#pragma once
#include "native_magnum_frame_admission.h"
#include <cassert>
namespace sin_port::magnum_primary_owned_tests {
namespace m=sin_port::magnum_owned;
namespace a=sin_port::fixed_service;
namespace p=sin_port::magnum_core;
struct Fixture {
    const p::PrimaryApi* primary;
    const a::CombatAmmoApi* ammo;
    const a::MagnumSecondaryApi* secondary;
    m::State state{};
    m::Inventory inventory{};
    m::PrimaryResult result{};
    float now=10.25f,interval=.125f;
    unsigned fires=0,empty=0;
    bool fail=false,nest=false,nested_refused=false;
    p::PrimaryHost host{p::primary_version,sizeof(p::PrimaryHost),&query,&effect,&fire};
    Fixture(const p::PrimaryApi* pr,const a::CombatAmmoApi* am,const a::MagnumSecondaryApi* se,
        a::MapEntityRef w,a::MapEntityRef o):primary(pr),ammo(am),secondary(se){
        state.weapon=w;state.owner=o;state.ammo_type=9;state.clip=3;
        state.primary_ammo_type=1;state.primary_clip=8;state.primary_deadline=10.f;
        inventory.owner=o;inventory.reserve[1]=10;inventory.reserve[9]=3;
    }
    bool run(){return m::invoke_primary(state,inventory,primary,ammo,&host,this,result);}
    static Fixture& self(void* ptr){return *static_cast<Fixture*>(ptr);}
    static int SIN_FIXED_CALL query(void* ptr,a::MapEntityRef w,a::MapEntityRef o,
        std::uint32_t op,std::uint32_t,a::MagnumSecondaryValue* v){
        auto& f=self(ptr);assert(m::same(w,f.state.weapon)&&m::same(o,f.state.owner)&&f.state.busy&&f.inventory.busy);
        switch(op){
        case p::PrimaryOwnerCapable:v->integer=1;break;
        case p::PrimarySelection:v->integer=7;break;
        case p::PrimaryInterval:v->real=f.interval;break;
        case p::PrimaryClock:v->real=f.now;break;
        case p::PrimaryOrigin:case p::PrimaryDirection:case p::PrimarySpread:v->vector={1,0,0};break;
        default:assert(false&&"owned primary query leaked");return 0;
        }return 1;
    }
    static int SIN_FIXED_CALL effect(void* ptr,a::MapEntityRef,a::MapEntityRef,
        std::uint32_t op,const a::MagnumSecondaryValue*,std::int32_t){
        auto& f=self(ptr);
        switch(op){
        case p::PrimaryEmpty:++f.empty;break;
        case p::PrimaryEvent:
            if(f.nest)f.nested_refused=!f.run()&&f.state.busy&&f.inventory.busy;
            break;
        case p::PrimaryOwnerFire:case p::PrimaryActivity:case p::PrimaryOwnerAnimation:
        case p::PrimaryPreFireHelper:case p::PrimaryOutOfAmmo:case p::PrimaryViewKick:break;
        default:assert(false&&"owned primary effect leaked");return 0;
        }return 1;
    }
    static int SIN_FIXED_CALL fire(void* ptr,a::MapEntityRef,const a::MagnumFireRecord* rec){
        auto& f=self(ptr);++f.fires;
        assert(rec->ammo_type==f.state.primary_ammo_type&&rec->tracer_frequency==2&&
            f.state.busy&&f.inventory.busy&&f.state.primary_deadline>f.now);
        return !f.fail;
    }
    // Same weapon state and reserve owner: independent secondary clip and
    // ammo channel, but both attack modes publish to the primary deadline.
    static int SIN_FIXED_CALL secondary_query(void*,a::MapEntityRef,a::MapEntityRef,
        std::uint32_t op,std::uint32_t,a::MagnumSecondaryValue* v){
        switch(op){
        case a::MagSecondaryOwnerCapable:v->integer=1;break;
        case a::MagSecondarySelection:v->integer=7;break;
        case a::MagSecondaryInterval:v->real=1.f;break;
        case a::MagSecondaryClock:v->real=12.f;break;
        case a::MagSecondaryOrigin:case a::MagSecondaryDirectVector:case a::MagSecondarySpread:v->vector={1,0,0};break;
        case a::MagSecondaryZoomed:v->integer=1;break;
        case a::MagSecondaryOwnerAngles:v->vector={0,0,0};break;
        case a::MagSecondaryRandomInt:v->integer=0;break;
        case a::MagSecondaryRandomFloat:v->real=0;break;
        default:return 0;
        }return 1;
    }
    static int SIN_FIXED_CALL secondary_effect(void*,a::MapEntityRef,a::MapEntityRef,
        std::uint32_t,const a::MagnumSecondaryValue*,std::int32_t){return 1;}
    static int SIN_FIXED_CALL secondary_fire(void*,a::MapEntityRef,const a::MagnumFireRecord* rec){
        return rec->ammo_type==9&&rec->tracer_frequency==1;
    }
    bool run_secondary(){
        m::Result out{};
        const a::MagnumSecondaryHost secondary_host{a::magnum_secondary_version,sizeof(a::MagnumSecondaryHost),
            &secondary_query,&secondary_effect,&secondary_fire};
        return m::invoke(state,inventory,secondary,ammo,&secondary_host,this,77,out);
    }
};
inline void run(const p::PrimaryApi* primary,const a::CombatAmmoApi* ammo,const a::MagnumSecondaryApi* secondary,
    const a::MapEntityApi* map,const a::Api* campaign){
    assert(primary&&ammo&&secondary&&map&&campaign&&campaign->begin_campaign(2));
    const auto epoch=map->begin_level("magnum_both_channels");assert(epoch);
    unsigned index=1;
    const auto make=[&](){
        a::MapEntityRef w{epoch,index++,1},o{epoch,1000,1};
        assert(map->create(w,"weapon_magnum")==a::MapApplied&&map->spawn(w)==a::MapApplied);
        return Fixture{primary,ammo,secondary,w,o};
    };
    {auto f=make();assert(f.run()&&f.state.primary_clip==5&&f.state.clip==3&&
        f.state.timer_writes==3&&f.state.primary_clip_changes==1&&f.state.primary_deadline==10.375f);
        assert(f.run_secondary()&&f.state.primary_clip==5&&f.state.clip==2&&
            f.state.primary_deadline==13.f&&f.state.secondary_deadline==13.f&&f.state.timer_writes==5);}
    {auto f=make();f.state.primary_uses_clip=f.state.uses_clip=false;
        assert(f.run()&&f.inventory.reserve[1]==7&&f.inventory.reserve[9]==3&&f.result.ammo_calls==2);
        assert(f.run_secondary()&&f.inventory.reserve[1]==7&&f.inventory.reserve[9]==2&&f.inventory.reserve_changes==2);}
    {auto f=make();f.state.primary_clip=0;assert(f.run()&&f.empty==1&&!f.fires&&!f.state.timer_writes&&f.state.clip==3);}
    {auto f=make();f.fail=true;assert(!f.run()&&f.state.failed&&f.inventory.failed&&f.state.primary_clip==5);
        assert(!f.run_secondary()&&f.state.clip==3);}
    {auto f=make();f.nest=true;assert(f.run()&&f.nested_refused&&f.result.attack.code==p::PrimaryCompleted&&f.fires==1);}
    {auto f=make();f.state.primary_ammo_type=-1;assert(!f.run()&&!f.state.failed&&!f.fires);}
    // Decoded primary requests share the existing character frame cursor.
    using Code=m::FrameCode;
    const auto observe=[](const Fixture& f){
        m::FrameObservation frame{};
        frame.owner=f.state.owner;frame.selected_weapon=f.state.weapon;
        frame.event_id=1;frame.now=f.now;frame.simulating=true;
        frame.owner_ready=true;frame.primary_requested=true;frame.timing_arg=77;
        return frame;
    };
    const auto frame_run=[](Fixture& f,m::FrameCursor& c,const m::FrameObservation& frame,m::PrimaryFrameResult& out){
        f.now=frame.now;
        return m::admit_primary_frame(f.state,f.inventory,c,frame,f.primary,f.ammo,&f.host,&f,out);
    };
    {auto f=make();m::FrameCursor c{f.state.owner};m::PrimaryFrameResult out{};auto frame=observe(f);
        assert(frame_run(f,c,frame,out)==Code::AttackCompleted&&out.attempted&&f.state.primary_clip==5&&c.last_attempted==1&&!c.busy);
        frame.event_id=2;frame.now=10.3f;
        assert(frame_run(f,c,frame,out)==Code::Cooldown&&!out.attempted&&c.last_attempted==1&&f.fires==1);
        frame.now=10.375f;
        assert(frame_run(f,c,frame,out)==Code::AttackCompleted&&f.state.primary_clip==4&&c.last_attempted==2);
        assert(frame_run(f,c,frame,out)==Code::Duplicate&&!out.attempted&&f.fires==2);}
    {auto f=make();m::FrameCursor c{f.state.owner};m::PrimaryFrameResult out{};auto frame=observe(f);
        frame.primary_requested=false;assert(frame_run(f,c,frame,out)==Code::NoRequest);
        frame.primary_requested=true;frame.reloading=true;assert(frame_run(f,c,frame,out)==Code::Reloading);
        frame.reloading=false;frame.holstered=true;assert(frame_run(f,c,frame,out)==Code::Holstered);
        frame.holstered=false;frame.owner_ready=false;assert(frame_run(f,c,frame,out)==Code::OwnerBlocked);
        frame.owner_ready=true;frame.transition_pending=true;assert(frame_run(f,c,frame,out)==Code::Paused);
        frame.transition_pending=false;++frame.selected_weapon.generation;
        assert(frame_run(f,c,frame,out)==Code::NotSelected&&!c.last_attempted&&!f.fires);}
    {auto f=make();m::FrameCursor c{f.state.owner};m::PrimaryFrameResult out{};auto frame=observe(f);
        f.state.primary_clip=0;
        assert(frame_run(f,c,frame,out)==Code::EmptyClip&&f.empty==1&&!f.fires);
        assert(frame_run(f,c,frame,out)==Code::Duplicate&&f.empty==1);}
    {auto f=make();m::FrameCursor c{f.state.owner};m::PrimaryFrameResult out{};auto frame=observe(f);
        f.fail=true;assert(frame_run(f,c,frame,out)==Code::Uncertain&&out.attempted&&f.state.failed&&f.inventory.failed);
        frame.event_id=2;frame.now=20.f;
        assert(frame_run(f,c,frame,out)==Code::Unavailable&&!out.attempted&&f.fires==1);}
    {auto f=make();m::FrameCursor c{f.state.owner};m::PrimaryFrameResult out{};auto frame=observe(f);
        assert(frame_run(f,c,frame,out)==Code::AttackCompleted);
        const a::MagnumSecondaryHost secondary_host{a::magnum_secondary_version,sizeof(a::MagnumSecondaryHost),
            &Fixture::secondary_query,&Fixture::secondary_effect,&Fixture::secondary_fire};
        m::FrameResult second{};frame.secondary_requested=true;frame.primary_requested=false;
        assert(m::admit_frame(f.state,f.inventory,c,frame,f.secondary,f.ammo,&secondary_host,&f,second)==Code::Duplicate&&f.state.clip==3);
        frame.event_id=2;frame.now=12.f;
        assert(m::admit_frame(f.state,f.inventory,c,frame,f.secondary,f.ammo,&secondary_host,&f,second)==Code::AttackCompleted&&f.state.clip==2);
        frame.event_id=3;frame.primary_requested=true;frame.secondary_requested=false;frame.now=12.99f;
        assert(frame_run(f,c,frame,out)==Code::Cooldown&&c.last_attempted==2&&f.fires==1);}
    {auto f=make();m::FrameCursor c{f.state.owner};m::PrimaryFrameResult out{};auto frame=observe(f);
        out.attempted=true;out.attack.attack.code=p::PrimaryCompleted;c.busy=true;
        assert(frame_run(f,c,frame,out)==Code::Unavailable&&out.attempted&&out.attack.attack.code==p::PrimaryCompleted&&c.busy);
        m::FrameResult second{};second.attempted=true;
        assert(m::admit_frame(f.state,f.inventory,c,frame,nullptr,nullptr,nullptr,nullptr,second)==Code::Unavailable&&second.attempted);}
    assert(map->end_level(epoch)&&campaign->end_campaign());
}
}
