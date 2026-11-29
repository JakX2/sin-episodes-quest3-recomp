#include "sin_compat/original_engine_client_class_ids_phase1781.hpp"
#include "sin_compat/original_client_class_catalog.hpp"
#include "sin_compat/original_client_native32_recvtable_image.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

// Phase1782: actual owner-original 164 static server class-name ordering
// joined to all original 191 client class names and authentic RecvTables.
// The original server SendTable names, except DT_WORLD, are NOT proven
// here; the name pairing is a safe host schema fixture, not retail ABI.
namespace ids=sin_compat::original_engine_client_class_ids_phase1781;
namespace client=sin_compat::original_client_class_catalog;
namespace native=sin_compat::original_client_native32_recvtable_image;
struct ServerIdentity final {std::size_t id;std::string name;};

static std::vector<ServerIdentity> ReadServerIdentities(
        const char* manifest) {
    std::ifstream input(manifest);
    assert(input.good());
    std::string line;
    assert(std::getline(input,line) &&
           line=="source_server_id,network_class");
    std::vector<ServerIdentity> entries;
    while(std::getline(input,line)) {
        if(line.empty())continue;
        const auto comma=line.find(',');
        assert(comma!=std::string::npos && comma>0u &&
               line.find(',',comma+1u)==std::string::npos);
        std::size_t ordinal=0u;
        for(std::size_t i=0u;i<comma;++i) {
            assert(line[i]>='0'&&line[i]<='9');
            ordinal=ordinal*10u+static_cast<std::size_t>(line[i]-'0');
        }
        const auto name=line.substr(comma+1u);
        assert(!name.empty() && ids::IsAscii(name));
        assert(ordinal==entries.size());
        for(const auto& earlier:entries)
            assert(!ids::EqualAsciiFolded(earlier.name,name));
        if(!entries.empty()) {
            // Complete original ServerClass constructor 0x22001290 uses
            // case-insensitive sorted insertion, not client CRT order.
            std::string a=entries.back().name,b=name;
            for(auto& c:a)c=ids::FoldAscii(c);
            for(auto& c:b)c=ids::FoldAscii(c);
            assert(a<b);
        }
        entries.push_back({ordinal,name});
    }
    assert(entries.size()==164u);
    return entries;
}
static std::int32_t Assigned(const std::vector<ids::HostClientClass>& source,
                             const std::string& name) {
    for(const auto& item:source)
        if(ids::EqualAsciiFolded(item.networkName,name))
            return item.assignedServerClassId;
    assert(false);
    return -1;
}
int main(int argc,char** argv) {
    assert(argc==3);
    const auto serverIdentity=ReadServerIdentities(argv[2]);
    std::ifstream input(argv[1]);
    assert(input.good());
    client::Catalog sourceCatalog;
    assert(sourceCatalog.Load(input) && sourceCatalog.Size()==191u);
    auto image=native::Image::Build(sourceCatalog);
    std::vector<ids::HostClientClass> clientClassNames;
    for(const auto* node=sourceCatalog.Head();node;node=node->next) {
        const auto ordinal=clientClassNames.size();
        const auto tableToken=image.staticTableTokens[ordinal];
        const auto tableName=image.arena.ReadString(
            image.arena.Read32(tableToken+12u));
        clientClassNames.push_back({node->networkName,tableName,-1});
    }
    assert(clientClassNames.size()==191u);
    std::vector<ids::HostServerClassInfo> serverInfos;
    for(const auto& record:serverIdentity) {
        std::string matchingTable;
        for(const auto& cls:clientClassNames)
            if(ids::EqualAsciiFolded(record.name,cls.networkName)) {
                matchingTable=cls.recvTableName;break;
            }
        assert(!matchingTable.empty()); // 164 known source server names
        if(record.name=="CWorld") {
            assert(matchingTable=="DT_World");
            matchingTable="DT_WORLD"; // independently source-proven
        }
        // The remaining server names are paired with client RecvTable
        // labels as HOST-ONLY test data. Their true server SendTable names
        // are not asserted to equal these source strings yet.
        serverInfos.push_back({record.name,matchingTable});
    }
    auto assigned=clientClassNames;
    const auto report=ids::TryAssign(assigned,serverInfos);
    assert(report.ok() && report.complete() && report.matched==164u);
    assert(report.asciiCaseFoldedMatches>=1u);
    for(const auto& server:serverIdentity)
        assert(Assigned(assigned,server.name)==
               static_cast<std::int32_t>(server.id));
    assert(Assigned(assigned,"CWorld")==156);
    assert(Assigned(assigned,"CNPC_EliteGrunt")==59);
    assert(Assigned(assigned,"CHL2_Player")==49);
    assert(Assigned(assigned,"CWeaponMelee")==152);
    assert(Assigned(assigned,"CBaseTempEntity")==16);
    assert(Assigned(assigned,"CGameRulesProxy")==47);
    std::size_t clientOnly=0u;
    for(const auto& cls:assigned)
        if(cls.assignedServerClassId==-1)++clientOnly;
    assert(clientOnly==27u && assigned.size()==191u);

    // Check true network-order class-ID authority: changing the incoming
    // order changes IDs, even though client CRT registration is unchanged.
    auto reordered=serverInfos;
    std::swap(reordered.front(),reordered.back());
    auto remapped=clientClassNames;
    const auto remap=ids::TryAssign(remapped,reordered);
    assert(remap.complete() && remap.matched==164u);
    assert(Assigned(remapped,serverIdentity.front().name)==163);
    assert(Assigned(remapped,serverIdentity.back().name)==0);
    assert(Assigned(remapped,"CWorld")==156); // neither endpoint moved
    // Original zero-property game rules and temp entity are NOT fake
    // creators; matching class IDs alone cannot make them executable.
    assert(!ids::CanEnableRetailClassIDs() &&
           !image.CanExposeToRetailEngine());
    std::puts("PASS Phase1782 owner-original 164 sorted server registrations "
              "+ original 191 client classes (164 matched, 27 client-only); "
              "World source class ID 156 and casefolded DT_World/DT_WORLD; "
              "no retail networking/creator publication");
}
