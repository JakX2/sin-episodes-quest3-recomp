// Phase1801: host-only Source-shaped replay through the original 2006
// engine's 5+8+11 SVC_UserMessage framing, into the client typed reader.
// This is NOT a netchannel, original engine invocation or live game.
#include "sin_compat/original_dddecisionmade_message_boundary_phase1800.hpp"
#include "sin_compat/original_dd_decisionmade_full_history_phase1798.hpp"
#include "sin_compat/original_engine_usermessage_frame_phase1801.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <utility>
#include <vector>
namespace boundary=sin_compat::original_dddecisionmade_message_boundary_phase1800;
namespace frame=sin_compat::original_engine_usermessage_frame_phase1801;
namespace wire=sin_compat::original_dddecisionmade_wire_bits_phase1799;
namespace history=sin_compat::original_dd_decisionmade_full_history_phase1798;
namespace dd=sin_compat::original_dd_decisionmade_record_lifetime_phase1796;

struct Delivery final {std::uint32_t recipient=0u;std::vector<std::uint8_t> bytes;};
struct FakeEngine final {
    std::int32_t dynamicId=71;
    std::uint32_t activeRecipient=0u;
    std::int32_t activeId=-1;
    bool active=false;
    bool hasPayload=false;
    Delivery staged{};
    std::vector<Delivery> delivered;
};
static std::int32_t Lookup(void* context,const char* name) noexcept {
    auto& e=*static_cast<FakeEngine*>(context);
    return std::strcmp(name,boundary::kSourceDDMessageName)==0?e.dynamicId:-1;
}
static std::uint32_t Begin(void* context,std::uint32_t recipient,
                           std::int32_t id) noexcept {
    auto& e=*static_cast<FakeEngine*>(context);
    if(e.active)return 0u;
    e.active=true;e.hasPayload=false;e.activeRecipient=recipient;
    e.activeId=id;e.staged={};return 0x110u; // host-owned fake writer
}
static bool Write(void* context,std::uint32_t writer,
                  const std::uint8_t* payload,std::size_t bits) noexcept {
    auto& e=*static_cast<FakeEngine*>(context);
    if(!e.active || writer!=0x110u || e.hasPayload || !payload ||
       e.activeId<0 || e.activeId>255 ||
       (bits!=wire::kControlBits && bits!=wire::kRecordBits))return false;
    try {
        frame::Frame msg{};
        msg.messageId=static_cast<std::uint32_t>(e.activeId);
        msg.payloadBits=bits;
        msg.payload.assign(payload,payload+(bits+7u)/8u);
        Delivery staged{};
        staged.recipient=e.activeRecipient;
        staged.bytes.resize((frame::kHeaderBits+bits+7u)/8u);
        std::size_t end=0u;
        if(!frame::TryWriteAt(msg,staged.bytes,0u,end) ||
           end!=frame::kHeaderBits+bits)return false;
        e.staged=std::move(staged);e.hasPayload=true;
        return true;
    } catch(...) {return false;}
}
static void End(void* context) noexcept {
    auto& e=*static_cast<FakeEngine*>(context);
    assert(e.active);
    if(e.hasPayload)e.delivered.push_back(std::move(e.staged));
    e.active=false;e.hasPayload=false;
}
static boundary::Hooks Hooks(FakeEngine& e) {
    return {&e,&e,Lookup,Begin,Write,End};
}
static wire::Message ToWire(const history::Frame& f) {
    wire::Message m{};
    if(f.kind==history::FrameKind::HardReset)m.kind=wire::Kind::HardReset;
    else if(f.kind==history::FrameKind::SoftReset)m.kind=wire::Kind::SoftReset;
    else {
        m.kind=wire::Kind::Ordinary;
        const auto& r=f.record;
        m.record={r.firstFloat,r.signed16Field2,r.signed16Field3,
                  r.signed16Field4,r.floatField5,r.floatField6,
                  r.floatField7,r.floatField8};
    }
    return m;
}
struct Token final {bool isFloat=false;float f=0.0f;std::int16_t i=0;};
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
static Reader ToReader(const wire::Message& m) {
    Reader reader{};
    if(m.kind!=wire::Kind::Ordinary) {
        reader.tokens.push_back({true,m.kind==wire::Kind::HardReset?-2.0f:-1.0f,0});
        return reader;
    }
    const auto& r=m.record;
    reader.tokens={{true,r.a,0},
        {false,0,static_cast<std::int16_t>(r.b)},
        {false,0,static_cast<std::int16_t>(r.c)},
        {false,0,static_cast<std::int16_t>(r.d)},
        {true,r.e,0},{true,r.f,0},{true,r.g,0},{true,r.h,0}};
    return reader;
}
static bool Receive(const Delivery& delivery,std::uint32_t recipient,
                    std::uint32_t expectedId,dd::State& client) {
    if(delivery.recipient!=recipient)return false;
    frame::Frame packet{};std::size_t readBits=0u;
    if(!frame::TryReadAt(delivery.bytes,0u,delivery.bytes.size()*8u,
                         packet,readBits) ||
       packet.messageId!=expectedId ||
       readBits!=delivery.bytes.size()*8u)return false;
    wire::Message decoded{};
    if(!wire::TryDecode(packet.payload.data(),packet.payload.size(),
                        packet.payloadBits,decoded))return false;
    Reader reader=ToReader(decoded);
    dd::Outcome outcome{};
    if(!dd::TryApply(reader,client,outcome))return false;
    return reader.next==reader.tokens.size() &&
           outcome.declaredBitsRead==packet.payloadBits;
}
static dd::Record Record(float first,int id) {
    return {first,id,-id,32767,1.25f,2.5f,-3.75f,4.125f};
}
int main() {
    FakeEngine engine{};
    auto hooks=Hooks(engine);
    boundary::State sender{};
    history::ServerSnapshot server{};
    server.sourceControllerEnabled=true;
    server.sourceRecipientExists=true;
    server.orderedHistory={Record(1.0f,101),Record(2.0f,202),
                           Record(3.0f,303),Record(4.0f,404)};
    server.activeSlotsPresent={true,true};
    history::Batch plan{};
    assert(history::TryPlan(server,plan) && plan.frames.size()==6u);
    for(const auto& item:plan.frames) {
        assert(boundary::TryBegin(hooks,42u,boundary::kSourceDDMessageName,sender));
        assert(boundary::TryWrite(hooks,ToWire(item),sender));
        assert(boundary::TryEnd(hooks,sender));
    }
    assert(engine.delivered.size()==6u && sender.emittedMessages==6u);
    dd::State client{};
    for(const auto& item:engine.delivered)
        assert(Receive(item,42u,71u,client));
    assert(client.records.size()==4u && client.active[0u]==2u &&
           client.active[1u]==3u && client.CheckInvariants());
    assert(engine.delivered.front().bytes.size()==7u);
    assert(engine.delivered[1u].bytes.size()==29u);
    assert(!Receive(engine.delivered[1u],42u,72u,client));
    assert(!Receive(engine.delivered[1u],43u,71u,client));
    assert(client.records.size()==4u);
    Delivery truncated=engine.delivered[1u];truncated.bytes.pop_back();
    assert(!Receive(truncated,42u,71u,client) && client.records.size()==4u);
    // Phase1800 allows a synthetic arbitrary registry ID of 391;
    // original engine's actual 8-bit user-message ID cannot encode it.
    engine.dynamicId=391;
    const auto before=engine.delivered.size();
    assert(boundary::TryBegin(hooks,42u,boundary::kSourceDDMessageName,sender));
    assert(!boundary::TryWrite(hooks,ToWire(plan.frames[1u]),sender));
    assert(boundary::TryEnd(hooks,sender));
    assert(engine.delivered.size()==before);
    engine.dynamicId=71;
    // Keep host-only boundaries explicit. No network/retail switch enabled.
    assert(!boundary::CanPublishRetailNetworking());
    assert(!frame::CanPublishRetailNetworking());
    assert(!wire::CanPublishRetailNetworking());
    std::puts("PASS Phase1801 full-history 6 original DDDecisionMade frames through Phase1800 named Begin/End, Phase1799 payload, engine 5+8+11 frame and Phase1796 client, with ID 391 refusal and malformed delivery");
}
