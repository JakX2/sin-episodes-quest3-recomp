/* Phase1842 source-only original-free 20-byte SendTable/RecvTable ROOT
 * descriptor images, no original executable bytes, actual game DLL,
 * real SendProp/RecvProp records, proxy callbacks, or networking.
 */
#include "../src/owned_network_table_roots_phase1842.hpp"
#include "class_registry_manifest_phase1839.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

namespace old=sin_phase1839;
namespace own=sin_phase1842;
namespace fixture=sin_phase1839_test_manifest;
static std::unique_ptr<old::Snapshot> Source(bool server) {
    auto snap=std::make_unique<old::Snapshot>();
    snap->count=server?164u:191u;
    snap->sourceManifestMatches=true;
    snap->orderedNameHash=server?old::kSourceServerNameHash:
                                 old::kSourceClientNameHash;
    for(std::size_t i=0u;i<snap->count;++i) {
        const auto* name=server?fixture::kServerNames[i]:
                                fixture::kClientNames[i];
        const std::size_t n=std::strlen(name);
        assert(n>0u && n<old::kNameBytes);
        std::memset(snap->rows[i].name,0u,old::kNameBytes);
        std::memcpy(snap->rows[i].name,name,n+1u);
        snap->rows[i].classId=-1;
    }
    return snap;
}
int main() {
    auto cs=Source(false);
    auto ss=Source(true);
    auto client=std::make_unique<own::ClientRoots>();
    auto server=std::make_unique<own::ServerRoots>();
    constexpr std::uint32_t cbase=0x14300000u;
    constexpr std::uint32_t sbase=0x25300000u;

    assert(sizeof(own::RecvTable32)==20u);
    assert(sizeof(own::SendTable32)==20u);
    assert(offsetof(own::RecvTable32,name)==12u);
    assert(offsetof(own::SendTable32,name)==8u);
    assert(own::BuildClient(*cs,cbase,*client)==own::Status::Ok);
    assert(own::BuildServer(*ss,sbase,*server)==own::Status::Ok);
    assert(own::ValidateClient(*client,cbase));
    assert(own::ValidateServer(*server,sbase));
    assert(client->totalDeclared==939u);
    assert(server->totalDeclared==858u);
    for(std::size_t i=0u;i<191u;++i) {
        const auto& d=client->roots[i];
        assert(d.props==0u && d.decoderAux==0u && d.flags==0u);
        assert(d.propCount==own::cat::kRecvRoots[i].declaredProps);
        assert(d.name==cbase+static_cast<std::uint32_t>(
                 offsetof(own::ClientRoots,names)+i*old::kNameBytes));
        assert(std::strcmp(client->names[i],
                           own::cat::kRecvRoots[i].name)==0);
    }
    for(std::size_t i=0u;i<164u;++i) {
        const auto& d=server->roots[i];
        assert(d.props==0u && d.precalc==0u && d.flags==0u);
        assert(d.propCount==own::cat::kSendRoots[i].declaredProps);
        assert(d.name==sbase+static_cast<std::uint32_t>(
                 offsetof(own::ServerRoots,names)+i*old::kNameBytes));
        assert(std::strcmp(server->names[i],
                           own::cat::kSendRoots[i].name)==0);
    }
    const auto p=own::PairCatalogs(*cs,*ss);
    assert(p.matchesPhase1783);
    assert(p.matches==164u && p.clientOnly==27u && p.caseOnly==1u &&
           p.equalCounts==157u && p.extraClientProps==7u &&
           p.incompatible==0u);
    assert(own::cat::kRecvRoots[75].declaredProps==9u);
    assert(std::strcmp(own::cat::kRecvRoots[75].name,"DT_World")==0);
    assert(std::strcmp(own::cat::kSendRoots[156].name,"DT_WORLD")==0);
    assert(own::sin_phase1841::kClients==191u); // source layout linkage

    // A client-only extra receive property is NOT an original server
    // SendProp, nor proof that source networking is unusable.
    const std::uint32_t expectedServerExtraIndices[7]={
        34u,44u,63u,68u,90u,125u,146u};
    for(const auto si:expectedServerExtraIndices) {
        const auto cname=ss->rows[si].name;
        std::size_t ci=191u;
        for(std::size_t j=0u;j<191u;++j)
            if(sin_phase1841::EqFoldAscii(cname,cs->rows[j].name)) {
                ci=j;
                break;
            }
        assert(ci<191u);
        assert(own::cat::kRecvRoots[ci].declaredProps==
               own::cat::kSendRoots[si].declaredProps+1u);
    }

    client->roots[0].props=0x24300000u; // fake original pointer rejected
    assert(!own::ValidateClient(*client,cbase));
    assert(own::BuildClient(*cs,cbase,*client)==own::Status::Ok);
    client->roots[0].decoderAux=0x24300000u;
    assert(!own::ValidateClient(*client,cbase));
    assert(own::BuildClient(*cs,cbase,*client)==own::Status::Ok);
    client->roots[0].name=cbase;
    assert(!own::ValidateClient(*client,cbase));
    assert(own::BuildClient(*cs,cbase,*client)==own::Status::Ok);
    client->names[0][0]='X';
    assert(!own::ValidateClient(*client,cbase));
    assert(own::BuildClient(*cs,cbase,*client)==own::Status::Ok);
    client->roots[0].propCount+=1;
    assert(!own::ValidateClient(*client,cbase));
    assert(own::BuildClient(*cs,cbase,*client)==own::Status::Ok);

    server->roots[0].props=0x22400000u;
    assert(!own::ValidateServer(*server,sbase));
    assert(own::BuildServer(*ss,sbase,*server)==own::Status::Ok);
    server->roots[0].precalc=0x22400000u;
    assert(!own::ValidateServer(*server,sbase));
    assert(own::BuildServer(*ss,sbase,*server)==own::Status::Ok);
    server->roots[0].flags=1u;
    assert(!own::ValidateServer(*server,sbase));
    assert(own::BuildServer(*ss,sbase,*server)==own::Status::Ok);
    server->names[0][0]='X';
    assert(!own::ValidateServer(*server,sbase));
    assert(own::BuildServer(*ss,sbase,*server)==own::Status::Ok);
    server->roots[0].propCount=4000;
    assert(!own::ValidateServer(*server,sbase));
    assert(own::BuildServer(*ss,sbase,*server)==own::Status::Ok);

    cs->rows[0].name[0]='X';
    assert(own::BuildClient(*cs,cbase,*client)==own::Status::BadSnapshot);
    assert(!client->ready);
    assert(!own::PairCatalogs(*cs,*ss).matchesPhase1783);
    cs=Source(false);
    assert(own::BuildClient(*cs,cbase,*client)==own::Status::Ok);
    assert(own::BuildClient(*cs,0u,*client)==own::Status::AddressOverflow);
    assert(!client->ready);
    assert(own::BuildServer(*ss,0xFFFFFF00u,*server)==
           own::Status::AddressOverflow);
    assert(!server->ready);
    std::puts("PASS Phase1842 original-free 191 RecvTable and 164 SendTable native 20-byte root headers: owned name relocation, source 939/858 declared props, 164 table pairs with 7 extra client receive properties, 1 case-only DT_WORLD, 27 client-only, NULL callback/property pointers and forged-metadata refusal");
    return 0;
}
