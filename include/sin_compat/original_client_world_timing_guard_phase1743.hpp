#pragma once
// Phase1743: source-authenticated fast-return paths of 362-byte
// CWorld network interpolation time function 0x240C88E0. The original
// 29-byte multiplier helper 0x240969E0 returns true only for exactly
// one max client AND a nonzero process-global DWORD at +0x2C.
// This models ONLY the FILD(1/2)*gpGlobals.interval_per_tick returns;
// it does not guess the x87 0.5+cache/interval timing roundtrip,
// engine vtable +0x1A0, client-state vtable +0x134, or helper 0x240C8810.
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "sin_compat/original_client_world_network_trace_phase1742.hpp"

namespace sin_compat::original_client_world_timing_guard_phase1743 {
namespace trace=sin_compat::original_client_world_network_trace_phase1742;
namespace v=sin_compat::original_client_world_vec3_setters_phase1733;
inline constexpr std::uint32_t kMultiplierHelperVA=0x240969E0u;
inline constexpr std::size_t kMultiplierHelperBytes=29u;
inline constexpr std::uint32_t kSourceTimeFunctionVA=0x240C88E0u;
inline constexpr std::size_t kSourceTimeFunctionBytes=362u;
inline constexpr std::uint32_t kSourceSlowClockHelperVA=0x240C8810u;
inline constexpr std::size_t kSourceSlowClockHelperBytes=199u;
inline constexpr std::size_t kOwnerForceClockOffset=0x2E8u;
inline constexpr std::size_t kWorldFlag0Offset=0x470u;
inline constexpr std::size_t kWorldFlag1Offset=0x471u;
inline constexpr std::uint32_t kOriginalVtableDispatchByte=0x1A0u;
inline constexpr std::uint32_t kOriginalClientStateVtableByte=0x134u;
inline constexpr std::size_t kOwnerMinBytes=1200u;
inline constexpr std::uint32_t kExpectedPrimaryWorldVtableVA=0x2429632Cu;
enum class ObservedBool:std::uint8_t { NotObserved, False, True };
struct ObservedGlobals final {
    // Exact Source CGlobalVarsBase +0x14 and +0x1C source offsets.
    std::int32_t maxClients=0;
    std::uint32_t tickIntervalFloatBits=0u;
    // The original helper reads process-global [0x2432BAF0]+0x2C
    // ONLY when maxClients==1; this is a source observed DWORD.
    std::uint32_t originalClientLocalControlWord=0u;
};
struct EngineWitnesses final {
    // Relevant ONLY if the owner+0x2E8 early return does not apply.
    ObservedBool sourceWorldVirtual1A0=ObservedBool::NotObserved;
    ObservedBool sourceClientStateVirtual134=ObservedBool::NotObserved;
};
enum class Status:std::uint8_t {
    ComputedSourceTickInterval,
    RefusedNull,RefusedTruncatedOwner,RefusedUnsafeOwnerToken,
    RefusedUnknownWorldVtable,RefusedBadGlobalsInterval,
    BlockedWorldVirtual1A0Unobserved,
    BlockedClientStateVirtual134Unobserved,
    BlockedNativeCacheClockAndHelper
};
struct Result final {
    Status status;
    std::uint32_t rawFloatBits=0u;
    std::uint32_t nativeTickMultiplier=0u;
    std::uint32_t nextBlockedNativeVA=0u;
};
inline bool ValidPositiveInterval(std::uint32_t bits) noexcept {
    // Fail-closed: the source x87 method accepts NaN and malformed time,
    // but no valid timestamp should be fabricated from those inputs.
    float interval=0.0f;
    std::memcpy(&interval,&bits,sizeof(interval));
    return std::isfinite(interval) && interval>0.0f;
}
inline Result ComputeSourceGuardedNetworkTime(
    const std::uint8_t* owner,std::size_t ownerBytes,
    std::uint32_t syntheticOwnerToken,
    std::uint32_t sourceRecordPropertyMask,
    const ObservedGlobals& globals,
    const EngineWitnesses& witnesses={}) noexcept {
    const auto refuse=[](Status status,std::uint32_t next=0u) noexcept {
        return Result{status,0u,0u,next};
    };
    if(owner==nullptr)return refuse(Status::RefusedNull);
    if(ownerBytes<kOwnerMinBytes)return refuse(Status::RefusedTruncatedOwner);
    if(!trace::prop::vec::SafeSyntheticToken(syntheticOwnerToken))
        return refuse(Status::RefusedUnsafeOwnerToken);
    if(v::Load32LE(owner)!=kExpectedPrimaryWorldVtableVA)
        return refuse(Status::RefusedUnknownWorldVtable);
    if(!ValidPositiveInterval(globals.tickIntervalFloatBits))
        return refuse(Status::RefusedBadGlobalsInterval);
    // Original 0x240969E0: return (maxClients==1 && [local+0x2C]!=0).
    const std::uint32_t originalIntegerMultiplier=
        globals.maxClients==1 && globals.originalClientLocalControlWord!=0u ? 2u:1u;
    bool early=owner[kOwnerForceClockOffset]!=0u;
    if(!early) {
        if(witnesses.sourceWorldVirtual1A0==ObservedBool::NotObserved)
            return refuse(Status::BlockedWorldVirtual1A0Unobserved,
                          kOriginalVtableDispatchByte);
        early=witnesses.sourceWorldVirtual1A0==ObservedBool::True;
    }
    if(!early) {
        // If maxClients >1 the source skips client-state+0x134 and
        // immediately enters 0x240C89FB's cached-clock calculation.
        if(globals.maxClients>1)
            return refuse(Status::BlockedNativeCacheClockAndHelper,
                          kSourceSlowClockHelperVA);
        if(witnesses.sourceClientStateVirtual134==ObservedBool::NotObserved)
            return refuse(Status::BlockedClientStateVirtual134Unobserved,
                          kOriginalClientStateVtableByte);
        if(witnesses.sourceClientStateVirtual134==ObservedBool::True)
            return refuse(Status::BlockedNativeCacheClockAndHelper,
                          kSourceSlowClockHelperVA);
        const bool f0=owner[kWorldFlag0Offset]!=0u;
        const bool f1=owner[kWorldFlag1Offset]!=0u;
        early=(f0 && f1) ||
            (((sourceRecordPropertyMask&1u)!=0u)&&f1) ||
            (((sourceRecordPropertyMask&2u)!=0u)&&f0);
    }
    if(!early)return refuse(Status::BlockedNativeCacheClockAndHelper,
                            kSourceSlowClockHelperVA);
    float interval=0.0f;
    std::memcpy(&interval,&globals.tickIntervalFloatBits,sizeof(interval));
    // For multiplier 1/2, FILD exact-integer and x87 FMUL by the source
    // float32 interval round to the same float32 bits as this scale. The
    // caller 0x240C8EDB performs FSTP m32. No slow x87 rounding invented.
    const float value=interval*static_cast<float>(originalIntegerMultiplier);
    if(!std::isfinite(value)||value<=0.0f)
        return refuse(Status::RefusedBadGlobalsInterval);
    std::uint32_t out=0u;
    std::memcpy(&out,&value,sizeof(out));
    return {Status::ComputedSourceTickInterval,out,originalIntegerMultiplier,0u};
}
inline constexpr bool CanPublishRetailInterpolatedTime() noexcept {return false;}
static_assert(kSourceTimeFunctionBytes==362u);
static_assert(kMultiplierHelperBytes==29u);
static_assert(!CanPublishRetailInterpolatedTime());
}
