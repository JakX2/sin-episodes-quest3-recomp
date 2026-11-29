#include "sin_compat/original_engine_client_class_ids_phase1781.hpp"
#include "sin_compat/original_client_class_catalog.hpp"
#include "sin_compat/original_client_native32_recvtable_image.hpp"
#include "sin_compat/original_client_native32_recvtable_manifest.hpp"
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

// Phase1783: use 164 ACTUAL owner-original server SendTable names, not
// Phase1782's mirrored-client fixture. No binary or retail ABI is exposed.
namespace ids=sin_compat::original_engine_client_class_ids_phase1781;
namespace client=sin_compat::original_client_class_catalog;
namespace native=sin_compat::original_client_native32_recvtable_image;
namespace schema=sin_compat::original_client_native32_recvtable_manifest;
struct ServerClass final {
    std::size_t id=0u;
    std::string name;
    std::string sendTable;
    std::size_t sendPropertyCount=0u;
};
static std::size_t Decimal(const std::string& value) {
    assert(!value.empty() && value.size()<=3u);
    std::size_t result=0u;
    for(const auto ch:value) {
        assert(ch>='0' && ch<='9');
        result=result*10u+static_cast<std::size_t>(ch-'0');
    }
    return result;
}
static std::vector<std::pair<std::size_t,std::string>> ReadIDs(
        const char* filename) {
    std::ifstream input(filename);
    assert(input.good());
    std::string row;
    assert(std::getline(input,row) && row=="source_server_id,network_class");
    std::vector<std::pair<std::size_t,std::string>> ids;
    while(std::getline(input,row)) {
        if(row.empty())continue;
        const auto sep=row.find(',');
        assert(sep!=std::string::npos && row.find(',',sep+1u)==std::string::npos);
        const auto ordinal=Decimal(row.substr(0u,sep));
        const auto name=row.substr(sep+1u);
        assert(ordinal==ids.size() && !name.empty());
        ids.emplace_back(ordinal,name);
    }
    assert(ids.size()==164u);
    return ids;
}
static std::vector<ServerClass> ReadOriginalTables(
        const char* filename,
        const std::vector<std::pair<std::size_t,std::string>>& idsByName) {
    std::ifstream input(filename);
    assert(input.good());
    std::string row;
    assert(std::getline(input,row) &&
           row=="source_server_id,original_sendtable_name,source_property_count");
    std::vector<ServerClass> out;
    while(std::getline(input,row)) {
        if(row.empty())continue;
        const auto first=row.find(',');
        const auto second=row.find(',',first+1u);
        assert(first!=std::string::npos && second!=std::string::npos &&
               row.find(',',second+1u)==std::string::npos);
        const auto id=Decimal(row.substr(0u,first));
        const auto name=row.substr(first+1u,second-first-1u);
        const auto count=Decimal(row.substr(second+1u));
        assert(id==out.size() && id<idsByName.size() &&
               idsByName[id].first==id && !name.empty() &&
               ids::IsAscii(name) && count<=256u);
        out.push_back({id,idsByName[id].second,name,count});
    }
    assert(out.size()==164u);
    return out;
}
static std::int32_t ClassID(
        const std::vector<ids::HostClientClass>& clients,
        const std::string& networkName) {
    for(const auto& cls:clients)
        if(ids::EqualAsciiFolded(cls.networkName,networkName))
            return cls.assignedServerClassId;
    assert(false);
    return -1;
}

