#pragma once
// Phase1764 source-authenticated min/max collision receive geometry.
// Native callbacks are only present in a separately built Win32 TEST DLL.
// Source 2006 PE32 CCollisionProperty getters are trivial this+0x8/0x14.
// The original sqrt dispatch pointer's INITIAL target is a 7-byte x87
// FLD/FSQRT/RET, but runtime replacement and x87 context are not bound.
// Require explicit host-only radius resolver; game-facing RecvTable NULL.
#include "sin_compat/original_client_collision_change_phase1761.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_compat::original_client_collision_bounds_phase1764 {
namespace c=original_client_collision_change_phase1761;
inline constexpr std::uint32_t kMinsProxyVA=0x2411B320u;
inline constexpr std::uint32_t kMaxsProxyVA=0x2411B340u;
inline constexpr std::uint32_t kSharedSetBoundsVA=0x2411B190u;
inline constexpr std::uint32_t kOriginalVtableVA=0x2429806Cu;
inline constexpr std::uint32_t kGetMinsVA=0x24119780u;
inline constexpr std::uint32_t kGetMaxsVA=0x24119790u;
inline constexpr std::uint32_t kChangeNoopVA=0x24119750u;
inline constexpr std::uint32_t kRadiusSourceScaleVA=0x242DE348u;
inline constexpr std::uint32_t kOriginalSqrtDispatchPtrVA=0x242FC48Cu;
inline constexpr std::uint32_t kOriginalSqrtInitialTargetVA=0x24167BA0u;
inline constexpr std::uint32_t kMinsOffset=0x08u;
inline constexpr std::uint32_t kMaxsOffset=0x14u;
inline constexpr std::uint32_t kRadiusOffset=0x2Cu;
inline constexpr std::uint32_t kVectorBytes=12u;
enum class Result:std::uint8_t { Refused, Unchanged, Changed };
enum class Event:std::uint8_t {
    OriginalMinWrite=1u, OriginalMaxWrite=2u,
    RadiusCommitted=3u,
    OriginalInvalidationRequest=4u, OriginalPartitionRefreshRequest=5u
};
using Observer=void(*)(void*,Event) noexcept;
using RadiusResolver=bool(*)(void*,const std::uint32_t*,
                            const std::uint32_t*,std::uint32_t*) noexcept;
struct Host final {
    std::uint8_t* entity=nullptr;
    std::size_t entityBytes=0u;
    std::uint8_t* collision=nullptr;
    std::size_t collisionBytes=0u;
    Observer observer=nullptr;
    void* observerCookie=nullptr;
    RadiusResolver radiusResolver=nullptr;
    void* radiusCookie=nullptr;
};
inline bool Valid(const Host& h) noexcept {
    return h.entity && h.collision && h.observer && h.radiusResolver &&
        h.entityBytes>=c::kEntityDirtyFlagsOffset+4u &&
        h.collisionBytes>=kRadiusOffset+4u;
}
inline bool SameVector(const std::uint32_t (&lhs)[3],
                       const std::uint32_t (&rhs)[3]) noexcept {
    return c::SourceFloatEqual(lhs[0],rhs[0]) &&
           c::SourceFloatEqual(lhs[1],rhs[1]) &&
           c::SourceFloatEqual(lhs[2],rhs[2]);
}
inline Result ApplyPair(Host& h,const std::uint32_t (&newMin)[3],
                       const std::uint32_t (&newMax)[3]) noexcept {
    if(!Valid(h))return Result::Refused;
    std::uint32_t oldMin[3]{},oldMax[3]{};
    std::memcpy(oldMin,h.collision+kMinsOffset,kVectorBytes);
    std::memcpy(oldMax,h.collision+kMaxsOffset,kVectorBytes);
    const bool minChanged=!SameVector(oldMin,newMin);
    const bool maxChanged=!SameVector(oldMax,newMax);
    if(!minChanged && !maxChanged)return Result::Unchanged;
    // The initial target of 0x242FC48C is the authenticated 7-byte
    // x87 FLD/FSQRT/RET at 0x24167BA0. Do not execute it via a
    // foreign game pointer: host runtime target/fp-control context may
    // differ. The source half-diagonal factor is 0.5 from 0x242DE348. Refuse
    // unknown radius requests BEFORE any partially committed writes.
    std::uint32_t radiusBits=0u;
    if(!h.radiusResolver(h.radiusCookie,newMin,newMax,&radiusBits))
        return Result::Refused;
    // The source CCollisionProperty +0x48 virtual in this build is RET,
    // so the original vector setters perform no observable extra work.
    if(minChanged) {
        std::memcpy(h.collision+kMinsOffset,newMin,kVectorBytes);
        h.observer(h.observerCookie,Event::OriginalMinWrite);
    }
    if(maxChanged) {
        std::memcpy(h.collision+kMaxsOffset,newMax,kVectorBytes);
        h.observer(h.observerCookie,Event::OriginalMaxWrite);
    }
    c::Store32(h.collision+kRadiusOffset,radiusBits);
    h.observer(h.observerCookie,Event::RadiusCommitted);
    auto* const flags=h.entity+c::kEntityDirtyFlagsOffset;
    c::Store32(flags,c::Load32(flags)|c::kEntityDirtyMask);
    h.observer(h.observerCookie,Event::OriginalInvalidationRequest);
    h.observer(h.observerCookie,Event::OriginalPartitionRefreshRequest);
    return Result::Changed;
}
inline Result ApplyMins(Host& h,const std::uint32_t (&incoming)[3]) noexcept {
    if(!Valid(h))return Result::Refused;
    std::uint32_t currentMax[3]{};
    // Original CCollisionProperty vtable+0x08, function 0x24119790:
    // LEA EAX,[ECX+0x14]; RET. No unknown entity resolution.
    std::memcpy(currentMax,h.collision+kMaxsOffset,kVectorBytes);
    return ApplyPair(h,incoming,currentMax);
}
inline Result ApplyMaxs(Host& h,const std::uint32_t (&incoming)[3]) noexcept {
    if(!Valid(h))return Result::Refused;
    std::uint32_t currentMin[3]{};
    // Original CCollisionProperty vtable+0x04, function 0x24119780:
    // LEA EAX,[ECX+0x08]; RET.
    std::memcpy(currentMin,h.collision+kMinsOffset,kVectorBytes);
    return ApplyPair(h,currentMin,incoming);
}
inline constexpr bool CanPublishRetailBoundsProxies() noexcept{return false;}
static_assert(kMinsOffset+kVectorBytes==kMaxsOffset);
static_assert(kMaxsOffset+kVectorBytes<=kRadiusOffset);
static_assert(!CanPublishRetailBoundsProxies());
}
