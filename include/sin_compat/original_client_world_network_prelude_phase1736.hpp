#pragma once
// Phase1736: source-authenticated CWorld singleton bootstrap and creator
// network prelude for the unchanged 2006 PE32 client.dll.
// This models ONLY the 4 PE32 vtable-label writes after the guarded
// constructor, original singleton binding, and the 3 native DWORD resets
// performed before world-specific network initialization delegates to the
// original 75-byte shared initializer 0x240C8FE0. Nothing calls a native
// vtable, original allocator, engine method or game callback. All original
// 32-bit addresses are INERT labels in host-owned memory.
#include <array>
#include <cstddef>
#include <cstdint>
#include "sin_compat/original_client_world_finalizer_tail_phase1735.hpp"

namespace sin_compat::original_client_world_network_prelude_phase1736 {
namespace tail=sin_compat::original_client_world_finalizer_tail_phase1735;
namespace v=sin_compat::original_client_world_vec3_setters_phase1733;
namespace vec=sin_compat::original_client_world_two_vector_entries_phase1731;
inline constexpr std::size_t kOwnerBytes=1200u;
inline constexpr std::uint32_t kBootstrapVA=0x240FCDD0u;
inline constexpr std::uint32_t kConstructorVA=0x240CCE30u;
inline constexpr std::uint32_t kCreatorVA=0x240FC920u;
inline constexpr std::uint32_t kSingletonGlobalVA=0x2433F3F4u;
inline constexpr std::uint32_t kWorldInitWrapperVA=0x240FCB10u;
inline constexpr std::uint32_t kFirstResetHelperVA=0x24085750u;
inline constexpr std::uint32_t kSecondResetHelperVA=0x24129480u;
inline constexpr std::uint32_t kFirstGlobalVA=0x2432B254u;
inline constexpr std::uint32_t kSecondGlobalVA=0x2436115Cu;
inline constexpr std::uint32_t kSharedNetworkInitializerVA=0x240C8FE0u;
inline constexpr std::size_t kWorldNetworkInitFieldOffset=0x480u;
inline constexpr std::size_t kCreatorSubobjectReturnOffset=8u;
inline constexpr std::array<std::uint32_t,4> kBootstrapWorldVTables{{
    0x2429632Cu,0x242962C4u,0x2429628Cu,0x24296274u
}};

enum class Stage:std::uint8_t { Unbound, WorldTagged, PreludeApplied };
struct HostOwnedWorldSingleton final {
    Stage stage=Stage::Unbound;
    std::uint32_t syntheticOwnerToken=0u;
};
struct HostOwnedStaticResetFields final {
    std::uint32_t first=0u;
    std::uint32_t second=0u;
};
enum class Status:std::uint8_t {
    BoundInertWorldVtables,
    PreludeAppliedAndRequiresOriginalSharedNetworkInitializer,
    RefusedNull,
    RefusedShort,
    RefusedUnsafeOwnerToken,
    RefusedUnprovenConstructorTrace,
    RefusedUnboundSingleton,
    RefusedWrongSingletonToken,
    RefusedUnexpectedWorldVtable,
    RefusedStageAlreadyAdvanced
};
struct Result final {
    Status status;
    std::uint32_t blockedOriginalNetworkVA;
    std::size_t blockedNetworkableReturnOffset;
};
inline Result Refuse(Status status) noexcept {return {status,0u,0u};}
inline Result TagSourceWorldAfterCompletedConstructor(
    std::uint8_t* owner,std::size_t bytes,
    HostOwnedWorldSingleton& singleton,std::uint32_t syntheticOwnerToken) noexcept {
    if(owner==nullptr)return Refuse(Status::RefusedNull);
    if(bytes<kOwnerBytes)return Refuse(Status::RefusedShort);
    if(!vec::SafeSyntheticToken(syntheticOwnerToken))
        return Refuse(Status::RefusedUnsafeOwnerToken);
    if(singleton.stage!=Stage::Unbound)
        return Refuse(Status::RefusedStageAlreadyAdvanced);
    // These are a minimal original-constructor-completion WITNESS,
    // not a general certification that an object is engine compatible.
    if(v::Load32LE(owner+0u)!=0x242895ECu ||
       v::Load32LE(owner+4u)!=0x24289584u ||
       v::Load32LE(owner+8u)!=0x24289550u ||
       v::Load32LE(owner+12u)!=0x24289538u ||
       (owner[0x142u]&4u)==0u || owner[0x119u]!=1u ||
       v::Load32LE(owner+0x50u)!=0xFFFFFFFFu ||
       v::Load32LE(owner+0x1Cu)!=2u)
        return Refuse(Status::RefusedUnprovenConstructorTrace);
    for(std::size_t i=0u;i<4u;++i)
        v::Store32LE(owner+4u*i,kBootstrapWorldVTables[i]);
    singleton.syntheticOwnerToken=syntheticOwnerToken;
    singleton.stage=Stage::WorldTagged;
    return {Status::BoundInertWorldVtables,0u,0u};
}
inline Result RunInertWorldCreatorNetworkPrelude(
    std::uint8_t* owner,std::size_t bytes,
    HostOwnedWorldSingleton& singleton,std::uint32_t syntheticOwnerToken,
    HostOwnedStaticResetFields& fields) noexcept {
    if(owner==nullptr)return Refuse(Status::RefusedNull);
    if(bytes<kOwnerBytes)return Refuse(Status::RefusedShort);
    if(!vec::SafeSyntheticToken(syntheticOwnerToken))
        return Refuse(Status::RefusedUnsafeOwnerToken);
    if(singleton.stage==Stage::Unbound)
        return Refuse(Status::RefusedUnboundSingleton);
    if(singleton.syntheticOwnerToken!=syntheticOwnerToken)
        return Refuse(Status::RefusedWrongSingletonToken);
    if(singleton.stage!=Stage::WorldTagged)
        return Refuse(Status::RefusedStageAlreadyAdvanced);
    for(std::size_t i=0u;i<4u;++i)
        if(v::Load32LE(owner+4u*i)!=kBootstrapWorldVTables[i])
            return Refuse(Status::RefusedUnexpectedWorldVtable);
    // Original 44B wrapper starts by clearing owner+0x480, then CALLs
    // two independent original 11B global-zero functions. Do not copy
    // native process-global addresses into this host process.
    v::Store32LE(owner+kWorldNetworkInitFieldOffset,0u);
    fields.first=0u;
    fields.second=0u;
    singleton.stage=Stage::PreludeApplied;
    // The source creator invokes the original 75B shared initializer
    // before returning owner+8. Therefore +8 is metadata ONLY: NO
    // subobject pointer may be returned until real native init works.
    return {Status::PreludeAppliedAndRequiresOriginalSharedNetworkInitializer,
            kSharedNetworkInitializerVA,kCreatorSubobjectReturnOffset};
}
inline constexpr bool CanPublishRetailWorldNetworkable() noexcept {return false;}
static_assert(kWorldNetworkInitFieldOffset+4u<=kOwnerBytes);
static_assert(kBootstrapWorldVTables[0]+0x94u==0x242963C0u);
static_assert(!CanPublishRetailWorldNetworkable());
} // namespace sin_compat::original_client_world_network_prelude_phase1736
