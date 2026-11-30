#pragma once
// Owns clip, reserve inventory and attack deadlines for one independent
// Magnum/character pair. This is a new port-side adapter, not retail ABI.
#include "server_fixed_difficulty_service.h"
#include <array>
#include <cmath>
#include <limits>

namespace sin_port::magnum_owned {
namespace a=sin_port::fixed_service;
inline bool same(a::MapEntityRef x,a::MapEntityRef y) noexcept {
    return x.epoch==y.epoch&&x.index==y.index&&x.generation==y.generation;
}
struct State {
    a::MapEntityRef weapon{},owner{};
    bool uses_clip=true,busy=false,failed=false;
    std::int32_t clip=0,ammo_type=-1;
    std::array<std::int32_t,a::ammo_slots> reserve{};
    float primary_deadline=0,secondary_deadline=0;
    unsigned clip_changes=0,reserve_changes=0,timer_writes=0,inventory_notifications=0;
};
struct Result {
    a::MagnumSecondaryReport attack{};
    unsigned owned_queries=0,owned_effects=0,ammo_calls=0;
};
// Only the authoritative owner may change State between calls. It must pin
// State and callback contexts and not mutate them while busy. Counters are
// local publication markers, not engine network dirty notifications.
// This wrapper deliberately admits normal, nonnegative ammo states only.
// The recovered low-level Magnum API retains its signed/corrupt-state paths.
namespace detail {
struct Invocation {
    State& s;
    const a::CombatAmmoApi ammo;
    const a::MagnumSecondaryHost foreign;
    void* context;
    Result& out;
    static Invocation& self(void* p) noexcept {return *static_cast<Invocation*>(p);}
    bool pair(a::MapEntityRef w,a::MapEntityRef o) const noexcept {
        return s.busy&&same(w,s.weapon)&&same(o,s.owner);
    }
    static int SIN_FIXED_CALL live(void* p,a::MapEntityRef o) {
        auto& i=self(p);return i.s.busy&&same(o,i.s.owner);
    }
    static int SIN_FIXED_CALL read(void* p,a::MapEntityRef o,std::int32_t index,std::int32_t* v) {
        auto& i=self(p);if(!live(p,o)||!v||index<0||index>=static_cast<int>(a::ammo_slots))return 0;
        *v=i.s.reserve[static_cast<unsigned>(index)];return 1;
    }
    static int SIN_FIXED_CALL notify(void* p,a::MapEntityRef o) {
        if(!live(p,o))return 0;
        ++self(p).s.inventory_notifications;return 1;
    }
    static int SIN_FIXED_CALL store(void* p,a::MapEntityRef o,std::int32_t index,std::int32_t v) {
        auto& i=self(p);if(!live(p,o)||index<0||index>=static_cast<int>(a::ammo_slots)||v<0)return 0;
        auto& slot=i.s.reserve[static_cast<unsigned>(index)];
        if(slot!=v){slot=v;++i.s.reserve_changes;}return 1;
    }
    bool apply(std::uint32_t operation,std::int32_t index,std::int32_t amount,a::AmmoReport& report) {
        // Use the recovered shared ammo semantics, including default ammo
        // definitions, infinite counts and the original notification order.
        const a::AmmoHost host{a::ammo_version,sizeof(a::AmmoHost),&live,nullptr,&read,&notify,&store};
        const a::AmmoRequest request{operation,index,amount};
        ++out.ammo_calls;
        return ammo.apply(s.owner,&request,&host,this,&report)!=0;
    }
    static int SIN_FIXED_CALL query(void* p,a::MapEntityRef w,a::MapEntityRef o,
        std::uint32_t op,std::uint32_t arg,a::MagnumSecondaryValue* v) {
        auto& i=self(p);if(!i.pair(w,o)||!v)return 0;
        *v={};
        switch(op){
        case a::MagSecondaryUsesClip:v->integer=i.s.uses_clip?1:0;break;
        case a::MagSecondaryReadClip:v->integer=i.s.clip;break;
        case a::MagSecondaryAmmoType:v->integer=i.s.ammo_type;break;
        case a::MagSecondaryReserveCount:{
            if(arg!=static_cast<std::uint32_t>(i.s.ammo_type))return 0;
            a::AmmoReport report{};
            if(!i.apply(a::AmmoGetCount,i.s.ammo_type,0,report)||report.code!=a::AmmoRead)return 0;
            v->integer=report.value;break;
        }
        default:return i.foreign.query(i.context,w,o,op,arg,v);
        }
        ++i.out.owned_queries;return 1;
    }
    static int SIN_FIXED_CALL effect(void* p,a::MapEntityRef w,a::MapEntityRef o,
        std::uint32_t op,const a::MagnumSecondaryValue* v,std::int32_t extra) {
        auto& i=self(p);if(!i.pair(w,o)||!v)return 0;
        switch(op){
        case a::MagSecondaryPrimaryTimer:case a::MagSecondarySecondaryTimer:
            if(!std::isfinite(v->real))return 0;
            (op==a::MagSecondaryPrimaryTimer?i.s.primary_deadline:i.s.secondary_deadline)=v->real;
            ++i.s.timer_writes;break;
        case a::MagSecondaryDebitClip:
            if(!i.s.uses_clip||v->integer<0||v->integer>i.s.clip)return 0;
            if(v->integer){i.s.clip-=v->integer;++i.s.clip_changes;}break;
        case a::MagSecondaryDebitReserve:{
            if(i.s.uses_clip||extra!=i.s.ammo_type||v->integer<0)return 0;
            a::AmmoReport report{};
            if(!i.apply(a::AmmoRemove,extra,v->integer,report)||
               (report.code!=a::AmmoChanged&&report.code!=a::AmmoUnchanged))return 0;
            break;
        }
        default:return i.foreign.effect(i.context,w,o,op,v,extra);
        }
        ++i.out.owned_effects;return 1;
    }
    static int SIN_FIXED_CALL fire(void* p,a::MapEntityRef o,const a::MagnumFireRecord* record) {
        auto& i=self(p);
        if(!record||!i.pair(record->weapon,o)||record->ammo_type!=i.s.ammo_type)return 0;
        // Real owner firing/trace/damage/prediction are still external.
        return i.foreign.fire(i.context,o,record);
    }
};
}
// Caller is responsible for input/cooldown admission before attack(), as
// with the existing low-level API. Failure after any callback is fail-stop;
// preserve committed state instead of pretending an external effect rolled back.
inline bool invoke(State& s,const a::MagnumSecondaryApi* attack,const a::CombatAmmoApi* ammo,
    const a::MagnumSecondaryHost* host,void* context,std::uint32_t timing_arg,Result& out) noexcept {
    out={};
    const auto invalid=(std::numeric_limits<std::uint32_t>::max)();
    if(s.busy||s.failed||!s.weapon.epoch||s.weapon.epoch!=s.owner.epoch||
       s.weapon.index==s.owner.index||s.weapon.index==invalid||s.owner.index==invalid||
       s.weapon.generation==invalid||s.owner.generation==invalid||s.clip<0||s.ammo_type<0||
       s.ammo_type>=static_cast<int>(a::ammo_slots)||!std::isfinite(s.primary_deadline)||
       !std::isfinite(s.secondary_deadline)||!attack||attack->version!=a::magnum_secondary_version||
       attack->size!=sizeof(*attack)||!attack->attack||!ammo||ammo->version!=a::ammo_version||
       ammo->size!=sizeof(*ammo)||!ammo->apply||!host||host->version!=a::magnum_secondary_version||
       host->size!=sizeof(*host)||!host->query||!host->effect||!host->fire)return false;
    for(auto count:s.reserve)if(count<0)return false;
    const auto attack_fn=attack->attack;
    detail::Invocation i{s,*ammo,*host,context,out};
    const a::MagnumSecondaryHost wrapped{a::magnum_secondary_version,sizeof(a::MagnumSecondaryHost),
        &detail::Invocation::query,&detail::Invocation::effect,&detail::Invocation::fire};
    const a::MagnumSecondaryObservation input{s.owner,1,timing_arg};
    s.busy=true;
    const bool returned=attack_fn(s.weapon,&input,&wrapped,&i,&out.attack)!=0;
    s.busy=false;
    if(!returned||out.attack.code==a::MagSecondaryUncertain||out.attack.needs_resync){s.failed=true;return false;}
    if(out.attack.code==a::MagSecondaryCompleted||out.attack.code==a::MagSecondaryEmptyClip)return true;
    if(out.attack.code!=a::MagSecondaryRejected||out.owned_effects||out.attack.effects_attempted)s.failed=true;
    return false;
}
}
