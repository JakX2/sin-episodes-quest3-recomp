// Phase1804 original pair: all 39 2006 PE32 names/lengths and
// source registration order match. Host offset is NOT retail ID.
#include "sin_compat/original_paired_usermessage_manifest_phase1804.hpp"
#include "sin_compat/original_engine_usermessage_receive_phase1802.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
namespace manifest=sin_compat::original_paired_usermessage_manifest_phase1804;
namespace reg=sin_compat::original_dddecisionmade_paired_registration_phase1803;
namespace svc=sin_compat::original_engine_usermessage_frame_phase1801;
namespace wire=sin_compat::original_dddecisionmade_wire_bits_phase1799;
namespace rx=sin_compat::original_engine_usermessage_receive_phase1802;
struct Observation final {
    std::size_t count=0u;
    std::size_t resetCount=0u;
    std::size_t consumedBits=0u;
    std::uint32_t lastSigned16=0u;
};
static void ReadDD(void* p,rx::PayloadReader& reader) noexcept {
    auto& o=*static_cast<Observation*>(p);
    float first=0.0f;
    assert(reader.ReadFloat32(first));
    ++o.count;
    if(first<0.0f) {
        ++o.resetCount;
        assert(reader.Remaining()==0u);
        o.consumedBits+=reader.Cursor();
        return;
    }
    std::uint32_t bits=0u;
    assert(reader.ReadUnsigned(16u,bits));
    o.lastSigned16=bits;
    assert(reader.ReadUnsigned(16u,bits));
    assert(reader.ReadUnsigned(16u,bits));
    for(std::size_t i=0u;i<4u;++i)
        assert(reader.ReadUnsigned(32u,bits));
    assert(reader.Cursor()==208u && reader.Remaining()==0u);
    o.consumedBits+=reader.Cursor();
}
static wire::Message Ordinary(std::int32_t i) {
    wire::Message m{};m.kind=wire::Kind::Ordinary;
    m.record={1.0f,i,-i,32767,1.25f,2.0f,3.0f,4.0f};
    return m;
}
static wire::Message Control(wire::Kind kind) {
    wire::Message m{};m.kind=kind;return m;
}
static void CheckOne(const reg::NamedRegistry& server,
                     const reg::NamedRegistry& client,
                     std::uint32_t syntheticId,
                     const wire::Message& original,
                     rx::Registry& consumer,
                     Observation& observed) {
    svc::Frame packet{};
    assert(reg::TryBuildDDFrame(server,client,original,packet));
    assert(packet.messageId==syntheticId);
    const auto len=original.kind==wire::Kind::Ordinary?208u:32u;
    assert(packet.payloadBits==len);
    const auto total=svc::kHeaderBits+packet.payloadBits;
    std::vector<std::uint8_t> bytes((total+7u)/8u);
    std::size_t cursor=0u;
    assert(svc::TryWriteAt(packet,bytes,0u,cursor) && cursor==total);
    rx::Outcome out{};
    std::size_t read=0u;
    const auto was=observed.count;
    assert(rx::TryProcess(bytes,total,read,consumer,out));
    assert(read==total && out.callbacksInvoked==1u &&
           out.messageId==syntheticId &&
           observed.count==was+1u);
}
int main() {
    assert(manifest::kCount==39u && manifest::kDDIndex==35u);
    assert(std::strcmp(manifest::kDeclarations[0u].name,"Train")==0);
    assert(std::strcmp(manifest::kDeclarations[20u].name,"ArenaMode")==0);
    assert(std::strcmp(manifest::kDeclarations[35u].name,reg::kMessageName)==0);
    assert(std::strcmp(manifest::kDeclarations[38u].name,"PoliceRadioMessage")==0);
    assert(manifest::kDeclarations[35u].declaredLength==-1);
    // Name ordering is original-static, ID offsets are synthetic.
    for(const std::uint32_t first:{0u,100u,217u}) {
        reg::NamedRegistry server{},client{};
        assert(manifest::TryInstallHostPair(first,server,client));
        assert(manifest::HostPairMatches(server,client,first));
        for(std::size_t i=0u;i<manifest::kCount;++i) {
            const auto* s=server.FindById(first+i);
            const auto* c=client.FindById(first+i);
            assert(s && c && s->name==c->name &&
                   s->declaredLength==c->declaredLength &&
                   s->declaredLength==manifest::kDeclarations[i].declaredLength &&
                   s->name==manifest::kDeclarations[i].name);
        }
        assert(server.FindById(first+35u)->name==reg::kMessageName);
        assert(client.FindByName(reg::kMessageName)->id==first+35u);
        rx::Registry consumer{};
        Observation observation{};
        const auto id=first+static_cast<std::uint32_t>(manifest::kDDIndex);
        assert(consumer.Bind(id,reg::kMessageName));
        assert(consumer.Hook(id,{&observation,&ReadDD}));
        CheckOne(server,client,id,Control(wire::Kind::HardReset),consumer,observation);
        CheckOne(server,client,id,Control(wire::Kind::SoftReset),consumer,observation);
        for(std::size_t i=0u;i<2500u;++i)
            CheckOne(server,client,id,Ordinary(static_cast<std::int32_t>(i)),
                     consumer,observation);
        assert(observation.count==2502u && observation.resetCount==2u &&
               observation.lastSigned16==2499u &&
               observation.consumedBits==2500u*208u+64u);
        const auto originalId=server.FindByName(reg::kMessageName)->id;
        assert(!manifest::TryInstallHostPair(218u,server,client));
        assert(server.FindByName(reg::kMessageName)->id==originalId);
        assert(manifest::HostPairMatches(server,client,first));
    }
    // A forged mismatch in the 39-source declaration names or sizes
    // must not be accepted as a matching original host pair.
    reg::NamedRegistry missing{},valid{};
    assert(valid.TryBind(35u,reg::kMessageName,-1));
    assert(!manifest::HostPairMatches(missing,valid,0u));
    assert(!manifest::HostPairMatches(valid,missing,0u));
    assert(!manifest::CanPublishRetailNetworking());
    std::puts("PASS Phase1804 source-paired 39-name manifests, DD position 35, three synthetic ID offsets, 7506 original-shaped SVC deliveries; retail OFF");
}
