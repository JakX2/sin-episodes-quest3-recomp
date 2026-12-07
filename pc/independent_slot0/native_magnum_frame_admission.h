#pragma once
// Port-side admission of an observed secondary-attack request. This is
// NOT a recovered ItemPostFrame/usercmd decoder or retail virtual ABI.
#include "native_magnum_owned_state.h"

namespace sin_port::magnum_owned {
// One cursor per live character, shared by its weapons. event_id is an
// owner-issued, strictly increasing request identifier, not a Source tick
// or usercmd number. Reinitialize only at an explicit lifetime boundary.
struct FrameCursor {
    a::MapEntityRef owner{};
    std::uint64_t last_attempted=0;
    bool busy=false;
};
struct FrameObservation {
    a::MapEntityRef owner{},selected_weapon{};
    std::uint64_t event_id=0;
    float now=0;
    std::uint32_t timing_arg=0;
    bool simulating=false,transition_pending=false,secondary_requested=false;
    bool owner_ready=false,reloading=false,holstered=false;
    bool primary_requested=false; // decoded request, not a raw usercmd bit
};
enum class FrameCode {
    Invalid,Paused,NoRequest,NotSelected,OwnerBlocked,Reloading,Holstered,
    Duplicate,Cooldown,Unavailable,Refused,Uncertain,EmptyClip,AttackCompleted
};
struct FrameResult {
    FrameCode code=FrameCode::Invalid;
    bool attempted=false;
    Result attack{};
};
// The owner supplies a coherent live frame observation and chooses which
// attack is requested. No raw button mapping, priority between attacks,
// reload cancellation, or exact retail scheduling is asserted here. The
// inclusive deadline check and one-attempt-per-event rule are explicit
// integration policies. Actual attack clock reads remain live callbacks.
inline FrameCode admit_frame(State& weapon,Inventory& inventory,FrameCursor& cursor,
    const FrameObservation& observed,const a::MagnumSecondaryApi* attack,
    const a::CombatAmmoApi* ammo,const a::MagnumSecondaryHost* host,void* context,
    FrameResult& out) noexcept {
    // Nested calls must not erase the active invocation's report.
    if(cursor.busy||weapon.busy||inventory.busy)return FrameCode::Unavailable;
    out={};
    const auto frame=observed;
    const auto finish=[&](FrameCode code) noexcept {out.code=code;return code;};
    const auto invalid=(std::numeric_limits<std::uint32_t>::max)();
    if(!frame.owner.epoch||frame.owner.index==invalid||frame.owner.generation==invalid||
       !same(frame.owner,weapon.owner)||!same(frame.owner,inventory.owner)||
       !same(frame.owner,cursor.owner)||weapon.weapon.epoch!=frame.owner.epoch||
       weapon.weapon.index==invalid||weapon.weapon.generation==invalid||
       weapon.weapon.index==frame.owner.index||!std::isfinite(frame.now)||
       !std::isfinite(weapon.secondary_deadline))return finish(FrameCode::Invalid);
    if(cursor.busy||weapon.busy||inventory.busy||weapon.failed||inventory.failed)
        return finish(FrameCode::Unavailable);
    if(!frame.simulating||frame.transition_pending)return finish(FrameCode::Paused);
    if(!frame.secondary_requested)return finish(FrameCode::NoRequest);
    if(!same(frame.selected_weapon,weapon.weapon))return finish(FrameCode::NotSelected);
    if(!frame.owner_ready)return finish(FrameCode::OwnerBlocked);
    if(frame.reloading)return finish(FrameCode::Reloading);
    if(frame.holstered)return finish(FrameCode::Holstered);
    if(!frame.event_id)return finish(FrameCode::Invalid);
    if(frame.event_id<=cursor.last_attempted)return finish(FrameCode::Duplicate);
    if(frame.now<weapon.secondary_deadline)return finish(FrameCode::Cooldown);

    // Consume an admitted request before invoking anything, even if the
    // underlying API refuses. An owner may issue a new request after a
    // pre-effect refusal; it must not replay the same attempted event.
    cursor.last_attempted=frame.event_id;
    cursor.busy=true;
    out.attempted=true;
    const bool ok=invoke(weapon,inventory,attack,ammo,host,context,frame.timing_arg,out.attack);
    cursor.busy=false;
    if(!ok)return finish((weapon.failed||inventory.failed)?FrameCode::Uncertain:FrameCode::Refused);
    if(out.attack.attack.code==a::MagSecondaryEmptyClip)return finish(FrameCode::EmptyClip);
    return finish(FrameCode::AttackCompleted);
}
// Primary uses the same owner cursor as secondary. The caller chooses one
// decoded attack per event; simultaneous button priority remains unknown.
struct PrimaryFrameResult {
    FrameCode code=FrameCode::Invalid;
    bool attempted=false;
    PrimaryResult attack{};
};
inline FrameCode admit_primary_frame(State& weapon,Inventory& inventory,FrameCursor& cursor,
    const FrameObservation& observed,const p::PrimaryApi* attack,
    const a::CombatAmmoApi* ammo,const p::PrimaryHost* host,void* context,
    PrimaryFrameResult& out) noexcept {
    if(cursor.busy||weapon.busy||inventory.busy)return FrameCode::Unavailable;
    out={};
    const auto frame=observed;
    const auto finish=[&](FrameCode code) noexcept {out.code=code;return code;};
    const auto invalid=(std::numeric_limits<std::uint32_t>::max)();
    if(!frame.owner.epoch||frame.owner.index==invalid||frame.owner.generation==invalid||
       !same(frame.owner,weapon.owner)||!same(frame.owner,inventory.owner)||
       !same(frame.owner,cursor.owner)||weapon.weapon.epoch!=frame.owner.epoch||
       weapon.weapon.index==invalid||weapon.weapon.generation==invalid||
       weapon.weapon.index==frame.owner.index||!std::isfinite(frame.now)||
       !std::isfinite(weapon.primary_deadline))return finish(FrameCode::Invalid);
    if(weapon.failed||inventory.failed)return finish(FrameCode::Unavailable);
    if(!frame.simulating||frame.transition_pending)return finish(FrameCode::Paused);
    if(!frame.primary_requested)return finish(FrameCode::NoRequest);
    if(!same(frame.selected_weapon,weapon.weapon))return finish(FrameCode::NotSelected);
    if(!frame.owner_ready)return finish(FrameCode::OwnerBlocked);
    if(frame.reloading)return finish(FrameCode::Reloading);
    if(frame.holstered)return finish(FrameCode::Holstered);
    if(!frame.event_id)return finish(FrameCode::Invalid);
    if(frame.event_id<=cursor.last_attempted)return finish(FrameCode::Duplicate);
    if(frame.now<weapon.primary_deadline)return finish(FrameCode::Cooldown);
    cursor.last_attempted=frame.event_id;
    cursor.busy=true;
    out.attempted=true;
    const bool ok=invoke_primary(weapon,inventory,attack,ammo,host,context,out.attack);
    cursor.busy=false;
    if(!ok)return finish((weapon.failed||inventory.failed)?FrameCode::Uncertain:FrameCode::Refused);
    if(out.attack.attack.code==p::PrimaryEmptyClip)return finish(FrameCode::EmptyClip);
    return finish(FrameCode::AttackCompleted);
}
} // namespace sin_port::magnum_owned
