#pragma once
// Only the separately compiled Phase1760 MSVC x86 diagnostic DLL/test.
// No original game pointer, gpGlobals, collision callback or retail export.
#include "sin_compat/original_client_nested_leaf_proxies_phase1760.hpp"
#include "native_original_client_world_recvprops_phase1756.h"
#include <cstdint>
#include <cstdlib>
#include <cstring>
namespace sin_independent::native_original_client_nested_leaf_proxies_phase1760 {
namespace src=sin_compat::original_client_nested_leaf_proxies_phase1760;
namespace rx=sin_independent::native_original_client_world_recvprops_phase1756;
struct HostTickGlobals final {std::int32_t tickCount;float interval;};
inline thread_local HostTickGlobals hostClock{0,0.f};
inline void SetHostClockForTest(std::int32_t ticks,float interval) noexcept {
    hostClock={ticks,interval};
}
inline std::int32_t ReceivedInt(const rx::NativeProxyData* input) noexcept {
    if(!input)std::abort();
    std::int32_t word=0;
    std::memcpy(&word,&input->value.integer,sizeof(word));
    return word;
}
inline void __cdecl SourceAnimationTimeToHost(
    const rx::NativeProxyData* input,void* entity,void*) noexcept {
    if(!src::TryWriteAnimationTime(ReceivedInt(input),
                                  hostClock.tickCount,hostClock.interval,
                                  entity,1200u))std::abort();
}
inline void __cdecl SourcePredictableIDToHost(
    const rx::NativeProxyData* input,void*,void* output) noexcept {
    if(!input || !src::TryWritePredictableID(input->value.integer,output,4u))
        std::abort();
}
inline void __cdecl SourcePlayerSimulatedToHost(
    const rx::NativeProxyData* input,void*,void* output) noexcept {
    if(!input || !src::TryWritePlayerSimulated(input->value.integer,output,1u))
        std::abort();
}
static_assert(sizeof(rx::NativeProxyData)==24u);
static_assert(!src::CanPublishRetailNestedLeafProxies());
} // namespace
