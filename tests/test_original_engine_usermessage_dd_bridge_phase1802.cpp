// Phase1802 end-to-end host-only receive: the original 2006
// DDDecisionMade full history through Source SVC frame and the client
// named registry into the original shape of the decision-list state.
#include "sin_compat/original_engine_usermessage_receive_phase1802.hpp"
#include "sin_compat/original_dddecisionmade_wire_bits_phase1799.hpp"
#include "sin_compat/original_dd_decisionmade_record_lifetime_phase1796.hpp"
#include "sin_compat/original_dd_decisionmade_full_history_phase1798.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <vector>
namespace rx=sin_compat::original_engine_usermessage_receive_phase1802;
namespace frame=sin_compat::original_engine_usermessage_frame_phase1801;
namespace wire=sin_compat::original_dddecisionmade_wire_bits_phase1799;
namespace dd=sin_compat::original_dd_decisionmade_record_lifetime_phase1796;
namespace full=sin_compat::original_dd_decisionmade_full_history_phase1798;

struct TypedAdapter final:dd::TypedReader {
    rx::PayloadReader& source;
    explicit TypedAdapter(rx::PayloadReader& s) noexcept:source(s) {}
    bool ReadFloat32(float& output) noexcept override {
        return source.ReadFloat32(output);
    }
    bool ReadSigned16(std::int16_t& output) noexcept override {
        return source.ReadSigned16(output);
    }
};
struct Client final {
    dd::State state{};
    std::size_t ddCalls=0u,successful=0u,totalBitsConsumed=0u;
    bool lastOk=false;
};
struct Observer final {
    std::size_t calls=0u,resetCount=0u,observedFromBit0=0u;
};
static void OnDDDecisionMade(void* context,rx::PayloadReader& reader) noexcept {
    auto& host=*static_cast<Client*>(context);
    ++host.ddCalls;
    TypedAdapter adapter(reader);
    dd::Outcome outcome{};
    host.lastOk=dd::TryApply(adapter,host.state,outcome);
    if(host.lastOk) {
        ++host.successful;
        host.totalBitsConsumed+=reader.Cursor();
        assert(reader.Cursor()==outcome.declaredBitsRead);
    }
}
static void Observe(void* context,rx::PayloadReader& reader) noexcept {
    auto& obs=*static_cast<Observer*>(context);
    ++obs.calls;
    obs.observedFromBit0+=reader.Cursor()==0u?1u:0u;
    float first=0.0f;
    assert(reader.ReadFloat32(first));
    if(first<0.0f)++obs.resetCount;
}
static dd::Record Record(float first,int id) {
    return {first,id,-id,32767,1.25f,2.5f,-3.75f,4.125f};
}
static wire::Message FromHistory(const full::Frame& f) {
    wire::Message m{};
    if(f.kind==full::FrameKind::HardReset)m.kind=wire::Kind::HardReset;
    else if(f.kind==full::FrameKind::SoftReset)m.kind=wire::Kind::SoftReset;
    else {
        m.kind=wire::Kind::Ordinary;
        const auto& r=f.record;
        m.record={r.firstFloat,r.signed16Field2,r.signed16Field3,
                  r.signed16Field4,r.floatField5,r.floatField6,
                  r.floatField7,r.floatField8};
    }
    return m;
}
static frame::Frame Build(std::uint32_t id,const wire::Message& m) {
    wire::Payload source{};
    assert(wire::TryEncode(m,source));
    frame::Frame out{};
    out.messageId=id;
    out.payloadBits=source.bits;
    out.payload.assign(source.storage.begin(),
                       source.storage.begin()+(source.bits+7u)/8u);
    return out;
}
int main() {
    rx::Registry registry{};
    Client client{};
    Observer observer{};
    constexpr std::uint32_t messageId=71u; // synthetic registry result
    assert(registry.Bind(messageId,rx::kSourceDDName));
    assert(registry.Hook(messageId,{&client,&OnDDDecisionMade}));
    assert(registry.Hook(messageId,{&observer,&Observe}));
    full::ServerSnapshot server{};
    server.sourceControllerEnabled=true;
    server.sourceRecipientExists=true;
    server.orderedHistory={Record(1.0f,101),Record(2.0f,202),
                           Record(3.0f,303),Record(4.0f,404)};
    server.activeSlotsPresent={true,true};
    full::Batch plan{};
    assert(full::TryPlan(server,plan) && plan.frames.size()==6u);
    std::vector<std::uint8_t> encoded(256u,0xa5u);
    std::size_t wrote=3u;
    for(const auto& item:plan.frames)
        assert(frame::TryWriteAt(Build(messageId,FromHistory(item)),
                                 encoded,wrote,wrote));
    std::size_t read=3u;
    rx::Outcome outcome{};
    for(std::size_t i=0u;i<plan.frames.size();++i) {
        assert(rx::TryProcess(encoded,wrote,read,registry,outcome));
        assert(outcome.callbacksInvoked==2u && outcome.messageId==71u);
        assert(client.lastOk && client.state.CheckInvariants());
    }
    assert(read==wrote && client.ddCalls==6u && client.successful==6u);
    assert(observer.calls==6u && observer.observedFromBit0==6u &&
           observer.resetCount==2u);
    assert(client.state.records.size()==4u &&
           client.state.records[0u].signed16Field2==101 &&
           client.state.records[1u].signed16Field2==202 &&
           client.state.records[2u].signed16Field2==404 &&
           client.state.records[3u].signed16Field2==303 &&
           client.state.active[0u]==2u && client.state.active[1u]==3u);
    assert(!rx::TryProcess(encoded,wrote,read,registry,outcome));
    assert(read==wrote && client.state.CheckInvariants());
    // Unknown 8-bit ID is framed/consumed but not dispatched.
    auto unknown=Build(99u,FromHistory(plan.frames[1u]));
    encoded.assign(40u,0u);wrote=0u;read=0u;
    assert(frame::TryWriteAt(unknown,encoded,wrote,wrote));
    assert(!rx::TryProcess(encoded,wrote,read,registry,outcome));
    assert(read==wrote && client.state.records.size()==4u);
    // 1000 repeat full-history cycles = 6000 additional callbacks,
    // with an owned-list hard reset before each replay.
    for(std::size_t j=0u;j<1000u;++j) {
        encoded.assign(256u,0u);wrote=0u;read=0u;
        for(const auto& item:plan.frames)
            assert(frame::TryWriteAt(Build(71u,FromHistory(item)),
                                     encoded,wrote,wrote));
        for(std::size_t i=0u;i<plan.frames.size();++i)
            assert(rx::TryProcess(encoded,wrote,read,registry,outcome));
        assert(client.state.records.size()==4u &&
               client.state.active[0u]==2u &&
               client.state.active[1u]==3u &&
               read==wrote && client.state.CheckInvariants());
    }
    assert(client.successful==6006u);
    assert(!rx::CanPublishRetailNetworking());
    std::puts("PASS Phase1802 1000 full-history cycles / 6006 real-shaped DD callbacks, independent reader copies and exact SVC framing; retail OFF");
}
