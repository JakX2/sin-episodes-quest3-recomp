#pragma once
// Phase1769: exact original 2006 PE32 CBaseEntity movetype/movecollide
// custom receive callbacks have NO original engine calls.
// movetype CDECL 0x240C7330 unconditionally writes entity+0x144 and
// resets entity+0x148 to zero; movecollide 0x240C61E0 writes +0x148.
// Their source DT_BaseEntity RecvPropInt offset metadata is ZERO/-1
// (no generic destination), so typed proxy must use these actual fields.
// Receive ordering matters: movecollide then movetype clears movecollide.
// Test-only source witness, never publish the incomplete network table.
#include "sin_compat/original_client_collision_change_phase1761.hpp"
#include <cstddef>
#include <cstdint>
namespace sin_compat::original_client_baseentity_move_phase1769 {
namespace mem=original_client_collision_change_phase1761;
inline constexpr std::uint32_t kMoveTypeProxyVA=0x240C7330u;
inline constexpr std::uint32_t kMoveCollideProxyVA=0x240C61E0u;
inline constexpr std::uint32_t kBaseEntityBuilderVA=0x240C7350u;
inline constexpr std::size_t kEntityBytes=1200u;
inline constexpr std::size_t kMoveTypeOffset=0x144u;
inline constexpr std::size_t kMoveCollideOffset=0x148u;
inline constexpr unsigned kMoveTypeSlot=17u;
inline constexpr unsigned kMoveCollideSlot=18u;
inline bool Valid(const void* entity,std::size_t entityBytes) noexcept {
    return entity && entityBytes<=kEntityBytes &&
           entityBytes>=kMoveCollideOffset+4u;
}
inline bool TryApplyMoveType(void* entity,std::size_t entityBytes,
                             std::uint32_t rawType) noexcept {
    if(!Valid(entity,entityBytes))return false;
    auto* const owner=static_cast<std::uint8_t*>(entity);
    mem::Store32(owner+kMoveTypeOffset,rawType);
    // Source is not conditional on old value and ALWAYS resets collide.
    mem::Store32(owner+kMoveCollideOffset,0u);
    return true;
}
inline bool TryApplyMoveCollide(void* entity,std::size_t entityBytes,
                                std::uint32_t rawCollide) noexcept {
    if(!Valid(entity,entityBytes))return false;
    auto* const owner=static_cast<std::uint8_t*>(entity);
    mem::Store32(owner+kMoveCollideOffset,rawCollide);
    return true;
}
inline constexpr bool CanPublishRetailMoveProxies() noexcept{return false;}
static_assert(kMoveCollideOffset==kMoveTypeOffset+4u);
static_assert(!CanPublishRetailMoveProxies());
}
