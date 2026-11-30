#pragma once
#include "native_magnum_resolved_hits.h"
#include <cassert>
#include <vector>

namespace sin_magnum_hit_test {
namespace mo=sin_port::magnum_owned;
namespace c=sin_compat::combat;
using sin_compat::EntityRef;
namespace a=sin_port::fixed_service;
struct Host final : mo::IResolvedFireHost {
    a::MapEntityRef owner,weapon;
    EntityRef target{201,7},filter{202,8};
    int payload=5;
    bool target_live=true,filter_live=true,has_filter=true,passes=true;
    bool remove_on_filter=false,remove_on_lookup=false,fail_filter=false,fail_trace_attack=false;
    bool fail_trace=false,ignore_stop=false,miss=false,wrong_epoch=false,emit_on_zero=false;
    bool recurse=false,nested_refused=false;
    mutable unsigned lookup_calls=0;
    unsigned trace_calls=0,filter_calls=0,attack_calls=0,visits=0;
    c::BulletTargetClass kind=c::BulletTargetClass::BaseCombatCharacter;
    std::uint32_t damage_type=0x00400002u;
    c::TraceAttackRoute route=c::TraceAttackRoute::BaseEntity;
    mo::HitSink* active_sink=nullptr;
    explicit Host(a::MapEntityRef o,a::MapEntityRef w):owner(o),weapon(w){}
    bool is_live(EntityRef ref) const override {
        if(ref==target)return target_live;
        if(ref==filter)return filter_live;
        return ref==EntityRef{owner.index,owner.generation}||ref==EntityRef{weapon.index,weapon.generation};
    }
    c::DamageFilterLookup resolve_damage_filter(EntityRef ref,EntityRef& out) const override {
        assert(ref==target);++lookup_calls;
        if(remove_on_lookup)const_cast<Host*>(this)->target_live=false;
        if(!has_filter)return c::DamageFilterLookup::NoFilter;
        out=filter;return c::DamageFilterLookup::LiveFilter;
    }
    bool invoke_damage_filter(EntityRef f,EntityRef ref,const c::DamageInfoView& damage,bool& allowed) override {
        assert(f==filter&&ref==target&&damage.host_payload==&payload);
        ++filter_calls;allowed=passes;
        if(remove_on_filter)target_live=false;
        return !fail_filter;
    }
    bool trace_attack(EntityRef ref,c::TraceAttackRoute selected,const c::DamageInfoView& damage) override {
        assert(ref==target&&target_live&&damage.host_payload==&payload);
        ++attack_calls;route=selected;
        if(recurse){assert(active_sink);nested_refused=!active_sink->visit(hit());}
        return !fail_trace_attack;
    }
    mo::ResolvedHit hit() const {
        return {{owner.epoch+(wrong_epoch?1u:0u),target.index,target.generation},kind,{damage_type,&payload}};
    }
    bool trace(a::MapEntityRef o,const a::MagnumFireRecord& record,mo::HitSink& sink) override {
        assert(mo::same(o,owner)&&mo::same(record.weapon,weapon));++trace_calls;
        if(miss||(!record.shots&&!emit_on_zero))return !fail_trace;
        active_sink=&sink;++visits;const bool ok=sink.visit(hit());
        if(!ok&&ignore_stop){++visits;assert(!sink.visit(hit()));}
        active_sink=nullptr;
        return (ok||ignore_stop)&&!fail_trace;
    }
};
} // namespace sin_magnum_hit_test
