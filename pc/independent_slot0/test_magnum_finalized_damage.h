#pragma once
#include "native_magnum_finalized_damage.h"
#include "test_magnum_resolved_hits.h"
#include <cassert>

namespace sin_magnum_damage_test {
namespace mo=sin_port::magnum_owned;
namespace c=sin_compat::combat;
using sin_compat::EntityRef;
namespace a=sin_port::fixed_service;
// Test-only engine: supplies an already-finalized amount. The value is not
// derived from the firing record or presented as original Magnum damage.
struct Host final : mo::IResolvedDamageHost {
    sin_magnum_hit_test::Host hit;
    int health=100;
    std::uint8_t life=0;
    unsigned writes=0,fraction_writes=0;
    std::uint32_t mode=2;
    float amount=12.9f,fraction=0;
    c::DamageClass kind=c::DamageClass::CombatCharacter;
    bool early=false,twice=false,duplicate=false,wrong_epoch=false;
    bool remove_on_read=false,remove_on_write=false,fail_write=false,fail_fraction=false,remove_on_fraction=false;
    bool fail_after=false,reenter=false,nested_refused=false,force_zero=false;
    mo::FinalDamageSink* active_damage=nullptr;
    explicit Host(a::MapEntityRef o,a::MapEntityRef w):hit(o,w){}
    bool is_live(EntityRef e) const override {return hit.is_live(e);}
    c::DamageFilterLookup resolve_damage_filter(EntityRef e,EntityRef& f) const override {
        return hit.resolve_damage_filter(e,f);
    }
    bool invoke_damage_filter(EntityRef f,EntityRef e,const c::DamageInfoView& d,bool& passes) override {
        return hit.invoke_damage_filter(f,e,d,passes);
    }
    bool trace_attack(EntityRef e,c::TraceAttackRoute route,const c::DamageInfoView& d) override {
        if(!hit.trace_attack(e,route,d))return false;
        return !early||deliver(*active_damage,1);
    }
    bool read_common_health(EntityRef e,mo::CommonHealthState& out) override {
        assert(e==hit.target&&hit.target_live);out={health,mode,life,fraction};
        if(remove_on_read)hit.target_live=false;
        return true;
    }
    bool write_fraction(EntityRef e,float value) override {
        assert(e==hit.target&&hit.target_live);if(fail_fraction)return false;
        fraction=value;++fraction_writes;
        if(remove_on_fraction)hit.target_live=false;
        return true;
    }
    bool write_health(EntityRef e,std::int32_t hp) override {
        assert(e==hit.target&&hit.target_live);if(fail_write)return false;
        health=hp;++writes;
        if(remove_on_write)hit.target_live=false;
        if(reenter)nested_refused=!deliver(*active_damage,2);
        return true;
    }
    bool deliver(mo::FinalDamageSink& damage,std::uint64_t id) {
        mo::FinalHealthResult result{};
        return damage.visit(event(id),result);
    }
    mo::FinalizedDamage event(std::uint64_t id) const {
        return {{hit.owner.epoch+(wrong_epoch?1u:0u),hit.target.index,hit.target.generation},kind,amount,id};
    }
    bool fire(a::MapEntityRef owner,const a::MagnumFireRecord& record,
        mo::HitSink& hits,mo::FinalDamageSink& damage) override {
        active_damage=&damage;
        const auto before=hit.attack_calls;
        bool ok=hit.trace(owner,record,hits);
        if(ok&&!early&&(hit.attack_calls!=before||force_zero))ok=deliver(damage,1);
        if(ok&&twice)ok=deliver(damage,duplicate?1:2);
        active_damage=nullptr;
        return ok&&!fail_after;
    }
};
} // namespace sin_magnum_damage_test
