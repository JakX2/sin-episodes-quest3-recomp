#pragma once
// Phase1768: BOTH original 2006 PE32 CBaseEntity byte-sized every-tick
// custom RecvProps call the SAME 56-byte CDECL proxy 0x241A8CF0.
// Subtle source behavior: incoming DWORD !=0 is compared to the OLD raw
// BYTE as normalized 0 or 1, but a change copies the original LOW BYTE,
// then requests virtual+0x44 and 0x240C8F00 dependent-object refresh.
// Example: old=0 and received=0x100 requests refresh but still writes 0.
// Host-only event witness, never execute original virtual/entity handles.
#include <cstddef>
#include <cstdint>
namespace sin_compat::original_client_baseentity_everytick_phase1768 {
inline constexpr std::uint32_t kOriginalProxyVA=0x241A8CF0u;
inline constexpr std::uint32_t kOriginalByteCopyVA=0x24126C70u;
inline constexpr std::uint32_t kOriginalRelatedRefreshVA=0x240C8F00u;
inline constexpr std::uint32_t kOriginalBuilderVA=0x240C7350u;
inline constexpr std::uint32_t kOriginalIntBuilderVA=0x24126DF0u;
inline constexpr std::size_t kEntityBytes=1200u;
enum class Kind:std::uint8_t { SimulatedEveryTick=22u, AnimatedEveryTick=23u };
inline constexpr std::size_t kSimulatedOffset=0x470u;
inline constexpr std::size_t kAnimatedOffset=0x471u;
enum class Result:std::uint8_t { Refused, Unchanged, Changed, SideEffectsOnly };
enum class Event:std::uint8_t {
    OriginalLowByteCommitted=1u,
    OriginalVirtualDataGetterRequest=2u,
    OriginalRelatedObjectRefreshRequest=3u
};
using Observer=void(*)(void*,Kind,Event) noexcept;
struct Host final {
    std::uint8_t* entity=nullptr;
    std::size_t entityBytes=0u;
    Observer observer=nullptr;
    void* observerCookie=nullptr;
};
inline bool Valid(const Host& h) noexcept {
    return h.entity && h.observer && h.entityBytes<=kEntityBytes &&
           h.entityBytes>=kAnimatedOffset+1u;
}
inline constexpr std::size_t Offset(Kind kind) noexcept {
    switch(kind) {
        case Kind::SimulatedEveryTick:return kSimulatedOffset;
        case Kind::AnimatedEveryTick:return kAnimatedOffset;
    }
    return kEntityBytes;
}
inline Result ApplyEveryTick(Host& h,Kind kind,
                            std::uint32_t incoming) noexcept {
    const auto offset=Offset(kind);
    if(!Valid(h) || offset>=h.entityBytes)return Result::Refused;
    auto* const dst=h.entity+offset;
    const auto previous=*dst;
    const std::uint8_t normalized=incoming!=0u?1u:0u;
    if(previous==normalized)return Result::Unchanged;
    *dst=static_cast<std::uint8_t>(incoming);
    h.observer(h.observerCookie,kind,Event::OriginalLowByteCommitted);
    h.observer(h.observerCookie,kind,Event::OriginalVirtualDataGetterRequest);
    h.observer(h.observerCookie,kind,Event::OriginalRelatedObjectRefreshRequest);
    return previous==*dst?Result::SideEffectsOnly:Result::Changed;
}
inline constexpr bool CanPublishRetailEveryTickProxies() noexcept{return false;}
static_assert(kAnimatedOffset==kSimulatedOffset+1u);
static_assert(!CanPublishRetailEveryTickProxies());
}
