#pragma once
#include "sin_magnum_primary.h"
#include <cassert>
#include <limits>
#include <vector>
namespace sin_port::magnum_primary_tests {
namespace c=sin_port::magnum_core;
namespace a=sin_port::fixed_service;
struct Fixture {
    const c::PrimaryApi* api;
    a::MapEntityRef weapon,owner;
    c::PrimaryHost host{c::primary_version,sizeof(c::PrimaryHost),&query,&effect,&fire};
    c::PrimaryObservation input{owner,1};
    c::PrimaryReport report{};
    std::vector<unsigned> order;
    float interval=.125f,deadline=10.f,now=10.25f;
    int clip=8,reserve=10,ammo=1;
    bool uses=true,capable=true,fail_fire=false;
    unsigned reserve_reads=0;
    Fixture(const c::PrimaryApi* p,a::MapEntityRef w,a::MapEntityRef o):api(p),weapon(w),owner(o){}
    bool run(){return api->attack(weapon,&input,&host,this,&report)!=0;}
    static Fixture& self(void* p){return *static_cast<Fixture*>(p);}
    static int SIN_FIXED_CALL query(void* p,a::MapEntityRef w,a::MapEntityRef,
        std::uint32_t op,std::uint32_t arg,a::MagnumSecondaryValue* v){
        auto& f=self(p);assert(w.index==f.weapon.index);f.order.push_back(op);
        switch(op){
        case c::PrimaryUsesClip:v->integer=f.uses;break;
        case c::PrimaryReadClip:v->integer=f.clip;break;
        case c::PrimaryOwnerCapable:v->integer=f.capable;break;
        case c::PrimarySelection:v->integer=7;break;
        case c::PrimaryOrigin:v->vector={1,2,3};break;
        case c::PrimaryDirection:assert(arg==0x3db27eb6u);v->vector={1,0,0};break;
        case c::PrimaryInterval:v->real=f.interval;break;
        case c::PrimaryDeadline:v->real=f.deadline;break;
        case c::PrimaryClock:v->real=f.now;break;
        case c::PrimaryAmmoType:v->integer=f.ammo;break;
        case c::PrimaryReserveCount:assert(arg==static_cast<unsigned>(f.ammo));++f.reserve_reads;v->integer=f.reserve;break;
        case c::PrimarySpread:v->vector={.1f,.2f,.3f};break;
        default:return 0;
        }return 1;
    }
    static int SIN_FIXED_CALL effect(void* p,a::MapEntityRef,a::MapEntityRef,
        std::uint32_t op,const a::MagnumSecondaryValue* v,std::int32_t extra){
        auto& f=self(p);f.order.push_back(100+op);
        switch(op){
        case c::PrimaryEvent:assert(v->integer==1);break;
        case c::PrimaryActivity:assert(v->integer==7);break;
        case c::PrimaryOwnerAnimation:case c::PrimaryPreFireHelper:assert(v->integer==5);break;
        case c::PrimaryWriteDeadline:f.deadline=v->real;break;
        case c::PrimaryDebitClip:f.clip-=v->integer;break;
        case c::PrimaryDebitReserve:assert(extra==f.ammo);f.reserve-=v->integer;break;
        default:break;
        }return 1;
    }
    static int SIN_FIXED_CALL fire(void* p,a::MapEntityRef owner,const a::MagnumFireRecord* rec){
        auto& f=self(p);f.order.push_back(200);
        assert(owner.index==f.owner.index&&rec->weapon.index==f.weapon.index);
        assert(rec->ammo_type==f.ammo&&rec->tracer_frequency==2&&rec->distance==56755.83984375f&&
            rec->force_scale==1.f&&rec->origin.z==3.f&&rec->direction.x==1.f&&rec->spread.y==.2f&&!rec->aux_enabled);
        return !f.fail_fire;
    }
};
inline void run(const c::PrimaryApi* api,const a::MapEntityApi* map,const a::Api* campaign){
    assert(api&&map&&campaign&&campaign->begin_campaign(2));
    const auto epoch=map->begin_level("magnum_primary");assert(epoch);
    unsigned index=1;
    const auto make=[&](){
        a::MapEntityRef w{epoch,index++,1},owner{epoch,1000,1};
        assert(map->create(w,"weapon_magnum")==a::MapApplied&&map->spawn(w)==a::MapApplied);
        return Fixture{api,w,owner};
    };
    {auto f=make();f.clip=0;assert(f.run()&&f.report.code==c::PrimaryEmptyClip);
        assert((f.order==std::vector<unsigned>{c::PrimaryUsesClip,c::PrimaryReadClip,100+c::PrimaryEmpty}));}
    {auto f=make();f.input.owner_present=0;assert(f.run()&&f.report.code==c::PrimaryNoPlayer&&!f.report.effects_attempted);}
    {auto f=make();f.capable=false;assert(f.run()&&f.report.code==c::PrimaryNoPlayer&&!f.report.effects_attempted);}
    {auto f=make();assert(f.run()&&f.report.code==c::PrimaryCompleted&&f.report.cadence_steps==3&&f.report.record.shots==3&&f.clip==5&&f.deadline==10.375f);
        const std::vector<unsigned> expected{c::PrimaryUsesClip,c::PrimaryReadClip,c::PrimaryOwnerCapable,
            100+c::PrimaryEvent,100+c::PrimaryOwnerFire,c::PrimarySelection,100+c::PrimaryActivity,100+c::PrimaryOwnerAnimation,
            c::PrimaryOrigin,c::PrimaryDirection,c::PrimaryInterval,c::PrimaryDeadline,c::PrimaryClock,100+c::PrimaryWriteDeadline,
            c::PrimaryDeadline,c::PrimaryClock,100+c::PrimaryWriteDeadline,c::PrimaryDeadline,c::PrimaryClock,100+c::PrimaryWriteDeadline,
            c::PrimaryDeadline,c::PrimaryClock,c::PrimaryUsesClip,c::PrimaryReadClip,100+c::PrimaryDebitClip,c::PrimaryAmmoType,c::PrimarySpread,
            100+c::PrimaryPreFireHelper,200,c::PrimaryReadClip,100+c::PrimaryViewKick};
        assert(f.order==expected);}
    {auto f=make();f.clip=1;f.reserve=0;assert(f.run()&&f.report.record.shots==1&&!f.clip&&f.report.cadence_steps==3);
        assert(f.order[f.order.size()-2]==100+c::PrimaryOutOfAmmo);}
    {auto f=make();f.interval=0;assert(f.run()&&f.report.cadence_steps==1&&f.deadline==10.f&&f.clip==7);}
    {auto f=make();f.deadline=11.f;assert(f.run()&&!f.report.cadence_steps&&!f.report.record.shots&&f.clip==8);}
    {auto f=make();f.uses=false;f.reserve=2;assert(f.run()&&f.report.record.shots==2&&!f.reserve&&f.reserve_reads==2&&f.clip==8);}
    {auto f=make();f.fail_fire=true;assert(f.run()&&f.report.code==c::PrimaryUncertain&&f.report.needs_resync&&f.clip==5);
        const auto n=f.order.size();assert(f.run()&&f.report.code==c::PrimaryRejected&&f.order.size()==n);}
    {auto f=make();f.interval=-1.f;assert(f.run()&&f.report.code==c::PrimaryUncertain&&!f.report.fire_attempted);}
    {auto f=make();f.deadline=f.now=1.e20f;assert(f.run()&&f.report.code==c::PrimaryUncertain&&!f.report.fire_attempted);}
    {auto f=make();f.interval=std::numeric_limits<float>::quiet_NaN();assert(f.run()&&f.report.code==c::PrimaryUncertain&&!f.report.fire_attempted);}
    assert(map->end_level(epoch)&&campaign->end_campaign());
}
}
