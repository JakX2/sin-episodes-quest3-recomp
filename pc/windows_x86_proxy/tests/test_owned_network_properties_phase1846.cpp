/*
 * Phase1846 original-free fake 32-bit memory. All source class and
 * table names come from checked-in Phase1839/1842 metadata; type
 * identities from Phase1700. No commercial PE bytes are available.
 */
#include "../src/owned_network_properties_phase1846.hpp"
#include "../src/network_prop_dependency_inventory_phase1849.hpp"
#include "../src/auxiliary_network_node_survey_phase1850.hpp"
#include "../src/owned_aux_network_props_phase1851.hpp"
#include "../src/aux_child_pointer_census_phase1852.hpp"
#include "../src/next_hop_aux_network_survey_phase1853.hpp"
#include "../src/owned_next_hop_network_props_phase1854.hpp"
#include "class_registry_manifest_phase1839.hpp"
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace {
constexpr std::uint32_t kBase=0x50000000u;
constexpr std::uint32_t kOwnClient=0x30000000u;
constexpr std::uint32_t kOwnServer=0x38000000u;
constexpr std::uint32_t kNodes=0x1000u;
constexpr std::uint32_t kTables=0x5000u;
constexpr std::uint32_t kProps=0x10000u;
constexpr std::uint32_t kPropNames=0x30000u;
constexpr std::uint32_t kClassNames=0x50000u;
constexpr std::uint32_t kTableNames=0x60000u;
constexpr std::size_t kBytes=0xb0000u;
struct FakeMemory { std::uint8_t bytes[kBytes]{}; };
static FakeMemory fake;
/* Keep large binary source fixtures OUT of the default Win32 1MB stack. */
static FakeMemory originalClient{};
static FakeMemory originalServer{};
static sin_phase1839::Snapshot source{};
static sin_phase1846::ClientPropImage clients{};
static sin_phase1846::ServerPropImage servers{};
static sin_phase1851::ClientImage auxClientOwned{};
static sin_phase1851::ServerImage auxServerOwned{};
static sin_phase1851::ClientImage nextClientOwned{};
static sin_phase1851::ServerImage nextServerOwned{};
constexpr std::uint32_t kOwnNextClient=0x44000000u;
constexpr std::uint32_t kOwnNextServer=0x46000000u;
constexpr std::uint32_t kOwnAuxClient=0x40000000u;
constexpr std::uint32_t kOwnAuxServer=0x42000000u;
static bool denyRead=false;
bool Read(void* context,std::uint32_t address,void* dest,std::size_t size) {
    auto* f=static_cast<FakeMemory*>(context);
    if(!f || !dest || denyRead || address<kBase || size>kBytes ||
       address-kBase>kBytes-size)return false;
    std::memcpy(dest,f->bytes+(address-kBase),size);
    return true;
}
void Write(std::uint32_t address,const void* sourceData,std::size_t size) {
    std::memcpy(fake.bytes+(address-kBase),sourceData,size);
}
void WriteWord(std::uint32_t address,std::uint32_t value) {
    Write(address,&value,sizeof(value));
}
void Setup(bool server) {
    /* Clear the byte buffer, not the nontrivial aggregate wrapper.
     * GCC -Wclass-memaccess and native MSVC /W4 /WX both stay clean.
     */
    std::memset(fake.bytes,0,sizeof(fake.bytes));
    std::memset(&source,0,sizeof(source));
    denyRead=false;
    source.sourceManifestMatches=true;
    const auto roots=server?sin_phase1846::kServers:sin_phase1846::kClients;
    const auto propSize=server?sin_phase1846::kSendSize:sin_phase1846::kRecvSize;
    source.count=roots;
    std::size_t ordinal=0u;
    for(std::size_t i=0u;i<roots;++i) {
        const auto* name=server?
            sin_phase1839_test_manifest::kServerNames[i]:
            sin_phase1839_test_manifest::kClientNames[i];
        const auto* tableName=server?
            sin_phase1842_catalog::kSendRoots[i].name:
            sin_phase1842_catalog::kRecvRoots[i].name;
        const auto count=server?
            sin_phase1842_catalog::kSendRoots[i].declaredProps:
            sin_phase1842_catalog::kRecvRoots[i].declaredProps;
        const auto node=kBase+kNodes+
          static_cast<std::uint32_t>(i*(server?20u:24u));
        const auto next=i+1u<roots?
          node+static_cast<std::uint32_t>(server?20u:24u):0u;
        const auto table=kBase+kTables+static_cast<std::uint32_t>(i*20u);
        const auto cn=kBase+kClassNames+static_cast<std::uint32_t>(i*48u);
        const auto tn=kBase+kTableNames+static_cast<std::uint32_t>(i*48u);
        if(server) {
            sin_phase1841::ServerClass32 classNode{};
            classNode.networkName=cn;
            classNode.sendTable=table;
            classNode.next=next;
            classNode.classId=-1;
            Write(node,&classNode,sizeof(classNode));
            sin_phase1842::SendTable32 root{};
            root.name=tn;
            root.propCount=count;
            root.props=count>0u?kBase+kProps+
              static_cast<std::uint32_t>(ordinal*propSize):0u;
            Write(table,&root,sizeof(root));
        } else {
            sin_phase1841::ClientClass32 classNode{};
            classNode.networkName=cn;
            classNode.recvTable=table;
            classNode.next=next;
            classNode.classId=-1;
            Write(node,&classNode,sizeof(classNode));
            sin_phase1842::RecvTable32 root{};
            root.name=tn;
            root.propCount=count;
            root.props=count>0u?kBase+kProps+
              static_cast<std::uint32_t>(ordinal*propSize):0u;
            Write(table,&root,sizeof(root));
        }
        Write(cn,name,std::strlen(name)+1u);
        Write(tn,tableName,std::strlen(tableName)+1u);
        std::memcpy(source.rows[i].name,name,std::strlen(name)+1u);
        source.rows[i].classId=-1;
        for(std::size_t p=0u;p<count;++p) {
            char propname[64]{};
            (void)std::snprintf(propname,sizeof(propname),
                                "m_Property_%04u",static_cast<unsigned>(ordinal));
            const auto propAddr=kBase+kProps+
              static_cast<std::uint32_t>(ordinal*propSize);
            const auto nameAddr=kBase+kPropNames+
              static_cast<std::uint32_t>(ordinal*64u);
            const std::uint32_t type=server?
              static_cast<std::uint32_t>((i+p)%8u):
              sin_phase1846_types::Type(ordinal);
            std::uint8_t raw[sin_phase1846::kSendSize]{};
            std::uint32_t marker=0xabc00000u+
              static_cast<std::uint32_t>(ordinal);
            if(server) {
                /* Real early Source PE32 SendProp76, not RecvProp:
                 * +0 virtual table, +4 matchingRecvProp, +8 type,
                 * +12 nBits, +44 property name, rest borrowed.
                 */
                constexpr std::uint32_t fakeVptr=0x50070000u;
                constexpr std::uint32_t fakeMatchedRecv=0x50071000u;
                std::memcpy(raw,&fakeVptr,4u);
                std::memcpy(raw+4u,&fakeMatchedRecv,4u);
                std::memcpy(raw+sin_phase1848_abi::kTypeOffset,&type,4u);
                std::memcpy(raw+12u,&marker,4u);
                std::memcpy(raw+sin_phase1848_abi::kNameOffset,
                            &nameAddr,4u);
            } else {
                std::memcpy(raw,&nameAddr,4u);
                std::memcpy(raw+4u,&type,4u);
                std::memcpy(raw+8u,&marker,4u);
            }
            Write(propAddr,raw,propSize);
            Write(nameAddr,propname,std::strlen(propname)+1u);
            ++ordinal;
        }
    }
    source.orderedNameHash=sin_phase1841::HashNames(source);
}
bool Check(bool condition,const char* why) {
    if(!condition)std::fprintf(stderr,"FAIL Phase1846: %s\n",why);
    return condition;
}
}
int main() {
    Setup(false);
    if(!Check(sin_phase1841::SourceSnapshot(source,false),
              "client source list corrupt"))return 1;
    std::memcpy(&originalClient,&fake,sizeof(fake));
    if(!Check(sin_phase1846::BuildClient(
         source,kBase+kNodes,kOwnClient,Read,&fake,clients)==
           sin_phase1846::Status::Ok &&
         sin_phase1846::ValidateClient(clients,kOwnClient),
         "939 client root RecvProps or 191 roots not captured"))return 2;
    if(!Check(clients.count==939u &&
              clients.first[0]==0u &&
              clients.first[191]==939u &&
              sin_phase1846::ReadWord(clients.data[0],0u)!=
                kBase+kPropNames &&
              sin_phase1846::ReadWord(clients.data[0],4u)==
                sin_phase1846_types::Type(0u) &&
              sin_phase1846::ReadWord(clients.data[938],8u)==
                0xabc00000u+938u &&
              std::memcmp(&fake,&originalClient,sizeof(fake))==0,
              "client owned property name relocation or source isolation broken"))
        return 3;
    std::size_t changed=0u;
    for(std::size_t i=0u;i<sin_phase1846::kRecvProps;++i) {
        std::uint32_t ownptr=0u;
        if(!sin_phase1841::Relocated(
           kOwnClient,sizeof(clients),
           offsetof(sin_phase1846::ClientPropImage,names)+
             i*sin_phase1846::kPropNameBytes,ownptr) ||
           !Check(sin_phase1846::ReadWord(clients.data[i],0u)==ownptr,
                  "client property still points to an original name"))
            return 4;
        ++changed;
    }
    if(!Check(changed==939u,"client source types incomplete"))return 5;

    // Phase1849 pure client graph census: every source-root pointer is
    // retained in the PRIVATE image, no original code/callback invoked.
    sin_phase1849::Counts cdeps{};
    if(!Check(sin_phase1849::InventoryClient(
              clients,kOwnClient,cdeps) && cdeps.ready &&
              cdeps.totalProps==939u && cdeps.totalRoots==191u &&
              cdeps.arrayTargets[0]==939u &&
              cdeps.tableTargets[0]==939u &&
              std::memcmp(&fake,&originalClient,sizeof(fake))==0,
              "939 source RecvProps private dependency census failed"))
        return 51;
    // Forge only PRIVATE bytes for known and unknown graph classification.
    std::size_t clientRootWithProps=0u;
    while(clientRootWithProps<191u &&
          clients.first[clientRootWithProps]==
          clients.first[clientRootWithProps+1u])
        ++clientRootWithProps;
    if(!Check(clientRootWithProps<191u,
              "no source client root props for dependency test"))return 52;
    const auto clientKnownProp=clients.sourceRootProps[clientRootWithProps];
    const auto clientKnownTable=clients.sourceRootTable[clientRootWithProps];
    const std::uint32_t unknownEdge=0x5ff00000u;
    const std::uint32_t dummyRecvProxy=0x51002000u;
    std::memcpy(clients.data[0]+offsetof(sin_phase1849::RecvProp32,arrayProp),
                &clientKnownProp,4u);
    std::memcpy(clients.data[0]+offsetof(sin_phase1849::RecvProp32,dataTable),
                &clientKnownTable,4u);
    std::memcpy(clients.data[1]+offsetof(sin_phase1849::RecvProp32,arrayProp),
                &unknownEdge,4u);
    std::memcpy(clients.data[1]+offsetof(sin_phase1849::RecvProp32,dataTable),
                &unknownEdge,4u);
    std::memcpy(clients.data[1]+offsetof(sin_phase1849::RecvProp32,valueProxy),
                &dummyRecvProxy,4u);
    if(!Check(sin_phase1849::InventoryClient(
              clients,kOwnClient,cdeps) &&
              cdeps.arrayTargets[(std::size_t)
                 sin_phase1849::Target::KnownUniqueRoot]==1u &&
              cdeps.arrayTargets[(std::size_t)
                 sin_phase1849::Target::UnknownExternal]==1u &&
              cdeps.tableTargets[(std::size_t)
                 sin_phase1849::Target::KnownUniqueRoot]==1u &&
              cdeps.tableTargets[(std::size_t)
                 sin_phase1849::Target::UnknownExternal]==1u &&
              cdeps.originalCallbackWords==1u &&
              std::memcmp(&fake,&originalClient,sizeof(fake))==0,
              "client raw pointer root/external classification or isolation failed"))
        return 53;

    Setup(true);
    if(!Check(sin_phase1841::SourceSnapshot(source,true),
              "server class order source mismatch"))return 6;
    std::memcpy(&originalServer,&fake,sizeof(fake));
    if(!Check(sin_phase1846::BuildServer(
          source,kBase+kNodes,kOwnServer,Read,&fake,servers)==
            sin_phase1846::Status::Ok &&
          sin_phase1846::ValidateServer(servers,kOwnServer) &&
          servers.count==858u && servers.first[164]==858u &&
          sin_phase1846::ReadWord(servers.data[857],12u)==
            0xabc00000u+857u &&
          sin_phase1846::ReadWord(servers.data[0],0u)==0x50070000u &&
          sin_phase1846::ReadWord(servers.data[0],4u)==0x50071000u &&
          std::memcmp(&fake,&originalServer,sizeof(fake))==0,
          "server 858 raw SendProps and own names not captured"))
        return 7;
    // Source SendPropType differs from the client 0..5 RecvType set:
    // DataTable=6, Int64=7. Both must survive validation and copying.
    std::uint32_t serverType6=0u,serverType7=0u;
    for(std::size_t i=0u;i<sin_phase1846::kSendProps;++i) {
        const auto type=sin_phase1846::ReadWord(
            servers.data[i],sin_phase1848_abi::kTypeOffset);
        if(type==6u)++serverType6;
        if(type==7u)++serverType7;
    }
    if(!Check(serverType6>0u && serverType7>0u,
              "actual 6/7 Source SendProp types missing from native-owned image"))
        return 81;
    // Phase1849 server graph census uses +24/+64 pointer words, but
    // +8 for type and +44 for name remain untouched and authenticated.
    sin_phase1849::Counts sdeps{};
    if(!Check(sin_phase1849::InventoryServer(
              servers,kOwnServer,sdeps) && sdeps.ready &&
              sdeps.totalProps==858u && sdeps.totalRoots==164u &&
              sdeps.arrayTargets[0]==858u &&
              sdeps.tableTargets[0]==858u &&
              sdeps.originalVptrWords==858u &&
              sdeps.originalMatchingRecvWords==858u &&
              std::memcmp(&fake,&originalServer,sizeof(fake))==0,
              "858 SendProps full source-private dependency census failed"))
        return 82;
    std::size_t serverRootWithProps=0u;
    while(serverRootWithProps<164u &&
          servers.first[serverRootWithProps]==
          servers.first[serverRootWithProps+1u])
        ++serverRootWithProps;
    if(!Check(serverRootWithProps<164u,
              "no source server root props for dependency test"))return 83;
    const auto serverKnownProp=servers.sourceRootProps[serverRootWithProps];
    const auto serverKnownTable=servers.sourceRootTable[serverRootWithProps];
    const std::uint32_t unknownServerEdge=0x5ff00000u;
    const std::uint32_t dummySendCallback=0x51003000u;
    std::memcpy(servers.data[0]+offsetof(
                sin_phase1848_abi::SendProp32,arrayProp),
                &serverKnownProp,4u);
    std::memcpy(servers.data[0]+offsetof(
                sin_phase1848_abi::SendProp32,dataTable),
                &serverKnownTable,4u);
    std::memcpy(servers.data[1]+offsetof(
                sin_phase1848_abi::SendProp32,arrayProp),
                &unknownServerEdge,4u);
    std::memcpy(servers.data[1]+offsetof(
                sin_phase1848_abi::SendProp32,dataTable),
                &unknownServerEdge,4u);
    std::memcpy(servers.data[1]+offsetof(
                sin_phase1848_abi::SendProp32,valueProxy),
                &dummySendCallback,4u);
    if(!Check(sin_phase1849::InventoryServer(
              servers,kOwnServer,sdeps) &&
              sdeps.arrayTargets[(std::size_t)
                 sin_phase1849::Target::KnownUniqueRoot]==1u &&
              sdeps.arrayTargets[(std::size_t)
                 sin_phase1849::Target::UnknownExternal]==1u &&
              sdeps.tableTargets[(std::size_t)
                 sin_phase1849::Target::KnownUniqueRoot]==1u &&
              sdeps.tableTargets[(std::size_t)
                 sin_phase1849::Target::UnknownExternal]==1u &&
              sdeps.originalCallbackWords==1u &&
              std::memcmp(&fake,&originalServer,sizeof(fake))==0,
              "server raw pointer root/external classification or isolation failed"))
        return 84;
    // A duplicate known table address must be reported ambiguous:
    // never arbitrarily resolve links to the first matched root.
    const std::uint32_t duplicates[2]={0x50005000u,0x50005000u};
    if(!Check(sin_phase1849::ClassifyTable(0x50005000u,duplicates)==
                  sin_phase1849::Target::AmbiguousRoots &&
              sin_phase1849::ClassifyTable(0u,duplicates)==
                  sin_phase1849::Target::Null &&
              sin_phase1849::ClassifyTable(0x60000000u,duplicates)==
                  sin_phase1849::Target::UnknownExternal,
              "duplicate/unknown/null source child table targets mislabeled"))
        return 85;
    // Each owned SendProp relocates ONLY the actual +44 varName word.
    // The +0 C++ virtual-table pointer and +4 matchingRecvProp remain
    // borrowed original addresses, not renamed or reinterpreted.
    for(std::size_t i=0u;i<sin_phase1846::kSendProps;++i) {
        std::uint32_t expected=0u;
        if(!sin_phase1841::Relocated(
            kOwnServer,sizeof(servers),
            offsetof(sin_phase1846::ServerPropImage,names)+
              i*sin_phase1846::kPropNameBytes,expected) ||
           !Check(sin_phase1846::ReadWord(
                   servers.data[i],sin_phase1848_abi::kNameOffset)==expected &&
                   sin_phase1846::ReadWord(servers.data[i],0u)==0x50070000u &&
                   sin_phase1846::ReadWord(servers.data[i],4u)==0x50071000u &&
                   sin_phase1846::ReadWord(servers.data[i],12u)==
                     0xabc00000u+static_cast<std::uint32_t>(i),
                   "server original vptr/match/nBits changed or owned name not +44"))
            return 8;
    }

    Setup(false);
    std::uint32_t corrupted=0u;
    const auto propertyType=kBase+kProps+4u;
    if(!Read(&fake,propertyType,&corrupted,sizeof(corrupted)))return 9;
    corrupted=(corrupted+1u)%6u;
    WriteWord(propertyType,corrupted);
    if(!Check(sin_phase1846::BuildClient(
         source,kBase+kNodes,kOwnClient,Read,&fake,clients)==
           sin_phase1846::Status::PropMismatch && !clients.ready,
           "forged original client RecvProp type was accepted"))return 10;
    // Explicit server 6/7 acceptance (beyond the full 858 fixture).
    Setup(true);
    WriteWord(kBase+kProps+sin_phase1848_abi::kTypeOffset,6u);
    if(!Check(sin_phase1846::BuildServer(
         source,kBase+kNodes,kOwnServer,Read,&fake,servers)==
           sin_phase1846::Status::Ok &&
         sin_phase1846::ValidateServer(servers,kOwnServer) &&
         sin_phase1846::ReadWord(servers.data[0],
             sin_phase1848_abi::kTypeOffset)==6u,
           "valid server DataTable=6 incorrectly rejected"))return 11;
    Setup(true);
    WriteWord(kBase+kProps+sin_phase1848_abi::kTypeOffset,7u);
    if(!Check(sin_phase1846::BuildServer(
         source,kBase+kNodes,kOwnServer,Read,&fake,servers)==
           sin_phase1846::Status::Ok &&
         sin_phase1846::ReadWord(servers.data[0],
             sin_phase1848_abi::kTypeOffset)==7u,
           "valid server Int64=7 incorrectly rejected"))return 111;
    Setup(true);
    WriteWord(kBase+kProps+sin_phase1848_abi::kTypeOffset,8u);
    if(!Check(sin_phase1846::BuildServer(
         source,kBase+kNodes,kOwnServer,Read,&fake,servers)==
           sin_phase1846::Status::PropMismatch && !servers.ready &&
           servers.failedRoot==0u && servers.failedSlot==0u &&
           servers.failedType==8u,
           "invalid type8 server SendProp accepted or failure site absent"))
        return 112;
    // Strict fail-closed name and polymorphic-vptr ABI fields.
    Setup(true);
    WriteWord(kBase+kProps+sin_phase1848_abi::kNameOffset,0u);
    if(!Check(sin_phase1846::BuildServer(
         source,kBase+kNodes,kOwnServer,Read,&fake,servers)==
           sin_phase1846::Status::PropMismatch && !servers.ready &&
           servers.failedRoot==0u && servers.failedSlot==0u,
           "server missing +44 variable name was not rejected"))return 114;
    Setup(true);
    WriteWord(kBase+kProps,0u);
    if(!Check(sin_phase1846::BuildServer(
         source,kBase+kNodes,kOwnServer,Read,&fake,servers)==
           sin_phase1846::Status::PropMismatch && !servers.ready &&
           servers.failedRoot==0u && servers.failedSlot==0u,
           "server invalid polymorphic vptr at +0 was not rejected"))return 115;
    // Changing the +4 matchingRecvProp pointer must NOT alter SendProp
    // enum interpretation or property-name offset.
    Setup(true);
    WriteWord(kBase+kProps+4u,8u);
    if(!Check(sin_phase1846::BuildServer(
         source,kBase+kNodes,kOwnServer,Read,&fake,servers)==
           sin_phase1846::Status::Ok &&
           sin_phase1846::ValidateServer(servers,kOwnServer) &&
           sin_phase1846::ReadWord(servers.data[0],4u)==8u,
           "matched RecvProp word +4 was incorrectly decoded as type"))
        return 116;
    // A client RecvProp type6 stays invalid despite the server fix.
    Setup(false);
    WriteWord(kBase+kProps+4u,6u);
    if(!Check(sin_phase1846::BuildClient(
         source,kBase+kNodes,kOwnClient,Read,&fake,clients)==
           sin_phase1846::Status::PropMismatch && !clients.ready,
           "server-only send type extension leaked into client RecvProp"))
        return 113;
    Setup(false);
    WriteWord(kBase+kProps,0u);
    if(!Check(sin_phase1846::BuildClient(
         source,kBase+kNodes,kOwnClient,Read,&fake,clients)==
           sin_phase1846::Status::PropMismatch && !clients.ready,
           "null source property name accepted"))return 12;
    Setup(true);
    const auto malformedRoot=kBase+kTables;
    WriteWord(malformedRoot,0u);
    if(!Check(sin_phase1846::BuildServer(
         source,kBase+kNodes,kOwnServer,Read,&fake,servers)==
           sin_phase1846::Status::RootMismatch && !servers.ready &&
           servers.failedRoot==0u && servers.failedSlot==UINT32_MAX,
           "missing SendTable props array accepted or root index not retained"))
        return 13;
    Setup(false);
    source.rows[0].name[0]='X';
    if(!Check(sin_phase1846::BuildClient(
         source,kBase+kNodes,kOwnClient,Read,&fake,clients)==
           sin_phase1846::Status::BadSnapshot && !clients.ready,
           "forged source catalog accepted"))return 14;
    Setup(true);
    denyRead=true;
    if(!Check(sin_phase1846::BuildServer(
         source,kBase+kNodes,kOwnServer,Read,&fake,servers)==
           sin_phase1846::Status::ReadFailed && !servers.ready,
           "unreadable original property data treated as published"))
        return 15;
    Setup(false);
    if(!Check(sin_phase1846::BuildClient(
         source,kBase+kNodes,0xffffff00u,Read,&fake,clients)==
           sin_phase1846::Status::BadAddress && !clients.ready,
           "overflowing own PE32 relocation was accepted"))return 16;
    // Phase1850 synthetic auxiliary network node survey. A private
    // external pointer is never dereferenced without injected guarded
    // Read(), nor is an original object changed by the survey.
    constexpr auto auxTableAddr=kBase+0x70000u;
    constexpr auto auxTableNameAddr=kBase+0x71000u;
    constexpr auto auxPropsAddr=kBase+0x72000u;
    constexpr auto invalidHeaderAddr=kBase+0x79000u;
    sin_phase1850::Report report{};
    Setup(false);
    if(!Check(sin_phase1846::BuildClient(
          source,kBase+kNodes,kOwnClient,Read,&fake,clients)==
              sin_phase1846::Status::Ok &&
          sin_phase1850::SurveyClient(clients,kOwnClient,Read,&fake,report) &&
          report.ready && report.scanned==939u &&
          report.externalTableEdges==0u && report.externalArrayEdges==0u,
          "Phase1850 client baseline private root survey failed"))return 200;
    std::size_t clientType5[3]{},clientFound=0u;
    for(std::size_t i=0u;i<939u && clientFound<3u;++i)
        if(sin_phase1846_types::Type(i)==5u)
            clientType5[clientFound++]=i;
    if(!Check(clientFound==3u,"Phase1850 client DataTable types absent"))
        return 201;
    sin_phase1842::RecvTable32 extraRecv{};
    extraRecv.props=auxPropsAddr;
    extraRecv.propCount=3;
    extraRecv.name=auxTableNameAddr;
    Write(auxTableAddr,&extraRecv,sizeof(extraRecv));
    static constexpr char kAuxRecvName[]="DT_Phase1850Client";
    Write(auxTableNameAddr,kAuxRecvName,sizeof(kAuxRecvName));
    const std::uint32_t clientTargets[3]={
        auxTableAddr,auxTableAddr,invalidHeaderAddr
    };
    for(std::size_t i=0u;i<3u;++i)
        std::memcpy(clients.data[clientType5[i]]+
                    offsetof(sin_phase1849::RecvProp32,dataTable),
                    &clientTargets[i],4u);
    std::memcpy(&originalClient,&fake,sizeof(fake));
    if(!Check(sin_phase1850::SurveyClient(
          clients,kOwnClient,Read,&fake,report) && report.ready &&
          report.scanned==939u && report.externalTableEdges==3u &&
          report.externalTableUnique==2u &&
          report.externalTableRepeated==1u &&
          report.externalTableHeadersValid==1u &&
          report.externalTableHeadersRejected==1u &&
          report.externalTableDeclaredProps==3u &&
          report.externalTableMaxProps==3u &&
          report.type5TableEdges==3u &&
          report.externalArrayEdges==0u &&
          std::memcmp(&fake,&originalClient,sizeof(fake))==0,
          "Phase1850 client de-duplicate/validate one-hop aux tables failed"))
        return 202;
    denyRead=true;
    if(!Check(sin_phase1850::SurveyClient(
          clients,kOwnClient,Read,&fake,report) && report.ready &&
          report.externalTableHeadersValid==0u &&
          report.externalTableHeadersRejected==2u,
          "Phase1850 client guarded read failure not counted"))return 203;
    denyRead=false;
    // A forged private snapshot must never trigger even one aux read.
    clients.ready=false;
    if(!Check(!sin_phase1850::SurveyClient(
          clients,kOwnClient,Read,&fake,report) && !report.ready,
          "Phase1850 malformed private image started auxiliary read"))
        return 204;

    Setup(true);
    if(!Check(sin_phase1846::BuildServer(
          source,kBase+kNodes,kOwnServer,Read,&fake,servers)==
              sin_phase1846::Status::Ok &&
          sin_phase1850::SurveyServer(servers,kOwnServer,Read,&fake,report) &&
          report.ready && report.scanned==858u &&
          report.externalTableEdges==0u && report.externalArrayEdges==0u,
          "Phase1850 server baseline private source survey failed"))
        return 205;
    std::size_t serverType5[3]{},serverType4[3]{};
    std::size_t serverFound5=0u,serverFound4=0u;
    for(std::size_t i=0u;i<858u;++i) {
        const auto type=sin_phase1846::ReadWord(
            servers.data[i],sin_phase1848_abi::kTypeOffset);
        if(type==5u && serverFound5<3u)
            serverType5[serverFound5++]=i;
        if(type==4u && serverFound4<3u)
            serverType4[serverFound4++]=i;
    }
    if(!Check(serverFound5==3u && serverFound4==3u,
              "Phase1850 synthetic server DataTable/Array types absent"))
        return 206;
    sin_phase1842::SendTable32 extraSend{};
    extraSend.props=auxPropsAddr;
    extraSend.propCount=2;
    extraSend.name=auxTableNameAddr;
    Write(auxTableAddr,&extraSend,sizeof(extraSend));
    static constexpr char kAuxSendName[]="DT_Phase1850Server";
    Write(auxTableNameAddr,kAuxSendName,sizeof(kAuxSendName));
    constexpr auto arrayAddr=kBase+0x76000u;
    constexpr auto arrayNameAddr=kBase+0x77000u;
    std::uint8_t auxArrayProp[sin_phase1846::kSendSize]{};
    const std::uint32_t auxVptr=0x50070000u,auxType=0u;
    std::memcpy(auxArrayProp,&auxVptr,4u);
    std::memcpy(auxArrayProp+sin_phase1848_abi::kTypeOffset,&auxType,4u);
    const std::uint32_t arrayNamePtr=arrayNameAddr;
    std::memcpy(auxArrayProp+sin_phase1848_abi::kNameOffset,
                &arrayNamePtr,4u);
    Write(arrayAddr,auxArrayProp,sizeof(auxArrayProp));
    static constexpr char kAuxArrayName[]="000";
    Write(arrayNameAddr,kAuxArrayName,sizeof(kAuxArrayName));
    const std::uint32_t serverTableTargets[3]={
        auxTableAddr,auxTableAddr,invalidHeaderAddr
    };
    const std::uint32_t serverArrayTargets[3]={
        arrayAddr,arrayAddr,invalidHeaderAddr
    };
    for(std::size_t i=0u;i<3u;++i) {
        std::memcpy(servers.data[serverType5[i]]+
                    offsetof(sin_phase1848_abi::SendProp32,dataTable),
                    &serverTableTargets[i],4u);
        std::memcpy(servers.data[serverType4[i]]+
                    offsetof(sin_phase1848_abi::SendProp32,arrayProp),
                    &serverArrayTargets[i],4u);
    }
    std::memcpy(&originalServer,&fake,sizeof(fake));
    if(!Check(sin_phase1850::SurveyServer(
          servers,kOwnServer,Read,&fake,report) && report.ready &&
          report.scanned==858u &&
          report.externalTableEdges==3u &&
          report.externalTableUnique==2u &&
          report.externalTableRepeated==1u &&
          report.externalTableHeadersValid==1u &&
          report.externalTableHeadersRejected==1u &&
          report.externalTableDeclaredProps==2u &&
          report.externalTableMaxProps==2u &&
          report.type5TableEdges==3u &&
          report.externalArrayEdges==3u &&
          report.externalArrayUnique==2u &&
          report.externalArrayRepeated==1u &&
          report.externalArrayDescriptorsValid==1u &&
          report.externalArrayDescriptorsRejected==1u &&
          report.type4ArrayEdges==3u &&
          std::memcmp(&fake,&originalServer,sizeof(fake))==0,
          "Phase1850 server de-duplicate/validate one-hop aux table + array failed"))
        return 207;
    // Malformed nested props count and invalid auxiliary vtable must
    // fail-closed as a counted rejection, never as a game-facing mutation.
    extraSend.propCount=2000;
    Write(auxTableAddr,&extraSend,sizeof(extraSend));
    std::uint32_t badVptr=0u;
    WriteWord(arrayAddr,badVptr);
    std::memcpy(&originalServer,&fake,sizeof(fake));
    if(!Check(sin_phase1850::SurveyServer(
          servers,kOwnServer,Read,&fake,report) && report.ready &&
          report.externalTableHeadersValid==0u &&
          report.externalTableHeadersRejected==2u &&
          report.externalArrayDescriptorsValid==0u &&
          report.externalArrayDescriptorsRejected==2u &&
          std::memcmp(&fake,&originalServer,sizeof(fake))==0,
          "Phase1850 malformed aux table count/array vptr did not fail closed"))
        return 208;
    // Phase1851: source-valid auxiliary child arrays are copied one
    // level deep. Only COPIED table+prop name pointer words are owned.
    // The external source arrays, game function pointers and source
    // network tables remain untouched, borrowed original memory.
    Setup(false);
    if(!Check(sin_phase1846::BuildClient(
          source,kBase+kNodes,kOwnClient,Read,&fake,clients)==
          sin_phase1846::Status::Ok,
          "Phase1851 baseline client root capture failed"))return 300;
    extraRecv=sin_phase1842::RecvTable32{};
    extraRecv.props=auxPropsAddr;
    extraRecv.propCount=3;
    extraRecv.name=auxTableNameAddr;
    Write(auxTableAddr,&extraRecv,sizeof(extraRecv));
    Write(auxTableNameAddr,kAuxRecvName,sizeof(kAuxRecvName));
    constexpr std::uint32_t auxChildNames=kBase+0x74000u;
    for(std::uint32_t j=0u;j<3u;++j) {
        char label[32]{};
        (void)std::snprintf(label,sizeof(label),"m_AuxRecv_%u",j);
        const std::uint32_t namePtr=auxChildNames+j*64u;
        std::uint8_t raw[sin_phase1846::kRecvSize]{};
        std::uint32_t type=j%6u;
        std::memcpy(raw,&namePtr,4u);
        std::memcpy(raw+4u,&type,4u);
        Write(auxPropsAddr+j*sin_phase1846::kRecvSize,raw,sizeof(raw));
        Write(namePtr,label,std::strlen(label)+1u);
    }
    const std::uint32_t clientAux=auxTableAddr;
    for(std::size_t j=0u;j<2u;++j)
        std::memcpy(clients.data[clientType5[j]]+
                    offsetof(sin_phase1849::RecvProp32,dataTable),
                    &clientAux,4u);
    std::memcpy(&originalClient,&fake,sizeof(fake));
    if(!Check(sin_phase1851::BuildClient(
          clients,kOwnClient,kOwnAuxClient,Read,&fake,auxClientOwned)==
             sin_phase1851::Status::Ok &&
          sin_phase1851::ValidateClient(auxClientOwned,kOwnAuxClient) &&
          auxClientOwned.tables==1u &&
          auxClientOwned.childCount==3u &&
          auxClientOwned.arrayCount==0u &&
          std::memcmp(&fake,&originalClient,sizeof(fake))==0,
          "Phase1851 client first-hop child props or owned table/name validation failed"))
        return 301;
    std::uint32_t recvNameExpected=0u,recvPropsExpected=0u;
    if(!Check(sin_phase1841::Relocated(
           kOwnAuxClient,sizeof(auxClientOwned),
           offsetof(sin_phase1851::ClientImage,childNames),
           recvNameExpected) &&
          sin_phase1841::Relocated(
           kOwnAuxClient,sizeof(auxClientOwned),
           offsetof(sin_phase1851::ClientImage,children),
           recvPropsExpected) &&
          sin_phase1846::ReadWord(auxClientOwned.children[0],0u)==
              recvNameExpected &&
          sin_phase1846::ReadWord(auxClientOwned.headers[0],0u)==
              recvPropsExpected &&
          auxClientOwned.first[0]==0u && auxClientOwned.first[1]==3u,
          "Phase1851 client child array/table pointer not owned"))return 302;
    // A forged private child record must fail without writes.
    WriteWord(auxPropsAddr,0u);
    if(!Check(sin_phase1851::BuildClient(
          clients,kOwnClient,kOwnAuxClient,Read,&fake,auxClientOwned)==
            sin_phase1851::Status::InvalidProp && !auxClientOwned.ready &&
          std::memcmp(&fake,&originalClient,sizeof(fake))!=0,
          "Phase1851 invalid client child variable name was accepted"))
        return 303;
    denyRead=true;
    if(!Check(sin_phase1851::BuildClient(
          clients,kOwnClient,kOwnAuxClient,Read,&fake,auxClientOwned)==
             sin_phase1851::Status::Unreadable && !auxClientOwned.ready,
          "Phase1851 guarded unreadable client header was accepted"))
        return 304;
    denyRead=false;

    // Server SendProp76: child name at +44 and type at +8.
    Setup(true);
    if(!Check(sin_phase1846::BuildServer(
          source,kBase+kNodes,kOwnServer,Read,&fake,servers)==
          sin_phase1846::Status::Ok,
          "Phase1851 baseline server root capture failed"))return 305;
    extraSend=sin_phase1842::SendTable32{};
    extraSend.props=auxPropsAddr;
    extraSend.propCount=2;
    extraSend.name=auxTableNameAddr;
    Write(auxTableAddr,&extraSend,sizeof(extraSend));
    Write(auxTableNameAddr,kAuxSendName,sizeof(kAuxSendName));
    for(std::uint32_t j=0u;j<2u;++j) {
        char label[32]{};
        (void)std::snprintf(label,sizeof(label),"m_AuxSend_%u",j);
        const std::uint32_t namePtr=auxChildNames+j*64u;
        const std::uint32_t type=(j==0u?5u:0u);
        const std::uint32_t fakeVirtual=0x50070000u;
        std::uint8_t raw[sin_phase1846::kSendSize]{};
        std::memcpy(raw,&fakeVirtual,4u);
        std::memcpy(raw+sin_phase1848_abi::kTypeOffset,&type,4u);
        std::memcpy(raw+sin_phase1848_abi::kNameOffset,&namePtr,4u);
        Write(auxPropsAddr+j*sin_phase1846::kSendSize,raw,sizeof(raw));
        Write(namePtr,label,std::strlen(label)+1u);
    }
    // The one-hop external array descriptor is a raw candidate only:
    // do not infer active DPT_Array serialization from the pointer.
    Write(arrayAddr,auxArrayProp,sizeof(auxArrayProp));
    Write(arrayNameAddr,kAuxArrayName,sizeof(kAuxArrayName));
    const std::uint32_t serverAux=auxTableAddr;
    for(std::size_t j=0u;j<2u;++j)
        std::memcpy(servers.data[serverType5[j]]+
                    offsetof(sin_phase1848_abi::SendProp32,dataTable),
                    &serverAux,4u);
    std::memcpy(servers.data[serverType4[0]]+
                offsetof(sin_phase1848_abi::SendProp32,arrayProp),
                &arrayAddr,4u);
    std::memcpy(&originalServer,&fake,sizeof(fake));
    if(!Check(sin_phase1851::BuildServer(
          servers,kOwnServer,kOwnAuxServer,Read,&fake,auxServerOwned)==
             sin_phase1851::Status::Ok &&
          sin_phase1851::ValidateServer(auxServerOwned,kOwnAuxServer) &&
          auxServerOwned.tables==1u &&
          auxServerOwned.childCount==2u &&
          auxServerOwned.arrayCount==1u &&
          std::memcmp(&fake,&originalServer,sizeof(fake))==0,
          "Phase1851 server child props/array candidates or own names invalid"))
        return 306;
    std::uint32_t sendNameExpected=0u,sendArrayExpected=0u;
    if(!Check(sin_phase1841::Relocated(
           kOwnAuxServer,sizeof(auxServerOwned),
           offsetof(sin_phase1851::ServerImage,childNames),
           sendNameExpected) &&
          sin_phase1841::Relocated(
           kOwnAuxServer,sizeof(auxServerOwned),
           offsetof(sin_phase1851::ServerImage,arrayNames),
           sendArrayExpected) &&
          sin_phase1846::ReadWord(
            auxServerOwned.children[0],sin_phase1848_abi::kNameOffset)==
              sendNameExpected &&
          sin_phase1846::ReadWord(
            auxServerOwned.arrays[0],sin_phase1848_abi::kNameOffset)==
              sendArrayExpected &&
          sin_phase1846::ReadWord(auxServerOwned.children[0],0u)==
              0x50070000u,
          "Phase1851 server virtual-table or 76B SendProp name relocation changed"))
        return 307;
    std::uint32_t invalidAuxType=8u;
    WriteWord(auxPropsAddr+sin_phase1848_abi::kTypeOffset,invalidAuxType);
    if(!Check(sin_phase1851::BuildServer(
          servers,kOwnServer,kOwnAuxServer,Read,&fake,auxServerOwned)==
            sin_phase1851::Status::InvalidProp && !auxServerOwned.ready,
          "Phase1851 unsupported server child SendProp type accepted"))
        return 308;
    // Phase1852: live production census uses only source provenance
    // stored privately by Phase1851, and never reads original child
    // pointers. This original-free fixture exercises both positive
    // matches and ambiguous/external edges in complete 939/858 roots.
    Setup(false);
    if(!Check(sin_phase1846::BuildClient(
          source,kBase+kNodes,kOwnClient,Read,&fake,clients)==
          sin_phase1846::Status::Ok,
          "Phase1852 baseline 939 client root properties unavailable"))
        return 400;
    extraRecv=sin_phase1842::RecvTable32{};
    extraRecv.props=auxPropsAddr;
    extraRecv.propCount=3u;
    extraRecv.name=auxTableNameAddr;
    Write(auxTableAddr,&extraRecv,sizeof(extraRecv));
    Write(auxTableNameAddr,kAuxRecvName,sizeof(kAuxRecvName));
    for(std::uint32_t j=0u;j<3u;++j) {
        char label[32]{};
        (void)std::snprintf(label,sizeof(label),"m_DeepRecv_%u",j);
        const std::uint32_t namePtr=auxChildNames+j*64u;
        const std::uint32_t type=(j==0u?5u:j==1u?4u:0u);
        std::uint8_t raw[sin_phase1846::kRecvSize]{};
        std::memcpy(raw,&namePtr,4u);
        std::memcpy(raw+4u,&type,4u);
        Write(auxPropsAddr+j*sin_phase1846::kRecvSize,raw,sizeof(raw));
        Write(namePtr,label,std::strlen(label)+1u);
    }
    // Reuse Phase1851's existing tested auxiliary pointer.
    
    std::memcpy(clients.data[clientType5[0]]+
                offsetof(sin_phase1849::RecvProp32,dataTable),
                &clientAux,4u);
    if(!Check(sin_phase1851::BuildClient(
          clients,kOwnClient,kOwnAuxClient,Read,&fake,auxClientOwned)==
            sin_phase1851::Status::Ok &&
          sin_phase1851::ValidateClient(auxClientOwned,kOwnAuxClient) &&
          auxClientOwned.sourceAuxTables[0]==auxTableAddr &&
          auxClientOwned.sourceAuxProps[0]==auxPropsAddr,
          "Phase1852 auxiliary client source provenance not retained"))
        return 401;
    const auto rootClientTable=clients.sourceRootTable[clientRootWithProps];
    const auto rootClientProp=clients.sourceRootProps[clientRootWithProps];
    const std::uint32_t rawExternal=0x5ff00000u;
    const std::uint32_t rawCallback=0x50123450u;
    const std::uint32_t deepClientTables[3]={
        rootClientTable,auxTableAddr,rawExternal
    };
    const std::uint32_t deepClientArrays[3]={
        rootClientProp,auxPropsAddr,rawExternal
    };
    for(std::size_t j=0u;j<3u;++j) {
        std::memcpy(auxClientOwned.children[j]+
          offsetof(sin_phase1849::RecvProp32,dataTable),
          &deepClientTables[j],4u);
        std::memcpy(auxClientOwned.children[j]+
          offsetof(sin_phase1849::RecvProp32,arrayProp),
          &deepClientArrays[j],4u);
    }
    std::memcpy(auxClientOwned.children[0]+
      offsetof(sin_phase1849::RecvProp32,valueProxy),
      &rawCallback,4u);
    sin_phase1852::Census deep{};
    if(!Check(sin_phase1852::ScanClient(
          clients,auxClientOwned,kOwnAuxClient,deep) && deep.ready &&
          deep.children.scanned==3u && deep.arrayCandidates.scanned==0u &&
          deep.children.tableTargets[(std::size_t)
            sin_phase1852::TableTarget::KnownRoot]==1u &&
          deep.children.tableTargets[(std::size_t)
            sin_phase1852::TableTarget::KnownAuxiliary]==1u &&
          deep.children.tableTargets[(std::size_t)
            sin_phase1852::TableTarget::External]==1u &&
          deep.children.arrayTargets[(std::size_t)
            sin_phase1852::ArrayTarget::KnownRootProp]==1u &&
          deep.children.arrayTargets[(std::size_t)
            sin_phase1852::ArrayTarget::KnownAuxiliaryProp]==1u &&
          deep.children.arrayTargets[(std::size_t)
            sin_phase1852::ArrayTarget::External]==1u &&
          deep.children.borrowedProxyWords==1u &&
          deep.children.rawType5TableWords==1u &&
          deep.children.rawType4ArrayWords==1u,
          "Phase1852 client root/aux/external child graph categories mismatched"))
        return 402;
    const std::uint32_t savedClientAuxTable=
        auxClientOwned.sourceAuxTables[0];
    const std::uint32_t savedClientAuxProp=
        auxClientOwned.sourceAuxProps[0];
    auxClientOwned.sourceAuxTables[0]=rootClientTable;
    auxClientOwned.sourceAuxProps[0]=rootClientProp;
    if(!Check(sin_phase1852::ClassifyTable(
          rootClientTable,clients.sourceRootTable,auxClientOwned)==
            sin_phase1852::TableTarget::Ambiguous &&
          sin_phase1852::ClassifyArray(
          rootClientProp,clients.sourceRootProps,
          clients.first,auxClientOwned)==
            sin_phase1852::ArrayTarget::Ambiguous,
          "Phase1852 cross-root/aux source alias not marked ambiguous"))
        return 403;
    auxClientOwned.sourceAuxTables[0]=savedClientAuxTable;
    auxClientOwned.sourceAuxProps[0]=savedClientAuxProp;
    auxClientOwned.ready=false;
    if(!Check(!sin_phase1852::ScanClient(
          clients,auxClientOwned,kOwnAuxClient,deep) && !deep.ready,
          "Phase1852 malformed copied client image was scanned"))
        return 404;

    Setup(true);
    if(!Check(sin_phase1846::BuildServer(
          source,kBase+kNodes,kOwnServer,Read,&fake,servers)==
          sin_phase1846::Status::Ok,
          "Phase1852 baseline 858 server root properties unavailable"))
        return 405;
    extraSend=sin_phase1842::SendTable32{};
    extraSend.props=auxPropsAddr;
    extraSend.propCount=2u;
    extraSend.name=auxTableNameAddr;
    Write(auxTableAddr,&extraSend,sizeof(extraSend));
    Write(auxTableNameAddr,kAuxSendName,sizeof(kAuxSendName));
    for(std::uint32_t j=0u;j<2u;++j) {
        char label[32]{};
        (void)std::snprintf(label,sizeof(label),"m_DeepSend_%u",j);
        const std::uint32_t namePtr=auxChildNames+j*64u;
        const std::uint32_t type=(j==0u?5u:4u);
        const std::uint32_t fakeVptr=0x50070000u;
        std::uint8_t raw[sin_phase1846::kSendSize]{};
        std::memcpy(raw,&fakeVptr,4u);
        std::memcpy(raw+sin_phase1848_abi::kTypeOffset,&type,4u);
        std::memcpy(raw+sin_phase1848_abi::kNameOffset,&namePtr,4u);
        Write(auxPropsAddr+j*sin_phase1846::kSendSize,raw,sizeof(raw));
        Write(namePtr,label,std::strlen(label)+1u);
    }
    Write(arrayAddr,auxArrayProp,sizeof(auxArrayProp));
    Write(arrayNameAddr,kAuxArrayName,sizeof(kAuxArrayName));
    // Reuse Phase1851's existing tested auxiliary pointer.
    
    std::memcpy(servers.data[serverType5[0]]+
       offsetof(sin_phase1848_abi::SendProp32,dataTable),
       &serverAux,4u);
    std::memcpy(servers.data[serverType4[0]]+
       offsetof(sin_phase1848_abi::SendProp32,arrayProp),
       &arrayAddr,4u);
    if(!Check(sin_phase1851::BuildServer(
          servers,kOwnServer,kOwnAuxServer,Read,&fake,auxServerOwned)==
            sin_phase1851::Status::Ok &&
          sin_phase1851::ValidateServer(auxServerOwned,kOwnAuxServer) &&
          auxServerOwned.sourceAuxTables[0]==auxTableAddr &&
          auxServerOwned.sourceAuxProps[0]==auxPropsAddr &&
          auxServerOwned.sourceAuxArrays[0]==arrayAddr,
          "Phase1852 auxiliary server source provenance missing"))
        return 406;
    const auto rootServerTable=servers.sourceRootTable[serverRootWithProps];
    const auto rootServerProp=servers.sourceRootProps[serverRootWithProps];
    std::memcpy(auxServerOwned.children[0]+
      offsetof(sin_phase1848_abi::SendProp32,dataTable),
      &rootServerTable,4u);
    std::memcpy(auxServerOwned.children[0]+
      offsetof(sin_phase1848_abi::SendProp32,arrayProp),
      &rootServerProp,4u);
    std::memcpy(auxServerOwned.children[1]+
      offsetof(sin_phase1848_abi::SendProp32,dataTable),
      &serverAux,4u);
    std::memcpy(auxServerOwned.children[1]+
      offsetof(sin_phase1848_abi::SendProp32,arrayProp),
      &arrayAddr,4u);
    std::memcpy(auxServerOwned.arrays[0]+
      offsetof(sin_phase1848_abi::SendProp32,dataTable),
      &rawExternal,4u);
    std::memcpy(auxServerOwned.arrays[0]+
      offsetof(sin_phase1848_abi::SendProp32,arrayProp),
      &auxPropsAddr,4u);
    if(!Check(sin_phase1852::ScanServer(
          servers,auxServerOwned,kOwnAuxServer,deep) && deep.ready &&
          deep.children.scanned==2u && deep.arrayCandidates.scanned==1u &&
          deep.children.tableTargets[(std::size_t)
            sin_phase1852::TableTarget::KnownRoot]==1u &&
          deep.children.tableTargets[(std::size_t)
            sin_phase1852::TableTarget::KnownAuxiliary]==1u &&
          deep.children.arrayTargets[(std::size_t)
            sin_phase1852::ArrayTarget::KnownRootProp]==1u &&
          deep.children.arrayTargets[(std::size_t)
            sin_phase1852::ArrayTarget::KnownArrayDescriptor]==1u &&
          deep.arrayCandidates.tableTargets[(std::size_t)
            sin_phase1852::TableTarget::External]==1u &&
          deep.arrayCandidates.arrayTargets[(std::size_t)
            sin_phase1852::ArrayTarget::KnownAuxiliaryProp]==1u &&
          deep.children.borrowedVptrWords==2u &&
          deep.arrayCandidates.borrowedVptrWords==1u &&
          deep.children.rawType5TableWords==1u &&
          deep.children.rawType4ArrayWords==1u,
          "Phase1852 server auxiliary child/candidate deep graph categories mismatched"))
        return 407;
    if(!Check(sin_phase1852::ClassifyArray(
          0u,servers.sourceRootProps,servers.first,auxServerOwned)==
            sin_phase1852::ArrayTarget::Null &&
          sin_phase1852::ClassifyTable(
          0u,servers.sourceRootTable,auxServerOwned)==
            sin_phase1852::TableTarget::Null,
          "Phase1852 null source link erroneously resolved"))
        return 408;
    // Phase1853: the external links observed by Phase1852 are now
    // inspected one more hop. Only first 20B Source table headers,
    // a bounded header name and fixed 60B/76B array candidate
    // records may be read. Duplicate external pointers are read once.
    constexpr auto secondTable=kBase+0x7b000u;
    constexpr auto secondTableName=kBase+0x7b100u;
    constexpr auto secondArray=kBase+0x7b200u;
    constexpr auto secondArrayName=kBase+0x7b300u;
    static constexpr char kSecondName[]="DT_Phase1853_SecondHop";
    static constexpr char kSecondArrayName[]="000";
    extraSend=sin_phase1842::SendTable32{};
    extraSend.props=0u;
    extraSend.propCount=0;
    extraSend.name=secondTableName;
    Write(secondTable,&extraSend,sizeof(extraSend));
    Write(secondTableName,kSecondName,sizeof(kSecondName));
    std::uint8_t rawSecondArray[sin_phase1846::kSendSize]{};
    const std::uint32_t fakeSecondVptr=0x50070000u;
    const std::uint32_t typeSecond=0u;
    std::memcpy(rawSecondArray,&fakeSecondVptr,4u);
    std::memcpy(rawSecondArray+sin_phase1848_abi::kTypeOffset,
                &typeSecond,4u);
    std::memcpy(rawSecondArray+sin_phase1848_abi::kNameOffset,
                &secondArrayName,4u);
    Write(secondArray,rawSecondArray,sizeof(rawSecondArray));
    Write(secondArrayName,kSecondArrayName,sizeof(kSecondArrayName));
    for(std::size_t j=0u;j<2u;++j)
        std::memcpy(auxServerOwned.children[j]+
          offsetof(sin_phase1848_abi::SendProp32,dataTable),
          &secondTable,4u);
    std::memcpy(auxServerOwned.children[1]+
      offsetof(sin_phase1848_abi::SendProp32,arrayProp),
      &secondArray,4u);
    std::memcpy(auxServerOwned.arrays[0]+
      offsetof(sin_phase1848_abi::SendProp32,dataTable),
      &secondTable,4u);
    sin_phase1853::Report second{};
    std::memcpy(&originalServer,&fake,sizeof(fake));
    if(!Check(sin_phase1853::SurveyServer(
          servers,kOwnServer,auxServerOwned,kOwnAuxServer,
          Read,&fake,second) && second.ready &&
          second.children.scanned==2u &&
          second.children.tableEdges==2u &&
          second.children.tableUnique==1u &&
          second.children.tableRepeated==1u &&
          second.children.tableValid==1u &&
          second.children.tableRejected==0u &&
          second.children.tableDeclaredProps==0u &&
          second.children.arrayEdges==1u &&
          second.children.arrayUnique==1u &&
          second.children.arrayValid==1u &&
          second.candidateDescriptors.scanned==1u &&
          second.candidateDescriptors.tableEdges==1u &&
          second.candidateDescriptors.tableValid==1u &&
          std::memcmp(&fake,&originalServer,sizeof(fake))==0,
          "Phase1853 server second-hop table/array headers or dedup failed"))
        return 500;
    WriteWord(secondTable+4u,1025u);
    std::memcpy(&originalServer,&fake,sizeof(fake));
    if(!Check(sin_phase1853::SurveyServer(
          servers,kOwnServer,auxServerOwned,kOwnAuxServer,
          Read,&fake,second) && second.ready &&
          second.children.tableValid==0u &&
          second.children.tableRejected==1u &&
          second.candidateDescriptors.tableRejected==1u &&
          std::memcmp(&fake,&originalServer,sizeof(fake))==0,
          "Phase1853 out-of-range 1025-prop next-hop table accepted"))
        return 501;
    denyRead=true;
    if(!Check(sin_phase1853::SurveyServer(
          servers,kOwnServer,auxServerOwned,kOwnAuxServer,
          Read,&fake,second) && second.ready &&
          second.children.tableRejected==1u &&
          second.children.arrayRejected==1u,
          "Phase1853 unreadable next-hop targets accepted as valid"))
        return 502;
    denyRead=false;
    auxServerOwned.ready=false;
    if(!Check(!sin_phase1853::SurveyServer(
          servers,kOwnServer,auxServerOwned,kOwnAuxServer,
          Read,&fake,second) && !second.ready,
          "Phase1853 unvalidated Phase1851 image could trigger dereference"))
        return 503;
    // Client ABI has the table name at +12, not server +8.
    auxClientOwned.ready=true;
    const auto secondRecvTable=kBase+0x7c000u;
    const auto secondRecvName=kBase+0x7c100u;
    sin_phase1842::RecvTable32 recvSecond{};
    recvSecond.props=0u;
    recvSecond.propCount=0;
    recvSecond.name=secondRecvName;
    Write(secondRecvTable,&recvSecond,sizeof(recvSecond));
    Write(secondRecvName,kSecondName,sizeof(kSecondName));
    std::memcpy(auxClientOwned.children[0]+
       offsetof(sin_phase1849::RecvProp32,dataTable),
       &secondRecvTable,4u);
    std::memcpy(&originalClient,&fake,sizeof(fake));
    if(!Check(sin_phase1853::SurveyClient(
         clients,kOwnClient,auxClientOwned,kOwnAuxClient,
         Read,&fake,second) && second.ready &&
         second.children.scanned==3u &&
         second.children.tableEdges==2u &&
         second.children.tableUnique==2u &&
         second.children.tableValid==1u &&
         second.children.tableRejected==1u &&
         std::memcmp(&fake,&originalClient,sizeof(fake))==0,
         "Phase1853 client 60B/20B next-hop RecvTable guarded survey failed"))
        return 504;
    // Phase1854 is a PRIVATE copy-building primitive only. It is not
    // wired into the live original-game proxy until the Phase1853
    // owner evidence validates real next-hop source header counts.
    // Build an independent, complete 939-root RecvProps synthetic
    // image and one first-level auxiliary table with two children.
    Setup(false);
    if(!Check(sin_phase1846::BuildClient(
        source,kBase+kNodes,kOwnClient,Read,&fake,clients)==
          sin_phase1846::Status::Ok,
          "Phase1854 client 939 root props unavailable"))return 600;
    extraRecv=sin_phase1842::RecvTable32{};
    extraRecv.props=auxPropsAddr;
    extraRecv.propCount=2;
    extraRecv.name=auxTableNameAddr;
    Write(auxTableAddr,&extraRecv,sizeof(extraRecv));
    Write(auxTableNameAddr,kAuxRecvName,sizeof(kAuxRecvName));
    for(std::uint32_t j=0u;j<2u;++j) {
        char label[32]{};
        (void)std::snprintf(label,sizeof(label),"m_Phase1854FirstRecv_%u",j);
        const std::uint32_t namePtr=auxChildNames+j*64u;
        const std::uint32_t type=5u;
        std::uint8_t raw[sin_phase1846::kRecvSize]{};
        std::memcpy(raw,&namePtr,4u);
        std::memcpy(raw+4u,&type,4u);
        Write(auxPropsAddr+j*sin_phase1846::kRecvSize,raw,sizeof(raw));
        Write(namePtr,label,std::strlen(label)+1u);
    }
    std::memcpy(clients.data[clientType5[0]]+
      offsetof(sin_phase1849::RecvProp32,dataTable),&clientAux,4u);
    if(!Check(sin_phase1851::BuildClient(
        clients,kOwnClient,kOwnAuxClient,Read,&fake,auxClientOwned)==
          sin_phase1851::Status::Ok,
          "Phase1854 client first-hop source graph unavailable"))return 601;
    // Private second-hop table with two RecvProp60 children.
    constexpr std::uint32_t secondRecvProps=kBase+0x78000u;
    constexpr std::uint32_t secondRecvNames=kBase+0x78100u;
    recvSecond=sin_phase1842::RecvTable32{};
    recvSecond.props=secondRecvProps;
    recvSecond.propCount=2;
    recvSecond.name=secondRecvName;
    Write(secondRecvTable,&recvSecond,sizeof(recvSecond));
    Write(secondRecvName,kSecondName,sizeof(kSecondName));
    for(std::uint32_t j=0u;j<2u;++j) {
        const std::uint32_t nm=secondRecvNames+j*64u;
        const std::uint32_t type=0u;
        std::uint8_t raw[sin_phase1846::kRecvSize]{};
        char label[32]{};
        (void)std::snprintf(label,sizeof(label),"m_Phase1854Recv_%u",j);
        std::memcpy(raw,&nm,4u);
        std::memcpy(raw+4u,&type,4u);
        Write(secondRecvProps+j*sin_phase1846::kRecvSize,raw,sizeof(raw));
        Write(nm,label,std::strlen(label)+1u);
    }
    for(std::uint32_t j=0u;j<2u;++j)
        std::memcpy(auxClientOwned.children[j]+
          offsetof(sin_phase1849::RecvProp32,dataTable),
          &secondRecvTable,4u);
    std::memcpy(&originalClient,&fake,sizeof(fake));
    if(!Check(sin_phase1854::BuildClient(
          clients,kOwnClient,auxClientOwned,kOwnAuxClient,
          kOwnNextClient,Read,&fake,nextClientOwned)==
            sin_phase1854::Status::Ok &&
          sin_phase1851::ValidateClient(nextClientOwned,kOwnNextClient) &&
          nextClientOwned.tables==1u &&
          nextClientOwned.childCount==2u &&
          nextClientOwned.arrayCount==0u &&
          nextClientOwned.first[0]==0u &&
          nextClientOwned.first[1]==2u &&
          nextClientOwned.sourceAuxTables[0]==secondRecvTable &&
          nextClientOwned.sourceAuxProps[0]==secondRecvProps &&
          std::memcmp(&fake,&originalClient,sizeof(fake))==0,
          "Phase1854 second-hop RecvProp60 own-copy, dedup and source immutability failed"))
        return 602;
    std::uint32_t ownSecondRecvName=0u,ownSecondRecvProps=0u;
    if(!Check(sin_phase1841::Relocated(
           kOwnNextClient,sizeof(nextClientOwned),
           offsetof(sin_phase1851::ClientImage,childNames),
           ownSecondRecvName) &&
          sin_phase1841::Relocated(
           kOwnNextClient,sizeof(nextClientOwned),
           offsetof(sin_phase1851::ClientImage,children),
           ownSecondRecvProps) &&
          sin_phase1846::ReadWord(nextClientOwned.children[0],0u)==
              ownSecondRecvName &&
          sin_phase1846::ReadWord(nextClientOwned.headers[0],0u)==
              ownSecondRecvProps,
          "Phase1854 client second-hop property-name/table array pointers are borrowed"))
        return 603;
    WriteWord(secondRecvProps,0u);
    if(!Check(sin_phase1854::BuildClient(
          clients,kOwnClient,auxClientOwned,kOwnAuxClient,
          kOwnNextClient,Read,&fake,nextClientOwned)==
            sin_phase1854::Status::InvalidProp &&
          !nextClientOwned.ready,
          "Phase1854 rejected client second-hop invalid child name not fail-closed"))
        return 604;

    Setup(true);
    if(!Check(sin_phase1846::BuildServer(
        source,kBase+kNodes,kOwnServer,Read,&fake,servers)==
          sin_phase1846::Status::Ok,
          "Phase1854 server 858 root props unavailable"))return 605;
    extraSend=sin_phase1842::SendTable32{};
    extraSend.props=auxPropsAddr;
    extraSend.propCount=2;
    extraSend.name=auxTableNameAddr;
    Write(auxTableAddr,&extraSend,sizeof(extraSend));
    Write(auxTableNameAddr,kAuxSendName,sizeof(kAuxSendName));
    for(std::uint32_t j=0u;j<2u;++j) {
        const std::uint32_t nm=auxChildNames+j*64u;
        const std::uint32_t type=(j==0u?5u:4u);
        const std::uint32_t fakeVptr=0x50070000u;
        std::uint8_t raw[sin_phase1846::kSendSize]{};
        char label[32]{};
        (void)std::snprintf(label,sizeof(label),"m_Phase1854FirstSend_%u",j);
        std::memcpy(raw,&fakeVptr,4u);
        std::memcpy(raw+sin_phase1848_abi::kTypeOffset,&type,4u);
        std::memcpy(raw+sin_phase1848_abi::kNameOffset,&nm,4u);
        Write(auxPropsAddr+j*sin_phase1846::kSendSize,raw,sizeof(raw));
        Write(nm,label,std::strlen(label)+1u);
    }
    std::memcpy(servers.data[serverType5[0]]+
      offsetof(sin_phase1848_abi::SendProp32,dataTable),&serverAux,4u);
    if(!Check(sin_phase1851::BuildServer(
        servers,kOwnServer,kOwnAuxServer,Read,&fake,auxServerOwned)==
          sin_phase1851::Status::Ok,
          "Phase1854 server first-hop source graph unavailable"))return 606;
    const std::uint32_t secondSendProps=kBase+0x79000u;
    const std::uint32_t secondSendNames=kBase+0x79200u;
    extraSend=sin_phase1842::SendTable32{};
    extraSend.props=secondSendProps;
    extraSend.propCount=2;
    extraSend.name=secondTableName;
    Write(secondTable,&extraSend,sizeof(extraSend));
    Write(secondTableName,kSecondName,sizeof(kSecondName));
    for(std::uint32_t j=0u;j<2u;++j) {
        const std::uint32_t nm=secondSendNames+j*64u;
        const std::uint32_t type=(j==0u?5u:0u);
        const std::uint32_t fakeVptr=0x50070000u;
        std::uint8_t raw[sin_phase1846::kSendSize]{};
        char label[32]{};
        (void)std::snprintf(label,sizeof(label),"m_Phase1854Send_%u",j);
        std::memcpy(raw,&fakeVptr,4u);
        std::memcpy(raw+sin_phase1848_abi::kTypeOffset,&type,4u);
        std::memcpy(raw+sin_phase1848_abi::kNameOffset,&nm,4u);
        Write(secondSendProps+j*sin_phase1846::kSendSize,raw,sizeof(raw));
        Write(nm,label,std::strlen(label)+1u);
    }
    Write(secondArray,rawSecondArray,sizeof(rawSecondArray));
    Write(secondArrayName,kSecondArrayName,sizeof(kSecondArrayName));
    for(std::uint32_t j=0u;j<2u;++j)
        std::memcpy(auxServerOwned.children[j]+
           offsetof(sin_phase1848_abi::SendProp32,dataTable),
           &secondTable,4u);
    std::memcpy(auxServerOwned.children[1]+
       offsetof(sin_phase1848_abi::SendProp32,arrayProp),
       &secondArray,4u);
    std::memcpy(&originalServer,&fake,sizeof(fake));
    if(!Check(sin_phase1854::BuildServer(
          servers,kOwnServer,auxServerOwned,kOwnAuxServer,
          kOwnNextServer,Read,&fake,nextServerOwned)==
            sin_phase1854::Status::Ok &&
          sin_phase1851::ValidateServer(nextServerOwned,kOwnNextServer) &&
          nextServerOwned.tables==1u &&
          nextServerOwned.childCount==2u &&
          nextServerOwned.arrayCount==1u &&
          nextServerOwned.sourceAuxTables[0]==secondTable &&
          nextServerOwned.sourceAuxProps[0]==secondSendProps &&
          nextServerOwned.sourceAuxArrays[0]==secondArray &&
          std::memcmp(&fake,&originalServer,sizeof(fake))==0,
          "Phase1854 second-hop SendProp76 own-copy, raw array candidate and source immutability failed"))
        return 607;
    std::uint32_t ownSecondSendName=0u,ownSecondArrayName=0u;
    if(!Check(sin_phase1841::Relocated(
            kOwnNextServer,sizeof(nextServerOwned),
            offsetof(sin_phase1851::ServerImage,childNames),
            ownSecondSendName) &&
          sin_phase1841::Relocated(
            kOwnNextServer,sizeof(nextServerOwned),
            offsetof(sin_phase1851::ServerImage,arrayNames),
            ownSecondArrayName) &&
          sin_phase1846::ReadWord(nextServerOwned.children[0],
            sin_phase1848_abi::kNameOffset)==ownSecondSendName &&
          sin_phase1846::ReadWord(nextServerOwned.arrays[0],
            sin_phase1848_abi::kNameOffset)==ownSecondArrayName &&
          sin_phase1846::ReadWord(nextServerOwned.children[0],0u)==
            0x50070000u,
          "Phase1854 second-hop server original C++ vptr or owned 76B names invalid"))
        return 608;
    extraSend.propCount=257;
    Write(secondTable,&extraSend,sizeof(extraSend));
    if(!Check(sin_phase1854::BuildServer(
          servers,kOwnServer,auxServerOwned,kOwnAuxServer,
          kOwnNextServer,Read,&fake,nextServerOwned)==
            sin_phase1854::Status::InvalidHeader &&
          !nextServerOwned.ready,
          "Phase1854 malformed 257-child next-hop source header accepted"))
        return 609;
    denyRead=true;
    if(!Check(sin_phase1854::BuildServer(
          servers,kOwnServer,auxServerOwned,kOwnAuxServer,
          kOwnNextServer,Read,&fake,nextServerOwned)==
            sin_phase1854::Status::Unreadable &&
          !nextServerOwned.ready,
          "Phase1854 unreadable next-hop original pointer not fail-closed"))
        return 610;
    denyRead=false;
    auxServerOwned.ready=false;
    if(!Check(sin_phase1854::BuildServer(
          servers,kOwnServer,auxServerOwned,kOwnAuxServer,
          kOwnNextServer,Read,&fake,nextServerOwned)==
            sin_phase1854::Status::BadSnapshot &&
          !nextServerOwned.ready,
          "Phase1854 malformed borrowed first-hop image led to an unsafe read"))
        return 611;

    // Phase1855: exercise the exact Phase1853 owner-game second-hop
    // cardinalities in independent synthetic PE32 memories. This
    // catches stride/relocation, 145/144-prop aggregate and second
    // array-descriptor buffer errors before any original DLL execution.
    // These are invented synthetic records, NOT retail source bytes.
    constexpr std::uint32_t kSecondTables=kBase+0x76000u;
    constexpr std::uint32_t kSecondTableNames=kBase+0x77000u;
    constexpr std::uint32_t kSecondProps=kBase+0x80000u;
    constexpr std::uint32_t kSecondPropNames=kBase+0x90000u;
    constexpr std::uint32_t kSecondArrays=kBase+0xa1000u;
    constexpr std::uint32_t kSecondArrayNames=kBase+0xa2000u;
    {
        Setup(false);
        if(!Check(sin_phase1846::BuildClient(
            source,kBase+kNodes,kOwnClient,Read,&fake,clients)==
              sin_phase1846::Status::Ok,
              "Phase1855 client root fixture failed"))return 700;
        sin_phase1842::RecvTable32 firstTable{};
        firstTable.props=auxPropsAddr;
        firstTable.propCount=4;
        firstTable.name=auxTableNameAddr;
        Write(auxTableAddr,&firstTable,sizeof(firstTable));
        Write(auxTableNameAddr,kAuxRecvName,sizeof(kAuxRecvName));
        const std::uint32_t firstNames=kBase+0x74000u;
        for(std::uint32_t j=0u;j<4u;++j) {
            const std::uint32_t nm=firstNames+j*64u;
            const std::uint32_t type=5u;
            std::uint8_t raw[sin_phase1846::kRecvSize]{};
            std::memcpy(raw,&nm,4u);
            std::memcpy(raw+4u,&type,4u);
            Write(auxPropsAddr+j*sin_phase1846::kRecvSize,raw,sizeof(raw));
            char label[32]{};
            (void)std::snprintf(label,sizeof(label),"m_Phase1855FirstC%u",j);
            Write(nm,label,std::strlen(label)+1u);
        }
        std::memcpy(clients.data[clientType5[0]]+
          offsetof(sin_phase1849::RecvProp32,dataTable),&clientAux,4u);
        if(!Check(sin_phase1851::BuildClient(
              clients,kOwnClient,kOwnAuxClient,Read,&fake,auxClientOwned)==
                  sin_phase1851::Status::Ok &&
              auxClientOwned.childCount==4u,
              "Phase1855 client first-level source descriptors invalid"))
            return 701;
        const std::uint32_t sizes[4]={36u,36u,36u,37u};
        std::uint32_t first=0u;
        for(std::uint32_t t=0u;t<4u;++t) {
            const std::uint32_t tbl=kSecondTables+t*20u;
            const std::uint32_t tblName=kSecondTableNames+t*64u;
            sin_phase1842::RecvTable32 h{};
            h.props=kSecondProps+first*sin_phase1846::kRecvSize;
            h.propCount=static_cast<std::int32_t>(sizes[t]);
            h.name=tblName;
            Write(tbl,&h,sizeof(h));
            char tn[32]{};
            (void)std::snprintf(tn,sizeof(tn),"DT_Phase1855_Client_%u",t);
            Write(tblName,tn,std::strlen(tn)+1u);
            std::memcpy(auxClientOwned.children[t]+
                offsetof(sin_phase1849::RecvProp32,dataTable),
                &tbl,4u);
            first+=sizes[t];
        }
        for(std::uint32_t j=0u;j<145u;++j) {
            const std::uint32_t nm=kSecondPropNames+j*64u;
            const std::uint32_t type=0u;
            std::uint8_t raw[sin_phase1846::kRecvSize]{};
            std::memcpy(raw,&nm,4u);
            std::memcpy(raw+4u,&type,4u);
            Write(kSecondProps+j*sin_phase1846::kRecvSize,
                  raw,sizeof(raw));
            char label[32]{};
            (void)std::snprintf(label,sizeof(label),"m_SecondRecv_%u",j);
            Write(nm,label,std::strlen(label)+1u);
        }
        std::memcpy(&originalClient,&fake,sizeof(fake));
        if(!Check(sin_phase1854::BuildClient(
              clients,kOwnClient,auxClientOwned,kOwnAuxClient,
              kOwnNextClient,Read,&fake,nextClientOwned)==
                  sin_phase1854::Status::Ok &&
              sin_phase1851::ValidateClient(
                  nextClientOwned,kOwnNextClient) &&
              nextClientOwned.tables==4u &&
              nextClientOwned.childCount==145u &&
              nextClientOwned.arrayCount==0u &&
              nextClientOwned.first[0]==0u &&
              nextClientOwned.first[4]==145u &&
              std::memcmp(&fake,&originalClient,sizeof(fake))==0,
              "Phase1855 client real-owner-sized 4 tables/145 properties failed"))
            return 702;
        const std::uint32_t badSourceName=0u;
        WriteWord(kSecondProps+144u*sin_phase1846::kRecvSize,
                  badSourceName);
        if(!Check(sin_phase1854::BuildClient(
              clients,kOwnClient,auxClientOwned,kOwnAuxClient,
              kOwnNextClient,Read,&fake,nextClientOwned)==
                  sin_phase1854::Status::InvalidProp &&
              !nextClientOwned.ready,
              "Phase1855 late client child corruption not rejected"))
            return 703;
    }
    {
        Setup(true);
        if(!Check(sin_phase1846::BuildServer(
            source,kBase+kNodes,kOwnServer,Read,&fake,servers)==
              sin_phase1846::Status::Ok,
              "Phase1855 server root fixture failed"))return 704;
        sin_phase1842::SendTable32 firstTable{};
        firstTable.props=auxPropsAddr;
        firstTable.propCount=6;
        firstTable.name=auxTableNameAddr;
        Write(auxTableAddr,&firstTable,sizeof(firstTable));
        Write(auxTableNameAddr,kAuxSendName,sizeof(kAuxSendName));
        const std::uint32_t firstNames=kBase+0x74000u;
        for(std::uint32_t j=0u;j<6u;++j) {
            const std::uint32_t nm=firstNames+j*64u;
            const std::uint32_t type=j<4u?5u:4u;
            const std::uint32_t vt=0x50070000u;
            std::uint8_t raw[sin_phase1846::kSendSize]{};
            std::memcpy(raw,&vt,4u);
            std::memcpy(raw+sin_phase1848_abi::kTypeOffset,&type,4u);
            std::memcpy(raw+sin_phase1848_abi::kNameOffset,&nm,4u);
            Write(auxPropsAddr+j*sin_phase1846::kSendSize,raw,sizeof(raw));
            char label[32]{};
            (void)std::snprintf(label,sizeof(label),"m_Phase1855FirstS%u",j);
            Write(nm,label,std::strlen(label)+1u);
        }
        std::memcpy(servers.data[serverType5[0]]+
          offsetof(sin_phase1848_abi::SendProp32,dataTable),
          &serverAux,4u);
        if(!Check(sin_phase1851::BuildServer(
              servers,kOwnServer,kOwnAuxServer,Read,&fake,auxServerOwned)==
                  sin_phase1851::Status::Ok &&
              auxServerOwned.childCount==6u,
              "Phase1855 server first-level source descriptors invalid"))
            return 705;
        for(std::uint32_t t=0u;t<4u;++t) {
            const std::uint32_t tbl=kSecondTables+t*20u;
            const std::uint32_t tn=kSecondTableNames+t*64u;
            sin_phase1842::SendTable32 h{};
            h.props=kSecondProps+(t*36u)*sin_phase1846::kSendSize;
            h.propCount=36;
            h.name=tn;
            Write(tbl,&h,sizeof(h));
            char label[32]{};
            (void)std::snprintf(label,sizeof(label),"DT_Phase1855_Server_%u",t);
            Write(tn,label,std::strlen(label)+1u);
            std::memcpy(auxServerOwned.children[t]+
               offsetof(sin_phase1848_abi::SendProp32,dataTable),
               &tbl,4u);
        }
        for(std::uint32_t j=0u;j<144u;++j) {
            const std::uint32_t nm=kSecondPropNames+j*64u;
            const std::uint32_t type=0u;
            const std::uint32_t vt=0x50070000u;
            std::uint8_t raw[sin_phase1846::kSendSize]{};
            std::memcpy(raw,&vt,4u);
            std::memcpy(raw+sin_phase1848_abi::kTypeOffset,&type,4u);
            std::memcpy(raw+sin_phase1848_abi::kNameOffset,&nm,4u);
            Write(kSecondProps+j*sin_phase1846::kSendSize,
                  raw,sizeof(raw));
            char label[32]{};
            (void)std::snprintf(label,sizeof(label),"m_SecondSend_%u",j);
            Write(nm,label,std::strlen(label)+1u);
        }
        for(std::uint32_t j=0u;j<2u;++j) {
            const std::uint32_t ptr=kSecondArrays+j*sin_phase1846::kSendSize;
            const std::uint32_t nm=kSecondArrayNames+j*64u;
            const std::uint32_t vt=0x50070000u;
            const std::uint32_t type=0u;
            std::uint8_t raw[sin_phase1846::kSendSize]{};
            std::memcpy(raw,&vt,4u);
            std::memcpy(raw+sin_phase1848_abi::kTypeOffset,&type,4u);
            std::memcpy(raw+sin_phase1848_abi::kNameOffset,&nm,4u);
            Write(ptr,raw,sizeof(raw));
            char name[32]{};
            (void)std::snprintf(name,sizeof(name),"m_SecondArray_%u",j);
            Write(nm,name,std::strlen(name)+1u);
            std::memcpy(auxServerOwned.children[4u+j]+
               offsetof(sin_phase1848_abi::SendProp32,arrayProp),
               &ptr,4u);
        }
        std::memcpy(&originalServer,&fake,sizeof(fake));
        if(!Check(sin_phase1854::BuildServer(
              servers,kOwnServer,auxServerOwned,kOwnAuxServer,
              kOwnNextServer,Read,&fake,nextServerOwned)==
                  sin_phase1854::Status::Ok &&
              sin_phase1851::ValidateServer(
                  nextServerOwned,kOwnNextServer) &&
              nextServerOwned.tables==4u &&
              nextServerOwned.childCount==144u &&
              nextServerOwned.arrayCount==2u &&
              nextServerOwned.first[0]==0u &&
              nextServerOwned.first[4]==144u &&
              std::memcmp(&fake,&originalServer,sizeof(fake))==0,
              "Phase1855 server real-owner-sized 4 tables/144 props+2 arrays failed"))
            return 706;
        const std::uint32_t corruptType=8u;
        WriteWord(kSecondProps+143u*sin_phase1846::kSendSize+
                  sin_phase1848_abi::kTypeOffset,corruptType);
        if(!Check(sin_phase1854::BuildServer(
              servers,kOwnServer,auxServerOwned,kOwnAuxServer,
              kOwnNextServer,Read,&fake,nextServerOwned)==
                  sin_phase1854::Status::InvalidProp &&
              !nextServerOwned.ready,
              "Phase1855 late server child type corruption not rejected"))
            return 707;
    }
    std::puts("PASS Phase1854: original-free independent private second-hop 60B RecvProp/76B SendProp records and names owned, table pointers relocated, bounded dedup, shallow array candidate, 257-child/invalid name/guarded unreadable/malformed snapshot rejected, no Source game publication");
    return 0;
}
