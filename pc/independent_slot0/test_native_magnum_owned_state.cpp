// Actual loaded independent server module, not a retail engine test.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "native_magnum_frame_admission.h"
#include "test_magnum_primary.h"
#include "test_magnum_primary_owned.h"
#include "test_magnum_resolved_hits.h"
#include "test_magnum_finalized_damage.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <limits>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <dlfcn.h>
#endif
namespace a=sin_port::fixed_service;
namespace mo=sin_port::magnum_owned;
struct Fixture {
    const a::MagnumSecondaryApi* attack;
    const a::CombatAmmoApi* ammo;
    mo::State state{};
    mo::Inventory inventory{};
    mo::Inventory* shared=&inventory;
    Fixture* nested_weapon=nullptr;
    mo::Result result{};
    mo::IResolvedFireHost* hit_host=nullptr;
    mo::HitReport hit_report{};
    mo::IResolvedDamageHost* damage_host=nullptr;
    const a::CombatDamageApi* combat_api=nullptr;
    mo::FinalDamageReport damage_report{};
    unsigned queries=0,effects=0,fires=0,empty=0,clock=0;
    bool direct=true,fail_fire=false,fail_feedback=false,reenter=false,unregister=false;
    bool nested_refused=false;
    float clock_start=10.f,clock_step=2.f;
    a::MagnumSecondaryHost host{a::magnum_secondary_version,sizeof(a::MagnumSecondaryHost),&query,&effect,&fire};
    void* context=this;
    Fixture(const a::MagnumSecondaryApi* attack_api,const a::CombatAmmoApi* ammo_api,
        a::MapEntityRef gun,a::MapEntityRef owner):attack(attack_api),ammo(ammo_api) {
        state.weapon=gun;state.owner=owner;state.ammo_type=9; // DUAG, shared definition #9
        state.clip=3;inventory.owner=owner;inventory.reserve[9]=3;
    }
    bool run(){clock=0;return mo::invoke(state,*shared,attack,ammo,&host,context,77,result);}
    static int SIN_FIXED_CALL query(void* p,a::MapEntityRef w,a::MapEntityRef o,
        std::uint32_t op,std::uint32_t arg,a::MagnumSecondaryValue* v) {
        auto& f=*static_cast<Fixture*>(p);
        assert(mo::same(w,f.state.weapon)&&mo::same(o,f.state.owner)&&f.state.busy&&f.shared->busy);
        ++f.queries;
        switch(op){
        case a::MagSecondaryOwnerCapable:v->integer=f.direct;break;
        case a::MagSecondarySelection:v->integer=0xc2;break;
        case a::MagSecondaryInterval:assert(arg==77);v->real=2.f;break;
        case a::MagSecondaryClock:v->real=f.clock++==0?f.clock_start:f.clock_start+f.clock_step;break;
        case a::MagSecondaryOrigin:v->vector={1.f,2.f,3.f};break;
        case a::MagSecondaryDirectVector:case a::MagSecondaryFallbackVector:v->vector={1.f,0.f,0.f};break;
        case a::MagSecondarySpread:v->vector={0.1f,0.1f,0.1f};break;
        case a::MagSecondaryZoomed:v->integer=1;break;
        case a::MagSecondaryOwnerAngles:v->vector={0.f,0.f,0.f};break;
        case a::MagSecondaryRandomInt:v->integer=0;break;
        case a::MagSecondaryRandomFloat:v->real=0.f;break;
        default:assert(false&&"owned query leaked to host");return 0;
        }
        return 1;
    }
    static int SIN_FIXED_CALL effect(void* p,a::MapEntityRef w,a::MapEntityRef o,
        std::uint32_t op,const a::MagnumSecondaryValue*,std::int32_t) {
        auto& f=*static_cast<Fixture*>(p);
        assert(mo::same(w,f.state.weapon)&&mo::same(o,f.state.owner)&&f.state.busy&&f.shared->busy);
        ++f.effects;
        switch(op){
        case a::MagSecondaryEmpty:++f.empty;break;
        case a::MagSecondaryEvent:
            if(f.unregister){f.host.query=nullptr;f.host.effect=nullptr;f.host.fire=nullptr;}
            if(f.reenter){mo::Result nested{};f.nested_refused=!mo::invoke(f.state,*f.shared,f.attack,f.ammo,&f.host,f.context,77,nested)&&f.state.busy&&f.shared->busy;}
            if(f.nested_weapon){f.nested_refused=!f.nested_weapon->run()&&f.shared->busy&&!f.nested_weapon->state.busy;}
            break;
        case a::MagSecondaryActivity:case a::MagSecondaryOwnerFire:case a::MagSecondaryOwnerAnimation:
        case a::MagSecondaryAngleHelper:case a::MagSecondaryPunch:break;
        case a::MagSecondaryFeedback:if(f.fail_feedback)return 0;break;
        default:assert(false&&"owned effect leaked to host");return 0;
        }
        return 1;
    }
    static int SIN_FIXED_CALL fire(void* p,a::MapEntityRef owner,const a::MagnumFireRecord* record){
        auto& f=*static_cast<Fixture*>(p);assert(record&&mo::same(owner,f.state.owner)&&mo::same(record->weapon,f.state.weapon));
        // Observe the *already committed* local debit and deadlines at the
        // actual firing callback boundary, not just at function return.
        assert(f.state.busy&&f.shared->busy&&f.state.primary_deadline==f.clock_start+2.f&&f.state.secondary_deadline==f.clock_start+f.clock_step+2.f);
        assert(record->ammo_type==f.state.ammo_type&&record->tracer_frequency==1);
        ++f.fires;
        if(f.damage_host){
            if(!mo::dispatch_resolved_damage(*f.damage_host,f.combat_api,owner,*record,f.damage_report))return 0;
        }else if(f.hit_host&&!mo::dispatch_resolved_hits(*f.hit_host,owner,*record,f.hit_report))return 0;
        return !f.fail_fire;
    }
};
static void cases(const a::Api* campaign,const a::MapEntityApi* map,const a::MagnumSecondaryApi* attack,const a::CombatAmmoApi* ammo,const a::CombatDamageApi* combat_api){
    assert(campaign&&map&&attack&&ammo&&combat_api&&campaign->begin_campaign(2));
    const auto epoch=map->begin_level("magnum_owned");assert(epoch);
    unsigned next=1;
    const auto weapon=[&](){a::MapEntityRef r{epoch,next++,1};assert(map->create(r,"weapon_magnum")==a::MapApplied&&map->spawn(r)==a::MapApplied);return r;};
    const a::MapEntityRef owner{epoch,100,1};
    {Fixture f{attack,ammo,weapon(),owner};assert(f.run()&&f.result.attack.code==a::MagSecondaryCompleted&&f.state.clip==2&&f.state.clip_changes==1&&f.inventory.reserve[9]==3&&f.state.timer_writes==2&&f.result.owned_queries==5&&f.result.owned_effects==3&&!f.result.ammo_calls&&f.fires==1&&!f.state.busy);}
    {Fixture f{attack,ammo,weapon(),owner};f.state.clip=0;assert(f.run()&&f.result.attack.code==a::MagSecondaryEmptyClip&&f.empty==1&&!f.fires&&!f.state.timer_writes&&!f.state.clip_changes&&f.result.owned_queries==2);}
    {Fixture f{attack,ammo,weapon(),owner};f.state.uses_clip=false;assert(f.run()&&f.result.attack.code==a::MagSecondaryCompleted&&f.inventory.reserve[9]==2&&f.inventory.reserve_changes==1&&f.inventory.inventory_notifications==1&&f.result.ammo_calls==2&&f.state.clip==3&&f.fires==1);}
    {Fixture f{attack,ammo,weapon(),owner};f.state.uses_clip=false;f.inventory.reserve[9]=1;assert(f.run()&&f.inventory.reserve[9]==0&&f.result.ammo_calls==3&&f.result.attack.record.shots==1);}
    {Fixture f{attack,ammo,weapon(),owner};f.state.uses_clip=false;f.inventory.reserve[9]=0;assert(f.run()&&f.result.attack.record.shots==0&&f.fires==1&&!f.inventory.reserve_changes&&!f.inventory.inventory_notifications&&f.result.ammo_calls==3);}
    {Fixture f{attack,ammo,weapon(),owner};f.direct=false;assert(f.run()&&f.state.clip==3&&f.inventory.reserve[9]==3&&!f.state.clip_changes&&!f.result.ammo_calls&&f.fires==1);}
    {Fixture f{attack,ammo,weapon(),owner};f.state.clip=-1;assert(!f.run()&&!f.queries&&!f.effects&&!f.state.failed);f.state.clip=1;f.state.ammo_type=-1;assert(!f.run()&&!f.queries&&!f.effects);f.state.ammo_type=9;f.inventory.reserve[9]=-1;assert(!f.run()&&!f.queries&&!f.effects);f.inventory.reserve[9]=1;f.state.primary_deadline=std::numeric_limits<float>::quiet_NaN();assert(!f.run()&&!f.queries&&!f.effects);}
    {Fixture f{attack,ammo,weapon(),owner};++f.state.owner.epoch;assert(!f.run()&&!f.queries&&!f.state.failed);}
    {Fixture f{attack,ammo,weapon(),owner};++f.state.weapon.generation;assert(!f.run()&&f.result.attack.code==a::MagSecondaryRejected&&!f.queries&&!f.effects&&!f.state.failed);}
    {Fixture f{attack,ammo,weapon(),owner};f.fail_fire=true;assert(!f.run()&&f.state.failed&&f.result.attack.code==a::MagSecondaryUncertain&&f.state.clip==2&&f.fires==1&&!f.state.busy);assert(!f.run()&&f.fires==1&&f.state.clip==2);}
    {Fixture f{attack,ammo,weapon(),owner};f.fail_feedback=true;assert(!f.run()&&f.state.failed&&f.result.attack.fire_delivered&&f.state.clip==2&&f.fires==1);assert(!f.run()&&f.fires==1);}
    {Fixture f{attack,ammo,weapon(),owner};f.reenter=true;assert(f.run()&&f.nested_refused&&f.fires==1&&f.state.clip==2);}
    {Fixture f{attack,ammo,weapon(),owner};f.unregister=true;assert(f.run()&&f.fires==1&&f.state.clip==2&&!f.host.query&&!f.host.effect&&!f.host.fire);assert(!f.run()&&f.fires==1&&!f.state.failed);}
    {Fixture f{attack,ammo,weapon(),owner};assert(f.run()&&f.run()&&f.state.clip==1&&f.state.clip_changes==2&&f.fires==2&&f.state.timer_writes==4);}
    // Two distinct map-owned weapons consume one character-owned reserve
    // inventory, while preserving weapon-local clips and timer fields.
    {Fixture f{attack,ammo,weapon(),owner},g{attack,ammo,weapon(),owner};
        g.shared=&f.inventory;f.state.uses_clip=g.state.uses_clip=false;
        assert(f.run()&&f.inventory.reserve[9]==2&&!g.state.timer_writes);
        assert(g.run()&&f.inventory.reserve[9]==1&&f.inventory.reserve_changes==2&&
            f.inventory.inventory_notifications==2&&g.state.timer_writes==2&&
            f.state.clip==3&&g.state.clip==3&&g.inventory.reserve[9]==3&&!f.inventory.busy);}
    {Fixture f{attack,ammo,weapon(),owner},g{attack,ammo,weapon(),owner};
        g.shared=&f.inventory;f.state.uses_clip=g.state.uses_clip=false;
        f.inventory.reserve[9]=1;
        assert(f.run()&&f.inventory.reserve[9]==0);
        assert(g.run()&&g.result.attack.record.shots==0&&f.inventory.reserve_changes==1);}
    {Fixture f{attack,ammo,weapon(),owner},g{attack,ammo,weapon(),owner};
        g.shared=&f.inventory;f.state.uses_clip=g.state.uses_clip=false;f.nested_weapon=&g;
        assert(f.run()&&f.nested_refused&&!g.queries&&!g.effects&&!g.state.failed&&
            f.inventory.reserve[9]==2&&!f.inventory.busy);
        assert(g.run()&&f.inventory.reserve[9]==1);}
    {Fixture f{attack,ammo,weapon(),owner},g{attack,ammo,weapon(),owner};
        g.shared=&f.inventory;f.state.uses_clip=g.state.uses_clip=false;f.fail_fire=true;
        assert(!f.run()&&f.state.failed&&f.inventory.failed&&f.inventory.reserve[9]==2&&!f.inventory.busy);
        assert(!g.run()&&!g.queries&&!g.effects&&!g.state.failed&&f.inventory.reserve[9]==2);}
    {Fixture f{attack,ammo,weapon(),owner};++f.inventory.owner.generation;
        assert(!f.run()&&!f.queries&&!f.effects&&!f.state.failed&&!f.inventory.failed);}
    {Fixture f{attack,ammo,weapon(),owner};f.inventory.busy=true;
        assert(!f.run()&&f.inventory.busy&&!f.state.busy&&!f.queries&&!f.effects);}
    // Frame admission is a port-side policy over an already decoded request,
    // not a claim about retail usercmd or ItemPostFrame ordering.
    using Code=mo::FrameCode;
    const auto observation=[](const Fixture& f){return mo::FrameObservation{
        f.state.owner,f.state.weapon,1u,10.f,77u,true,false,true,true,false,false};};
    const auto frame_run=[](Fixture& f,mo::FrameCursor& cursor,const mo::FrameObservation& frame,mo::FrameResult& out){
        f.clock=0;f.clock_start=frame.now;
        return mo::admit_frame(f.state,*f.shared,cursor,frame,f.attack,f.ammo,&f.host,f.context,out);
    };
    {Fixture f{attack,ammo,weapon(),owner};mo::FrameCursor c{owner};mo::FrameResult out{};auto frame=observation(f);
        assert(frame_run(f,c,frame,out)==Code::AttackCompleted&&out.attempted&&f.state.clip==2&&c.last_attempted==1&&!c.busy);
        frame.event_id=2;frame.now=13.99f;const auto calls=f.queries;
        assert(frame_run(f,c,frame,out)==Code::Cooldown&&!out.attempted&&f.queries==calls&&c.last_attempted==1);
        frame.now=14.f;assert(frame_run(f,c,frame,out)==Code::AttackCompleted&&f.state.clip==1&&f.state.secondary_deadline==18.f&&c.last_attempted==2);
        frame.now=18.f;assert(frame_run(f,c,frame,out)==Code::Duplicate&&!out.attempted&&f.fires==2);
        frame.event_id=1;assert(frame_run(f,c,frame,out)==Code::Duplicate&&f.fires==2);}
    {Fixture f{attack,ammo,weapon(),owner};f.state.clip=0;mo::FrameCursor c{owner};mo::FrameResult out{};auto frame=observation(f);
        assert(frame_run(f,c,frame,out)==Code::EmptyClip&&out.attempted&&f.empty==1&&!f.fires&&c.last_attempted==1);
        assert(frame_run(f,c,frame,out)==Code::Duplicate&&!out.attempted&&f.empty==1);}
    {Fixture f{attack,ammo,weapon(),owner};mo::FrameCursor c{owner};mo::FrameResult out{};auto frame=observation(f);++frame.owner.generation;
        assert(frame_run(f,c,frame,out)==Code::Invalid&&!out.attempted&&!f.queries&&!c.last_attempted);}
    {Fixture f{attack,ammo,weapon(),owner};mo::FrameCursor c{owner};mo::FrameResult out{};auto frame=observation(f);++frame.selected_weapon.generation;
        assert(frame_run(f,c,frame,out)==Code::NotSelected&&!out.attempted&&!f.queries&&!c.last_attempted);}
    {Fixture f{attack,ammo,weapon(),owner};mo::FrameCursor c{owner};mo::FrameResult out{};auto frame=observation(f);frame.secondary_requested=false;
        assert(frame_run(f,c,frame,out)==Code::NoRequest&&!f.queries&&!c.last_attempted);}
    {Fixture f{attack,ammo,weapon(),owner};mo::FrameCursor c{owner};mo::FrameResult out{};auto frame=observation(f);frame.simulating=false;
        assert(frame_run(f,c,frame,out)==Code::Paused&&!f.queries&&!c.last_attempted);frame.simulating=true;frame.transition_pending=true;
        assert(frame_run(f,c,frame,out)==Code::Paused&&!f.queries&&!c.last_attempted);}
    {Fixture f{attack,ammo,weapon(),owner};mo::FrameCursor c{owner};mo::FrameResult out{};auto frame=observation(f);frame.owner_ready=false;
        assert(frame_run(f,c,frame,out)==Code::OwnerBlocked&&!f.queries&&!c.last_attempted);frame.owner_ready=true;frame.reloading=true;
        assert(frame_run(f,c,frame,out)==Code::Reloading&&!f.queries&&!c.last_attempted);frame.reloading=false;frame.holstered=true;
        assert(frame_run(f,c,frame,out)==Code::Holstered&&!f.queries&&!c.last_attempted);}
    {Fixture f{attack,ammo,weapon(),owner};mo::FrameCursor c{owner};mo::FrameResult out{};auto frame=observation(f);frame.event_id=0;
        assert(frame_run(f,c,frame,out)==Code::Invalid&&!f.queries&&!c.last_attempted);frame.event_id=1;frame.now=std::numeric_limits<float>::quiet_NaN();
        assert(frame_run(f,c,frame,out)==Code::Invalid&&!f.queries&&!c.last_attempted);}
    {Fixture f{attack,ammo,weapon(),owner};mo::FrameCursor c{owner};mo::FrameResult out{};auto frame=observation(f);c.busy=true;
        assert(frame_run(f,c,frame,out)==Code::Unavailable&&c.busy&&!f.queries&&!c.last_attempted);c.busy=false;f.inventory.busy=true;
        assert(frame_run(f,c,frame,out)==Code::Unavailable&&f.inventory.busy&&!f.queries&&!c.last_attempted);}
    {Fixture f{attack,ammo,weapon(),owner};mo::FrameCursor c{owner};mo::FrameResult out{};++f.state.weapon.generation;auto frame=observation(f);
        assert(frame_run(f,c,frame,out)==Code::Refused&&out.attempted&&!f.queries&&c.last_attempted==1&&!c.busy&&!f.state.failed);
        assert(frame_run(f,c,frame,out)==Code::Duplicate&&!out.attempted&&!f.queries);}
    {Fixture f{attack,ammo,weapon(),owner};mo::FrameCursor c{owner};mo::FrameResult out{};auto frame=observation(f);f.fail_fire=true;
        assert(frame_run(f,c,frame,out)==Code::Uncertain&&out.attempted&&f.state.failed&&f.inventory.failed&&f.state.clip==2&&!c.busy);
        frame.event_id=2;frame.now=20.f;assert(frame_run(f,c,frame,out)==Code::Unavailable&&!out.attempted&&f.fires==1);}
    {Fixture f{attack,ammo,weapon(),owner},g{attack,ammo,weapon(),owner};g.shared=&f.inventory;f.state.uses_clip=g.state.uses_clip=false;
        mo::FrameCursor c{owner};mo::FrameResult out{};auto frame=observation(f);
        assert(frame_run(f,c,frame,out)==Code::AttackCompleted&&f.inventory.reserve[9]==2);
        frame.selected_weapon=g.state.weapon;assert(frame_run(g,c,frame,out)==Code::Duplicate&&!g.queries&&f.inventory.reserve[9]==2);
        frame.event_id=2;assert(frame_run(g,c,frame,out)==Code::AttackCompleted&&f.inventory.reserve[9]==1&&c.last_attempted==2);}
    // End-to-end source-level connection from frame admission and owned
    // ammo through the reconstructed firing callback to target dispatch.
    using HitHost=sin_magnum_hit_test::Host;
    namespace bc=sin_compat::combat;
    {Fixture f{attack,ammo,weapon(),owner};HitHost h{owner,f.state.weapon};f.hit_host=&h;
        mo::FrameCursor c{owner};mo::FrameResult out{};auto frame=observation(f);
        assert(frame_run(f,c,frame,out)==Code::AttackCompleted&&f.state.clip==2&&f.hit_report.completed&&
            f.hit_report.candidates==1&&f.hit_report.dispatched==1&&h.filter_calls==1&&h.attack_calls==1);}
    {Fixture f{attack,ammo,weapon(),owner};HitHost h{owner,f.state.weapon};f.hit_host=&h;h.kind=bc::BulletTargetClass::Hl2Player;
        assert(f.run()&&f.hit_report.dispatched==1&&h.route==bc::TraceAttackRoute::BasePlayer);}
    {Fixture f{attack,ammo,weapon(),owner};HitHost h{owner,f.state.weapon};f.hit_host=&h;h.kind=bc::BulletTargetClass::PhysicsProp;
        assert(f.run()&&h.route==bc::TraceAttackRoute::PhysicsPropOrContainerCopyThenBase&&f.hit_report.dispatched==1);}
    {Fixture f{attack,ammo,weapon(),owner};HitHost h{owner,f.state.weapon};f.hit_host=&h;h.miss=true;
        assert(f.run()&&f.state.clip==2&&f.hit_report.completed&&!f.hit_report.candidates&&!h.attack_calls);}
    {Fixture f{attack,ammo,weapon(),owner};HitHost h{owner,f.state.weapon};f.hit_host=&h;h.damage_type=0x00400000u;
        assert(f.run()&&f.hit_report.rejected==1&&!h.lookup_calls&&!h.attack_calls);}
    {Fixture f{attack,ammo,weapon(),owner};HitHost h{owner,f.state.weapon};f.hit_host=&h;h.passes=false;
        assert(f.run()&&f.hit_report.rejected==1&&h.filter_calls==1&&!h.attack_calls);}
    {Fixture f{attack,ammo,weapon(),owner};HitHost h{owner,f.state.weapon};f.hit_host=&h;h.remove_on_filter=true;
        assert(f.run()&&f.hit_report.stale==1&&h.filter_calls==1&&!h.attack_calls);}
    {Fixture f{attack,ammo,weapon(),owner};HitHost h{owner,f.state.weapon};f.hit_host=&h;h.remove_on_lookup=true;
        assert(f.run()&&f.hit_report.stale==1&&!h.filter_calls&&!h.attack_calls);}
    {Fixture f{attack,ammo,weapon(),owner};HitHost h{owner,f.state.weapon};f.hit_host=&h;h.wrong_epoch=true;h.ignore_stop=true;
        assert(!f.run()&&f.hit_report.failed&&f.state.failed&&f.inventory.failed&&h.visits==2&&!h.lookup_calls&&!h.attack_calls);}
    {Fixture f{attack,ammo,weapon(),owner};HitHost h{owner,f.state.weapon};f.hit_host=&h;h.fail_trace_attack=true;
        assert(!f.run()&&f.hit_report.failed&&f.state.clip==2&&h.attack_calls==1&&f.inventory.failed);
        assert(!f.run()&&h.attack_calls==1);}
    {Fixture f{attack,ammo,weapon(),owner};HitHost h{owner,f.state.weapon};f.hit_host=&h;h.fail_trace=true;
        assert(!f.run()&&f.hit_report.dispatched==1&&f.hit_report.failed&&f.state.failed&&h.attack_calls==1);}
    {Fixture f{attack,ammo,weapon(),owner};HitHost h{owner,f.state.weapon};f.hit_host=&h;h.recurse=true;
        assert(!f.run()&&h.nested_refused&&h.attack_calls==1&&f.hit_report.failed&&f.inventory.failed);}
    {Fixture f{attack,ammo,weapon(),owner};HitHost h{owner,f.state.weapon};f.hit_host=&h;f.state.uses_clip=false;f.inventory.reserve[9]=0;
        assert(f.run()&&f.hit_report.completed&&!f.hit_report.candidates&&!h.attack_calls);}
    {Fixture f{attack,ammo,weapon(),owner};HitHost h{owner,f.state.weapon};f.hit_host=&h;f.state.uses_clip=false;f.inventory.reserve[9]=0;h.emit_on_zero=true;
        assert(!f.run()&&f.hit_report.failed&&!h.attack_calls&&f.inventory.failed);}
    // The test host explicitly supplies the post-rule damage argument;
    // the bridge never derives final damage from a hit or ammunition type.
    using DamageHost=sin_magnum_damage_test::Host;
    using DamageStatus=mo::FinalHealthCode;
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;
        mo::FrameCursor c{owner};mo::FrameResult out{};auto frame=observation(f);
        assert(frame_run(f,c,frame,out)==Code::AttackCompleted&&f.state.clip==2&&h.health==88&&h.writes==1&&
            f.damage_report.completed&&f.damage_report.hits.dispatched==1&&f.damage_report.applied==1&&f.damage_report.health_writes==1);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.early=true;h.amount=100.9f;
        assert(f.run()&&h.health==0&&h.life==0&&h.writes==1&&f.damage_report.health_writes==1&&f.damage_report.hits.dispatched==1);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.twice=true;
        assert(f.run()&&h.health==75&&f.damage_report.applied==2&&f.damage_report.last_delivery==2);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.twice=h.duplicate=true;
        assert(!f.run()&&h.health==88&&h.writes==1&&f.damage_report.failed&&f.inventory.failed);
        assert(!f.run()&&h.writes==1);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.hit.miss=true;
        assert(f.run()&&h.health==100&&!h.writes&&!f.damage_report.events&&f.damage_report.completed);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.hit.passes=false;
        assert(f.run()&&f.damage_report.hits.rejected==1&&!f.damage_report.events&&!h.writes);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.life=1;
        assert(f.run()&&f.damage_report.last.code==DamageStatus::AlreadyDead&&f.damage_report.skipped==1&&!h.writes);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.remove_on_read=true;
        assert(f.run()&&f.damage_report.last.code==DamageStatus::StaleBeforeWrite&&f.damage_report.skipped==1&&!h.writes&&!h.fraction_writes);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.remove_on_write=true;h.amount=100.f;
        assert(!f.run()&&h.health==0&&f.damage_report.last.code==DamageStatus::StaleAfterWrite&&
            f.damage_report.health_writes==1&&h.life==0&&f.inventory.failed);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.fail_write=true;
        assert(!f.run()&&h.health==100&&!h.writes&&h.fraction_writes==1&&f.damage_report.last.fraction_written&&f.damage_report.last.code==DamageStatus::HealthWriteFailed&&f.inventory.failed);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.fail_fraction=true;
        assert(!f.run()&&h.health==100&&!h.writes&&!h.fraction_writes&&f.damage_report.last.code==DamageStatus::FractionWriteFailed&&f.inventory.failed);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.wrong_epoch=true;
        assert(!f.run()&&f.damage_report.failed&&!f.damage_report.events&&!h.writes&&f.inventory.failed);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.amount=std::numeric_limits<float>::quiet_NaN();
        assert(!f.run()&&!f.damage_report.events&&!h.writes&&f.inventory.failed);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.kind=bc::DamageClass::Unknown;
        assert(!f.run()&&!f.damage_report.events&&!h.writes&&f.inventory.failed);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.fail_after=true;
        assert(!f.run()&&f.damage_report.applied==1&&f.damage_report.failed&&h.health==88&&f.inventory.failed);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.reenter=true;
        assert(!f.run()&&h.nested_refused&&h.writes==1&&f.damage_report.last.code==DamageStatus::InterruptedAfterWrite&&f.damage_report.failed&&f.inventory.failed);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;f.state.uses_clip=false;f.inventory.reserve[9]=0;
        assert(f.run()&&!f.damage_report.events&&h.health==100&&f.damage_report.completed);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;f.state.uses_clip=false;f.inventory.reserve[9]=0;h.force_zero=true;
        assert(!f.run()&&!f.damage_report.events&&!h.writes&&f.inventory.failed);}
    // Four quarter hits must carry into one integer HP change; this is
    // the newer recovered common-health behavior, not Phase125 truncation.
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.amount=0.25f;f.state.clip=4;
        for(int i=1;i<=4;++i){assert(f.run());assert(h.health==(i==4?99:100));
            assert(h.fraction==(i==4?0.f:i*0.25f)&&h.fraction_writes==static_cast<unsigned>(i));}
        assert(h.writes==1&&f.state.clip==0&&f.damage_report.last.numeric_code==a::CommonDamageReduced);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.amount=0.5f;h.twice=true;
        assert(f.run()&&h.health==99&&h.fraction==0.f&&h.writes==1&&h.fraction_writes==2&&f.damage_report.applied==2);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.mode=1;h.fraction=0.5f;
        assert(f.run()&&h.health==100&&h.fraction==0.5f&&!h.writes&&!h.fraction_writes&&f.damage_report.last.numeric_code==a::CommonDamageEventsOnly);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.remove_on_fraction=true;
        assert(!f.run()&&h.health==100&&!h.writes&&h.fraction_writes==1&&f.damage_report.last.code==DamageStatus::StaleAfterWrite&&f.inventory.failed);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.fraction=1.5f;
        assert(!f.run()&&f.damage_report.last.code==DamageStatus::NumericRejected&&!h.fraction_writes&&!h.writes&&f.inventory.failed);}
    {Fixture f{attack,ammo,weapon(),owner};DamageHost h{owner,f.state.weapon};f.damage_host=&h;f.combat_api=combat_api;h.amount=-1.f;
        assert(!f.run()&&!f.damage_report.events&&!h.fraction_writes&&!h.writes&&f.inventory.failed);}
    assert(map->end_level(epoch)&&campaign->end_campaign());
}
int main(int argc,char** argv){
    assert(argc==2);
#if defined(_WIN32)
    const auto dll=LoadLibraryA(argv[1]);assert(dll);
    const auto symbol=[&](const char* n){return GetProcAddress(dll,n);};
#else
    const auto dll=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);if(!dll)std::fprintf(stderr,"%s\n",dlerror());assert(dll);
    const auto symbol=[&](const char* n){return dlsym(dll,n);};
