#include "sin_compat/original_client_class_catalog.hpp"
#include "sin_compat/original_client_native32_recvtable_image.hpp"
#include "sin_compat/original_client_classinfo_native32_phase1792.hpp"
#include "sin_compat/original_client_overlay_native32_image_phase1790.hpp"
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

namespace classes=sin_compat::original_client_class_catalog;
namespace native=sin_compat::original_client_native32_recvtable_image;
namespace join=sin_compat::original_client_classinfo_native32_phase1792;
namespace ids=sin_compat::original_engine_client_class_ids_phase1781;
namespace overlay=sin_compat::original_client_overlay_native32_image_phase1790;

static std::vector<std::string> Names(const char* path,
                                       const std::string& header,
                                       bool threeColumns=false) {
    std::ifstream file(path);
    assert(file.good());
    std::string line;
    assert(std::getline(file,line));
    if(!line.empty()&&line.back()=='\r')line.pop_back();
    assert(line==header);
    std::vector<std::string> names;
    while(std::getline(file,line)) {
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        if(line.empty())continue;
        const auto first=line.find(',');
        const auto second=line.find(',',first+1u);
        assert(first!=std::string::npos &&
               first>0u &&
               std::stoul(line.substr(0u,first))==names.size());
        if(threeColumns) {
            assert(second!=std::string::npos &&
                   line.find(',',second+1u)==std::string::npos);
            names.push_back(line.substr(first+1u,second-first-1u));
            assert(std::stoul(line.substr(second+1u))<=256u);
        } else {
            assert(second==std::string::npos);
            names.push_back(line.substr(first+1u));
        }
    }
    assert(names.size()==164u);
    return names;
}
static std::uint32_t FindID(const join::OwnedNativeImage& owner,
                            const std::string& className) {
    for(const auto ptr:owner.classNodes)
        if(owner.arena.ReadString(owner.arena.Read32(ptr+8u))==className)
            return owner.arena.Read32(ptr+20u);
    assert(false);
    return join::kHostUnassignedClassID;
}
int main(int argc,char** argv) {
    assert(argc==4);
    std::ifstream clientSource(argv[1]);
    assert(clientSource.good());
    classes::Catalog catalog;
    assert(catalog.Load(clientSource)&&catalog.Size()==191u);
    const auto serverNames=Names(argv[2],"source_server_id,network_class");
    const auto serverTables=Names(argv[3],
        "source_server_id,original_sendtable_name,source_property_count",true);
    std::vector<ids::HostServerClassInfo> server;
    for(std::size_t i=0u;i<164u;++i)
        server.push_back({serverNames[i],serverTables[i]});
    auto image=native::Image::Build(catalog);
    assert(image.WalkFromClientClassRoots().visitedTables==224u);
    const auto originalBytes=image.arena.Size();

    join::OwnedNativeImage owner{};
    assert(join::TryBuild(image,catalog,server,owner));
    assert(join::TryAudit(owner,server));
    assert(owner.arena.Size()>originalBytes &&
           image.arena.Size()==originalBytes &&
           owner.serverMatched==164u && owner.clientOnly==27u &&
           owner.foldedPairs==1u);
    for(const auto token:owner.classNodes) {
        assert(token!=0u);
        assert(owner.arena.Read32(token+0u)==0u &&
               owner.arena.Read32(token+4u)==0u);
    }
    assert(FindID(owner,"CWorld")==156u);
    assert(FindID(owner,"CHL2_Player")==49u);
    assert(FindID(owner,"CNPC_EliteGrunt")==59u);
    assert(FindID(owner,"CWeaponMelee")==152u);
    assert(FindID(owner,"CBaseTempEntity")==16u);
    assert(FindID(owner,"CGameRulesProxy")==47u);
    std::size_t assigned=0u,unknown=0u;
    for(const auto node:owner.classNodes) {
        if(owner.arena.Read32(node+20u)==join::kHostUnassignedClassID)++unknown;
        else ++assigned;
    }
    assert(assigned==164u&&unknown==27u);
    // Exact 16B original ClassInfo layout: resolved native32 class token,
    // original incoming server class/table name tokens and unused +12.
    for(std::uint32_t ordinal=0u;ordinal<164u;++ordinal) {
        const auto record=owner.serverClassInfos+ordinal*16u;
        const auto cls=owner.arena.Read32(record+0u);
        assert(cls==owner.classNodes[owner.serverToClientOrdinal[ordinal]]);
        assert(owner.arena.Read32(cls+20u)==ordinal);
        assert(owner.arena.ReadString(owner.arena.Read32(record+4u))==
               server[ordinal].networkName);
        assert(owner.arena.ReadString(owner.arena.Read32(record+8u))==
               server[ordinal].sendTableName);
        assert(owner.arena.Read32(record+12u)==0u);
    }
    const auto worldNode=owner.classNodes[owner.serverToClientOrdinal[156u]];
    const auto worldTable=owner.arena.Read32(worldNode+12u);
    assert(owner.arena.ReadString(owner.arena.Read32(worldTable+12u))==
           "DT_World");
    // Actual source server table uses DT_WORLD, engine folds ASCII.
    assert(server[156u].sendTableName=="DT_WORLD");

    // Network-sent order is the class-ID authority, NOT client CRT order.
    auto reordered=server;
    std::swap(reordered.front(),reordered.back());
    join::OwnedNativeImage reorderedOwner{};
    assert(join::TryBuild(image,catalog,reordered,reorderedOwner));
    assert(join::TryAudit(reorderedOwner,reordered) &&
           FindID(reorderedOwner,server.front().networkName)==163u &&
           FindID(reorderedOwner,server.back().networkName)==0u &&
           FindID(reorderedOwner,"CWorld")==156u);
    assert(image.arena.Size()==originalBytes);

    // Every error gate is transactional: output and source stay intact.
    join::OwnedNativeImage sentinel{};
    sentinel.clientOnly=123u;
    sentinel.classHead=0xABC12340u;
    auto wrong=server;
    wrong[156u].sendTableName="DT_NotWorld";
    assert(!join::TryBuild(image,catalog,wrong,sentinel));
    assert(sentinel.clientOnly==123u && sentinel.classHead==0xABC12340u);
    wrong=server;
    wrong[156u].networkName="CNonexistentOriginal";
    assert(!join::TryBuild(image,catalog,wrong,sentinel));
    wrong=server;
    wrong[1u].networkName=wrong[0u].networkName;
    assert(!join::TryBuild(image,catalog,wrong,sentinel));
    wrong=server;
    wrong.pop_back();
    assert(!join::TryBuild(image,catalog,wrong,sentinel));
    assert(sentinel.clientOnly==123u && sentinel.classHead==0xABC12340u &&
           image.arena.Size()==originalBytes);

    // One bad source static +12 name token aborts the native32 class
    // join even if class names still happen to match by themselves.
    {
        auto wrongImage=image;
        wrongImage.arena.Write32(wrongImage.staticTableTokens[0]+12u,0u);
        assert(!join::TryBuild(wrongImage,catalog,server,sentinel));
        assert(sentinel.classHead==0xABC12340u);
    }
    // A corrupted live resolved record or class ID must be refused.
    {
        auto wrongOwner=owner;
        wrongOwner.arena.Write32(wrongOwner.serverClassInfos+0u,0u);
        assert(!join::TryAudit(wrongOwner,server));
    }
    {
        auto wrongOwner=owner;
        wrongOwner.arena.Write32(wrongOwner.classNodes[
            owner.serverToClientOrdinal[156u]]+20u,42u);
        assert(!join::TryAudit(wrongOwner,server));
    }

    {
        auto wrongOwner=owner;
        // A valid but WRONG native ClassName pointer must not be hidden
        // by a matching 16B server record's own network-name pointer.
        const auto world=wrongOwner.classNodes[
            owner.serverToClientOrdinal[156u]];
        wrongOwner.arena.Write32(world+8u,
                                wrongOwner.arena.Read32(owner.classNodes[0u]+8u));
        assert(!join::TryAudit(wrongOwner,server));
    }
    {
        auto wrongOwner=owner;
        // Source ClassInfo +12 field has no proven meaning. It is an
        // inert zero in this host record and must stay so.
        wrongOwner.arena.Write32(wrongOwner.serverClassInfos+12u,1u);
        assert(!join::TryAudit(wrongOwner,server));
    }
    {
        auto wrongImage=image;
        wrongImage.classHeadToken=0u;
        assert(!join::TryBuild(wrongImage,catalog,server,sentinel));
        assert(sentinel.classHead==0xABC12340u);
    }

    // Combine source 164 network IDs with real 191-node 24B linked
    // class image and the Phase1790 227-table native32 receive graph.
    overlay::Tokens special{};
    assert(overlay::TryAttach(owner.arena,
               image.unresolvedOverlayDescriptorToken,
               image.staticTableTokens[196u],special));
    overlay::Walk tables{};
    std::vector<std::uint32_t> roots;
    for(std::size_t i=0u;i<owner.classNodes.size();++i)
        roots.push_back(owner.arena.Read32(owner.classNodes[i]+12u));
    const std::vector<std::uint32_t> staticTables(
        image.staticTableTokens.begin(),image.staticTableTokens.end());
    const std::vector<std::uint32_t> genericTables(
        image.dynamicTableTokens.begin(),image.dynamicTableTokens.end());
    assert(overlay::TryWalk(owner.arena,roots,staticTables,genericTables,
                            special,tables));
    assert(tables.tables==227u && tables.properties==1818u &&
           tables.nestedType5==223u);
    assert(!owner.CanPublishRetailClassList() &&
           !join::CanPublishRetailClassList() &&
           !overlay::CanPublishRetailNetworking());
    std::puts("PASS Phase1792 original server-order 164 ClassInfo records / 191 client native32 24B nodes, 27 unassigned, 1 casefold World, class+0x14 IDs, mutations, full 227-table host recursion; retail OFF");
}
