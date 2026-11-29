// Phase1799: bridge exact 32/208-bit source scalar payloads into the
// existing Phase1796 host receiver and Phase1797/1798 source senders.
// This is an original-free typed payload test, not a network frame.
#include "sin_compat/original_dddecisionmade_wire_bits_phase1799.hpp"
#include "sin_compat/original_dd_decisionmade_server_replay_phase1797.hpp"
#include "sin_compat/original_dd_decisionmade_full_history_phase1798.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <optional>
#include <vector>
namespace wire=sin_compat::original_dddecisionmade_wire_bits_phase1799;
namespace dd=sin_compat::original_dd_decisionmade_record_lifetime_phase1796;
namespace quick=sin_compat::original_dd_decisionmade_server_replay_phase1797;
namespace full=sin_compat::original_dd_decisionmade_full_history_phase1798;

struct Token { bool isFloat=false;float f=0.0f;std::int16_t i=0; };
struct Reader final:dd::TypedReader {
    std::vector<Token> tokens;
    std::size_t next=0u;
    bool ReadFloat32(float& output) noexcept override {
        if(next>=tokens.size() || !tokens[next].isFloat)return false;
        output=tokens[next++].f;return true;
    }
    bool ReadSigned16(std::int16_t& output) noexcept override {
        if(next>=tokens.size() || tokens[next].isFloat)return false;
        output=tokens[next++].i;return true;
    }
};
static wire::Record ToWire(const dd::Record& r) {
    return {r.firstFloat,r.signed16Field2,r.signed16Field3,
            r.signed16Field4,r.floatField5,r.floatField6,
            r.floatField7,r.floatField8};
}
static dd::Record Example(float first,int id) {
    dd::Record r{};r.firstFloat=first;
    r.signed16Field2=id;r.signed16Field3=-id;
    r.signed16Field4=32767;
    r.floatField5=1.5f;r.floatField6=-2.25f;
    r.floatField7=7.125f;r.floatField8=0.0f;
    return r;
}
static Reader ToTypedSource(const wire::Message& decoded) {
    Reader reader{};
    if(decoded.kind!=wire::Kind::Ordinary) {
        reader.tokens.push_back({true,
            decoded.kind==wire::Kind::HardReset?-2.0f:-1.0f,0});
        return reader;
    }
    const auto& r=decoded.record;
    reader.tokens={{true,r.a,0},
        {false,0,static_cast<std::int16_t>(r.b)},
        {false,0,static_cast<std::int16_t>(r.c)},
        {false,0,static_cast<std::int16_t>(r.d)},
        {true,r.e,0},{true,r.f,0},{true,r.g,0},{true,r.h,0}};
    return reader;
}
static void ApplyWire(const wire::Message& source,dd::State& client) {
    wire::Payload bits{};
    assert(wire::TryEncode(source,bits));
    // Encode/decode the 2006 source's actual typed bit payload before
    // handing its values to the existing original-client host model.
    wire::Message decoded{};
    assert(wire::TryDecode(bits,decoded));
    assert(source.kind==decoded.kind);
    Reader reader=ToTypedSource(decoded);
    dd::Outcome outcome{};
    assert(dd::TryApply(reader,client,outcome));
    assert(reader.next==reader.tokens.size());
    assert(outcome.declaredBitsRead==bits.bits);
    if(source.kind==wire::Kind::Ordinary) {
        assert(outcome.branch==dd::Branch::OrdinaryRecord);
        assert(client.records.back().signed16Field2==source.record.b);
        assert(wire::FloatBits(client.records.back().firstFloat)==
               wire::FloatBits(source.record.a));
    } else assert(outcome.branch==
        (source.kind==wire::Kind::HardReset?
         dd::Branch::ClearOwnedList:dd::Branch::ClearTwoAliases));
}
static void ApplyFull(const full::Batch& plan,dd::State& client) {
    for(const auto& frame:plan.frames) {
        wire::Message message{};
        if(frame.kind==full::FrameKind::OrdinaryRecord) {
            message.kind=wire::Kind::Ordinary;
            message.record=ToWire(frame.record);
        } else message.kind=frame.kind==full::FrameKind::HardReset?
              wire::Kind::HardReset:wire::Kind::SoftReset;
        ApplyWire(message,client);
    }
}
static void ApplyQuick(const quick::OutboundBatch& plan,dd::State& client) {
    for(const auto& frame:plan.frames) {
        wire::Message message{};
        message.kind=frame.kind==quick::FrameKind::OrdinaryRecord?
                     wire::Kind::Ordinary:wire::Kind::SoftReset;
        if(message.kind==wire::Kind::Ordinary)
            message.record=ToWire(frame.record);
        ApplyWire(message,client);
    }
}
int main() {
    static_assert(sizeof(dd::Record)==sizeof(wire::Record));
    full::ServerSnapshot server{};
    server.sourceControllerEnabled=true;
    server.sourceRecipientExists=true;
    server.orderedHistory={Example(1.0f,101),Example(2.0f,202),
                           Example(3.0f,303),Example(4.0f,404)};
    server.activeSlotsPresent={true,true};
    full::Batch fullHistory{};
    assert(full::TryPlan(server,fullHistory));
    assert(fullHistory.frames.size()==6u &&
           fullHistory.aggregateTypedPayloadBits==64u+4u*208u);
    dd::State client{};
    client.records.push_back(Example(90.0f,90));
    client.active={0u,0u};
    ApplyFull(fullHistory,client);
    assert(client.records.size()==4u &&
           client.records[0u].signed16Field2==101 &&
           client.records[1u].signed16Field2==202 &&
           client.records[2u].signed16Field2==404 &&
           client.records[3u].signed16Field2==303 &&
           client.active[0u]==2u && client.active[1u]==3u);
    ApplyFull(fullHistory,client);
    assert(client.records.size()==4u && client.active[0u]==2u);
    quick::SourceServerView q{};
    q.sourceControllerEnabled=true;q.sourceRecipientExists=true;
    q.active={Example(10.0f,10),Example(11.0f,11)};
    quick::OutboundBatch batch{};
    assert(quick::TryPlan(q,batch) && batch.frames.size()==3u);
    ApplyQuick(batch,client);
    assert(client.records.size()==6u &&
           client.records[4u].signed16Field2==10 &&
           client.records[5u].signed16Field2==11 &&
           client.active[0u]==4u && client.active[1u]==5u);
    const auto retained=client.records.size();
    wire::Message hard{};hard.kind=wire::Kind::HardReset;
    ApplyWire(hard,client);
    assert(client.records.empty() && !client.active[0u] &&
           !client.active[1u] && retained==6u);
    server.orderedHistory={Example(std::numeric_limits<float>::quiet_NaN(),7)};
    server.activeSlotsPresent={false,false};
    assert(full::TryPlan(server,fullHistory));
    ApplyFull(fullHistory,client);
    assert(client.records.size()==1u &&
           std::isnan(client.records[0u].firstFloat));
    // Deterministic varied full histories and quick active refreshes.
    std::uint32_t seed=0x17991799u;
    std::size_t frames=0u;
    for(std::size_t n=0u;n<2500u;++n) {
        seed=seed*1664525u+1013904223u;
        const auto count=static_cast<std::size_t>(seed%7u);
        server.orderedHistory.clear();
        for(std::size_t i=0u;i<count;++i) {
            seed=seed*1664525u+1013904223u;
            if((seed&3u)!=0u)
                server.orderedHistory.push_back(Example(
                    static_cast<float>((seed>>12u)&127u),
                    static_cast<int>((seed>>3u)&0x3ffu)));
            else server.orderedHistory.push_back(std::nullopt);
        }
        const auto slots=count>=2u?2u:count;
        server.activeSlotsPresent={slots>=1u,slots>=2u};
        assert(full::TryPlan(server,fullHistory));
        frames+=fullHistory.frames.size();
        ApplyFull(fullHistory,client);
        assert(client.CheckInvariants());
        assert(client.records.size()<=count);
    }
    assert(frames>=5000u);
    assert(!wire::CanPublishRetailNetworking());
    std::puts("PASS Phase1799 exact 208/32-bit payload bridge into original client Phase1796 via quick Phase1797 and full-history Phase1798 source plans, 2500 mixed histories, no retail net transport");
}
