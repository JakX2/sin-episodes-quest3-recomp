#pragma once
// Phase1790: materialize the SHA-attested 621B original AnimOverlay graph
// as OWNED 32-bit ARENA TOKENS, extending the existing Phase1700 host arena.
// This is NOT a native Win32 RecvTable, an executable callback image, or
// permission to answer VClient011.slot5. The original source builder uses
// ONE 28B helper referenced by 16 outer RecvProps and a separate length
// RecvProp: 17 NON-OWNING references, NOT 17 allocations.
// The generated table names are derived from the source format strings,
// original input m_AnimOverlay and count 15. Original string ownership,
// native callback installation and runtime teardown remain unimplemented.
#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <limits>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>
#include "sin_compat/original_client_native32_recvtable_manifest.hpp"
#include "sin_compat/original_client_static_table_names_phase1791.hpp"
#include "sin_compat/original_client_nested_array_table.hpp"
#include "sin_compat/original_client_aux_dynamic_receivers.hpp"
#include "sin_compat/original_client_native_member_offsets.hpp"
#include "sin_compat/original_client_native_type4_array_fields.hpp"
#include "sin_compat/original_client_source_string_sizes.hpp"

namespace sin_compat::original_client_overlay_native32_image_phase1790 {
namespace source=sin_compat::original_client_native32_recvtable_manifest;
namespace sourceNames=sin_compat::original_client_static_table_names_phase1791;
namespace classArrays=sin_compat::original_client_nested_array_table;
namespace auxArrays=sin_compat::original_client_aux_dynamic_receivers;
namespace links=sin_compat::original_client_static_recvtable_links;
namespace offsets=sin_compat::original_client_native_member_offsets;
namespace arrays4=sin_compat::original_client_native_type4_array_fields;
namespace strings=sin_compat::original_client_source_string_sizes;
inline constexpr std::size_t kLayers=15u;
inline constexpr std::size_t kOuterProps=16u;
inline constexpr std::size_t kAuxAliases=kOuterProps+1u;
inline constexpr std::uint32_t kSharedIndexNameCount=256u;
inline constexpr std::uint32_t kRecvPropBytes=60u;
inline constexpr std::uint32_t kRecvTableBytes=20u;
inline constexpr std::uint32_t kAuxContextBytes=28u;
inline constexpr std::uint32_t kOverlayMemberOffset=0x7A4u;
inline constexpr std::uint32_t kElementStride=32u;
inline constexpr std::uint32_t kType5=5u;
inline constexpr std::uint32_t kNativePropName=0u;
inline constexpr std::uint32_t kNativePropType=4u;
inline constexpr std::uint32_t kNativePropHelper=20u;
inline constexpr std::uint32_t kNativePropVarCallback=32u;
inline constexpr std::uint32_t kNativePropTableCallback=36u;
inline constexpr std::uint32_t kNativePropChild=40u;
inline constexpr std::uint32_t kNativePropMember=44u;
inline constexpr std::uint32_t kNativePropIndex=48u;
inline constexpr std::uint32_t kNativeTableProps=0u;
inline constexpr std::uint32_t kNativeTableCount=4u;
inline constexpr std::uint32_t kNativeTableName=12u;
inline constexpr std::uint32_t kOriginalLayerStaticOrdinal=196u;
inline constexpr std::uint32_t kOriginalOverlayParentOrdinal=197u;
inline constexpr const char* kHostLengthTableName="_LPT_m_AnimOverlay_15";
inline constexpr const char* kHostOuterTableName="_ST_m_AnimOverlay_15";
inline constexpr const char* kHostLengthPropertyName="lengthprop15";

struct Tokens final {
    std::uint32_t originalParentProp=0u;
    std::uint32_t originalLayerTable=0u;
    std::uint32_t generatedProps=0u; // original size request: 960
    std::uint32_t sharedAux=0u; // original size request: 28
    std::uint32_t lengthProp=0u; // original size request: 60
    std::uint32_t lengthTable=0u; // original size request: 20
    std::uint32_t outerTable=0u; // original size request: 20
    // Optional source-attested static 0x242FB110 numeric-name alias
    // table mirrored as ONE 256x4B pointer table in the host arena.
    std::uint32_t numericIndexNamePointerTable=0u;
    bool CanPublishRetailNetworking() const noexcept {return false;}
};
struct Walk final {
    std::size_t tables=0u;
    std::size_t properties=0u;
    std::size_t nestedType5=0u;
    std::size_t repeatedEdges=0u;
    std::vector<std::uint32_t> registrationOrder;
    bool CanPublishRetailNetworking() const noexcept {return false;}
};

inline std::string NumberName(std::uint32_t i) {
    return std::string{
        static_cast<char>('0'+i/100u),
        static_cast<char>('0'+(i/10u)%10u),
        static_cast<char>('0'+i%10u)
    };
}
inline bool CheckedProp(std::uint32_t array,std::uint32_t index,
                        std::uint32_t& result) noexcept {
    const auto at=static_cast<std::uint64_t>(array)+
        static_cast<std::uint64_t>(index)*kRecvPropBytes;
    if(at>std::numeric_limits<std::uint32_t>::max())return false;
    result=static_cast<std::uint32_t>(at);
    return true;
}

template<class Arena>
bool TryAudit(const Arena& arena,const Tokens& t) noexcept {
    if(t.originalParentProp==0u || t.originalLayerTable==0u ||
       t.generatedProps==0u || t.sharedAux==0u ||
       t.lengthProp==0u || t.lengthTable==0u || t.outerTable==0u)
        return false;
    try {
        if(arena.Read32(t.originalParentProp+kNativePropType)!=kType5 ||
           arena.Read32(t.originalParentProp+kNativePropChild)!=t.outerTable ||
           arena.Read32(t.originalParentProp+kNativePropMember)!=0u ||
           arena.Read32(t.originalLayerTable+kNativeTableCount)!=5u ||
           arena.Read32(t.lengthTable+kNativeTableProps)!=t.lengthProp ||
           arena.Read32(t.lengthTable+kNativeTableCount)!=1u ||
           arena.Read32(t.outerTable+kNativeTableProps)!=t.generatedProps ||
           arena.Read32(t.outerTable+kNativeTableCount)!=kOuterProps ||
           arena.ReadString(arena.Read32(t.lengthTable+kNativeTableName))!=
               kHostLengthTableName ||
           arena.ReadString(arena.Read32(t.outerTable+kNativeTableName))!=
               kHostOuterTableName)
            return false;
        // Never leak source callback addresses into a host pointer slot.
        for(std::uint32_t off=0u;off<16u;off+=4u)
            if(arena.Read32(t.sharedAux+off)!=0u)return false;
        if(arena.Read32(t.sharedAux+16u)!=kElementStride ||
           arena.Read32(t.sharedAux+20u)!=kOverlayMemberOffset ||
           arena.Read32(t.sharedAux+24u)!=kLayers)return false;
        if(t.numericIndexNamePointerTable!=0u) {
            for(std::uint32_t i=0u;i<kSharedIndexNameCount;++i) {
                const auto token=arena.Read32(
                    t.numericIndexNamePointerTable+i*4u);
                if(token==0u || arena.ReadString(token)!=NumberName(i))
                    return false;
            }
        }
        const auto layerProps=arena.Read32(t.originalLayerTable+kNativeTableProps);
        constexpr std::array<std::uint32_t,5u> kOriginalLayerTypes{{0u,1u,1u,1u,0u}};
        for(std::uint32_t j=0u;j<5u;++j) {
            std::uint32_t p=0u;
            if(!CheckedProp(layerProps,j,p) ||
               arena.Read32(p+kNativePropType)!=kOriginalLayerTypes[j])
                return false;
        }
        if(arena.Read32(t.lengthProp+kNativePropType)!=0u ||
           arena.Read32(t.lengthProp+kNativePropHelper)!=t.sharedAux ||
           arena.Read32(t.lengthProp+kNativePropChild)!=0u ||
           arena.ReadString(arena.Read32(t.lengthProp+kNativePropName))!=
               kHostLengthPropertyName)
            return false;
        const auto zeroth=t.generatedProps;
        if(arena.Read32(zeroth+kNativePropType)!=kType5 ||
           arena.Read32(zeroth+kNativePropHelper)!=t.sharedAux ||
           arena.Read32(zeroth+kNativePropChild)!=t.lengthTable ||
           arena.ReadString(arena.Read32(zeroth+kNativePropName))!="lengthproxy")
            return false;
        for(std::uint32_t j=0u;j<kOuterProps;++j) {
            std::uint32_t p=0u;
            if(!CheckedProp(t.generatedProps,j,p) ||
               arena.Read32(p+kNativePropType)!=kType5 ||
               arena.Read32(p+kNativePropHelper)!=t.sharedAux ||
               arena.Read32(p+kNativePropVarCallback)!=0u ||
               arena.Read32(p+kNativePropTableCallback)!=0u)
                return false;
            if(j==0u)continue;
            if(arena.Read32(p+kNativePropChild)!=t.originalLayerTable ||
               arena.Read32(p+kNativePropIndex)!=j-1u ||
               arena.ReadString(arena.Read32(p+kNativePropName))!=NumberName(j-1u))
                return false;
            if(t.numericIndexNamePointerTable!=0u &&
               arena.Read32(p+kNativePropName)!=
                   arena.Read32(t.numericIndexNamePointerTable+(j-1u)*4u))
                return false;
        }
        return arena.Read32(t.lengthProp+kNativePropVarCallback)==0u &&
               arena.Read32(t.lengthProp+kNativePropTableCallback)==0u;
    } catch(const std::exception&) {
        return false;
    }
}

// Staged transaction. Validates original source parent and real five-prop
// static DT_Animationlayer before writing. Errors leave the source arena
// untouched, including the original Phase1700 unresolved type-5 edge.
template<class Arena>
bool TryAttach(Arena& arena,std::uint32_t originalParentProperty,
               std::uint32_t originalAnimationLayerTable,
               Tokens& output,
               std::uint32_t numericNamePointerTable=0u) {
    try {
        if(originalParentProperty==0u || originalAnimationLayerTable==0u ||
           arena.Read32(originalParentProperty+kNativePropType)!=kType5 ||
           arena.Read32(originalParentProperty+kNativePropChild)!=0u ||
           arena.Read32(originalParentProperty+kNativePropMember)!=0u ||
           arena.Read32(originalAnimationLayerTable+kNativeTableCount)!=5u)
            return false;
        // Source type sequence, not a later SDK assumption.
        const auto sourceLayerProps=arena.Read32(
            originalAnimationLayerTable+kNativeTableProps);
        constexpr std::array<std::uint32_t,5u> types{{0u,1u,1u,1u,0u}};
        for(std::uint32_t j=0u;j<5u;++j) {
            std::uint32_t p=0u;
            if(!CheckedProp(sourceLayerProps,j,p) ||
               arena.Read32(p+kNativePropType)!=types[j])return false;
        }
        // Verify all 256 original static digit names before ANY
        // host state mutation; these pointers are borrowed original
        // .rdata names mirrored as owned host tokens, never heap-
        // allocated separately by the generic/overlay builders.
        if(numericNamePointerTable!=0u) {
            for(std::uint32_t i=0u;i<kSharedIndexNameCount;++i) {
                const auto token=arena.Read32(numericNamePointerTable+i*4u);
                if(token==0u || arena.ReadString(token)!=NumberName(i))
                    return false;
            }
        }
        Arena staged=arena;
        Tokens candidate{};
        candidate.numericIndexNamePointerTable=numericNamePointerTable;
        candidate.originalParentProp=originalParentProperty;
        candidate.originalLayerTable=originalAnimationLayerTable;
        // Preserve the five original direct size requests, in order.
        candidate.generatedProps=staged.Allocate(kOuterProps*kRecvPropBytes);
        candidate.sharedAux=staged.Allocate(kAuxContextBytes);
        candidate.lengthProp=staged.Allocate(kRecvPropBytes);
        candidate.lengthTable=staged.Allocate(kRecvTableBytes);
        candidate.outerTable=staged.Allocate(kRecvTableBytes);
        if(candidate.generatedProps==0u || candidate.sharedAux==0u ||
           candidate.lengthProp==0u || candidate.lengthTable==0u ||
           candidate.outerTable==0u)return false;
        // Only scalar fields copied. Executable callbacks +0,+4,+8,+12
        // stay ZEROED inside the host, NOT claimed original values.
        staged.Write32(candidate.sharedAux+16u,kElementStride);
        staged.Write32(candidate.sharedAux+20u,kOverlayMemberOffset);
        staged.Write32(candidate.sharedAux+24u,static_cast<std::uint32_t>(kLayers));

        staged.Write32(candidate.lengthProp+kNativePropName,
                       staged.StoreString(kHostLengthPropertyName));
        staged.Write32(candidate.lengthProp+kNativePropType,0u);
        staged.Write32(candidate.lengthProp+kNativePropHelper,candidate.sharedAux);
        staged.Write32(candidate.lengthTable+kNativeTableProps,candidate.lengthProp);
        staged.Write32(candidate.lengthTable+kNativeTableCount,1u);
        staged.Write32(candidate.lengthTable+kNativeTableName,
                       staged.StoreString(kHostLengthTableName));

        staged.Write32(candidate.generatedProps+kNativePropName,
                       staged.StoreString("lengthproxy"));
        staged.Write32(candidate.generatedProps+kNativePropType,kType5);
        staged.Write32(candidate.generatedProps+kNativePropHelper,candidate.sharedAux);
        staged.Write32(candidate.generatedProps+kNativePropChild,candidate.lengthTable);
        for(std::uint32_t i=0u;i<kLayers;++i) {
            const auto p=candidate.generatedProps+(i+1u)*kRecvPropBytes;
            // The original overlay builder advances the same global
            // 256-entry pointer table used by all fourteen generic
            // arrays. With source-pool mode enabled, the 15 descriptors
            // borrow those EXACT host tokens and allocate no new
            // per-element name strings.
            staged.Write32(p+kNativePropName,
                numericNamePointerTable!=0u?
                    staged.Read32(numericNamePointerTable+i*4u):
                    staged.StoreString(NumberName(i)));
            staged.Write32(p+kNativePropType,kType5);
            staged.Write32(p+kNativePropHelper,candidate.sharedAux);
            staged.Write32(p+kNativePropChild,candidate.originalLayerTable);
            staged.Write32(p+kNativePropIndex,i);
        }
        staged.Write32(candidate.outerTable+kNativeTableProps,candidate.generatedProps);
        staged.Write32(candidate.outerTable+kNativeTableCount,kOuterProps);
        staged.Write32(candidate.outerTable+kNativeTableName,
                       staged.StoreString(kHostOuterTableName));
        staged.Write32(candidate.originalParentProp+kNativePropChild,
                       candidate.outerTable);
        if(!TryAudit(staged,candidate))return false;
        arena=std::move(staged);
        output=candidate;
        return true;
    } catch(const std::exception&) {
        return false;
    }
}

// Phase1793: The source name/type/link contract must be checked on the
// *same arena* as the opt-in specialized graph. Previous TryWalk() only
// checked type <=5 and count <=256, so a valid-but-wrong static type,
// swapped class root, forged static child edge, or generated-array offset
// could be accepted. This private helper is read-only and fail-closed.
// It must not be used to claim original executable RecvProxy ownership.
template<class Arena>
bool TryValidateAllSourceTables(
    const Arena& arena,const std::vector<std::uint32_t>& roots,
    const std::vector<std::uint32_t>& staticTables,
    const std::vector<std::uint32_t>& genericTables,
    const Tokens& special,
    const std::array<std::string,source::kStaticPropertySlots>*
        originalPropertyNames=nullptr) noexcept {
    if(roots.size()!=source::kStaticClassTables ||
       staticTables.size()!=source::kStaticTables ||
       genericTables.size()!=source::kGeneratedGenericSubtables ||
       staticTables[kOriginalLayerStaticOrdinal]!=special.originalLayerTable)
        return false;
    try {
        if(arena.Read32(staticTables[kOriginalOverlayParentOrdinal]+
                        kNativeTableProps)!=special.originalParentProp)
            return false;
        // Exact 191 source client-root order is distinct from arbitrary
        // order of a 211-table exhaustive inventory traversal.
        for(std::size_t i=0u;i<roots.size();++i)
            if(roots[i]!=staticTables[i])return false;
        // Source allocates every nonempty RecvProp array separately.
        // Merely comparing type/name/stride allows two 33-element
        // generated arrays with identical layouts to ALIAS the same
        // writable backing properties. Reject overlapping owned
        // descriptor spans before the engine registration model runs.
        std::vector<std::pair<std::uint64_t,std::uint64_t>> propSpans;
        const auto trackProps=[&](std::uint32_t begin,
                                  std::uint32_t count)->bool {
            if(count==0u)return begin==0u; // host-owned zero-slot policy
            if(begin==0u)return false;
            const auto first=static_cast<std::uint64_t>(begin);
            const auto last=first+
                static_cast<std::uint64_t>(count)*kRecvPropBytes;
            if(last>static_cast<std::uint64_t>(
                        std::numeric_limits<std::uint32_t>::max())+1u)
                return false;
            for(const auto& previous:propSpans)
                if(first<previous.second && previous.first<last)
                    return false;
            propSpans.push_back({first,last});
            return true;
        };
        std::size_t staticProps=0u,type5=0u;
        for(std::size_t i=0u;i<staticTables.size();++i) {
            const auto table=staticTables[i];
            const auto count=source::kCounts[i];
            const auto props=arena.Read32(table+kNativeTableProps);
            if(arena.Read32(table+kNativeTableCount)!=count ||
               !trackProps(props,count) ||
               arena.ReadString(arena.Read32(table+kNativeTableName))!=
                   sourceNames::kOriginalTables[i].name)
                return false;
            staticProps+=count;
            for(std::uint32_t j=0u;j<count;++j) {
                std::uint32_t p=0u;
                if(!CheckedProp(props,j,p))return false;
                const auto type=source::kTypes[source::kTypePrefixes[i]+j];
                if(arena.Read32(p+kNativePropType)!=type)return false;
                // Phase1704 authenticated all 1,110 original static
                // RecvProp names. Strict opt-in requires the matching
                // owned-token name, not merely an in-bounds name pointer.
                if(originalPropertyNames!=nullptr) {
                    const auto& expected=(*originalPropertyNames)[
                        source::kTypePrefixes[i]+j];
                    if(expected.empty() ||
                       arena.ReadString(arena.Read32(p+kNativePropName))!=
                           expected)
                        return false;
                }
                // Phase1702's 1,082 directly authenticated native +44
                // member offsets remain authoritative even when the
                // enclosing table is reachable through the new overlay.
                const auto directOffset=offsets::kSourceNativeMemberOffsets[
                    source::kTypePrefixes[i]+j];
                if(directOffset!=offsets::kNotDirectlyRecovered &&
                   arena.Read32(p+kNativePropMember)!=directOffset)
                    return false;
                // Phase1708: all twelve native type-3 buffer capacities
                // are original 2006 PE32 constructor arguments.
                if(type==3u &&
                   arena.Read32(p+12u)!=strings::SourceCapacity(i,j))
                    return false;
                // Phase1703: all 13 native TYPE4 array descriptors have
                // their own source count/stride/name, not child tables.
                if(type==4u) {
                    unsigned type4Routes=0u;
                    for(const auto& array:arrays4::kSourceArrays) {
                        if(array.tableOrdinal!=i || array.propertySlot!=j)
                            continue;
                        ++type4Routes;
                        if(arena.Read32(p+kNativePropMember)!=0u ||
                           arena.Read32(p+48u)!=array.elementStride ||
                           arena.Read32(p+52u)!=array.elementCount ||
                           arena.Read32(p+28u)!=0u ||
                           arena.ReadString(arena.Read32(p+kNativePropName))!=
                               array.originalPropertyName)
                            return false;
                    }
                    if(type4Routes!=1u)return false;
                }
                if(type!=kType5)continue;
                ++type5;
                std::uint32_t target=0u;
                unsigned routes=0u;
                for(const auto& edge:links::kOriginalSourceEdges)
                    if(edge.parentTableOrdinal==i &&
                       edge.parentPropertySlot==j) {
                        target=staticTables[edge.childTableOrdinal];
                        ++routes;
                    }
                for(std::size_t k=0u;k<source::kGeneratedGenericSubtables;++k)
                    if(source::kGeneratedOuters[k].parentTableOrdinal==i &&
                       source::kGeneratedOuters[k].parentSlot==j) {
                        target=genericTables[k];
                        ++routes;
                    }
                if(i==kOriginalOverlayParentOrdinal && j==0u) {
                    target=special.outerTable;
                    ++routes;
                }
                if(routes!=1u ||
                   arena.Read32(p+kNativePropChild)!=target)
                    return false;
            }
        }
        if(staticProps!=source::kStaticPropertySlots ||
           type5!=source::kNativeTypeFiveProps)return false;
        std::size_t generatedProps=0u;
        for(std::size_t k=0u;k<genericTables.size();++k) {
            const bool isClass=k<classArrays::kSourceArrayShapeCount;
            const auto shape=k<classArrays::kSourceArrayShapeCount?k:
                k-classArrays::kSourceArrayShapeCount;
            const auto count=isClass?
                classArrays::kOriginalShapes[shape].elements:
                auxArrays::kSourceShapes[shape].elements;
            const auto stride=isClass?
                classArrays::kOriginalShapes[shape].byteStride:
                auxArrays::kSourceShapes[shape].byteStride;
            const auto elementType=isClass?
                classArrays::kOriginalShapes[shape].elementNativeType:
                auxArrays::kSourceShapes[shape].originalElementType;
            const auto originalName=isClass?
                classArrays::kOriginalShapes[shape].networkProperty:
                auxArrays::kSourceShapes[shape].networkProperty;
            const auto table=genericTables[k];
            const auto props=arena.Read32(table+kNativeTableProps);
            if(arena.Read32(table+kNativeTableCount)!=count ||
               !trackProps(props,count) ||
               arena.ReadString(arena.Read32(table+kNativeTableName))!=
                   originalName)
                return false;
            generatedProps+=count;
            for(std::uint32_t j=0u;j<count;++j) {
                std::uint32_t p=0u;
                if(!CheckedProp(props,j,p) ||
                   arena.Read32(p+kNativePropType)!=elementType ||
                   arena.Read32(p+kNativePropMember)!=j*stride ||
                   arena.ReadString(arena.Read32(p+kNativePropName))!=NumberName(j))
                    return false;
                if(special.numericIndexNamePointerTable!=0u &&
                   arena.Read32(p+kNativePropName)!=
                       arena.Read32(special.numericIndexNamePointerTable+j*4u))
                    return false;
            }
        }
        if(!trackProps(special.generatedProps,kOuterProps) ||
           !trackProps(special.lengthProp,1u))return false;
        // Count is determined by the actual source nonempty table
        // headers; zero-slot static tables intentionally have no
        // RecvProp allocation token in the host arena.
        return generatedProps==source::kGeneratedGenericSubtableProps;
    } catch(const std::exception&) {
        return false;
    }
}

// Source-order depth-first traversal over *actual 32-bit pointer tokens*.
// Caller's allowlist should contain all 211 source static tables, fourteen
// pre-existing generic dynamic tables, and exactly two specialized tables.
// Unlike Phase1700's original WalkRoots this does not assert a NULL parent
// overlay edge; the parent must be audited by TryAudit above first.
// Fail atomically on invalid/foreign pointer, type, count, or depth.
template<class Arena>
bool TryWalk(const Arena& arena,const std::vector<std::uint32_t>& roots,
             const std::vector<std::uint32_t>& staticTables,
             const std::vector<std::uint32_t>& genericTables,
             const Tokens& special,Walk& output,
             const std::array<std::string,source::kStaticPropertySlots>*
                 originalPropertyNames=nullptr) {
    if(roots.size()!=191u || staticTables.size()!=211u ||
       genericTables.size()!=14u || !TryAudit(arena,special) ||
       !TryValidateAllSourceTables(arena,roots,staticTables,genericTables,
                                   special,originalPropertyNames))
        return false;
    try {
        std::unordered_set<std::uint32_t> allowed;
        for(const auto token:staticTables) {
            if(token==0u || !allowed.insert(token).second)return false;
        }
        for(const auto token:genericTables) {
            if(token==0u || !allowed.insert(token).second)return false;
        }
        if(!allowed.insert(special.lengthTable).second ||
           !allowed.insert(special.outerTable).second ||
           allowed.size()!=227u ||
           !allowed.count(special.originalLayerTable))
            return false;
        Walk staged{};
        std::unordered_set<std::uint32_t> visited;
        std::function<bool(std::uint32_t,std::size_t)> visit;
        visit=[&](std::uint32_t table,std::size_t depth)->bool {
            if(depth>1024u || !allowed.count(table))return false;
            if(!visited.insert(table).second) {
                ++staged.repeatedEdges;
                return true;
            }
            const auto props=arena.Read32(table+kNativeTableProps);
            const auto count=arena.Read32(table+kNativeTableCount);
            if(count>256u || (count!=0u && props==0u))return false;
            staged.registrationOrder.push_back(table);
            ++staged.tables;
            staged.properties+=count;
            for(std::uint32_t j=0u;j<count;++j) {
                std::uint32_t p=0u;
                if(!CheckedProp(props,j,p))return false;
                const auto type=arena.Read32(p+kNativePropType);
                if(type>5u)return false;
                if(type!=kType5)continue;
                ++staged.nestedType5;
                const auto child=arena.Read32(p+kNativePropChild);
                if(child==0u || !visit(child,depth+1u))return false;
            }
            return true;
        };
        for(const auto root:roots)
            if(!visit(root,0u))return false;
        if(staged.tables!=227u || staged.properties!=1818u ||
           staged.nestedType5!=223u ||
           staged.registrationOrder.size()!=227u)return false;
        output=std::move(staged);
        return true;
    } catch(const std::exception&) {
        return false;
    }
}
inline constexpr bool CanPublishRetailNetworking() noexcept {return false;}
static_assert(kAuxAliases==17u);
static_assert(kOuterProps*kRecvPropBytes==960u);
static_assert(!CanPublishRetailNetworking());
} // namespace sin_compat::original_client_overlay_native32_image_phase1790
