#pragma once
// Phase1760: exact-source deterministic fragments of three nested receive
// leaves. Original owner-private 2006 PE32 client.dll only; all original
// virtual addresses below are inert evidence, NEVER executable pointers.
// The animation callback reads gpGlobals via 0x242FA458 and stores in
// pStruct+0x64. The host supplies its own tick count and interval.
// Other animation, prediction, collision and engine registration is UNPORTED.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
namespace sin_compat::original_client_nested_leaf_proxies_phase1760 {
inline constexpr std::uint32_t kAnimProxyVA=0x240C42D0u;
inline constexpr std::uint32_t kPredictProxyVA=0x241A8D60u;
inline constexpr std::uint32_t kPredictStoreVA=0x24195390u;
inline constexpr std::uint32_t kIntBuilderVA=0x24126DF0u;
inline constexpr std::uint32_t kInt8ProxyVA=0x24126C70u;
inline constexpr std::size_t kAnimOwnerOffset=0x64u;
inline constexpr std::size_t kPredictOutputWidth=4u;
inline constexpr std::size_t kSimulatedOutputWidth=1u;
inline constexpr std::int64_t kPacketPeriod=256;

// Exact original sequence: trunc(tick/100)*100 + received int;
// add 256 while below tick-127; subtract 256 while above tick+127;
// convert the final signed tick to x87 float seconds using tick interval.
// We shorten the loops arithmetically and refuse source overflow windows.
inline bool TryDecodeAnimationTime(std::int32_t encodedTicks,
                                   std::int32_t currentTick,
                                   float intervalPerTick,
                                   float& seconds) noexcept {
    if(!std::isfinite(intervalPerTick) || intervalPerTick<=0.f ||
       currentTick<std::numeric_limits<std::int32_t>::min()+128 ||
       currentTick>std::numeric_limits<std::int32_t>::max()-128)
        return false;
    const std::int64_t tick=currentTick;
    const std::int64_t base=(tick/100)*100;
    std::int64_t candidate=base+encodedTicks;
    if(candidate<std::numeric_limits<std::int32_t>::min()+256LL ||
       candidate>std::numeric_limits<std::int32_t>::max()-256LL)
        return false;
    const std::int64_t lower=tick-127;
    const std::int64_t upper=tick+127;
    if(candidate<lower)
        candidate+=((lower-candidate+255)/kPacketPeriod)*kPacketPeriod;
    if(candidate>upper)
        candidate-=((candidate-upper+255)/kPacketPeriod)*kPacketPeriod;
    if(candidate<std::numeric_limits<std::int32_t>::min() ||
       candidate>std::numeric_limits<std::int32_t>::max())return false;
    const double value=static_cast<double>(candidate)*
                       static_cast<double>(intervalPerTick);
    if(!std::isfinite(value) ||
       value>static_cast<double>(std::numeric_limits<float>::max()) ||
       value<-static_cast<double>(std::numeric_limits<float>::max()))
        return false;
    seconds=static_cast<float>(value);
    return true;
}
inline bool TryWriteAnimationTime(std::int32_t encodedTicks,
                                  std::int32_t currentTick,
                                  float intervalPerTick,
                                  void* owner,
                                  std::size_t ownerBytes) noexcept {
    if(!owner || ownerBytes<kAnimOwnerOffset+sizeof(float))return false;
    float seconds=0.f;
    if(!TryDecodeAnimationTime(encodedTicks,currentTick,intervalPerTick,
                               seconds))return false;
    std::memcpy(static_cast<unsigned char*>(owner)+kAnimOwnerOffset,
                &seconds,sizeof(seconds));
    return true;
}
// Original custom PredictableID wrapper 0x241A8D60 calls the original
// 9-byte thiscall DWORD setter 0x24195390. Controlled pOut only.
inline bool TryWritePredictableID(std::uint32_t raw,
                                  void* output,
                                  std::size_t bytes) noexcept {
    if(!output || bytes<kPredictOutputWidth)return false;
    std::memcpy(output,&raw,kPredictOutputWidth);
    return true;
}
// Width-1 source RecvPropInt constructor chooses default 0x24126C70,
// copying only the low byte of NativeProxyData.value.integer to pOut.
inline bool TryWritePlayerSimulated(std::uint32_t raw,
                                    void* output,
                                    std::size_t bytes) noexcept {
    if(!output || bytes<kSimulatedOutputWidth)return false;
    const std::uint8_t low=static_cast<std::uint8_t>(raw);
    std::memcpy(output,&low,kSimulatedOutputWidth);
    return true;
}
inline constexpr bool CanPublishRetailNestedLeafProxies() noexcept {
    return false;
}
static_assert(kAnimOwnerOffset==0x64u);
static_assert(!CanPublishRetailNestedLeafProxies());
} // namespace
