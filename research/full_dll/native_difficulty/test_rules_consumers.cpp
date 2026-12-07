#include "rules_consumers.hpp"
#include <cassert>
#include <iostream>
using namespace sin_native_difficulty;

int main() {
    Variables v=initial_variables;
    v[0].current=1.5f; v[1].current=.5f; v[2].current=1.25f;
    assert(outgoing_damage(v,20.f)==10.f);
    assert(incoming_damage(v,20.f,0)==30.f);
    for(unsigned bit=0;bit<32;++bit) {
        const auto mask=std::uint32_t(1)<<bit;
        assert(incoming_damage(v,20.f,mask)==((mask&0x80024021u)?20.f:30.f));
    }
    assert(ammo_scale(v)==1.25f);
    v[11].current=.25f; assert(firing_delay(v,1.f)==1.25f);
    int calls=0;
    float sample=.25f;
    auto draw=[&](float lo,float hi){assert(lo==0.f&&hi==1.f);++calls;return sample;};
    assert(!chance(0.f,draw) && !chance(-0.f,draw));
    assert(!chance(std::numeric_limits<float>::quiet_NaN(),draw) && calls==1);
    calls=0;
    assert(chance(.25f,draw) && chance(-.25f,draw) && calls==2);
    assert(!chance(.125f,draw) && calls==3);
    v[3].current=2.f; v[4].current=0.f;
    assert(health_kit(v,draw) && v[3].current==1.f && calls==3);
    assert(health_kit(v,draw) && v[3].current==0.f && calls==3);
    assert(!health_kit(v,draw) && calls==3);
    v[3].current=-1.f;
    assert(health_kit(v,draw) && v[3].current==0.f && calls==3);
    v[3].current=std::numeric_limits<float>::quiet_NaN();
    assert(health_kit(v,draw) && std::isnan(v[3].current) && calls==3);
    v[3].current=0.f;
    v[4].current=.25f;
    assert(health_kit(v,draw) && calls==4);
    v[5].current=.25f; v[8].current=.125f;
    v[9].current=-.25f; v[10].current=0.f;
    assert(secondary_fire(v,draw));
    assert(!wears_helmet(v,draw));
    assert(helmet_shot_off(v,draw));
    assert(!takes_cover(v,draw) && calls==7);
    v[7].current=.25f;
    assert(spawn_quantity(v,5,draw)==6);
    v[7].current=-.25f;
    assert(spawn_quantity(v,5,draw)==4);
    v[7].current=.125f;
    assert(spawn_quantity(v,5,draw)==5);
    v[7].current=.25f;
    auto mutate=[&](float,float){v[7].current=-.25f;return .25f;};
    assert(spawn_quantity(v,5,mutate)==4);
    v[7].current=1.f;
    assert(spawn_quantity(v,std::numeric_limits<std::int32_t>::max(),draw)==std::numeric_limits<std::int32_t>::min());
    v[7].current=-1.f;
    assert(spawn_quantity(v,std::numeric_limits<std::int32_t>::min(),draw)==std::numeric_limits<std::int32_t>::max());
    v[13].current=.5f;
    sample=.125f; assert(!mobility(v,1.f,draw));
    sample=.1f; assert(mobility(v,1.f,draw));
    int prior=calls; assert(!mobility(v,0.f,draw) && calls==prior);
    // Mutations affect the next consumer invocation, not a stale snapshot.
    v[5].current=0.f; assert(!secondary_fire(v,draw));
    apply_delta(v[5],.5f,true); assert(secondary_fire(v,draw));
    std::cout<<"32 damage-mask bits and consumer probability, forced-kit, live-read, spawn-wrap, mobility and mutation checks passed\n";
}
