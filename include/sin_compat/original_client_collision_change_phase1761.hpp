#pragma once
// Phase1761: authenticated receive-callback change detection for FOUR
// nested DT_CollisionProperty fields in the 2006 SiN client.dll.
// Host-only, owner-pinned byte ranges: never pass unknown game pointers.
// The two emitted events are REQUESTS for unported original side effects,
// NOT implementations of the game's engine/physics service callbacks.
// Original VA labels are inert, never executable pointers.
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cmath>

namespace sin_compat::original_client_collision_change_phase1761 {
inline constexpr std::uint32_t kVec3ProxyVA = 0x2411AF10u;
inline constexpr std::uint32_t kSurroundTypeProxyVA = 0x2411AFB0u;
inline constexpr std::uint32_t kTriggerBloatProxyVA = 0x2411B000u;
inline constexpr std::uint32_t kInvalidateHelperVA = 0x2411AE30u;
inline constexpr std::uint32_t kEntityDirtyFlagsOffset = 0x140u;
inline constexpr std::uint32_t kEntityDirtyMask = 0x14000u;
inline constexpr std::uint32_t kSurroundTypeOffset = 0x28u;
inline constexpr std::uint32_t kTriggerBloatOffset = 0x30u;
inline constexpr std::uint32_t kSpecifiedMinsOffset = 0x34u;
inline constexpr std::uint32_t kSpecifiedMaxsOffset = 0x40u;
// Important: source RecvPropInt constructor passes 1 as declared size,
// but actual 0x2411AFB0 callback compares and stores a full DWORD.
inline constexpr std::size_t kSurroundTypeStoreBytes = 4u;
inline constexpr std::size_t kCollisionObjectBytes = 0x64u;
inline constexpr std::size_t kVec3StoreBytes = 12u;

enum class Result : std::uint8_t { Refused, Unchanged, Changed };
enum class Event : std::uint8_t {
    OriginalInvalidationRequest, OriginalEnginePartitionRefreshRequest
};
using Observer = void (*)(void*, Event) noexcept;
struct Host final {
    std::uint8_t* entity = nullptr;
    std::size_t entityBytes = 0u;
    std::uint8_t* collision = nullptr;
    std::size_t collisionBytes = 0u;
    Observer observer = nullptr;
    void* observerCookie = nullptr;
};
inline bool Valid(const Host& h) noexcept {
    return h.entity && h.collision && h.observer &&
           h.entityBytes >= kEntityDirtyFlagsOffset + 4u &&
           h.collisionBytes >= kCollisionObjectBytes;
}
inline std::uint32_t Load32(const std::uint8_t* p) noexcept {
    std::uint32_t v = 0u;
    std::memcpy(&v,p,sizeof(v));
    return v;
}
inline void Store32(std::uint8_t* p,std::uint32_t v) noexcept {
    std::memcpy(p,&v,sizeof(v));
}
inline bool SourceFloatEqual(std::uint32_t oldBits,
                             std::uint32_t incomingBits) noexcept {
    float a=0.f,b=0.f;
    std::memcpy(&a,&oldBits,sizeof(a));
    std::memcpy(&b,&incomingBits,sizeof(b));
    // Matches x87 FUCOMPP: +0 and -0 compare equal; unordered NaNs
    // do not compare equal. We do not emulate x87 exception flags.
    return a==b;
}
inline void ReportChanged(Host& h) noexcept {
    auto* bits=h.entity+kEntityDirtyFlagsOffset;
    Store32(bits,Load32(bits)|kEntityDirtyMask);
    // Original code next invokes 0x2411AE30, then calls through the
    // engine service vtables. This witness records ORDERED requests;
    // the real engine behavior is neither executed nor fabricated.
    h.observer(h.observerCookie,Event::OriginalInvalidationRequest);
    h.observer(h.observerCookie,Event::OriginalEnginePartitionRefreshRequest);
}
inline Result ApplySurroundType(Host& h,std::uint32_t value) noexcept {
    if(!Valid(h))return Result::Refused;
    auto* const dst=h.collision+kSurroundTypeOffset;
    if(Load32(dst)==value)return Result::Unchanged;
    Store32(dst,value);
    ReportChanged(h);
    return Result::Changed;
}
inline Result ApplyTriggerBloat(Host& h,std::uint32_t valueBits) noexcept {
    if(!Valid(h))return Result::Refused;
    auto* const dst=h.collision+kTriggerBloatOffset;
    if(SourceFloatEqual(Load32(dst),valueBits))return Result::Unchanged;
    Store32(dst,valueBits);
    ReportChanged(h);
    return Result::Changed;
}
inline Result ApplySpecifiedVector(Host& h,std::uint32_t fieldOffset,
                                   const std::uint32_t (&value)[3]) noexcept {
    if(!Valid(h) ||
       (fieldOffset!=kSpecifiedMinsOffset &&
        fieldOffset!=kSpecifiedMaxsOffset))return Result::Refused;
    auto* const dst=h.collision+fieldOffset;
    bool identical=true;
    for(std::size_t k=0u;k<3u;++k)
        identical=identical && SourceFloatEqual(Load32(dst+k*4u),value[k]);
    if(identical)return Result::Unchanged;
    for(std::size_t k=0u;k<3u;++k)Store32(dst+k*4u,value[k]);
    ReportChanged(h);
    return Result::Changed;
}
inline constexpr bool CanPublishRetailCollisionChangeProxies() noexcept {
    return false;
}
static_assert(kSpecifiedMaxsOffset+kVec3StoreBytes <= kCollisionObjectBytes);
static_assert(kSurroundTypeStoreBytes==4u);
static_assert(!CanPublishRetailCollisionChangeProxies());
} // namespace
