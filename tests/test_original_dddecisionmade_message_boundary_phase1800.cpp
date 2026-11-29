#include "sin_compat/original_dddecisionmade_message_boundary_phase1800.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <cstdio>
#include <string>
#include <vector>
namespace boundary=sin_compat::original_dddecisionmade_message_boundary_phase1800;
namespace wire=sin_compat::original_dddecisionmade_wire_bits_phase1799;

struct FakeEngine final {
    std::int32_t id=71;
    std::uint32_t nextWriter=0x110u;
    bool writeAccepted=true;
    std::vector<char> events;
    std::vector<wire::Payload> payloads;
    std::vector<std::uint32_t> recipients;
    std::vector<std::int32_t> seenIds;
    std::string lastName;
};
static std::int32_t Lookup(void* ctx,const char* name) noexcept {
    auto& host=*static_cast<FakeEngine*>(ctx);
    host.events.push_back('L');host.lastName=name;
    return name==std::string(boundary::kSourceDDMessageName)?host.id:-1;
}
static std::uint32_t Begin(void* ctx,std::uint32_t recipient,
                           std::int32_t id) noexcept {
    auto& host=*static_cast<FakeEngine*>(ctx);
    host.events.push_back('B');host.seenIds.push_back(id);
    host.recipients.push_back(recipient);
    return host.nextWriter;
}
static bool Write(void* ctx,std::uint32_t writer,
                  const std::uint8_t* payload,std::size_t bits) noexcept {
    auto& host=*static_cast<FakeEngine*>(ctx);
    assert(writer==host.nextWriter && payload!=nullptr);
    host.events.push_back('W');
    if(!host.writeAccepted)return false;
    wire::Payload item{};
    assert(bits==32u || bits==208u);
    item.bits=bits;
    for(std::size_t i=0u;i<(bits+7u)/8u;++i)item.storage[i]=payload[i];
    host.payloads.push_back(item);
    return true;
}
static void End(void* ctx) noexcept {
    auto& host=*static_cast<FakeEngine*>(ctx);
    host.events.push_back('E');
}
static boundary::Hooks Make(FakeEngine& host) {
    return {&host,&host,Lookup,Begin,Write,End};
}
static wire::Message Ordinary(std::int32_t v,float first=1.0f) {
    wire::Message msg{};msg.kind=wire::Kind::Ordinary;
    msg.record={first,v,-v,32767,1.25f,2.5f,-3.75f,4.125f};
    return msg;
}
static void Verify(const wire::Message& msg,const wire::Payload& src) {
    wire::Message out{};assert(wire::TryDecode(src,out));
    assert(out.kind==msg.kind);
    if(out.kind==wire::Kind::Ordinary) {
        assert(out.record.b==msg.record.b &&
               wire::FloatBits(out.record.a)==wire::FloatBits(msg.record.a));
    }
}
int main() {
    FakeEngine host{};
    auto hooks=Make(host);
    boundary::State state{};
    assert(!state.IsActive());
    assert(!boundary::TryEnd(hooks,state));
    assert(!boundary::TryWrite(hooks,Ordinary(11),state));
    assert(!boundary::TryBegin(hooks,0u,boundary::kSourceDDMessageName,state));
    assert(host.events.empty());
    assert(!boundary::TryBegin(hooks,42u,"unknown-name",state));
    assert(host.events==std::vector<char>({'L'}) && !state.IsActive());
    host.events.clear();
    assert(boundary::TryBegin(hooks,42u,boundary::kSourceDDMessageName,state));
    assert(state.IsActive() && state.lastMessageId==71 &&
           host.seenIds.size()==1u && host.seenIds.back()==71 &&
           host.recipients.back()==42u);
    assert(!boundary::TryBegin(hooks,43u,boundary::kSourceDDMessageName,state));
    assert(host.events==std::vector<char>({'L','B'}));
    auto record=Ordinary(-32767);
    assert(boundary::TryWrite(hooks,record,state));
    assert(state.payloadBits==208u && host.payloads.size()==1u);
    Verify(record,host.payloads.back());
    auto invalid=Ordinary(32768);
    assert(!boundary::TryWrite(hooks,invalid,state) &&
           state.payloadBits==208u && host.payloads.size()==1u);
    host.writeAccepted=false;
    assert(!boundary::TryWrite(hooks,Ordinary(22),state));
    assert(state.payloadBits==208u);
    host.writeAccepted=true;
    assert(boundary::TryEnd(hooks,state));
    assert(!state.IsActive() && state.emittedMessages==1u &&
           host.events==std::vector<char>({'L','B','W','W','E'}));
    assert(!boundary::TryEnd(hooks,state));
    host.events.clear();
    // Host-only overflow guard is not a claim about retail buffer safety.
    assert(boundary::TryBegin(hooks,42u,boundary::kSourceDDMessageName,state));
    state.payloadBits=std::numeric_limits<std::size_t>::max()-1u;
    const auto previousPayloadCount=host.payloads.size();
    assert(!boundary::TryWrite(hooks,Ordinary(11),state));
    assert(state.payloadBits==std::numeric_limits<std::size_t>::max()-1u &&
           host.payloads.size()==previousPayloadCount);
    assert(boundary::TryEnd(hooks,state));
    host.events.clear();
    // No original DLL writer addresses. Arbitrary looked-up numeric ID
    // verifies name registry supplies ID rather than source hardcoding.
    host.id=391;
    assert(boundary::TryBegin(hooks,99u,boundary::kSourceDDMessageName,state));
    wire::Message hard{};hard.kind=wire::Kind::HardReset;
    assert(boundary::TryWrite(hooks,hard,state));
    Verify(hard,host.payloads.back());
    assert(state.payloadBits==32u && state.lastMessageId==391);
    assert(boundary::TryEnd(hooks,state));
    assert(state.emittedMessages==3u);
    // Unknown original source name is refused in host although the
    // commercial 2006 wrapper logs and forwards -1 to engine.
    host.id=-1;host.events.clear();
    assert(!boundary::TryBegin(hooks,99u,boundary::kSourceDDMessageName,state));
    assert(host.events==std::vector<char>({'L'}));
    host.id=71;host.nextWriter=0;
    assert(!boundary::TryBegin(hooks,99u,boundary::kSourceDDMessageName,state));
    assert(!state.IsActive());
    host.nextWriter=0x110u;
    // Multiple original DDDecisionMade typed frames MUST remain
    // separate begin/payload/end units. This is a host API contract,
    // not the original engine's serialized message header.
    host.events.clear();
    const auto earlier=state.emittedMessages;
    wire::Message soft{};soft.kind=wire::Kind::SoftReset;
    for(std::size_t i=0u;i<2500u;++i) {
        const auto msg=i%3u==0u?hard:i%3u==1u?soft:Ordinary(static_cast<int>(i));
        assert(boundary::TryBegin(hooks,100u+i%4u,boundary::kSourceDDMessageName,state));
        assert(boundary::TryWrite(hooks,msg,state));
        assert(boundary::TryEnd(hooks,state));
        assert(!state.IsActive());
        Verify(msg,host.payloads.back());
    }
    assert(state.emittedMessages==earlier+2500u &&
           host.events.size()==10000u &&
           host.payloads.size()==2502u);
    for(std::size_t i=0u;i<host.events.size();i+=4u)
        assert(host.events[i]=='L' && host.events[i+1u]=='B' &&
               host.events[i+2u]=='W' && host.events[i+3u]=='E');
    assert(!boundary::CanPublishRetailNetworking());
    std::puts("PASS Phase1800 original server name registry -> engine+0xAC Begin -> typed 32/208bit write -> engine+0xB0 End, 2500 distinct frames, fail-closed invalid IDs and nested sends; retail OFF");
}