int main(int argc,char** argv) {
    assert(argc==4);
    const auto sourceServerIDs=ReadIDs(argv[2]);
    const auto originalServer=ReadOriginalTables(argv[3],sourceServerIDs);
    std::ifstream clientInput(argv[1]);
    assert(clientInput.good());
    client::Catalog sourceClient;
    assert(sourceClient.Load(clientInput) && sourceClient.Size()==191u);
    auto image=native::Image::Build(sourceClient);

    std::vector<ids::HostClientClass> clients;
    std::vector<std::size_t> clientCounts;
    for(const auto* cls=sourceClient.Head();cls;cls=cls->next) {
        const auto index=clients.size();
        const auto recvTable=image.staticTableTokens[index];
        const auto name=image.arena.ReadString(
            image.arena.Read32(recvTable+12u));
        const auto count=image.arena.Read32(recvTable+4u);
        assert(count==schema::kCounts[index]);
        clients.push_back({cls->networkName,name,-1});
        clientCounts.push_back(count);
    }
    assert(clients.size()==191u);
    std::vector<ids::HostServerClassInfo> server;
    std::size_t exact=0u,caseOnly=0u,countAsymmetry=0u;
    std::vector<std::string> asymmetricNames;
    for(const auto& row:originalServer) {
        std::size_t match=clients.size();
        for(std::size_t i=0u;i<clients.size();++i)
            if(ids::EqualAsciiFolded(clients[i].networkName,row.name)) {
                match=i;break;
            }
        assert(match<clients.size());
        const auto& recvName=clients[match].recvTableName;
        // Actual original source SendTable versus original RecvTable
        // names, not assumed or copied from the other module.
        assert(ids::EqualAsciiFolded(row.sendTable,recvName));
        if(row.sendTable==recvName)++exact;
        else {
            ++caseOnly;
            assert(row.name=="CWorld" && row.sendTable=="DT_WORLD" &&
                   recvName=="DT_World");
        }
        if(row.sendPropertyCount!=clientCounts[match]) {
            assert(row.sendPropertyCount+1u==clientCounts[match]);
            ++countAsymmetry;
            asymmetricNames.push_back(row.name);
        }
        server.push_back({row.name,row.sendTable});
    }
    assert(exact==163u && caseOnly==1u && countAsymmetry==7u);
    assert(asymmetricNames==(std::vector<std::string>{
        "CEnvWind","CFuncOccluder","CPhysBox","CPlasma",
        "CShadowControl","CTEImpact","CWaterLODControl"
    }));

    auto mapped=clients;
    const auto status=ids::TryAssign(mapped,server);
    assert(status.complete() && status.matched==164u &&
           status.asciiCaseFoldedMatches==1u);
    assert(ClassID(mapped,"CWorld")==156);
    assert(ClassID(mapped,"CHL2_Player")==49);
    assert(ClassID(mapped,"CNPC_EliteGrunt")==59);
    assert(ClassID(mapped,"CBaseTempEntity")==16);
    assert(ClassID(mapped,"CGameRulesProxy")==47);
    std::size_t unmatched=0u;
    for(const auto& cls:mapped)
        if(cls.assignedServerClassId==-1)++unmatched;
    assert(unmatched==27u);

    // One incorrect server-side table name must NOT be accepted just
    // because network CLASS name matches, even with correct ID order.
    auto drift=server;
    drift[156u].sendTableName="DT_World_Wrong";
    auto initiallyUnknown=clients;
    const auto rejected=ids::TryAssign(initiallyUnknown,drift);
    assert(!rejected.ok() &&
           rejected.error==ids::Error::DataTableMismatch);
    for(const auto& cls:initiallyUnknown)
        assert(cls.assignedServerClassId==-1);
    // Source names are not case-sensitive. Preserve the special case;
    // a lower/upper spelling change must not change the assigned ID.
    drift=server;
    drift[156u].sendTableName="dt_world";
    initiallyUnknown=clients;
    assert(ids::TryAssign(initiallyUnknown,drift).complete());
    assert(ClassID(initiallyUnknown,"CWorld")==156);
    assert(!image.CanExposeToRetailEngine() &&
           !ids::CanEnableRetailClassIDs());

    std::puts("PASS Phase1783 real 164 original server SendTables match 191 "
              "client class/RecvTable labels: 163 exact + 1 casefold; "
              "7 declared-property count asymmetries; 164 authentic IDs "
              "and 27 client-only, wrong-table refusal; retail OFF");
}
