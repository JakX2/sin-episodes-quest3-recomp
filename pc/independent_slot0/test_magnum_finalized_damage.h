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
    unsigned writes=0,deaths=0;
    float amount=12.9f;
    c::DamageClass kind=c::DamageClass::CombatCharacter;
    bool early=false,twice=false,duplicate=false,wrong_epoch=false;
    bool remove_on_read=false,remove_on_write=false,fail_write=false,fail_death=false;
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
        return !early||active_damage->visit(event(1));
    }
    bool read_health_and_life_state(EntityRef e,std::int32_t& hp,std::uint8_t& ls) const override {
        assert(e==hit.target&&hit.target_live);hp=health;ls=life;
        if(remove_on_read)const_cast<Host*>(this)->hit.target_live=false;
        return true;
    }
    bool write_health(EntityRef e,std::int32_t hp) override {
        assert(e==hit.target&&hit.target_live);if(fail_write)return false;
        health=hp;++writes;
        if(remove_on_write)hit.target_live=false;
        if(reenter)nested_refused=!active_damage->visit(event(2));
        return true;
    }
    bool dispatch_killed(EntityRef e,c::DamageClass dc) override {
        assert(e==hit.target&&hit.target_live&&dc==kind&&health<=0);++deaths;
        if(fail_death)return false;
        life=1;return true;
    }
    mo::FinalizedDamage event(std::uint64_t id) const {
        return {{hit.owner.epoch+(wrong_epoch?1u:0u),hit.target.index,hit.target.generation},kind,amount,id};
    }
    bool fire(a::MapEntityRef owner,const a::MagnumFireRecord& record,
        mo::HitSink& hits,mo::FinalDamageSink& damage) override {
        active_damage=&damage;
        const auto before=hit.attack_calls;
        bool ok=hit.trace(owner,record,hits);
        if(ok&&!early&&(hit.attack_calls!=before||force_zero))ok=damage.visit(event(1));
        if(ok&&twice)ok=damage.visit(event(duplicate?1:2));
        active_damage=nullptr;
        return ok&&!fail_after;
    }
};
} // namespace sin_magnum_damage_test
