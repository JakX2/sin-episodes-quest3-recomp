#pragma once
// Phase1763 HOST-ONLY decision witness for 2006 PE32 0x2411B2E0 / 0x2411B060.
// This models deterministic solid setter and event ordering. The original
// 0x242FA734 entity registry, 0x240963E0 resolver and virtual +0x10C are
// replaced by test-owned explicitly injected observations, never executed.
#include "sin_compat/original_client_collision_change_phase1761.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>
namespace sin_compat::original_client_collision_solid_phase1763 {
namespace c=original_client_collision_change_phase1761;
inline constexpr std::uint32_t kWrapperVA=0x2411B2E0u;
inline constexpr std::uint32_t kSetterVA=0x2411B060u;
inline constexpr std::uint32_t kRegistryGlobalVA=0x242FA734u;
inline constexpr std::uint32_t kResolverVA=0x240963E0u;
inline constexpr std::uint32_t kFieldOffset=0x20u;
inline constexpr std::uint32_t kOwnerHandleOffset=0x14Cu;
inline constexpr std::uint32_t kInvalidHandle=0xFFFFFFFFu;
inline constexpr std::uint32_t kRegistryIndexMask=0xFFFu;
inline constexpr std::uint32_t kRegistrySerialShift=12u;
enum class Result:std::uint8_t { Refused, Unchanged, Changed, SideEffectsOnly };
enum class Event:std::uint8_t {
    OriginalCollisionInvalidationRequest=1u,
    OriginalPartitionRefreshRequest=2u,
    OriginalResolvedEntityProbeRequest=3u,
    OriginalVirtualChangeRequest=4u
};
using Observer=void(*)(void*,Event) noexcept;
struct RegistryObservation final {
    std::uint32_t serial=0;
    bool entityPresent=false;
    bool probeKnown=false;
    std::uint32_t probeValue=0;
};
struct Host final {
    std::uint8_t* entity=nullptr;
    std::size_t entityBytes=0u;
    std::uint8_t* collision=nullptr;
    std::size_t collisionBytes=0u;
    const RegistryObservation* entries=nullptr;
    std::size_t entriesCount=0u;
    Observer observer=nullptr;
    void* observerCookie=nullptr;
};
inline bool Valid(const Host& h) noexcept {
    return h.entity && h.collision && h.observer &&
        h.entityBytes>=kOwnerHandleOffset+4u &&
        h.collisionBytes>=kFieldOffset+4u;
}
inline Result ApplySolid(Host& h,std::uint32_t requested) noexcept {
    if(!Valid(h))return Result::Refused;
    auto* const dst=h.collision+kFieldOffset;
    const auto old=c::Load32(dst);
    if(old==requested)return Result::Unchanged;
    const RegistryObservation* matched=nullptr;
    if(requested==1u) {
        const auto handle=c::Load32(h.entity+kOwnerHandleOffset);
        if(handle!=kInvalidHandle) {
            const auto idx=handle & kRegistryIndexMask;
            if(!h.entries || idx>=h.entriesCount)return Result::Refused;
            const auto& entry=h.entries[idx];
            if(entry.serial==(handle>>kRegistrySerialShift) &&
               entry.entityPresent) {
                if(!entry.probeKnown)return Result::Refused;
                matched=&entry;
            }
        }
    }
    auto* flags=h.entity+c::kEntityDirtyFlagsOffset;
    c::Store32(flags,c::Load32(flags)|c::kEntityDirtyMask);
    h.observer(h.observerCookie,Event::OriginalCollisionInvalidationRequest);
    h.observer(h.observerCookie,Event::OriginalPartitionRefreshRequest);
    auto normalized=requested;
    if(matched) {
        h.observer(h.observerCookie,Event::OriginalResolvedEntityProbeRequest);
        if(matched->probeValue!=1u)normalized=6u;
    }
    if(normalized==old)return Result::SideEffectsOnly;
    h.observer(h.observerCookie,Event::OriginalVirtualChangeRequest);
    c::Store32(dst,normalized);
    return Result::Changed;
}
inline constexpr bool CanPublishRetailSolidProxy() noexcept{return false;}
static_assert(!CanPublishRetailSolidProxy());
}
