// Phase1803 original server AND client DDDecisionMade registration
// both use the same name with -1 length. This verifies host-only
// compatibility against Phase1799 payload, Phase1801 framing and
// Phase1802 receive, not retail engine ID negotiation.
#include "sin_compat/original_dddecisionmade_paired_registration_phase1803.hpp"
#include "sin_compat/original_engine_usermessage_receive_phase1802.hpp"
#include "sin_compat/original_dd_decisionmade_record_lifetime_phase1796.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <vector>
namespace reg=sin_compat::original_dddecisionmade_paired_registration_phase1803;
namespace svc=sin_compat::original_engine_usermessage_frame_phase1801;
namespace wire=sin_compat::original_dddecisionmade_wire_bits_phase1799;
namespace rx=sin_compat::original_engine_usermessage_receive_phase1802;
namespace dd=sin_compat::original_dd_decisionmade_record_lifetime_phase1796;

struct Adapter final:dd::TypedReader {
    rx::PayloadReader& r;
    explicit Adapter(rx::PayloadReader& p) noexcept:r(p) {}
    bool ReadFloat32(float& out) noexcept override {
        return r.ReadFloat32(out);
    }
    bool ReadSigned16(std::int16_t& out) noexcept override {
        return r.ReadSigned16(out);
    }
};
struct Client final {
    dd::State state{};
    std::size_t invocations=0u;
    std::size_t failures=0u;
    std::size_t bitsRead=0u;
};
static void OnDD(void* ctx,rx::PayloadReader& data) noexcept {
    auto& client=*static_cast<Client*>(ctx);
    ++client.invocations;
    Adapter adapter(data);
    dd::Outcome outcome{};
    if(!dd::TryApply(adapter,client.state,outcome) ||
       outcome.declaredBitsRead!=data.Cursor()) {
        ++client.failures;
        return;
    }
    client.bitsRead+=data.Cursor();
}
static wire::Message Ordinary(std::int32_t n) {
    wire::Message m{};m.kind=wire::Kind::Ordinary;
    m.record={1.0f,n,-n,32767,1.25f,2.5f,-3.75f,4.125f};
    return m;
}
static wire::Message Control(wire::Kind kind) {
    wire::Message m{};m.kind=kind;return m;
}
static void Deliver(const reg::NamedRegistry& s,
                    const reg::NamedRegistry& c,
                    std::uint32_t expectedId,
                    const wire::Message& message,
                    rx::Registry& receiving,Client& host) {
    svc::Frame packet{};
    assert(reg::TryBuildDDFrame(s,c,message,packet));
    assert(packet.messageId==expectedId);
    const auto bits=message.kind==wire::Kind::Ordinary?208u:32u;
    assert(packet.payloadBits==bits);
    std::vector<std::uint8_t> bytes((svc::kHeaderBits+bits+7u)/8u);
    std::size_t end=0u;
    assert(svc::TryWriteAt(packet,bytes,0u,end));
    assert(bytes.size()==(message.kind==wire::Kind::Ordinary?29u:7u));
    std::size_t consumed=0u;
    rx::Outcome outcome{};
    const auto before=host.invocations;
    assert(rx::TryProcess(bytes,end,consumed,receiving,outcome));
    assert(consumed==end && outcome.callbacksInvoked==1u &&
           outcome.payloadBits==bits && host.invocations==before+1u &&
           host.failures==0u && host.state.CheckInvariants());
}
int main() {
    static_assert(offsetof(reg::NativeDescriptorImage,declaredLength)==0u);
    static_assert(offsetof(reg::NativeDescriptorImage,nameToken)==4u);
    static_assert(offsetof(reg::NativeDescriptorImage,cleared)==8u);
    static_assert(offsetof(reg::NativeRegistrySlotImage,descriptorToken)==20u);
    reg::NamedRegistry server{},client{};
    svc::Frame output{};output.messageId=251u;output.payloadBits=5u;
    assert(!reg::TryBuildDDFrame(server,client,Ordinary(11),output));
    assert(output.messageId==251u && output.payloadBits==5u);
    assert(!server.TryBind(256u,reg::kMessageName,reg::kVariableLength));
    assert(!server.TryBind(71u,nullptr,reg::kVariableLength));
    assert(!server.TryBind(71u,"",reg::kVariableLength));
    assert(!server.TryBind(71u,reg::kMessageName,-2));
    assert(!server.TryBind(71u,reg::kMessageName,256));
    assert(server.TryBind(71u,reg::kMessageName,reg::kVariableLength));
    assert(client.TryBind(71u,reg::kMessageName,reg::kVariableLength));
    assert(!server.TryBind(71u,"Other",reg::kVariableLength));
    assert(!server.TryBind(72u,reg::kMessageName,reg::kVariableLength));
    assert(server.TryBind(72u,"AnotherMessage",5));
    assert(server.FindByName(reg::kMessageName)->declaredLength==-1);
    assert(client.FindByName(reg::kMessageName)->declaredLength==-1);
    assert(server.FindById(71u)->name==client.FindById(71u)->name);
    assert(server.FindByName("missing")==nullptr);
    assert(server.FindById(256u)==nullptr);
    assert(reg::TryBuildDDFrame(server,client,Ordinary(11),output));
    assert(output.messageId==71u && output.payloadBits==208u);
    const auto saved=output;
    auto bad=Ordinary(32768);
    assert(!reg::TryBuildDDFrame(server,client,bad,output));
    assert(output==saved);
    // Name match with different negotiated IDs does NOT establish
    // compatible on-wire dispatch. IDs are HOST labels, not guessed
    // original retail ID values.
    reg::NamedRegistry differentClient{};
    assert(differentClient.TryBind(193u,reg::kMessageName,-1));
    assert(!reg::TryBuildDDFrame(server,differentClient,Ordinary(11),output));
    assert(output==saved);
    reg::NamedRegistry fixedClient{};
    assert(fixedClient.TryBind(71u,reg::kMessageName,26));
    assert(!reg::TryBuildDDFrame(server,fixedClient,Ordinary(11),output));
    assert(output==saved);
    rx::Registry callbacks{};
    Client clientState{};
    assert(callbacks.Bind(71u,reg::kMessageName));
    assert(callbacks.Hook(71u,{&clientState,&OnDD}));
    Deliver(server,client,71u,Control(wire::Kind::HardReset),
            callbacks,clientState);
    Deliver(server,client,71u,Ordinary(11),callbacks,clientState);
    Deliver(server,client,71u,Control(wire::Kind::SoftReset),
            callbacks,clientState);
    Deliver(server,client,71u,Ordinary(22),callbacks,clientState);
    assert(clientState.invocations==4u && clientState.failures==0u);
    assert(clientState.state.records.size()==2u &&
           clientState.state.records[0u].signed16Field2==11 &&
           clientState.state.records[1u].signed16Field2==22 &&
           clientState.state.active[0u]==1u &&
           !clientState.state.active[1u].has_value());
    // Exercise another DYNAMIC host-registry ID, not a purported
    // original ID. One 32-bit reset then ordinary records.
    reg::NamedRegistry server2{},client2{};
    assert(server2.TryBind(193u,reg::kMessageName,-1));
    assert(client2.TryBind(193u,reg::kMessageName,-1));
    rx::Registry receive2{};Client host2{};
    assert(receive2.Bind(193u,reg::kMessageName));
    assert(receive2.Hook(193u,{&host2,&OnDD}));
    std::size_t sent=0u;
    for(std::size_t i=0u;i<2500u;++i) {
        Deliver(server2,client2,193u,Control(wire::Kind::HardReset),
                receive2,host2);
        Deliver(server2,client2,193u,Ordinary(static_cast<std::int32_t>(i)),
                receive2,host2);
        sent+=2u;
        assert(host2.state.records.size()==1u &&
               host2.state.records[0u].signed16Field2==static_cast<std::int32_t>(i));
    }
    assert(host2.invocations==sent && host2.failures==0u);
    assert(!reg::CanPublishRetailNetworking());
    std::puts("PASS Phase1803 both original DDDecisionMade -1 variable registries, 5000 framed deliveries, two dynamic host IDs, 4B/26B payloads; retail OFF");
}
