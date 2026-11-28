#pragma once
// Phase1743: compose the source-authenticated fast-return 362B clock with
// Phase1742's inert 75B CWorld network-init trace. Original +0x2E8 must
// be a CALLER-SUPPLIED observed world flag. No fake timing words required,
// but real entity/spatial engine callbacks are still host witnesses.
#include "sin_compat/original_client_world_timing_guard_phase1743.hpp"

namespace sin_compat::original_client_world_timed_network_trace_phase1743 {
namespace clock=sin_compat::original_client_world_timing_guard_phase1743;
namespace trace=clock::trace;
struct Result final {
    clock::Status clockStatus;
    trace::Result networkResult;
    std::array<std::uint32_t,2> computedTimestampBits{};
};
inline Result RunNetworkTraceWithSourceGuardedClock(
    std::uint8_t* owner,std::size_t ownerBytes,
    trace::net::HostOwnedWorldSingleton& singleton,
    const trace::prop::vec::HostOwnedSidecar& entries,
    std::uint32_t ownerToken,std::uint32_t sidecarToken,
    trace::reg::HostOwnedRegistry& entityRegistry,
    trace::h::HostOwnedLifecycle& spatial,
    trace::prop::HostOwnedLoopPhase& propertyLoop,
    trace::HostOwnedTrace& sourceTrace,
    std::size_t networkIndex,std::int32_t forcedSerial,
    trace::HostEventRecorder entityEvent,
    trace::HostSpatialRecorder spatialCreate,
    const clock::ObservedGlobals& globals,
    const clock::EngineWitnesses& witnesses={},
    void* hostContext=nullptr) noexcept {
    const auto clockA=clock::ComputeSourceGuardedNetworkTime(
        owner,ownerBytes,ownerToken,2u,globals,witnesses);
    if(clockA.status!=clock::Status::ComputedSourceTickInterval)
        return {clockA.status,{trace::Status::RefusedUnexpectedSourcePrerequisite,
                trace::reg::kInvalidHandle,trace::h::kInvalidHandle,0u},{}};
    const auto clockB=clock::ComputeSourceGuardedNetworkTime(
        owner,ownerBytes,ownerToken,2u,globals,witnesses);
    if(clockB.status!=clock::Status::ComputedSourceTickInterval)
        return {clockB.status,{trace::Status::RefusedUnexpectedSourcePrerequisite,
                trace::reg::kInvalidHandle,trace::h::kInvalidHandle,0u},{}};
    const std::array<std::uint32_t,2> bits{{clockA.rawFloatBits,clockB.rawFloatBits}};
    const auto result=trace::RunInertWholeOriginalWorldNetworkTrace(
        owner,ownerBytes,singleton,entries,ownerToken,sidecarToken,
        entityRegistry,spatial,propertyLoop,sourceTrace,networkIndex,
        forcedSerial,entityEvent,spatialCreate,bits,hostContext);
    return {clock::Status::ComputedSourceTickInterval,result,bits};
}
inline constexpr bool CanPublishRetailTimedWorld() noexcept {return false;}
static_assert(!CanPublishRetailTimedWorld());
}
