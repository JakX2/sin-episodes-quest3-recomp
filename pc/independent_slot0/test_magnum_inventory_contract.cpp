// Adapter contract test: attack and ammo APIs here are deliberate test doubles.
#include "native_magnum_owned_state.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdio>
namespace a=sin_port::fixed_service;
namespace mo=sin_port::magnum_owned;
static unsigned attack_calls=0;
static int SIN_FIXED_CALL attack(a::MapEntityRef weapon,const a::MagnumSecondaryObservation* input,
    const a::MagnumSecondaryHost* host,void* context,a::MagnumSecondaryReport* out) noexcept {
    ++attack_calls;
    *out={};
    const auto owner=input->owner;
    a::MagnumSecondaryValue value{};
    auto q=[&](unsigned op,unsigned arg=0u){return host->query(context,weapon,owner,op,arg,&value)!=0;};
    auto e=[&](unsigned op,int arg=0){return host->effect(context,weapon,owner,op,&value,arg)!=0;};
    const auto fail=[&](){out->code=a::MagSecondaryUncertain;out->needs_resync=1;return 1;};
    if(!q(a::MagSecondaryUsesClip))return fail();
    const bool clip=value.integer!=0;
    if(!e(a::MagSecondaryEvent))return fail();
    if(!q(a::MagSecondaryAmmoType))return fail();
    const int type=value.integer;
    if(clip){if(!q(a::MagSecondaryReadClip))return fail();}
    else if(!q(a::MagSecondaryReserveCount,static_cast<unsigned>(type)))return fail();
    const int shots=value.integer>0?1:0;
    value.integer=shots;
    if(!e(clip?a::MagSecondaryDebitClip:a::MagSecondaryDebitReserve,type))return fail();
    value.real=12.f;if(!e(a::MagSecondaryPrimaryTimer))return fail();
    value.real=14.f;if(!e(a::MagSecondarySecondaryTimer))return fail();
    out->record.weapon=weapon;out->record.ammo_type=type;out->record.shots=shots;
    out->fire_attempted=1;
    if(!host->fire(context,owner,&out->record))return fail();
    out->fire_delivered=1;out->code=a::MagSecondaryCompleted;return 1;
}
static int SIN_FIXED_CALL ammo(a::MapEntityRef owner,const a::AmmoRequest* request,
    const a::AmmoHost* host,void* context,a::AmmoReport* out) noexcept {
    *out={};
    int value=0;
    if(!host->live(context,owner)||!host->read(context,owner,request->index,&value))return 1;
    if(request->operation==a::AmmoGetCount){out->code=a::AmmoRead;out->value=value;return 1;}
    assert(request->operation==a::AmmoRemove&&request->amount>=0&&request->amount<=value);
    if(!request->amount){out->code=a::AmmoUnchanged;return 1;}
    if(!host->notify(context,owner)||!host->store(context,owner,request->index,value-request->amount)){
        out->code=a::AmmoUncertain;return 1;
    }
    out->code=a::AmmoChanged;return 1;
}
static const a::MagnumSecondaryApi attack_api{a::magnum_secondary_version,sizeof(a::MagnumSecondaryApi),&attack};
static const a::CombatAmmoApi ammo_api{a::ammo_version,sizeof(a::CombatAmmoApi),&ammo};
struct Pair {
    mo::Inventory inventory{};
    mo::State first{},second{};
    mo::Result result{};
    bool recurse=false,nested_refused=false,fail_fire=false;
    unsigned effects=0,fires=0;
    a::MagnumSecondaryHost host{a::magnum_secondary_version,sizeof(a::MagnumSecondaryHost),
        [](void*,a::MapEntityRef,a::MapEntityRef,std::uint32_t,std::uint32_t,a::MagnumSecondaryValue*)->int{assert(false);return 0;},
        [](void* p,a::MapEntityRef,a::MapEntityRef,std::uint32_t op,const a::MagnumSecondaryValue*,std::int32_t)->int{
            auto& f=*static_cast<Pair*>(p);assert(op==a::MagSecondaryEvent&&f.inventory.busy);++f.effects;
            if(f.recurse){mo::Result nested{};f.nested_refused=!mo::invoke(f.second,f.inventory,&attack_api,&ammo_api,&f.host,&f,0,nested)&&!f.second.busy&&f.inventory.busy;}
            return 1;
        },
        [](void* p,a::MapEntityRef,const a::MagnumFireRecord* record)->int{
            auto& f=*static_cast<Pair*>(p);assert(f.inventory.busy);auto& s=mo::same(record->weapon,f.first.weapon)?f.first:f.second;
            assert(s.busy&&s.primary_deadline==12.f&&s.secondary_deadline==14.f);++f.fires;return !f.fail_fire;
        }};
    Pair(){inventory.owner={1,100,2};inventory.reserve[9]=3;first.owner=second.owner=inventory.owner;
        first.weapon={1,1,1};second.weapon={1,2,1};first.uses_clip=second.uses_clip=false;
        first.ammo_type=second.ammo_type=9;first.clip=second.clip=3;}
    bool run(mo::State& state){return mo::invoke(state,inventory,&attack_api,&ammo_api,&host,this,0,result);}
};
int main(){
    {Pair f;assert(f.run(f.first)&&f.inventory.reserve[9]==2&&f.first.timer_writes==2&&!f.second.timer_writes);
        assert(f.run(f.second)&&f.inventory.reserve[9]==1&&f.inventory.reserve_changes==2&&f.inventory.inventory_notifications==2);
        assert(f.first.clip==3&&f.second.clip==3&&!f.inventory.busy&&f.fires==2);}
    {Pair f;f.first.uses_clip=true;assert(f.run(f.first)&&f.first.clip==2&&f.inventory.reserve[9]==3&&!f.inventory.reserve_changes);
        assert(f.run(f.second)&&f.inventory.reserve[9]==2&&f.second.clip==3);}
    {Pair f;f.inventory.reserve[9]=1;assert(f.run(f.first)&&f.inventory.reserve[9]==0);assert(f.run(f.second)&&f.result.attack.record.shots==0&&f.inventory.reserve_changes==1);}
    {Pair f;f.recurse=true;const auto before=attack_calls;assert(f.run(f.first)&&f.nested_refused&&attack_calls==before+1&&f.inventory.reserve[9]==2&&!f.second.failed);}
    {Pair f;++f.inventory.owner.generation;const auto before=attack_calls;assert(!f.run(f.first)&&attack_calls==before&&!f.inventory.failed&&!f.first.failed);}
    {Pair f;f.inventory.busy=true;const auto before=attack_calls;assert(!f.run(f.first)&&attack_calls==before&&f.inventory.busy&&!f.first.busy);}
    {Pair f;f.fail_fire=true;assert(!f.run(f.first)&&f.first.failed&&f.inventory.failed&&f.inventory.reserve[9]==2&&!f.inventory.busy);
        f.fail_fire=false;const auto before=attack_calls;assert(!f.run(f.second)&&attack_calls==before&&!f.second.failed&&f.inventory.reserve[9]==2);}
    {Pair f;f.inventory.reserve[9]=-1;const auto before=attack_calls;assert(!f.run(f.first)&&attack_calls==before&&!f.inventory.failed);}
    std::puts("8 shared character inventory adapter contract cases passed");
}
