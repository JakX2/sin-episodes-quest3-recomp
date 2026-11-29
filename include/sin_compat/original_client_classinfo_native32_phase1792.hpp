#pragma once
// Phase1792: opt-in 24-byte ClientClass native32 image + sixteen-byte
// server ClassInfo records. Source engine.dll 0x20007C30 assigns IDs by
// NETWORK-SENT SERVER ORDINAL, writing ClientClass+0x14 and ClassInfo+0.
// Uses source-attested static RecvTable +0x0C names from Phase1791 and
// the existing Phase1781 ASCII-safe matching algorithm. No retail memory,
// original executable callbacks or live VClient011.slot5 publication.
#include "sin_compat/original_client_class_catalog.hpp"
#include "sin_compat/original_client_native32_recvtable_image.hpp"
#include "sin_compat/original_client_static_table_names_phase1791.hpp"
#include "sin_compat/original_engine_client_class_ids_phase1781.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <string>
#include <utility>
#include <vector>

namespace sin_compat::original_client_classinfo_native32_phase1792 {
namespace ids=original_engine_client_class_ids_phase1781;
namespace client=original_client_class_catalog;
namespace native=original_client_native32_recvtable_image;
namespace sourceNames=original_client_static_table_names_phase1791;
inline constexpr std::size_t kSourceClientClasses=191u;
inline constexpr std::size_t kAuthenticatedServerClasses=164u;
inline constexpr std::size_t kClientOnlyClasses=27u;
inline constexpr std::uint32_t kHostExtendedClassBytes=24u;
inline constexpr std::uint32_t kSourceClassInfoBytes=16u;
inline constexpr std::uint32_t kHostUnassignedClassID=0xFFFFFFFFu;

struct OwnedNativeImage final {
    native::Arena arena;
    std::array<std::uint32_t,kSourceClientClasses> classNodes{};
    std::uint32_t classHead=0u;
    std::uint32_t serverClassInfos=0u; // host-owned contiguous 164*16B
    std::array<std::uint32_t,kAuthenticatedServerClasses> serverToClientOrdinal{};
    std::size_t clientOnly=0u;
    std::size_t serverMatched=0u;
    std::size_t foldedPairs=0u;
    bool CanPublishRetailClassList() const noexcept {return false;}
};

inline bool TryAudit(const OwnedNativeImage& owned,
                     const std::vector<ids::HostServerClassInfo>& server) noexcept {
    if(server.size()!=kAuthenticatedServerClasses ||
       owned.classHead==0u || owned.classHead!=owned.classNodes[0] ||
       owned.serverClassInfos==0u ||
       owned.serverMatched!=kAuthenticatedServerClasses ||
       owned.clientOnly!=kClientOnlyClasses)return false;
    try {
        std::size_t matched=0u,unassigned=0u;
        for(std::size_t i=0u;i<owned.classNodes.size();++i) {
            const auto cls=owned.classNodes[i];
            if(cls==0u || owned.arena.Read32(cls+0u)!=0u ||
               owned.arena.Read32(cls+4u)!=0u ||
               owned.arena.Read32(cls+8u)==0u ||
               owned.arena.Read32(cls+12u)==0u ||
               owned.arena.Read32(cls+16u)!=
                   (i+1u<owned.classNodes.size()?owned.classNodes[i+1u]:0u))
                return false;
            const auto table=owned.arena.Read32(cls+12u);
            const auto tableName=owned.arena.Read32(table+12u);
            if(tableName==0u || owned.arena.ReadString(tableName).empty())
                return false;
            const auto classId=owned.arena.Read32(cls+ids::kSourceClientClassIdOffset);
            if(classId==kHostUnassignedClassID)++unassigned;
            else if(classId<kAuthenticatedServerClasses &&
                    owned.serverToClientOrdinal[classId]==i)++matched;
            else return false;
        }
        if(matched!=kAuthenticatedServerClasses ||
           unassigned!=kClientOnlyClasses)return false;
        for(std::uint32_t i=0u;i<kAuthenticatedServerClasses;++i) {
            const auto record=owned.serverClassInfos+i*kSourceClassInfoBytes;
            const auto node=owned.arena.Read32(record+0u);
            if(node!=owned.classNodes[owned.serverToClientOrdinal[i]] ||
               owned.arena.Read32(node+ids::kSourceClientClassIdOffset)!=i ||
               owned.arena.Read32(record+12u)!=0u || // inert host policy
               !ids::EqualAsciiFolded(
                   owned.arena.ReadString(owned.arena.Read32(
                       node+ids::kSourceClientClassNameOffset)),
                   server[i].networkName) ||
               !ids::EqualAsciiFolded(
                   owned.arena.ReadString(owned.arena.Read32(record+4u)),
                   server[i].networkName) ||
               !ids::EqualAsciiFolded(
                   owned.arena.ReadString(owned.arena.Read32(record+8u)),
                   server[i].sendTableName))
                return false;
            const auto table=owned.arena.Read32(node+ids::kSourceClientRecvTableOffset);
            if(!ids::EqualAsciiFolded(
                   owned.arena.ReadString(owned.arena.Read32(table+12u)),
                   server[i].sendTableName))
                return false;
        }
        return true;
    } catch(const std::exception&) {
        return false;
    }
}

// Input has the 191 source ClientClass and 164 actual server ClassInfo
// metadata records. This host build rejects missing classes, duplicate
// names, source table name mismatch or malformed old arena pointers
// BEFORE committing any new owned-memory token. Native engine 2006
// writes can be partially committed on failure; our staging is an
// intentional safety difference, not a byte-accurate instruction replay.
inline bool TryBuild(const native::Image& sourceImage,
                     const client::Catalog& sourceCatalog,
                     const std::vector<ids::HostServerClassInfo>& server,
                     OwnedNativeImage& output) {
    if(!sourceCatalog.IsLoaded() ||
       sourceCatalog.Size()!=kSourceClientClasses ||
       server.size()!=kAuthenticatedServerClasses ||
       sourceImage.classHeadToken!=sourceImage.classNodeTokens[0u])
        return false;
    try {
        std::vector<ids::HostClientClass> clients;
        clients.reserve(kSourceClientClasses);
        std::size_t ordinal=0u;
        for(const auto* cls=sourceCatalog.Head();cls;cls=cls->next,++ordinal) {
            if(ordinal>=kSourceClientClasses ||
               sourceImage.classNodeTokens[ordinal]==0u ||
               cls->originalRecvTableVA!=
                   sourceNames::kOriginalTables[ordinal].originalTableVA)
                return false;
            const auto old=sourceImage.classNodeTokens[ordinal];
            if(sourceImage.arena.Read32(old+0u)!=0u ||
               sourceImage.arena.Read32(old+4u)!=0u ||
               sourceImage.arena.ReadString(
                   sourceImage.arena.Read32(old+ids::kSourceClientClassNameOffset))
                       !=cls->networkName ||
               sourceImage.arena.Read32(old+ids::kSourceClientRecvTableOffset)
                       !=sourceImage.staticTableTokens[ordinal] ||
               sourceImage.arena.Read32(old+ids::kSourceClientClassNextOffset)
                       !=(ordinal+1u<kSourceClientClasses?
                            sourceImage.classNodeTokens[ordinal+1u]:0u))
                return false;
            const auto table=sourceImage.staticTableTokens[ordinal];
            const auto tableName=sourceImage.arena.ReadString(
                sourceImage.arena.Read32(table+ids::kSourceRecvTableNameOffset));
            clients.push_back({cls->networkName,tableName,-1});
        }
        if(ordinal!=kSourceClientClasses)return false;
        const auto report=ids::TryAssign(clients,server);
        if(!report.complete() ||
           report.matched!=kAuthenticatedServerClasses)return false;
        OwnedNativeImage candidate{};
        candidate.arena=sourceImage.arena;
        candidate.serverMatched=report.matched;
        candidate.foldedPairs=report.asciiCaseFoldedMatches;
        for(std::size_t i=0u;i<kSourceClientClasses;++i) {
            const auto old=sourceImage.classNodeTokens[i];
            const auto fresh=candidate.arena.Allocate(kHostExtendedClassBytes);
            candidate.classNodes[i]=fresh;
            candidate.arena.Write32(fresh+0u,0u); // original creator OFF
            candidate.arena.Write32(fresh+4u,0u); // original event creator OFF
            candidate.arena.Write32(fresh+8u,sourceImage.arena.Read32(old+8u));
            candidate.arena.Write32(fresh+12u,sourceImage.arena.Read32(old+12u));
            const auto assigned=clients[i].assignedServerClassId;
            if(assigned<0)++candidate.clientOnly;
            candidate.arena.Write32(fresh+ids::kSourceClientClassIdOffset,
                assigned<0?kHostUnassignedClassID:
                    static_cast<std::uint32_t>(assigned));
        }
        candidate.classHead=candidate.classNodes[0];
        for(std::size_t i=0u;i<kSourceClientClasses;++i)
            candidate.arena.Write32(
                candidate.classNodes[i]+ids::kSourceClientClassNextOffset,
                i+1u<kSourceClientClasses?candidate.classNodes[i+1u]:0u);
        candidate.serverClassInfos=candidate.arena.Allocate(
            kAuthenticatedServerClasses*kSourceClassInfoBytes);
        for(std::size_t i=0u;i<kAuthenticatedServerClasses;++i) {
            std::size_t matchedOrdinal=kSourceClientClasses;
            for(std::size_t j=0u;j<kSourceClientClasses;++j)
                if(clients[j].assignedServerClassId==
                   static_cast<std::int32_t>(i)) {
                    matchedOrdinal=j;break;
                }
            if(matchedOrdinal==kSourceClientClasses)return false;
            candidate.serverToClientOrdinal[i]=static_cast<std::uint32_t>(matchedOrdinal);
            const auto record=candidate.serverClassInfos+
                static_cast<std::uint32_t>(i)*kSourceClassInfoBytes;
            // Host-only 16B original ClassInfo label record.
            candidate.arena.Write32(record+0u,candidate.classNodes[matchedOrdinal]);
            candidate.arena.Write32(record+4u,
                candidate.arena.StoreString(server[i].networkName));
            candidate.arena.Write32(record+8u,
                candidate.arena.StoreString(server[i].sendTableName));
            candidate.arena.Write32(record+12u,0u); // unmodeled source field
        }
        if(!TryAudit(candidate,server))return false;
        output=std::move(candidate);
        return true;
    } catch(const std::exception&) {
        return false;
    }
}
inline constexpr bool CanPublishRetailClassList() noexcept {return false;}
static_assert(kSourceClientClasses==191u);
static_assert(kAuthenticatedServerClasses+kClientOnlyClasses==
              kSourceClientClasses);
static_assert(ids::kSourceClientClassIdOffset+4u==kHostExtendedClassBytes);
static_assert(ids::kSourceServerInfoStride==kSourceClassInfoBytes);
static_assert(!CanPublishRetailClassList());
} // namespace sin_compat::original_client_classinfo_native32_phase1792