#endif
    const auto get_campaign=reinterpret_cast<a::GetApi>(symbol(a::export_name));
    const auto get_map=reinterpret_cast<a::GetMapEntityApi>(symbol(a::map_entity_export_name));
    const auto get_attack=reinterpret_cast<a::GetMagnumSecondaryApi>(symbol(a::magnum_secondary_export_name));
    const auto get_ammo=reinterpret_cast<a::GetCombatAmmoApi>(symbol(a::ammo_export_name));
    const auto get_combat=reinterpret_cast<a::GetCombatDamageApi>(symbol(a::combat_export_name));
    namespace primary=sin_port::magnum_core;
    const auto get_primary=reinterpret_cast<primary::GetPrimaryApi>(symbol(primary::primary_export_name));
    assert(get_primary);
    assert(get_campaign&&get_map&&get_attack&&get_ammo&&get_combat);
    cases(get_campaign(a::abi_version,sizeof(a::Api)),get_map(a::map_entity_version,sizeof(a::MapEntityApi)),
        get_attack(a::magnum_secondary_version,sizeof(a::MagnumSecondaryApi)),get_ammo(a::ammo_version,sizeof(a::CombatAmmoApi)),get_combat(a::combat_version,sizeof(a::CombatDamageApi)));
    sin_port::magnum_primary_tests::run(get_primary(primary::primary_version,sizeof(primary::PrimaryApi)),
        get_map(a::map_entity_version,sizeof(a::MapEntityApi)),get_campaign(a::abi_version,sizeof(a::Api)));
    sin_port::magnum_primary_owned_tests::run(get_primary(primary::primary_version,sizeof(primary::PrimaryApi)),
        get_ammo(a::ammo_version,sizeof(a::CombatAmmoApi)),get_attack(a::magnum_secondary_version,sizeof(a::MagnumSecondaryApi)),
        get_map(a::map_entity_version,sizeof(a::MapEntityApi)),get_campaign(a::abi_version,sizeof(a::Api)));
#if defined(_WIN32)
    FreeLibrary(dll);
#else
    dlclose(dll);
#endif
    std::puts("20 owned Magnum, 12 frame-admission, 14 resolved-hit and 24 finalized-damage and 12 primary-fire and 6 shared primary/secondary ownership cases passed");
}
