// Actual loaded independent server module, not a retail engine test.
#include "native_magnum_owned_state.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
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
    unsigned queries=0,effects=0,fires=0,empty=0,clock=0;
    bool direct=true,fail_fire=false,fail_feedback=false,reenter=false,unregister=false;
    bool nested_refused=false;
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
        case a::MagSecondaryClock:v->real=f.clock++==0?10.f:12.f;break;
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
        assert(f.state.busy&&f.shared->busy&&f.state.primary_deadline==12.f&&f.state.secondary_deadline==14.f);
        assert(record->ammo_type==f.state.ammo_type&&record->tracer_frequency==1);
        ++f.fires;return !f.fail_fire;
    }
};
static void cases(const a::Api* campaign,const a::MapEntityApi* map,const a::MagnumSecondaryApi* attack,const a::CombatAmmoApi* ammo){
    assert(campaign&&map&&attack&&ammo&&campaign->begin_campaign(2));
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
    assert(get_campaign&&get_map&&get_attack&&get_ammo);
    cases(get_campaign(a::abi_version,sizeof(a::Api)),get_map(a::map_entity_version,sizeof(a::MapEntityApi)),
        get_attack(a::magnum_secondary_version,sizeof(a::MagnumSecondaryApi)),get_ammo(a::ammo_version,sizeof(a::CombatAmmoApi)));
#if defined(_WIN32)
    FreeLibrary(dll);
#else
    dlclose(dll);
#endif
    std::puts("20 owned Magnum secondary adapter cases passed");
}
