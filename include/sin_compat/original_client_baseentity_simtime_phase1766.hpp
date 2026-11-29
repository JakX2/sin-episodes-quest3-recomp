#pragma once
// Phase1766: source-authenticated m_flSimulationTime receive proxy from
// 2006 PE32 client.dll at 0x240C4360 (141 bytes).
// It uses the same 100-tick anchor, +/-127 window, 256-tick unwrap, and
// x87 seconds conversion as 0x240C42D0 m_flAnimTime, but stores to
// CBaseEntity+0x6C rather than +0x64. No retail decoder is enabled.
#include "sin_compat/original_client_nested_leaf_proxies_phase1760.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_compat::original_client_baseentity_simtime_phase1766 {
namespace anim=original_client_nested_leaf_proxies_phase1760;
inline constexpr std::uint32_t kOriginalProxyVA=0x240C4360u;
inline constexpr std::uint32_t kOriginalSourceBuilderVA=0x240C7350u;
inline constexpr std::uint32_t kOriginalIntBuilderVA=0x24126DF0u;
inline constexpr std::uint32_t kOriginalTickGlobalsVA=0x242FA458u;
inline constexpr std::size_t kSimulationTimeOffset=0x6Cu;
inline constexpr std::size_t kBaseEntityBytes=1200u;
inline constexpr unsigned kBaseEntityPropSlot=1u;
inline bool TryWriteSimulationTime(std::int32_t encodedTicks,
                                   std::int32_t currentTick,
                                   float intervalPerTick,
                                   void* entity,
                                   std::size_t entityBytes) noexcept {
    if(!entity || entityBytes>kBaseEntityBytes ||
       entityBytes<kSimulationTimeOffset+4u)return false;
    float seconds=0.f;
    if(!anim::TryDecodeAnimationTime(encodedTicks,currentTick,
                                     intervalPerTick,seconds))return false;
    std::memcpy(static_cast<std::uint8_t*>(entity)+kSimulationTimeOffset,
                &seconds,sizeof(seconds));
    return true;
}
inline constexpr bool CanPublishRetailSimulationTimeProxy() noexcept {
    return false;
}
static_assert(kSimulationTimeOffset==anim::kAnimOwnerOffset+8u);
static_assert(!CanPublishRetailSimulationTimeProxy());
}
