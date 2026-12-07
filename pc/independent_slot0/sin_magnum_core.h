#pragma once
// Shared, independently authored gameplay rules. All objects/state are
// caller-owned and pinned for synchronous game-thread callbacks.
#include "server_fixed_difficulty_service.h"
#include "sin_magnum_primary.h"

namespace sin_port::magnum_core {
namespace abi=sin_port::fixed_service;
struct AmmoAccess {abi::MapEntityRef owner{};std::uint32_t operation=0xffffffffu;};
struct Runtime {
    bool& output_active;
    AmmoAccess& ammo_access;
    bool& ammo_active;
    const void*& impact_target;
};
// identity is an opaque lifetime token only, never dereferenced.
// uncertain points at the live weapon's caller-owned uncertainty flag.
struct WeaponAccess {
    const void* identity=nullptr;
    bool* uncertain=nullptr;
    bool resync=false;
};
int SIN_FIXED_CALL common_health_stage(const abi::CommonDamageInput*,abi::CommonDamageOutput*) noexcept;
int combat_ammo(Runtime,bool active_level,abi::MapEntityRef,const abi::AmmoRequest*,
    const abi::AmmoHost*,void*,abi::AmmoReport*) noexcept;
int magnum_primary(Runtime,WeaponAccess,abi::MapEntityRef,const PrimaryObservation*,
    const PrimaryHost*,void*,PrimaryReport*) noexcept;
int magnum_secondary(Runtime,WeaponAccess,abi::MapEntityRef,const abi::MagnumSecondaryObservation*,
    const abi::MagnumSecondaryHost*,void*,abi::MagnumSecondaryReport*) noexcept;
}
