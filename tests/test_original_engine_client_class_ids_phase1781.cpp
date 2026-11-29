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
#include <vector>

namespace ids=sin_compat::original_engine_client_class_ids_phase1781;
namespace classes=sin_compat::original_client_class_catalog;
namespace native=sin_compat::original_client_native32_recvtable_image;

int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream input(argv[1]);
    assert(input.good());
    classes::Catalog sourceCatalog;
    assert(sourceCatalog.Load(input) && sourceCatalog.Size()==191u);
    auto image=native::Image::Build(sourceCatalog);
    std::vector<ids::HostClientClass> originalClients;
    for(const auto* ptr=sourceCatalog.Head();ptr;ptr=ptr->next) {
        const auto token=image.staticTableTokens[originalClients.size()];
        const auto sourceTableName=image.arena.ReadString(
            image.arena.Read32(token+12u));
        originalClients.push_back({
            ptr->networkName,sourceTableName,-1});
    }
    assert(originalClients.size()==191u);
    assert(!ids::CanEnableRetailClassIDs() &&
           !image.CanExposeToRetailEngine());

    // A real source list of 191 class names and genuine RecvTable names,
    // but a deliberately SYNTHETIC server network order. The original
    // retail server class IDs have not been independently recovered.
    std::vector<ids::HostServerClassInfo> server;
    server.reserve(originalClients.size());
    std::vector<std::size_t> serverToClient;
    std::size_t worldClient=originalClients.size();
    for(std::size_t i=0u;i<originalClients.size();++i) {
        if(originalClients[i].networkName=="CWorld") {
            worldClient=i;break;
        }
    }
    assert(worldClient<originalClients.size() &&
           originalClients[worldClient].recvTableName=="DT_World");
    for(std::size_t i=0u;i<191u;++i) {
        const auto sourceOrdinal=(i*17u+37u)%191u; // permutes all 191
        const auto& cls=originalClients[sourceOrdinal];
        auto name=cls.recvTableName;
        if(cls.networkName=="CWorld")
            name="DT_WORLD"; // actual original server SendTable spelling
        server.push_back({cls.networkName,name});
        serverToClient.push_back(sourceOrdinal);
    }
    assert(server.size()==191u);
    auto ready=originalClients;
    const auto report=ids::TryAssign(ready,server);
    assert(report.ok() && report.complete() && report.matched==191u);
    assert(report.missingClientClasses==0u);
    assert(report.asciiCaseFoldedMatches>=1u);
    assert(report.missingServerNames.empty());
    for(std::size_t i=0u;i<serverToClient.size();++i) {
        assert(ready[serverToClient[i]].assignedServerClassId==
               static_cast<std::int32_t>(i));
        assert(ready[serverToClient[i]].networkName==
               originalClients[serverToClient[i]].networkName);
    }
    assert(ready[worldClient].assignedServerClassId>=0);
    // Reversing class startup order must NOT be confused with the
    // server's independently assigned, network-supplied class IDs.
    assert(ready.front().assignedServerClassId!=0);

    // Source emits a warning and continues when it lacks a class
    // network name; host success alone must not mean a complete match.
    auto includesUnknown=server;
    includesUnknown.push_back({"CExternalUnimplemented","DT_Unknown"});
    auto missing=originalClients;
    const auto warned=ids::TryAssign(missing,includesUnknown);
    assert(warned.ok() && !warned.complete());
    assert(warned.matched==191u && warned.missingClientClasses==1u);
    assert(warned.missingServerNames.size()==1u &&
           warned.missingServerNames[0]=="CExternalUnimplemented");
    assert(missing[worldClient].assignedServerClassId==
           ready[worldClient].assignedServerClassId);

    // Source name equality is CASE INSENSITIVE, not substring matching.
    // Reject a real class with a wrong sendtable name and do not leave
    // partial class IDs from earlier server records.
    auto incorrect=server;
    for(auto& record:incorrect)
        if(record.networkName=="CWorld")
            record.sendTableName="DT_WORLd_Broken";
    auto notTouched=originalClients;
    const auto failure=ids::TryAssign(notTouched,incorrect);
    assert(!failure.ok() && failure.error==ids::Error::DataTableMismatch);
    for(const auto& cls:notTouched)
        assert(cls.assignedServerClassId==-1);

    // Host-only hardening: source original writes partially on failure.
    // Our test model deliberately stages writes and refuses ambiguity.
    auto noTable=server;
    noTable[0].sendTableName.clear();
    notTouched=originalClients;
    assert(ids::TryAssign(notTouched,noTable).error==
           ids::Error::MissingServerTableName);
    for(const auto& cls:notTouched)
        assert(cls.assignedServerClassId==-1);
    auto duplicate=server;
    duplicate[1].networkName=duplicate[0].networkName;
    assert(ids::TryAssign(notTouched,duplicate).error==
           ids::Error::DuplicateServerClassName);
    auto duplicateClient=originalClients;
    duplicateClient[1].networkName=duplicateClient[0].networkName;
    assert(ids::TryAssign(duplicateClient,server).error==
           ids::Error::DuplicateClientName);
    std::vector<ids::HostServerClassInfo> tooMany(
        ids::kHostMaxServerClasses+1u,{"CSynthetic","DT_Synthetic"});
    assert(ids::TryAssign(notTouched,tooMany).error==
           ids::Error::TooManyServerClasses);

    assert(ids::EqualAsciiFolded("DT_World","DT_WORLD"));
    assert(ids::EqualAsciiFolded("cWORLD","CWorld"));
    assert(!ids::EqualAsciiFolded("DT_World","DT_WORLDS"));
    assert(!ids::EqualAsciiFolded("DT_World","DT_Else"));
    assert(!ids::CanEnableRetailClassIDs());
    std::puts("PASS Phase1781 original engine class-ID assignment: "
              "191 REAL source class/RecvTable labels, server-order IDs, "
              "ASCII casefold DT_World/DT_WORLD, missing-class warning, "
              "table mismatch transaction, no retail network publication");
    return 0;
}
