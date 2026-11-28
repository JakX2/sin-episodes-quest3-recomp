#pragma once
// Phase1742: full 75-byte original 2006 PE32 CWorld NETWORK INIT CONTROL
// FLOW, but ONLY on synthetic host-owned state with explicit IHandleEntity
// and SpatialPartition001 recorder callbacks and external raw x87 timing
// results. No retail engine services, actual game entity pointers, or
// native networkable factory callbacks are published or executed.
// This composes source-authenticated phases 1736–1741, but DOES NOT
// pretend their injected callbacks are engine interface implementations.
#include <array>
#include <cstddef>
#include <cstdint>
#include "sin_compat/original_client_world_network_property_loop_phase1739.hpp"
#include "sin_compat/original_client_entity_entrypoints_phase1741.hpp"

namespace sin_compat::original_client_world_network_trace_phase1742 {
namespace net=sin_compat::original_client_world_network_prelude_phase1736;
namespace h=sin_compat::original_client_world_spatial_handle_phase1738;
namespace leaf=sin_compat::original_client_world_virtual44_leaf_phase1737;
namespace prop=sin_compat::original_client_world_network_property_loop_phase1739;
namespace entity=sin_compat::original_client_entity_entrypoints_phase1741;
namespace reg=entity::reg;
namespace v=sin_compat::original_client_world_vec3_setters_phase1733;
inline constexpr std::size_t kOwnerBytes=1200u;
inline constexpr std::uint32_t kSourceNetworkVA=0x240C8FE0u;
inline constexpr std::size_t kSourceNetworkBytes=75u;
inline constexpr std::uint32_t kSourceWorldEntityGetterVA=0x24054EC0u;
inline constexpr std::uint32_t kSourceOriginalEntityRegistryGlobalVA=0x242FA738u;
inline constexpr std::uint32_t kSourceNativeSpatialGlobalVA=0x2433F6B8u;
inline constexpr std::uint32_t kSourceOriginalClockVA=0x240C88E0u;
inline constexpr std::size_t kSourceNetworkIndexField=0x50u;
inline constexpr std::uint32_t kWorldSecondaryVtableVA=0x242962C4u;
using HostEventRecorder=entity::HostEventRecorder;
using HostSpatialRecorder=h::HostCreateRecord;
enum class Stage:std::uint8_t { NotStarted, CompleteInertTrace, FailedAfterEntityInsert, FailedAfterSpatialCreate, FailedAfterVirtualLeaf };
struct HostOwnedTrace final { Stage stage=Stage::NotStarted; std::uint32_t sourceEntryHandle=reg::kInvalidHandle; };
enum class Status:std::uint8_t {
    CompletedInertSourceNetworkTrace,
    RefusedNull,RefusedShort,RefusedUntrustedOwner,
    RefusedNetworkIndex,RefusedForcedSerial,
    RefusedWrongWorldVtable,RefusedNoHostEngineWitness,
    RefusedRegistryUninitialized,RefusedUnexpectedSourcePrerequisite,
    RefusedAlreadyAttempted,FailedEntityInsertion,
    FailedSpatialRegistrationAfterEntityInsert,
    FailedVirtualLeafAfterSpatialRegistration,
    FailedPropertyWalkerAfterVirtualLeaf
};
struct Result final {
    Status status;
    std::uint32_t sourceEntityHandle;
    std::uint16_t observedSourceSpatialHandle;
    std::uint32_t sourceBlockedRealClockVA;
};
inline Result RunInertWholeOriginalWorldNetworkTrace(
    std::uint8_t* owner,std::size_t ownerBytes,
    net::HostOwnedWorldSingleton& singleton,
    const prop::vec::HostOwnedSidecar& sourceEntries,
    std::uint32_t syntheticOwnerToken,
    std::uint32_t syntheticSidecarToken,
    reg::HostOwnedRegistry& entityRegistry,
    h::HostOwnedLifecycle& spatial,
    prop::HostOwnedLoopPhase& propertyLoop,
    HostOwnedTrace& trace,
    std::size_t sourceNetworkIndex,std::int32_t sourceForcedSerial,
    HostEventRecorder entityEvent,
    HostSpatialRecorder spatialCreate,
    const std::array<std::uint32_t,2>& explicitClockBits,
    void* hostContext=nullptr) noexcept {
    const auto refuse=[](Status status) noexcept {
        return Result{status,reg::kInvalidHandle,h::kInvalidHandle,0u};
    };
    if(owner==nullptr)return refuse(Status::RefusedNull);
    if(ownerBytes<kOwnerBytes)return refuse(Status::RefusedShort);
    if(!prop::vec::SafeSyntheticToken(syntheticOwnerToken)||
       !prop::vec::SafeSyntheticToken(syntheticSidecarToken))
        return refuse(Status::RefusedUntrustedOwner);
    if(trace.stage!=Stage::NotStarted)return refuse(Status::RefusedAlreadyAttempted);
    if(sourceNetworkIndex>=reg::kNetworkableSlots)return refuse(Status::RefusedNetworkIndex);
    if(sourceForcedSerial< -1 || sourceForcedSerial>static_cast<std::int32_t>(reg::kSerialMask))
        return refuse(Status::RefusedForcedSerial);
    if(v::Load32LE(owner)!=net::kBootstrapWorldVTables[0] ||
       v::Load32LE(owner+4u)!=kWorldSecondaryVtableVA)
        return refuse(Status::RefusedWrongWorldVtable);
    if(entityEvent==nullptr||spatialCreate==nullptr)
        return refuse(Status::RefusedNoHostEngineWitness);
    if(!entityRegistry.initialized)return refuse(Status::RefusedRegistryUninitialized);
    if(singleton.stage!=net::Stage::PreludeApplied ||
       singleton.syntheticOwnerToken!=syntheticOwnerToken ||
       v::Load32LE(owner+kSourceNetworkIndexField)!=0xFFFFFFFFu ||
       spatial.phase!=h::Phase::NeverRequested || propertyLoop.mirrored ||
       trace.sourceEntryHandle!=reg::kInvalidHandle ||
       v::Load32LE(owner+h::kInterpolatorOffset+4u)!=syntheticOwnerToken ||
       h::Load16LE(owner+h::kInterpolatorOffset+h::kInterpolatorSpatialHandleOffset)!=h::kInvalidHandle ||
       owner[0x24u]!=0u ||
       entityRegistry.slots[sourceNetworkIndex].entityToken!=0u)
        return refuse(Status::RefusedUnexpectedSourcePrerequisite);
    // 0x240C8FEC: call [(this+4)->vtable[0]]: source 4B getter
    // 0x24054EC0 returns this+4-4 = owner (opaque token here).
    // 0x240C8FF6: global manager -> 32B AddNetworkable wrapper.
    const auto inserted=entity::AddNetworkableSourceEntry(
        entityRegistry,sourceNetworkIndex,syntheticOwnerToken,
        sourceForcedSerial,entityEvent,hostContext);
    if(inserted.status!=entity::Status::AddedNetworkableInert)
        return refuse(Status::FailedEntityInsertion);
    trace.sourceEntryHandle=inserted.affectedCurrentHandle;
    // 0x240C9007: spatial register interpolator+0x16c, calls original
    // client SpatialPartition001 virtual +4. Host records 16-bit return.
    const auto spatialResult=h::RecordSourceCreateHandle(
        owner,ownerBytes,syntheticOwnerToken,spatial,spatialCreate,hostContext);
    if(spatialResult.status!=h::Status::CreatedInertHandle &&
       spatialResult.status!=h::Status::RecordedInvalidHandle) {
        trace.stage=Stage::FailedAfterEntityInsert; // NO fake rollback
        return {Status::FailedSpatialRegistrationAfterEntityInsert,
                trace.sourceEntryHandle,h::kInvalidHandle,0u};
    }
    // 0x240C9012: vtable+0x44 -> 21B one-time owner+0x10 leaf.
    const auto leafResult=leaf::CallInertSourceVirtual44Leaf(
        owner,ownerBytes,syntheticOwnerToken);
    if(leafResult.status!=leaf::Status::FirstCallInitialized &&
       leafResult.status!=leaf::Status::AlreadyInitializedUnchanged) {
        trace.stage=Stage::FailedAfterSpatialCreate;
        return {Status::FailedVirtualLeafAfterSpatialRegistration,
                trace.sourceEntryHandle,spatialResult.observedSourceHandle,0u};
    }
    // 0x240C901C: 106B 2-record interpolation walker; 362B
    // 0x240C88E0 computes x87 times using engine vtables and gpGlobals.
    // Source float bits supplied explicitly, never guessed.
    const auto loop=prop::MirrorZeroedSourceNetworkPropertyLoop(
        owner,ownerBytes,sourceEntries,singleton,syntheticOwnerToken,
        syntheticSidecarToken,propertyLoop,explicitClockBits);
    if(loop.status!=prop::Status::HostTimingSuppliedSourceWritesApplied) {
        trace.stage=Stage::FailedAfterVirtualLeaf;
        return {Status::FailedPropertyWalkerAfterVirtualLeaf,
                trace.sourceEntryHandle,spatialResult.observedSourceHandle,
                kSourceOriginalClockVA};
    }
    // Original network initializer does this only AFTER completing all
    // engine-backed calls, at 0x240C9021: MOV [owner+0x50],EDI, AL=1.
    v::Store32LE(owner+kSourceNetworkIndexField,
                 static_cast<std::uint32_t>(sourceNetworkIndex));
    trace.stage=Stage::CompleteInertTrace;
    return {Status::CompletedInertSourceNetworkTrace,
            trace.sourceEntryHandle,spatialResult.observedSourceHandle,
            kSourceOriginalClockVA};
}
inline constexpr bool CanPublishRetailNetworkable() noexcept{return false;}
static_assert(kSourceNetworkBytes==75u);
static_assert(!CanPublishRetailNetworkable());
}
