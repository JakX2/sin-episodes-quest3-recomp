#pragma once
// Phase1766: original 141-byte CDECL simulation-time receive behavior,
// but strictly on an already authenticated synthetic 1200-byte owner.
// Engine gpGlobals is replaced by the earlier host-only Phase1760 clock.
#include "sin_compat/original_client_baseentity_simtime_phase1766.hpp"
#include "native_original_client_baseentity_default_int_phase1765.h"
#include "native_original_client_nested_leaf_proxies_phase1760.h"
#include "native_original_client_world_recvprops_phase1756.h"
#include <cstddef>
#include <cstdint>
#include <cstdlib>

namespace sin_independent::native_original_client_baseentity_simtime_phase1766 {
namespace src=sin_compat::original_client_baseentity_simtime_phase1766;
namespace before=sin_independent::native_original_client_baseentity_default_int_phase1765;
namespace rx=sin_independent::native_original_client_world_recvprops_phase1756;
namespace clock=sin_independent::native_original_client_nested_leaf_proxies_phase1760;
inline bool Trusted(const rx::NativeProxyData* data,
                    void* entity,void* output) noexcept {
    return before::session.active &&
           data && data->prop &&
           data->prop->type==rx::RecvType::Int &&
           data->prop->fieldOffset==static_cast<std::int32_t>(
                                          src::kSimulationTimeOffset) &&
           entity==before::session.owner &&
           before::session.ownerBytes==src::kBaseEntityBytes &&
           output==before::session.owner+src::kSimulationTimeOffset;
}
inline void __cdecl SourceSimulationTimeToHost(
    const rx::NativeProxyData* data,void* entity,void* output) noexcept {
    if(!Trusted(data,entity,output) ||
       !src::TryWriteSimulationTime(
          clock::ReceivedInt(data),
          clock::hostClock.tickCount,clock::hostClock.interval,
          entity,before::session.ownerBytes))
        std::abort();
}
static_assert(sizeof(rx::NativeProxyData)==24u);
static_assert(!src::CanPublishRetailSimulationTimeProxy());
}
