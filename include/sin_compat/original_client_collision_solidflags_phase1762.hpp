#pragma once
// Phase1762 source-authenticated solidflags receive setter from the 2006 PE32
// client.dll: CDECL adapter VA 0x2411B300 -> THISCALL 0x2411B110.
// This models ONLY the deterministic 16-bit write and side-effect REQUESTS.
// It never invokes an original virtual callback, physics or engine service.
#include "sin_compat/original_client_collision_change_phase1761.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>
namespace sin_compat::original_client_collision_solidflags_phase1762 {
namespace previous=original_client_collision_change_phase1761;
inline constexpr std::uint32_t kProxyVA=0x2411B300u;
inline constexpr std::uint32_t kSetterVA=0x2411B110u;
inline constexpr std::uint32_t kDependentNotifyVA=0x24095D20u;
inline constexpr std::uint32_t kFieldOffset=0x24u;
inline constexpr std::uint16_t kCollisionRefreshBits=0x00C0u;
inline constexpr std::uint16_t kPhysicsUpdateBits=0x0004u;
inline constexpr std::uint32_t kDirtyMask=previous::kEntityDirtyMask;
enum class Result:std::uint8_t { Refused, Unchanged, Changed };
enum class Event:std::uint8_t {
    OriginalVirtualChangeRequest=1u,
    OriginalCollisionInvalidationRequest=2u,
    OriginalEnginePartitionRefreshRequest=3u,
    OriginalDependentNotifyRequest=4u
};
using Observer=void(*)(void*,Event) noexcept;
struct Host final {
    std::uint8_t* entity=nullptr;
    std::size_t entityBytes=0u;
    std::uint8_t* collision=nullptr;
    std::size_t collisionBytes=0u;
    Observer observer=nullptr;
    void* observerCookie=nullptr;
};
inline bool Valid(const Host& h) noexcept {
    return h.entity && h.collision && h.observer &&
        h.entityBytes>=previous::kEntityDirtyFlagsOffset+4u &&
        h.collisionBytes>=kFieldOffset+2u;
}
inline std::uint16_t Load16(const std::uint8_t* ptr) noexcept {
    std::uint16_t v=0;
    std::memcpy(&v,ptr,sizeof(v));
    return v;
}
inline void Store16(std::uint8_t* ptr,std::uint16_t v) noexcept {
    std::memcpy(ptr,&v,sizeof(v));
}
inline Result ApplySolidFlags(Host& h,std::uint32_t input) noexcept {
    if(!Valid(h))return Result::Refused;
    auto* const dst=h.collision+kFieldOffset;
    const auto old=Load16(dst);
    // ESI+0x24 is explicitly compared/stored with WORD instructions;
    // the CDECL proxy passes a DWORD but the original setter narrows it.
    const auto next=static_cast<std::uint16_t>(input);
    if(old==next)return Result::Unchanged;
    // Original virtual slot +0x48 fires before the 16-bit store.
    h.observer(h.observerCookie,Event::OriginalVirtualChangeRequest);
    Store16(dst,next);
    const auto delta=static_cast<std::uint16_t>(old^next);
    if((delta&kCollisionRefreshBits)!=0u) {
        auto* const flags=h.entity+previous::kEntityDirtyFlagsOffset;
        previous::Store32(flags,previous::Load32(flags)|kDirtyMask);
        h.observer(h.observerCookie,Event::OriginalCollisionInvalidationRequest);
        h.observer(h.observerCookie,Event::OriginalEnginePartitionRefreshRequest);
    }
    if((delta&kPhysicsUpdateBits)!=0u)
        h.observer(h.observerCookie,Event::OriginalDependentNotifyRequest);
    return Result::Changed;
}
inline constexpr bool CanPublishRetailSolidFlagsProxy() noexcept {
    return false;
}
static_assert(kFieldOffset+2u<=previous::kCollisionObjectBytes);
static_assert(!CanPublishRetailSolidFlagsProxy());
} // namespace
