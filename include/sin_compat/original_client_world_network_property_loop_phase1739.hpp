#pragma once
// Phase1739: source-verified 106B CWorld network property-list walker,
// 0x240C8E90, for exactly TWO 12B constructor-created world records.
// This models the 17B vtable+0 bindings, 4B virtual+0x14 mask getters,
// and 10B virtual+4 32-bit property-time stores in SOURCE ORDER.
// Original walker calls full native 0x240C88E0 for x87 timing between
// each getter and time setter; that engine-dependent clock computation
// is NOT ported and must be provided as externally supplied *float bits*.
// No real engine, native CWorld, spatial interface or x86 allocator runs.
// Calling this helper does NOT complete the source 75B network init.
#include <array>
#include <cstddef>
#include <cstdint>
#include "sin_compat/original_client_world_virtual44_leaf_phase1737.hpp"
#include "sin_compat/original_client_world_spatial_handle_phase1738.hpp"

namespace sin_compat::original_client_world_network_property_loop_phase1739 {
namespace net=sin_compat::original_client_world_network_prelude_phase1736;
namespace v=sin_compat::original_client_world_vec3_setters_phase1733;
namespace vec=sin_compat::original_client_world_two_vector_entries_phase1731;
inline constexpr std::size_t kOwnerBytes=1200u;
inline constexpr std::uint32_t kOriginalListWalkerVA=0x240C8E90u;
inline constexpr std::size_t kOriginalListWalkerBytes=106u;
inline constexpr std::uint32_t kBlockedClockComputationVA=0x240C88E0u;
inline constexpr std::array<std::uint32_t,2> kPropertyVtableLabels{{
    0x24278AA4u,0x24289418u
}};
inline constexpr std::array<std::size_t,2> kPropertyObjectOffsets{{0x22Cu,0x268u}};
inline constexpr std::array<std::size_t,2> kOriginalValueOffsets{{0x220u,0x25Cu}};
inline constexpr std::uint32_t kSourcePropertyMask=2u;
struct HostOwnedLoopPhase final { bool mirrored=false; };
enum class Status:std::uint8_t {
    HostTimingSuppliedSourceWritesApplied,
    RefusedNull, RefusedShort, RefusedInvalidOwnerToken,
    RefusedWrongSingletonStage, RefusedUnexpectedVectorMetadata,
    RefusedWrongPropertyVtable, RefusedUnprovenInitialPropertyState,
    RefusedAlreadyApplied
};
struct Result final {
    Status status;
    std::uint32_t originalUnportedClockVA;
    std::size_t sourceRecordCount;
};
inline Result MirrorZeroedSourceNetworkPropertyLoop(
    std::uint8_t* owner,std::size_t bytes,
    const vec::HostOwnedSidecar& sourceEntries,
    const net::HostOwnedWorldSingleton& singleton,
    std::uint32_t ownerToken,std::uint32_t storageToken,
    HostOwnedLoopPhase& phase,
    const std::array<std::uint32_t,2>& externallySuppliedClockFloatBits) noexcept {
    const auto refuse=[](Status status) noexcept {
        return Result{status,0u,0u};
    };
    if(owner==nullptr)return refuse(Status::RefusedNull);
    if(bytes<kOwnerBytes)return refuse(Status::RefusedShort);
    if(!vec::SafeSyntheticToken(ownerToken)||!vec::SafeSyntheticToken(storageToken))
        return refuse(Status::RefusedInvalidOwnerToken);
    if(singleton.stage!=net::Stage::PreludeApplied ||
       singleton.syntheticOwnerToken!=ownerToken)
        return refuse(Status::RefusedWrongSingletonStage);
    if(phase.mirrored)return refuse(Status::RefusedAlreadyApplied);
    if(sourceEntries.state!=vec::HostOwnedSidecar::State::Initialized ||
       v::Load32LE(owner+0x10u)!=storageToken ||
       v::Load32LE(owner+0x14u)!=3u ||
       v::Load32LE(owner+0x1Cu)!=2u ||
       v::Load32LE(owner+0x20u)!=storageToken ||
       owner[0x24u]!=1u || v::Load32LE(owner+0x28u)!=0u)
        return refuse(Status::RefusedUnexpectedVectorMetadata);
    for(std::size_t i=0u;i<2u;++i) {
        const auto prop=kPropertyObjectOffsets[i];
        if(sourceEntries.words[i][0]!=kSourcePropertyMask ||
           sourceEntries.words[i][1]!=ownerToken+kOriginalValueOffsets[i] ||
           sourceEntries.words[i][2]!=ownerToken+prop)
            return refuse(Status::RefusedUnexpectedVectorMetadata);
        if(v::Load32LE(owner+prop)!=kPropertyVtableLabels[i])
            return refuse(Status::RefusedWrongPropertyVtable);
        if(v::Load32LE(owner+prop+4u)!=0u ||
           v::Load32LE(owner+prop+0x18u)!=1u ||
           v::Load32LE(owner+prop+0x28u)!=0u)
            return refuse(Status::RefusedUnprovenInitialPropertyState);
    }
    // Original 106B walker for two records, linked-list tail at +0x28=0:
    // [vtable+0]: MOV [this+4]=record.sourcePtr;
    //             MOV [this+0x18]=record.mask (2).
    // [vtable+0x14]: MOV EAX,[this+0x18] (returns 2).
    // Original 0x240C88E0: calculate x87 time (not ported).
    // [vtable+4]: MOV [this+0x28]=external time float bits.
    for(std::size_t i=0u;i<2u;++i) {
        const auto prop=kPropertyObjectOffsets[i];
        v::Store32LE(owner+prop+4u,sourceEntries.words[i][1]);
        v::Store32LE(owner+prop+0x18u,sourceEntries.words[i][0]);
        v::Store32LE(owner+prop+0x28u,externallySuppliedClockFloatBits[i]);
    }
    phase.mirrored=true;
    return {Status::HostTimingSuppliedSourceWritesApplied,
            kBlockedClockComputationVA,2u};
}
inline constexpr bool CanPublishRetailInterpolators() noexcept {return false;}
static_assert(kPropertyObjectOffsets[1]+0x2Cu<=kOwnerBytes);
static_assert(kOriginalListWalkerBytes==106u);
static_assert(!CanPublishRetailInterpolators());
}
