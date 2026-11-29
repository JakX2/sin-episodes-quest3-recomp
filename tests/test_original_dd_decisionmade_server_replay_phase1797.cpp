#include "sin_compat/original_dd_decisionmade_server_replay_phase1797.hpp"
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

namespace dd=sin_compat::original_dd_decisionmade_record_lifetime_phase1796;
namespace send=sin_compat::original_dd_decisionmade_server_replay_phase1797;
struct TypedToken final {
    enum class Kind:std::uint8_t {Float,Signed16};
    Kind kind;
    float f=0.0f;
    std::int16_t i=0;
};
struct Reader final:dd::TypedReader {
    std::vector<TypedToken> tokens;
    std::size_t at=0u;
    bool ReadFloat32(float& result) noexcept override {
        if(at>=tokens.size() || tokens[at].kind!=TypedToken::Kind::Float)
            return false;
        result=tokens[at++].f;return true;
    }
    bool ReadSigned16(std::int16_t& result) noexcept override {
        if(at>=tokens.size() || tokens[at].kind!=TypedToken::Kind::Signed16)
            return false;
        result=tokens[at++].i;return true;
    }
};
static Reader TypedFrame(const send::Frame& f) {
    Reader reader{};
    if(f.kind==send::FrameKind::SoftReset) {
        reader.tokens.push_back({TypedToken::Kind::Float,-1.0f,0});
        return reader;
    }
    const auto& r=f.record;
    reader.tokens={{TypedToken::Kind::Float,r.firstFloat,0},
        {TypedToken::Kind::Signed16,0,static_cast<std::int16_t>(r.signed16Field2)},
        {TypedToken::Kind::Signed16,0,static_cast<std::int16_t>(r.signed16Field3)},
        {TypedToken::Kind::Signed16,0,static_cast<std::int16_t>(r.signed16Field4)},
        {TypedToken::Kind::Float,r.floatField5,0},
        {TypedToken::Kind::Float,r.floatField6,0},
        {TypedToken::Kind::Float,r.floatField7,0},
        {TypedToken::Kind::Float,r.floatField8,0}};
    return reader;
}
static void Apply(const send::OutboundBatch& batch,dd::State& state) {
    for(const auto& f:batch.frames) {
        auto source=TypedFrame(f);
        dd::Outcome out{};
        assert(dd::TryApply(source,state,out));
        assert(source.at==source.tokens.size());
        assert(out.declaredBitsRead==f.typedPayloadBits);
        if(f.kind==send::FrameKind::SoftReset)
            assert(out.branch==dd::Branch::ClearTwoAliases);
        else assert(out.branch==dd::Branch::OrdinaryRecord);
    }
}
static dd::Record OriginalRecord(float first,std::int16_t n) {
    dd::Record r{};
    r.firstFloat=first;
    r.signed16Field2=n;
    r.signed16Field3=-n;
    r.signed16Field4=7;
    r.floatField5=1.25f;
    r.floatField6=2.5f;
    r.floatField7=-3.75f;
    r.floatField8=4.125f;
    return r;
}
int main() {
    static_assert(sizeof(dd::Record)==32u &&
                  send::kSourceFirstActiveSlotOffset==0x94u &&
                  send::kSourceSecondActiveSlotOffset==0x98u &&
                  send::kShortSentinelBits==0xBF800000u);
    send::OutboundBatch result{};
    result.aggregateTypedPayloadBits=999u;
    const dd::Record first=OriginalRecord(0.0f,-32768);
    const dd::Record second=OriginalRecord(10.0f,32767);
    send::SourceServerView server{};
    server.active[0u]=first;
    server.active[1u]=second;
    assert(send::TryPlan(server,result));
    assert(result.sourceGateSkipped && result.frames.empty() &&
           result.aggregateTypedPayloadBits==0u);
    server.sourceControllerEnabled=true;
    assert(send::TryPlan(server,result)); // no recipient => no send
    assert(result.sourceGateSkipped && result.frames.empty());
    server.sourceRecipientExists=true;
    assert(send::TryPlan(server,result));
    assert(!result.sourceGateSkipped && result.frames.size()==3u &&
           result.ordinaryCount==2u &&
           result.aggregateTypedPayloadBits==32u+208u*2u);
    assert(result.frames[0].kind==send::FrameKind::SoftReset &&
           result.frames[0].typedPayloadBits==32u);
    assert(result.frames[1].record.signed16Field2==-32768 &&
           result.frames[2].record.signed16Field2==32767);
    // Pre-existing received records are owned independently from
    // active slots; original -1.0 soft reset must NOT free those.
    dd::State client{};
    client.records.push_back(OriginalRecord(0.5f,123));
    client.active[0u]=0u;
    Apply(result,client);
    assert(client.records.size()==3u && client.active[0u]==1u &&
           client.active[1u]==2u &&
           client.records[1u].signed16Field2==-32768 &&
           client.records[2u].signed16Field2==32767);
    // Original server sends another -1.0 and two records on every
    // successful invocation. It does NOT send a hard ownership clear.
    Apply(result,client);
    assert(client.records.size()==5u && client.active[0u]==3u &&
           client.active[1u]==4u);
    server.active[0u].reset();
    assert(send::TryPlan(server,result));
    assert(result.frames.size()==2u && result.ordinaryCount==1u &&
           result.aggregateTypedPayloadBits==240u &&
           result.frames[1u].record.signed16Field2==32767);
    Apply(result,client);
    assert(client.records.size()==6u && !client.active[1u].has_value() &&
           client.active[0u]==5u);
    server.active[1u].reset();
    assert(send::TryPlan(server,result));
    assert(result.frames.size()==1u && result.ordinaryCount==0u &&
           result.aggregateTypedPayloadBits==32u);
    Apply(result,client);
    assert(client.records.size()==6u &&
           !client.active[0u].has_value() && !client.active[1u].has_value());
    // The host refuses an 'ordinary' record that would be mistaken
    // by the original client for a negative control short frame.
    result.aggregateTypedPayloadBits=999u;
    server.active[0u]=OriginalRecord(-0.5f,10);
    assert(!send::TryPlan(server,result));
    assert(result.aggregateTypedPayloadBits==999u &&
           result.frames.size()==1u); // result unchanged on refusal
    server.active[0u]=OriginalRecord(-1.5f,10);
    assert(!send::TryPlan(server,result));
    server.active[0u]=OriginalRecord(-0.0f,10);
    assert(send::TryPlan(server,result) && result.frames.size()==2u);
    assert(std::signbit(result.frames[1u].record.firstFloat));
    server.active[0u]=OriginalRecord(std::numeric_limits<float>::quiet_NaN(),10);
    assert(send::TryPlan(server,result) && result.frames.size()==2u);
    dd::State nanState{};
    Apply(result,nanState);
    assert(nanState.records.size()==1u &&
           std::isnan(nanState.records[0u].firstFloat));
    // Deterministic host-only mixed model: status and ordering are
    // independent of source process pointers and list mutations.
    std::uint32_t state=0x17971797u;
    dd::State replay{};
    std::size_t produced=0u,replayed=0u;
    for(std::size_t i=0u;i<2500u;++i) {
        state=state*1664525u+1013904223u;
        server.sourceControllerEnabled=(state&3u)!=0u;
        server.sourceRecipientExists=(state&4u)!=0u;
        for(std::size_t slot=0u;slot<2u;++slot) {
            if(((state>>(slot*4u+4u))&1u)!=0u)
                server.active[slot]=OriginalRecord(
                    static_cast<float>((state>>(slot*4u+5u))&31u),
                    static_cast<std::int16_t>(state>>8u));
            else server.active[slot].reset();
        }
        assert(send::TryPlan(server,result));
        if(result.sourceGateSkipped)assert(result.frames.empty());
        else {
            assert(!result.frames.empty() &&
                   result.frames[0].kind==send::FrameKind::SoftReset);
            ++produced;
            const auto used=result.ordinaryCount;
            replayed+=used;
            if(replay.records.size()+used<=dd::kMaxHostRecords)Apply(result,replay);
        }
    }
    assert(produced>100u && replayed>100u &&
           replay.CheckInvariants() &&
           !send::CanPublishRetailNetworking());
    std::puts("PASS Phase1797 source-gated server DDDecisionMade -1.0 reset + up-to-two 208-bit records, exact 2-slot order, 2500 randomized cases and safe Phase1796 client replay; retail OFF");
}
