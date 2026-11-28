#pragma once
// Phase1738: original SiN 2006 PE32 CWorld interpolation-entity spatial
// handle create/destroy lifecycle as host-owned, SOURCE-ORDERED interface
// REQUESTS ONLY. Original client 0x24119570 (32 bytes) calls
// vtable[0] of the interpolation subobject at CWorld+0x16C, whose 4-byte
// source getter 0x241194F0 returns [subobject+4] (the owner); it passes
// that opaque owner to the client's SpatialPartition001 interface virtual
// byte +0x04 and saves the low 16-bit return at subobject+0x26.
// Original 0x24119590 (33 bytes) checks for FFFF, calls spatial virtual
// byte +0x08 with the 16-bit handle if valid, then saves FFFF.
// The older Source SDK confirms the public interface name, 16-bit handle
// and FFFF invalid sentinel; native virtual slot numbering is taken
// specifically from the 2006 PE32 disassembly, not assumed from the SDK.
// These hooks are synthetic host-only event recorders; they must never
// be used as live original engine callbacks or native retail pointers.
#include <cstddef>
#include <cstdint>
#include "sin_compat/original_client_world_network_prelude_phase1736.hpp"

namespace sin_compat::original_client_world_spatial_handle_phase1738 {
namespace net=sin_compat::original_client_world_network_prelude_phase1736;
namespace v=sin_compat::original_client_world_vec3_setters_phase1733;
namespace vec=sin_compat::original_client_world_two_vector_entries_phase1731;
inline constexpr std::size_t kOwnerBytes=1200u;
inline constexpr std::size_t kInterpolatorOffset=0x16Cu;
inline constexpr std::size_t kInterpolatorOwnerField=0x04u;
inline constexpr std::size_t kInterpolatorSpatialHandleOffset=0x26u;
inline constexpr std::uint32_t kInterpolatorNativeVtableVA=0x24288E3Cu;
inline constexpr std::uint32_t kSourceGetterVA=0x241194F0u;
inline constexpr std::uint32_t kSourceCreateHandleVA=0x24119570u;
inline constexpr std::uint32_t kSourceDestroyHandleVA=0x24119590u;
inline constexpr std::uint32_t kSpatialPartitionGlobalVA=0x2433F6B8u;
inline constexpr std::uint32_t kSourceCreateVtableByte=4u;
inline constexpr std::uint32_t kSourceDestroyVtableByte=8u;
inline constexpr std::uint16_t kInvalidHandle=0xFFFFu;
using HostCreateRecord=bool(*)(std::uint32_t opaqueEntityToken,
                                std::uint16_t* outHandle,
                                void* user) noexcept;
using HostDestroyRecord=bool(*)(std::uint16_t handle,
                                 void* user) noexcept;
enum class Phase:std::uint8_t { NeverRequested, ValidHandleRecorded, InvalidHandleRecorded, DestroyRecorded };
struct HostOwnedLifecycle final { Phase phase=Phase::NeverRequested; };
enum class Status:std::uint8_t {
    CreatedInertHandle, RecordedInvalidHandle, DestroyedInertHandle,
    SourceInvalidHandleSkippedDestroy,
    RefusedNull, RefusedShort, RefusedUnsafeOwnerToken,
    RefusedWrongSubobjectIdentity, RefusedWrongOwnerToken,
    RefusedAlreadyRequested, RefusedUntrackedHandle,
    RefusedHostCallbackUnavailable, RefusedHostCallbackFailed
};
struct Result final { Status status; std::uint16_t observedSourceHandle; };
inline std::uint16_t Load16LE(const std::uint8_t* addr) noexcept {
    return static_cast<std::uint16_t>(std::uint16_t(addr[0]) |
                                      (std::uint16_t(addr[1]) << 8u));
}
inline void Store16LE(std::uint8_t* addr,std::uint16_t value) noexcept {
    addr[0]=static_cast<std::uint8_t>(value&0xFFu);
    addr[1]=static_cast<std::uint8_t>(value>>8u);
}
inline Status PreflightOwner(std::uint8_t* owner,std::size_t bytes,
                            std::uint32_t syntheticOwnerToken) noexcept {
    if(owner==nullptr)return Status::RefusedNull;
    if(bytes<kOwnerBytes)return Status::RefusedShort;
    if(!vec::SafeSyntheticToken(syntheticOwnerToken))
        return Status::RefusedUnsafeOwnerToken;
    const auto* const sub=owner+kInterpolatorOffset;
    if(v::Load32LE(sub)!=kInterpolatorNativeVtableVA)
        return Status::RefusedWrongSubobjectIdentity;
    if(v::Load32LE(sub+kInterpolatorOwnerField)!=syntheticOwnerToken)
        return Status::RefusedWrongOwnerToken;
    return Status::CreatedInertHandle;
}
inline Result RecordSourceCreateHandle(
    std::uint8_t* owner,std::size_t bytes,
    std::uint32_t syntheticOwnerToken,
    HostOwnedLifecycle& lifecycle,
    HostCreateRecord record,void* user=nullptr) noexcept {
    const auto state=PreflightOwner(owner,bytes,syntheticOwnerToken);
    if(state!=Status::CreatedInertHandle)return {state,kInvalidHandle};
    if(lifecycle.phase!=Phase::NeverRequested)
        return {Status::RefusedAlreadyRequested,kInvalidHandle};
    auto* const handle=owner+kInterpolatorOffset+kInterpolatorSpatialHandleOffset;
    if(Load16LE(handle)!=kInvalidHandle)
        return {Status::RefusedUntrackedHandle,Load16LE(handle)};
    if(record==nullptr)return {Status::RefusedHostCallbackUnavailable,kInvalidHandle};
    // The original getter returns subobject[+4], an owner token, NOT
    // subobject+0x16C or a native pointer. Callback records a 16-bit
    // result but does not touch the object, permitting safe rollback.
    std::uint16_t returned=kInvalidHandle;
    if(!record(syntheticOwnerToken,&returned,user))
        return {Status::RefusedHostCallbackFailed,kInvalidHandle};
    Store16LE(handle,returned);
    lifecycle.phase=returned==kInvalidHandle ?
        Phase::InvalidHandleRecorded:Phase::ValidHandleRecorded;
    return {returned==kInvalidHandle ? Status::RecordedInvalidHandle:
            Status::CreatedInertHandle,returned};
}
inline Result RecordSourceDestroyHandle(
    std::uint8_t* owner,std::size_t bytes,
    std::uint32_t syntheticOwnerToken,
    HostOwnedLifecycle& lifecycle,
    HostDestroyRecord record,void* user=nullptr) noexcept {
    const auto state=PreflightOwner(owner,bytes,syntheticOwnerToken);
    if(state!=Status::CreatedInertHandle)return {state,kInvalidHandle};
    auto* const handle=owner+kInterpolatorOffset+kInterpolatorSpatialHandleOffset;
    const auto current=Load16LE(handle);
    if(current==kInvalidHandle) {
        // Source early-return: never calls SpatialPartition001.
        if(lifecycle.phase==Phase::ValidHandleRecorded)
            return {Status::RefusedUntrackedHandle,kInvalidHandle};
        return {Status::SourceInvalidHandleSkippedDestroy,kInvalidHandle};
    }
    if(lifecycle.phase!=Phase::ValidHandleRecorded)
        return {Status::RefusedUntrackedHandle,current};
    if(record==nullptr)return {Status::RefusedHostCallbackUnavailable,current};
    if(!record(current,user))return {Status::RefusedHostCallbackFailed,current};
    Store16LE(handle,kInvalidHandle);
    lifecycle.phase=Phase::DestroyRecorded;
    return {Status::DestroyedInertHandle,current};
}
inline constexpr bool CanPublishRetailSpatialPartitionHandle() noexcept {return false;}
static_assert(kInterpolatorOffset+kInterpolatorSpatialHandleOffset+2u<=kOwnerBytes);
static_assert(kSourceDestroyVtableByte==2u*kSourceCreateVtableByte);
static_assert(!CanPublishRetailSpatialPartitionHandle());
}
