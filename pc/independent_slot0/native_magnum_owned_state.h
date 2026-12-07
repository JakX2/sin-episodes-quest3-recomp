#pragma once
// Owns weapon clip/deadlines separately from character reserve inventory.
// This is a new port-side adapter, not retail ABI.
#include "server_fixed_difficulty_service.h"
#include "sin_magnum_primary.h"
#include <array>
#include <cmath>
#include <limits>

namespace sin_port::magnum_owned {
namespace a=sin_port::fixed_service;
inline bool same(a::MapEntityRef x,a::MapEntityRef y) noexcept {
    return x.epoch==y.epoch&&x.index==y.index&&x.generation==y.generation;
}
// All weapons belonging to one character must use the SAME Inventory.
// The caller owns registration/lifetime; this adapter is not a global registry.
struct Inventory {
    a::MapEntityRef owner{};
    bool busy=false,failed=false;
    std::array<std::int32_t,a::ammo_slots> reserve{};
    unsigned reserve_changes=0,inventory_notifications=0;
};
struct State {
    a::MapEntityRef weapon{},owner{};
    bool uses_clip=true,busy=false,failed=false;
    std::int32_t clip=0,ammo_type=-1;
    float primary_deadline=0,secondary_deadline=0;
    unsigned clip_changes=0,timer_writes=0;
    // Separate primary channel: original 0x4ec/0x4e4 vs secondary
    // 0x4f0/0x4e8. Both attacks share deadlines and failure guards.
    bool primary_uses_clip=true;
    std::int32_t primary_clip=0,primary_ammo_type=-1;
    unsigned primary_clip_changes=0;
};
struct Result {
    a::MagnumSecondaryReport attack{};
    unsigned owned_queries=0,owned_effects=0,ammo_calls=0;
};
// Only the authoritative owner may change State/Inventory between calls.
// Pin both objects and callback contexts; do not mutate them while busy. Counters are
// local publication markers, not engine network dirty notifications.
// This wrapper deliberately admits normal, nonnegative ammo states only.
// The recovered low-level Magnum API retains its signed/corrupt-state paths.
namespace detail {
struct InventoryAccess {
    State& s;
    Inventory& inventory;
    const a::CombatAmmoApi& ammo;
    unsigned& calls;
    static InventoryAccess& self(void* p) noexcept {return *static_cast<InventoryAccess*>(p);}
    static int SIN_FIXED_CALL live(void* p,a::MapEntityRef o) {
        auto& i=self(p);return i.s.busy&&i.inventory.busy&&same(o,i.s.owner)&&same(o,i.inventory.owner);
    }
    static int SIN_FIXED_CALL read(void* p,a::MapEntityRef o,std::int32_t index,std::int32_t* v) {
        auto& i=self(p);if(!live(p,o)||!v||index<0||index>=static_cast<int>(a::ammo_slots))return 0;
        *v=i.inventory.reserve[static_cast<unsigned>(index)];return 1;
    }
    static int SIN_FIXED_CALL notify(void* p,a::MapEntityRef o) {
        if(!live(p,o))return 0;
        ++self(p).inventory.inventory_notifications;return 1;
    }
    static int SIN_FIXED_CALL store(void* p,a::MapEntityRef o,std::int32_t index,std::int32_t v) {
        auto& i=self(p);if(!live(p,o)||index<0||index>=static_cast<int>(a::ammo_slots)||v<0)return 0;
        auto& slot=i.inventory.reserve[static_cast<unsigned>(index)];
        if(slot!=v){slot=v;++i.inventory.reserve_changes;}return 1;
    }
    bool apply(std::uint32_t operation,std::int32_t index,std::int32_t amount,a::AmmoReport& report) {
        const a::AmmoHost host{a::ammo_version,sizeof(a::AmmoHost),&live,nullptr,&read,&notify,&store};
        const a::AmmoRequest request{operation,index,amount};
        ++calls;
        return ammo.apply(s.owner,&request,&host,this,&report)!=0;
    }
};
struct Invocation {
    State& s;
    Inventory& inventory;
    const a::CombatAmmoApi ammo;
    const a::MagnumSecondaryHost foreign;
    void* context;
    Result& out;
    static Invocation& self(void* p) noexcept {return *static_cast<Invocation*>(p);}
    bool pair(a::MapEntityRef w,a::MapEntityRef o) const noexcept {
        return s.busy&&inventory.busy&&same(w,s.weapon)&&same(o,s.owner)&&same(o,inventory.owner);
    }
    bool apply(std::uint32_t operation,std::int32_t index,std::int32_t amount,a::AmmoReport& report) {
        InventoryAccess access{s,inventory,ammo,out.ammo_calls};
        return access.apply(operation,index,amount,report);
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
inline bool invoke(State& s,Inventory& inventory,const a::MagnumSecondaryApi* attack,const a::CombatAmmoApi* ammo,
    const a::MagnumSecondaryHost* host,void* context,std::uint32_t timing_arg,Result& out) noexcept {
    out={};
    const auto invalid=(std::numeric_limits<std::uint32_t>::max)();
    if(s.busy||s.failed||inventory.busy||inventory.failed||!same(s.owner,inventory.owner)||!s.weapon.epoch||s.weapon.epoch!=s.owner.epoch||
       s.weapon.index==s.owner.index||s.weapon.index==invalid||s.owner.index==invalid||
       s.weapon.generation==invalid||s.owner.generation==invalid||s.clip<0||s.ammo_type<0||
       s.ammo_type>=static_cast<int>(a::ammo_slots)||!std::isfinite(s.primary_deadline)||
       !std::isfinite(s.secondary_deadline)||!attack||attack->version!=a::magnum_secondary_version||
       attack->size!=sizeof(*attack)||!attack->attack||!ammo||ammo->version!=a::ammo_version||
       ammo->size!=sizeof(*ammo)||!ammo->apply||!host||host->version!=a::magnum_secondary_version||
       host->size!=sizeof(*host)||!host->query||!host->effect||!host->fire)return false;
    for(auto count:inventory.reserve)if(count<0)return false;
    const auto attack_fn=attack->attack;
    detail::Invocation i{s,inventory,*ammo,*host,context,out};
    const a::MagnumSecondaryHost wrapped{a::magnum_secondary_version,sizeof(a::MagnumSecondaryHost),
        &detail::Invocation::query,&detail::Invocation::effect,&detail::Invocation::fire};
    const a::MagnumSecondaryObservation input{s.owner,1,timing_arg};
    s.busy=inventory.busy=true;
    const bool returned=attack_fn(s.weapon,&input,&wrapped,&i,&out.attack)!=0;
    s.busy=inventory.busy=false;
    // A partially completed operation may affect both weapon and character.
    // Refuse subsequent attacks through either owner until explicit teardown.
    if(!returned||out.attack.code==a::MagSecondaryUncertain||out.attack.needs_resync){
        s.failed=inventory.failed=true;return false;
    }
    if(out.attack.code==a::MagSecondaryCompleted||out.attack.code==a::MagSecondaryEmptyClip)return true;
    if(out.attack.code!=a::MagSecondaryRejected||out.owned_effects||out.attack.effects_attempted)
        s.failed=inventory.failed=true;
    return false;
}

namespace p=sin_port::magnum_core;
struct PrimaryResult {
    p::PrimaryReport attack{};
    unsigned owned_queries=0,owned_effects=0,ammo_calls=0;
};
namespace detail {
struct PrimaryInvocation {
    State& s;Inventory& inventory;
    const a::CombatAmmoApi ammo;
    const p::PrimaryHost foreign;
    void* context;
    PrimaryResult& out;
    static PrimaryInvocation& self(void* ptr) noexcept {return *static_cast<PrimaryInvocation*>(ptr);}
    bool pair(a::MapEntityRef w,a::MapEntityRef o) const noexcept {
        return s.busy&&inventory.busy&&same(w,s.weapon)&&same(o,s.owner)&&same(o,inventory.owner);
    }
    bool apply(std::uint32_t op,std::int32_t index,std::int32_t amount,a::AmmoReport& report){
        InventoryAccess access{s,inventory,ammo,out.ammo_calls};
        return access.apply(op,index,amount,report);
    }
    static int SIN_FIXED_CALL query(void* ptr,a::MapEntityRef w,a::MapEntityRef o,
        std::uint32_t op,std::uint32_t arg,a::MagnumSecondaryValue* v){
        auto& i=self(ptr);if(!i.pair(w,o)||!v)return 0;*v={};
        switch(op){
        case p::PrimaryUsesClip:v->integer=i.s.primary_uses_clip;break;
        case p::PrimaryReadClip:v->integer=i.s.primary_clip;break;
        case p::PrimaryAmmoType:v->integer=i.s.primary_ammo_type;break;
        case p::PrimaryDeadline:v->real=i.s.primary_deadline;break;
        case p::PrimaryReserveCount:{
            if(arg!=static_cast<std::uint32_t>(i.s.primary_ammo_type))return 0;
            a::AmmoReport report{};
            if(!i.apply(a::AmmoGetCount,i.s.primary_ammo_type,0,report)||report.code!=a::AmmoRead)return 0;
            v->integer=report.value;break;
        }
        default:return i.foreign.query(i.context,w,o,op,arg,v);
        }
        ++i.out.owned_queries;return 1;
    }
    static int SIN_FIXED_CALL effect(void* ptr,a::MapEntityRef w,a::MapEntityRef o,
        std::uint32_t op,const a::MagnumSecondaryValue* v,std::int32_t extra){
        auto& i=self(ptr);if(!i.pair(w,o)||!v)return 0;
        switch(op){
        case p::PrimaryWriteDeadline:
            if(!std::isfinite(v->real))return 0;
            i.s.primary_deadline=v->real;++i.s.timer_writes;break;
        case p::PrimaryDebitClip:
            if(!i.s.primary_uses_clip||v->integer<0||v->integer>i.s.primary_clip)return 0;
            if(v->integer){i.s.primary_clip-=v->integer;++i.s.primary_clip_changes;}break;
        case p::PrimaryDebitReserve:{
            if(i.s.primary_uses_clip||extra!=i.s.primary_ammo_type||v->integer<0)return 0;
            a::AmmoReport report{};
            if(!i.apply(a::AmmoRemove,extra,v->integer,report)||
               (report.code!=a::AmmoChanged&&report.code!=a::AmmoUnchanged))return 0;
            break;
        }
        default:return i.foreign.effect(i.context,w,o,op,v,extra);
        }
        ++i.out.owned_effects;return 1;
    }
    static int SIN_FIXED_CALL fire(void* ptr,a::MapEntityRef o,const a::MagnumFireRecord* rec){
        auto& i=self(ptr);
        if(!rec||!i.pair(rec->weapon,o)||rec->ammo_type!=i.s.primary_ammo_type)return 0;
        return i.foreign.fire(i.context,o,rec);
    }
};
}
inline bool invoke_primary(State& s,Inventory& inventory,const p::PrimaryApi* attack,const a::CombatAmmoApi* ammo,
    const p::PrimaryHost* host,void* context,PrimaryResult& out) noexcept {
    // Refuse nested calls before clearing the output, including a caller
    // accidentally passing the outer result again from a callback.
    if(s.busy||inventory.busy)return false;
    out={};
    const auto invalid=(std::numeric_limits<std::uint32_t>::max)();
    if(s.failed||inventory.failed||!same(s.owner,inventory.owner)||!s.weapon.epoch||s.weapon.epoch!=s.owner.epoch||
       s.weapon.index==s.owner.index||s.weapon.index==invalid||s.owner.index==invalid||
       s.weapon.generation==invalid||s.owner.generation==invalid||s.primary_clip<0||s.primary_ammo_type<0||
       s.primary_ammo_type>=static_cast<int>(a::ammo_slots)||!std::isfinite(s.primary_deadline)||
       !std::isfinite(s.secondary_deadline)||!attack||attack->version!=p::primary_version||
       attack->size!=sizeof(*attack)||!attack->attack||!ammo||ammo->version!=a::ammo_version||
       ammo->size!=sizeof(*ammo)||!ammo->apply||!host||host->version!=p::primary_version||
       host->size!=sizeof(*host)||!host->query||!host->effect||!host->fire)return false;
    for(auto count:inventory.reserve)if(count<0)return false;
    const auto attack_fn=attack->attack;
    detail::PrimaryInvocation i{s,inventory,*ammo,*host,context,out};
    const p::PrimaryHost wrapped{p::primary_version,sizeof(p::PrimaryHost),
        &detail::PrimaryInvocation::query,&detail::PrimaryInvocation::effect,&detail::PrimaryInvocation::fire};
    const p::PrimaryObservation input{s.owner,1};
    s.busy=inventory.busy=true;
    const bool returned=attack_fn(s.weapon,&input,&wrapped,&i,&out.attack)!=0;
    s.busy=inventory.busy=false;
    if(!returned||out.attack.code==p::PrimaryUncertain||out.attack.needs_resync){
        s.failed=inventory.failed=true;return false;
    }
    if(out.attack.code==p::PrimaryCompleted||out.attack.code==p::PrimaryEmptyClip)return true;
    if((out.attack.code!=p::PrimaryRejected&&out.attack.code!=p::PrimaryNoPlayer)||
       out.owned_effects||out.attack.effects_attempted)s.failed=inventory.failed=true;
    return false;
}
}
