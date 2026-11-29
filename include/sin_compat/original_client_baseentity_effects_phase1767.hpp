#pragma once
// Phase1767: source-authenticated 2006 PE32 CBaseEntity m_fEffects receive.
// CDECL wrapper 0x240C4420 calls THISCALL 0x24094260, which compares and
// stores DWORD [entity+0x78], and on changed values invokes 0x240C90B0.
// That dependency has engine/render vtables and is recorded as a REQUEST.
// No original entity/engine pointers may be passed to this host-only model.
#include "sin_compat/original_client_collision_change_phase1761.hpp"
#include <cstddef>
#include <cstdint>
namespace sin_compat::original_client_baseentity_effects_phase1767 {
namespace mem=original_client_collision_change_phase1761;
inline constexpr std::uint32_t kOriginalProxyVA=0x240C4420u;
inline constexpr std::uint32_t kOriginalSetterVA=0x24094260u;
inline constexpr std::uint32_t kOriginalInvalidateVA=0x240C90B0u;
inline constexpr std::uint32_t kOriginalBuilderVA=0x240C7350u;
inline constexpr std::uint32_t kOriginalIntBuilderVA=0x24126DF0u;
inline constexpr std::size_t kEntityBytes=1200u;
inline constexpr std::size_t kEffectsFieldOffset=0x78u;
inline constexpr unsigned kBaseEntityPropSlot=5u;
enum class Result:std::uint8_t { Refused, Unchanged, Changed };
enum class Event:std::uint8_t { OriginalEffectInvalidationRequest=1u };
using Observer=void(*)(void*,Event) noexcept;
struct Host final {
    std::uint8_t* entity=nullptr;
    std::size_t entityBytes=0u;
    Observer observer=nullptr;
    void* observerCookie=nullptr;
};
inline bool Valid(const Host& h) noexcept {
    return h.entity && h.observer &&
           h.entityBytes<=kEntityBytes &&
           h.entityBytes>=kEffectsFieldOffset+4u;
}
inline Result ApplyEffects(Host& h,std::uint32_t incoming) noexcept {
    if(!Valid(h))return Result::Refused;
    auto* const dst=h.entity+kEffectsFieldOffset;
    if(mem::Load32(dst)==incoming)return Result::Unchanged;
    mem::Store32(dst,incoming);
    // Original 0x240C90B0 has engine/render methods. Never execute them.
    h.observer(h.observerCookie,Event::OriginalEffectInvalidationRequest);
    return Result::Changed;
}
inline constexpr bool CanPublishRetailEffectsProxy() noexcept{return false;}
static_assert(kEffectsFieldOffset+4u<=kEntityBytes);
static_assert(!CanPublishRetailEffectsProxy());
}
