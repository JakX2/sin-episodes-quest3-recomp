/*
 * Phase1845 original-free PE32 virtual-address simulation.
 * Verify that engine writes to OWN ServerClass nodes are propagated
 * to original static class-ID fields only after complete validation.
 * No game data, original binaries, code bytes or processes involved.
 */
#include "../src/server_classid_mirror_phase1845.hpp"
#include "class_registry_manifest_phase1839.hpp"
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace {
constexpr std::uint32_t kBase=0x50000000u;
constexpr std::uint32_t kOwned=0x30000000u;
constexpr std::uint32_t kNodes=0x1000u;
constexpr std::uint32_t kTables=0x3000u;
constexpr std::uint32_t kNames=0x4000u;
constexpr std::uint32_t kTableNames=0x7000u;
constexpr std::size_t kBytes=65536u;
constexpr std::size_t kWidth=sin_phase1839::kNameBytes;
struct FakeMemory { std::uint8_t bytes[kBytes]{}; };
static FakeMemory fake;
static sin_phase1839::Snapshot source{};
static sin_phase1844::ServerPublishedImage published{};
static sin_phase1845::MirrorPlan plan{};
static std::uint32_t writeCount=0u;
static bool denyWrite=false;

bool Read(void* context,std::uint32_t addr,void* out,std::size_t size) {
    auto* f=static_cast<FakeMemory*>(context);
    if(!f || !out || addr<kBase || size>kBytes ||
       addr-kBase>kBytes-size)return false;
    std::memcpy(out,f->bytes+(addr-kBase),size);
    return true;
}
void Write(std::uint32_t addr,const void* p,std::size_t n) {
    std::memcpy(fake.bytes+(addr-kBase),p,n);
}
bool CompareExchange(void* context,std::uint32_t addr,
                     std::int32_t expected,std::int32_t desired) {
    auto* f=static_cast<FakeMemory*>(context);
    std::int32_t prior=0;
    if(denyWrite || !Read(f,addr,&prior,sizeof(prior)) ||
       prior!=expected)return false;
    std::memcpy(f->bytes+(addr-kBase),&desired,sizeof(desired));
    ++writeCount;
    return true;
}
void Setup() {
    fake=FakeMemory{};
    source=sin_phase1839::Snapshot{};
    source.count=sin_phase1841::kServers;
    source.sourceManifestMatches=true;
    writeCount=0u;
    denyWrite=false;
    for(std::size_t i=0u;i<sin_phase1841::kServers;++i) {
        const auto* name=sin_phase1839_test_manifest::kServerNames[i];
        const auto* tablename=sin_phase1842_catalog::kSendRoots[i].name;
        std::memcpy(source.rows[i].name,name,std::strlen(name)+1u);
        source.rows[i].classId=-1;
        const auto node=kBase+kNodes+
          static_cast<std::uint32_t>(i*sizeof(sin_phase1841::ServerClass32));
        const auto table=kBase+kTables+
          static_cast<std::uint32_t>(i*sizeof(sin_phase1842::SendTable32));
        const auto nameloc=kBase+kNames+static_cast<std::uint32_t>(i*kWidth);
        const auto tableloc=kBase+kTableNames+static_cast<std::uint32_t>(i*kWidth);
        sin_phase1841::ServerClass32 original{};
        original.networkName=nameloc;
        original.sendTable=table;
        original.next=i+1u<sin_phase1841::kServers?
          node+sizeof(original):0u;
        original.classId=-1;
        original.initialized=0xFFFFFFFFu; // m_InstanceBaselineIndex invalid
        sin_phase1842::SendTable32 st{};
        st.props=0x10101010u;
        st.propCount=sin_phase1842_catalog::kSendRoots[i].declaredProps;
        st.name=tableloc;
        Write(node,&original,sizeof(original));
        Write(table,&st,sizeof(st));
        Write(nameloc,name,std::strlen(name)+1u);
        Write(tableloc,tablename,std::strlen(tablename)+1u);
    }
    source.orderedNameHash=sin_phase1841::HashNames(source);
}
bool Check(bool condition,const char* why) {
    if(!condition)std::fprintf(stderr,"FAIL Phase1845: %s\n",why);
    return condition;
}
void AssignOwned() {
    for(std::size_t i=0u;i<sin_phase1841::kServers;++i)
        published.nodes[i].classId=static_cast<std::int32_t>(i);
}
}
int main() {
    Setup();
    if(!Check(sin_phase1844::BuildServer(
          source,kBase+kNodes,kOwned,Read,&fake,published)==
            sin_phase1844::Status::Ok &&
          sin_phase1844::ValidateServer(published,kOwned),
          "cannot assemble owned server list"))return 1;
    auto old=fake;
    if(!Check(sin_phase1845::PrepareIdMirror(
          source,published,kOwned,Read,&fake,plan)==
            sin_phase1845::Status::OwnedIdsNotAssigned &&
          std::memcmp(&old,&fake,sizeof(fake))==0,
          "allowed mirror before engine assigns all 164 IDs"))return 2;
    AssignOwned();
    if(!Check(sin_phase1845::PrepareIdMirror(
          source,published,kOwned,Read,&fake,plan)==
            sin_phase1845::Status::Ok && plan.ready && plan.pending==164u &&
          std::memcmp(&old,&fake,sizeof(fake))==0,
          "source mirror plan not fully validated or wrote prematurely"))return 3;
    std::uint32_t changed=0u;
    if(!Check(sin_phase1845::ApplyIdMirror(
          plan,CompareExchange,&fake,changed)==sin_phase1845::Status::Ok &&
          changed==164u && writeCount==164u,
          "could not atomically mirror 164 static ID fields"))return 4;
    for(std::size_t i=0u;i<sin_phase1841::kServers;++i) {
        sin_phase1841::ServerClass32 current{},prior{};
        const auto addr=kBase+kNodes+
          static_cast<std::uint32_t>(i*sizeof(current));
        std::memcpy(&prior,old.bytes+(addr-kBase),sizeof(prior));
        if(!Check(Read(&fake,addr,&current,sizeof(current)) &&
           current.classId==static_cast<std::int32_t>(i) &&
           current.initialized==0xFFFFFFFFu &&
           current.sendTable==prior.sendTable &&
           current.networkName==prior.networkName &&
           current.next==prior.next,
           "mirror changed original network tables, link or instance baseline"))
            return 5;
    }
    if(!Check(sin_phase1845::PrepareIdMirror(
          source,published,kOwned,Read,&fake,plan)==
            sin_phase1845::Status::Ok && plan.pending==0u,
          "idempotent post-mirror source verification failed"))return 6;

    // Fail-closed when first source node pointer/table changed.
    Setup();
    if(sin_phase1844::BuildServer(
         source,kBase+kNodes,kOwned,Read,&fake,published)!=
           sin_phase1844::Status::Ok)return 7;
    AssignOwned();
    sin_phase1841::ServerClass32 node{};
    if(!Read(&fake,kBase+kNodes,&node,sizeof(node)))return 8;
    node.sendTable=0u;
    Write(kBase+kNodes,&node,sizeof(node));
    const auto corrupted=fake;
    if(!Check(sin_phase1845::PrepareIdMirror(
          source,published,kOwned,Read,&fake,plan)==
            sin_phase1845::Status::OriginalNodeMismatch &&
          !plan.ready && writeCount==0u &&
          std::memcmp(&corrupted,&fake,sizeof(fake))==0,
          "changed original static SendTable was accepted"))return 9;
    Setup();
    if(sin_phase1844::BuildServer(
         source,kBase+kNodes,kOwned,Read,&fake,published)!=
           sin_phase1844::Status::Ok)return 10;
    AssignOwned();
    if(!Read(&fake,kBase+kNodes,&node,sizeof(node)))return 11;
    node.classId=9001; // not the authentic first-call ID nor own ID
    Write(kBase+kNodes,&node,sizeof(node));
    if(!Check(sin_phase1845::PrepareIdMirror(
          source,published,kOwned,Read,&fake,plan)==
            sin_phase1845::Status::OriginalIdMismatch && !plan.ready &&
          writeCount==0u,
          "unexpected source static ID was overwritten"))return 12;
    Setup();
    if(sin_phase1844::BuildServer(
         source,kBase+kNodes,kOwned,Read,&fake,published)!=
           sin_phase1844::Status::Ok)return 13;
    AssignOwned();
    if(sin_phase1845::PrepareIdMirror(
          source,published,kOwned,Read,&fake,plan)!=
            sin_phase1845::Status::Ok)return 14;
    denyWrite=true;
    if(!Check(sin_phase1845::ApplyIdMirror(
          plan,CompareExchange,&fake,changed)==
            sin_phase1845::Status::WriteRejected && changed==0u &&
          writeCount==0u,
          "write callback rejection not honored"))return 15;
    Setup();
    if(sin_phase1844::BuildServer(
         source,kBase+kNodes,kOwned,Read,&fake,published)!=
           sin_phase1844::Status::Ok)return 16;
    AssignOwned();
    published.nodes[163].classId=-1;
    if(!Check(sin_phase1845::PrepareIdMirror(
          source,published,kOwned,Read,&fake,plan)==
            sin_phase1845::Status::OwnedIdsNotAssigned &&
          writeCount==0u,
          "partial engine ID assignment leaked into original statics"))
        return 17;
    std::puts("PASS Phase1845 original-free 164 network IDs verified and mirrored, preassignment gate, field-bound atomic writes, no original table/baseline mutation, poisoned-source rejection");
    return 0;
}
