#pragma once
#include "server_fixed_difficulty_service.h"

namespace sin_port::magnum_core {
namespace abi=sin_port::fixed_service;
// Independently authored typed port contract, not original PE32 or SDK ABI.
// Host resolves/converts a live player before submitting owner_present=1.
// All callbacks run synchronously, with stable owner/weapon lifetime.
inline constexpr char primary_export_name[]="SiN_GetMagnumPrimaryApi";
inline constexpr std::uint32_t primary_version=1;
enum PrimaryQuery : std::uint32_t {
    PrimaryUsesClip,PrimaryReadClip,PrimaryOwnerCapable,PrimarySelection,
    PrimaryOrigin,PrimaryDirection,PrimaryInterval,PrimaryDeadline,PrimaryClock,
    PrimaryAmmoType,PrimaryReserveCount,PrimarySpread
};
enum PrimaryEffect : std::uint32_t {
    PrimaryEmpty,PrimaryEvent,PrimaryOwnerFire,PrimaryActivity,PrimaryOwnerAnimation,
    PrimaryWriteDeadline,PrimaryDebitClip,PrimaryDebitReserve,PrimaryPreFireHelper,
    PrimaryOutOfAmmo,PrimaryViewKick
};
enum PrimaryCode : std::uint32_t {PrimaryRejected,PrimaryEmptyClip,PrimaryNoPlayer,PrimaryCompleted,PrimaryUncertain};
struct PrimaryObservation {abi::MapEntityRef owner;std::uint32_t owner_present;};
struct PrimaryHost {
    std::uint32_t version,size;
    // arg is ammo type for reserve count, 0x3db27eb6 for direction.
    int (SIN_FIXED_CALL *query)(void*,abi::MapEntityRef,abi::MapEntityRef,std::uint32_t,std::uint32_t,abi::MagnumSecondaryValue*);
    // Event(1), OwnerAnimation(5), PreFireHelper(5). OutOfAmmo requests
    // the original !HEV_AMO0 notification with both other args zero.
    int (SIN_FIXED_CALL *effect)(void*,abi::MapEntityRef,abi::MapEntityRef,std::uint32_t,const abi::MagnumSecondaryValue*,std::int32_t);
    int (SIN_FIXED_CALL *fire)(void*,abi::MapEntityRef,const abi::MagnumFireRecord*);
};
struct PrimaryReport {
    std::uint32_t code,queries_attempted,queries_delivered,effects_attempted,effects_delivered,
        fire_attempted,fire_delivered,needs_resync;
    std::uint32_t cadence_steps;
    abi::MagnumFireRecord record;
};
struct PrimaryApi {
    std::uint32_t version,size;
    int (SIN_FIXED_CALL *attack)(abi::MapEntityRef,const PrimaryObservation*,const PrimaryHost*,void*,PrimaryReport*) noexcept;
};
using GetPrimaryApi=const PrimaryApi* (SIN_FIXED_CALL *)(std::uint32_t,std::uint32_t) noexcept;
}
