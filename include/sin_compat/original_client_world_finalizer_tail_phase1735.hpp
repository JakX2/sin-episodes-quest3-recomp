#pragma once
// Phase1735: complete a *guarded inert trace* of the 2006 PE32 CWorld
// constructor's finalizer tail (source 0x240CA0A5..0x240CA0DE) and
// constructor epilogue (0x240CD063..0x240CD06D). The source C++
// CHLClient::Init saves pGlobals at 0x242FA458; its x86
// CGlobalVarsBase::tickcount field is +0x18. The native finalizer then
// calls its original allocator-backed one-argument wrapper 0x2416FD60
// with CWorld+0xA8, which is exactly NULL on this verified startup
// path. Our injected callback RECORDS this call and NEVER invokes
// original x86 allocator/vtables, engine objects or native pointers.
// This models the request/field writes only: no retail DLL CWorld,
// no original engine method execution, no real heap object lifetime.
#include <cstddef>
#include <cstdint>
#include "sin_compat/original_client_world_finalizer_prefix_phase1734.hpp"

namespace sin_compat::original_client_world_finalizer_tail_phase1735 {
namespace vec=sin_compat::original_client_world_two_vector_entries_phase1731;
namespace v=sin_compat::original_client_world_vec3_setters_phase1733;
inline constexpr std::size_t kOwnerBytes=1200u;
inline constexpr std::uint32_t kSourceCHLClientInitVA=0x240FE0E0u;
inline constexpr std::uint32_t kSourceGlobalVarsStoreVA=0x240FE110u;
inline constexpr std::uint32_t kSourceGlobalVarsPointerVA=0x242FA458u;
inline constexpr std::uint32_t kSourceInitialDummyVarsVA=0x242FA464u;
inline constexpr std::uint32_t kSourceTickcountOffset=0x18u;
inline constexpr std::uint32_t kSourceFreeWrapperVA=0x2416FD60u;
inline constexpr std::uint32_t kSourceFreeVtableByteOffset=0x14u;
inline constexpr std::uint32_t kOriginalFinalizerVA=0x240C9F40u;
inline constexpr std::uint32_t kSourceRemainingTailVA=0x240CA0A5u;
inline constexpr std::uint32_t kOriginalFinalizerEndVA=0x240CA0DEu;
inline constexpr std::uint32_t kSourceFinalTailResetVA=0x240C90B0u;
inline constexpr std::uint32_t kSourceConstructorReturnVA=0x240CD063u;
inline constexpr std::uint32_t kSourceConstructorEndVA=0x240CD06Du;
// The sole callback captures a HOST-ONLY event for the original
// 0x2416FD60 one-argument allocator dispatch. It never frees memory
// and does not imply the original IMemAlloc call was executed.
using HostAllocatorCallWitness=void (*)(std::uint32_t sourceArgBits,
                                         void* userdata) noexcept;
enum class Status:std::uint8_t {
    CompletedInertSourceConstructorTrace,
    RefusedNull,
    RefusedShort,
    RefusedInvalidOwnerToken,
    RefusedUnprovenSourcePrefix,
    RefusedNonNullSourceFree,
    RefusedMissingAllocatorWitness,
    RefusedAlreadyApplied
};
struct Result final {
    Status status;
    std::uint32_t syntheticOriginalConstructorReturnToken;
};
inline Result CompleteGuardedInertSourceConstructorTrace(
    std::uint8_t* owner,std::size_t bytes,
    std::uint32_t syntheticOwnerToken,
    std::uint32_t explicitGlobalsTickcountBits,
    HostAllocatorCallWitness sourceAllocatorWitness,
    void* hostContext=nullptr) noexcept {
    const auto refuse=[](Status status) noexcept {
        return Result{status,0u};
    };
    if(owner==nullptr)return refuse(Status::RefusedNull);
    if(bytes<kOwnerBytes)return refuse(Status::RefusedShort);
    if(!vec::SafeSyntheticToken(syntheticOwnerToken))
        return refuse(Status::RefusedInvalidOwnerToken);
    if((owner[0x142u]&4u)!=0u)
        return refuse(Status::RefusedAlreadyApplied);
    // Source 0x240C90B0's last tail-JMP reuses the already source-
    // authenticated no-engine branch: +4 vtable, +0x60==0,
    // +0xB8/+0x136 handles FFFF, so the first virtual returns false.
    if(v::Load32LE(owner+0x00u)!=0x242895ECu ||
       v::Load32LE(owner+0x04u)!=0x24289584u ||
       v::Load32LE(owner+0x08u)!=0x24289550u ||
       v::Load32LE(owner+0x50u)!=0xFFFFFFFFu ||
       v::Load32LE(owner+0x5Cu)!=0xFFFFFFFFu ||
       v::Load32LE(owner+0x60u)!=0u ||
       v::Load32LE(owner+0x7Cu)!=0u ||
       v::Load32LE(owner+0x88u)!=0u ||
       v::Load32LE(owner+0x1D8u)!=0xFFFFFFFFu ||
       owner[0x119u]!=1u ||
       owner[0xB8u]!=0xFFu || owner[0xB9u]!=0xFFu ||
       owner[0x136u]!=0xFFu || owner[0x137u]!=0xFFu ||
       (owner[0x142u]&4u)!=0u)
        return refuse(Status::RefusedUnprovenSourcePrefix);
    const auto sourceOldPointer=v::Load32LE(owner+0xA8u);
    if(sourceOldPointer!=0u)return refuse(Status::RefusedNonNullSourceFree);
    if(sourceAllocatorWitness==nullptr)
        return refuse(Status::RefusedMissingAllocatorWitness);
    // The engine-supplied pGlobals field is read before the allocator
    // wrapper call; tickcount is copied as exactly four source bits.
    v::Store32LE(owner+0x88u,explicitGlobalsTickcountBits);
    sourceAllocatorWitness(sourceOldPointer,hostContext); // intent ONLY
    owner[0x142u]=static_cast<std::uint8_t>(owner[0x142u]|4u);
    v::Store32LE(owner+0xA8u,0u);
    // Original 414B finalizer tail-jumps 0x240C90B0. The previously
    // proven FFFF/zero owner state makes this a no-engine return path.
    // The 10-byte original constructor epilogue MOV EAX,ESI returns
    // its original owner pointer. We return only an opaque TEST token.
    return {Status::CompletedInertSourceConstructorTrace,
            syntheticOwnerToken};
}
inline constexpr bool CanPublishRetailCWorld() noexcept{return false;}
static_assert(kSourceRemainingTailVA==kOriginalFinalizerVA+357u);
static_assert(kOriginalFinalizerEndVA==kOriginalFinalizerVA+414u);
static_assert(kSourceConstructorReturnVA+10u==kSourceConstructorEndVA);
static_assert(!CanPublishRetailCWorld());
} // namespace sin_compat::original_client_world_finalizer_tail_phase1735
