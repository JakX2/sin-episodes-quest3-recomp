/*
 * Phase1841: original-free native descriptor construction and full
 * 24/20-byte Source ABI invariants. Synthetic snapshot objects use only
 * original source-authenticated NAME catalogs, not original binaries.
 *
 * The descriptors are NEVER published to game engine; all executable
 * creators, SendTables and RecvTables are provably zero on every test.
 */
#include "../src/owned_class_descriptors_phase1841.hpp"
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
namespace own=sin_phase1841;
namespace fixture=sin_phase1839_test_manifest;

/* Portable, bounded synthetic fixture copies. Native MSVC Release
 * treats CRT unbounded string helpers as /W4 /WX violations, and no
 * test must introduce an out-of-bounds source or destination.
 */
static void CopyFakeName(char (&dest)[old::kNameBytes],const char *name) {
    const std::size_t n=std::strlen(name);
    assert(n>0u && n<old::kNameBytes);
    std::memset(dest,0,sizeof(dest));
    std::memcpy(dest,name,n+1u);
}
static std::unique_ptr<old::Snapshot> SourceSnapshot(bool server) {
    auto snapshot=std::make_unique<old::Snapshot>();
    snapshot->count=server?164u:191u;
    snapshot->orderedNameHash=server?old::kSourceServerNameHash:
                                    old::kSourceClientNameHash;
    snapshot->sourceManifestMatches=true;
    snapshot->serverIdsSequential=false;
    for(std::size_t i=0u;i<snapshot->count;++i) {
        const auto* name=server?fixture::kServerNames[i]:
                                fixture::kClientNames[i];
        assert(std::strlen(name)<old::kNameBytes);
        CopyFakeName(snapshot->rows[i].name,name);
        snapshot->rows[i].classId=-1;
    }
    return snapshot;
}
static void TestClient() {
    auto src=SourceSnapshot(false);
    auto image=std::make_unique<own::ClientImage>();
    constexpr std::uint32_t base=0x11800000u;
    assert(own::SourceSnapshot(*src,false));
    assert(own::BuildClient(*src,base,*image)==own::Status::Ok);
    assert(image->ready);
    assert(image->candidateMatched==164u);
    assert(own::ValidateClient(*image,base));
    unsigned unmatched=0;
    bool seenUnmatched=false;
    for(std::size_t i=0u;i<own::kClients;++i) {
        const auto& d=image->nodes[i];
        assert(d.creator==0u && d.eventCreator==0u &&
               d.recvTable==0u && d.classId==-1);
        assert(d.networkName==
               base+static_cast<std::uint32_t>(
                 offsetof(own::ClientImage,names)+i*old::kNameBytes));
        assert(d.next==((i+1u<own::kClients)?
              base+static_cast<std::uint32_t>(
                 offsetof(own::ClientImage,nodes)+(i+1u)*24u):0u));
        assert(std::strcmp(image->names[i],fixture::kClientNames[i])==0);
        const auto expected=own::CandidateServerClassId(image->names[i]);
        assert(image->candidateServerIds[i]==expected);
        if(expected==own::kUnmatched){++unmatched;seenUnmatched=true;}
    }
    assert(unmatched==27u && seenUnmatched);
    assert(own::CandidateServerClassId("ar2explosion")==0);
    assert(own::CandidateServerClassId("AR2Explosion")==0);
    assert(own::CandidateServerClassId("SPORETRAIL")==163);
    assert(own::CandidateServerClassId("CWeaponRocketLauncher")==-1);
    assert(image->sourceNameOrderHash==old::kSourceClientNameHash);

    // Every actual engine class ID remains the exact original COPY
    // (possibly unassigned at first getter); candidate server mapping
    // belongs to metadata, not to the Source-class network field.
    src->rows[0].classId=0x1234;
    assert(own::BuildClient(*src,base,*image)==own::Status::Ok);
    assert(image->nodes[0].classId==0x1234);
    assert(image->candidateServerIds[0]>=0);
    src->rows[0].classId=-1;

    image->nodes[0].creator=0xF0000000u;
    assert(!own::ValidateClient(*image,base));
    assert(own::BuildClient(*src,base,*image)==own::Status::Ok);
    image->nodes[1].recvTable=0xF1234567u;
    assert(!own::ValidateClient(*image,base));
    assert(own::BuildClient(*src,base,*image)==own::Status::Ok);
    image->names[0][0]=static_cast<char>(image->names[0][0]+1);
    assert(!own::ValidateClient(*image,base));
    assert(own::BuildClient(*src,base,*image)==own::Status::Ok);
    image->candidateServerIds[0]=-1;
    assert(!own::ValidateClient(*image,base));
    assert(own::BuildClient(*src,base,*image)==own::Status::Ok);
    image->nodes[0].networkName=0x24000000u; // forged original game pointer
    assert(!own::ValidateClient(*image,base));
    assert(own::BuildClient(*src,base,*image)==own::Status::Ok);
    image->nodes[0].next=base;
    assert(!own::ValidateClient(*image,base));
    assert(own::BuildClient(*src,base,*image)==own::Status::Ok);

    // Reject a supposedly source-matching but forged or corrupted name.
    src->rows[0].name[0]='X';
    assert(own::BuildClient(*src,base,*image)==own::Status::BadSourceSnapshot);
    assert(!image->ready);
    CopyFakeName(src->rows[0].name,fixture::kClientNames[0]);
    assert(own::BuildClient(*src,base,*image)==own::Status::Ok);
    // Bad/non-null-terminated source name is not accepted.
    std::memset(src->rows[1].name,'A',old::kNameBytes);
    assert(own::BuildClient(*src,base,*image)==own::Status::BadSourceSnapshot);
    CopyFakeName(src->rows[1].name,fixture::kClientNames[1]);
    // Image must fit entirely inside 32-bit address space.
    assert(own::BuildClient(*src,0u,*image)==own::Status::UnsupportedAddress);
    assert(own::BuildClient(*src,0xFFFFFF00u,*image)==
           own::Status::UnsupportedAddress);
    assert(own::BuildClient(*src,base+1u,*image)==
           own::Status::UnsupportedAddress);
    assert(own::BuildClient(*src,base,*image)==own::Status::Ok);
}
static void TestServer() {
    auto src=SourceSnapshot(true);
    auto image=std::make_unique<own::ServerImage>();
    constexpr std::uint32_t base=0x22800000u;
    assert(own::BuildServer(*src,base,*image)==own::Status::Ok);
    assert(image->ready);
    assert(own::ValidateServer(*image,base));
    assert(!image->sourceIdsAlreadySequential);
    for(std::size_t i=0u;i<own::kServers;++i) {
        const auto& d=image->nodes[i];
        assert(d.sendTable==0u && d.initialized==0u);
        assert(d.classId==static_cast<std::int32_t>(i));
        assert(src->rows[i].classId==-1); // pre-engine-assignment synthetic
        assert(d.networkName==
               base+static_cast<std::uint32_t>(
                 offsetof(own::ServerImage,names)+i*old::kNameBytes));
        assert(d.next==((i+1u<own::kServers)?
              base+static_cast<std::uint32_t>(
                 offsetof(own::ServerImage,nodes)+(i+1u)*20u):0u));
        assert(std::strcmp(image->names[i],fixture::kServerNames[i])==0);
    }
    // Server source gets its REAL IDs later; the owned DESCRIPTOR
    // source-ID model deliberately uses IDs from independently known
    // source ordering, not the pre-assignment original snapshot.
    for(std::size_t i=0u;i<src->count;++i)
        src->rows[i].classId=static_cast<std::int32_t>(i);
    src->serverIdsSequential=true;
    assert(own::BuildServer(*src,base,*image)==own::Status::Ok);
    assert(image->sourceIdsAlreadySequential);
    assert(own::ValidateServer(*image,base));

    image->nodes[0].sendTable=0x22100000u;
    assert(!own::ValidateServer(*image,base));
    assert(own::BuildServer(*src,base,*image)==own::Status::Ok);
    image->nodes[0].initialized=0xFFFFu;
    assert(!own::ValidateServer(*image,base));
    assert(own::BuildServer(*src,base,*image)==own::Status::Ok);
    image->nodes[0].next=0u;
    assert(!own::ValidateServer(*image,base));
    assert(own::BuildServer(*src,base,*image)==own::Status::Ok);
    image->nodes[0].classId=12345;
    assert(!own::ValidateServer(*image,base));
    assert(own::BuildServer(*src,base,*image)==own::Status::Ok);
    image->names[0][1]='X';
    assert(!own::ValidateServer(*image,base));

    src->rows[0].name[0]='Q';
    assert(own::BuildServer(*src,base,*image)==own::Status::BadSourceSnapshot);
    assert(!image->ready);
    CopyFakeName(src->rows[0].name,fixture::kServerNames[0]);
    assert(own::BuildServer(*src,base,*image)==own::Status::Ok);
    src->sourceManifestMatches=false;
    assert(own::BuildServer(*src,base,*image)==own::Status::BadSourceSnapshot);
    src->sourceManifestMatches=true;
    src->count=163u;
    assert(own::BuildServer(*src,base,*image)==own::Status::BadSourceSnapshot);
    src->count=164u;
    assert(own::BuildServer(*src,0xFFFFFF00u,*image)==
           own::Status::UnsupportedAddress);
    assert(own::BuildServer(*src,base,*image)==own::Status::Ok);
}
int main() {
    TestClient();
    TestServer();
    std::puts("PASS Phase1841 own-source ClientClass24/ServerClass20 relocatable image links and owned names, source 191/164 order, 164 candidate server IDs / 27 unmatched client names, unresolved networking pointers zero, 32-bit relocation and corruption/forgery rejections");
    return 0;
}
