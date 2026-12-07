#include "npc_variation.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <map>
#include <vector>
using namespace sin_native_difficulty;

int main() {
    Variables v=initial_variables;
    std::map<std::string,VariantPair> pairs{
        {"b",{"a","c"}},{"c",{"b","d"}},{"d",{"c","d"}},{"a",{"a","b"}}
    };
    int checks=0, lookups=0, modes=0, draws=0;
    bool accelerated=false;
    float sample=0;
    auto contains=[&](const std::string& n){++checks;return pairs.count(n)!=0;};
    auto lookup=[&](const std::string& n)->std::optional<VariantPair>{
        ++lookups;auto it=pairs.find(n);if(it==pairs.end())return std::nullopt;
        return it->second;
    };
    auto mode=[&](){++modes;return accelerated;};
    auto draw=[&](float lo,float hi){assert(lo==0&&hi==1);++draws;return sample;};
    assert(npc_variant(v,"unregistered",contains,lookup,mode,draw)=="unregistered");
    assert(checks==1&&lookups==0&&modes==0&&draws==0);
    v[6].current=.15f;
    assert(npc_variant(v,"b",contains,lookup,mode,draw)=="c");
    assert(lookups==2&&draws==1&&modes==3);
    v[6].current=-.15f;
    assert(npc_variant(v,"b",contains,lookup,mode,draw)=="a");
    v[6].current=0;int old=draws;
    assert(npc_variant(v,"b",contains,lookup,mode,draw)=="b"&&draws==old);
    v[6].current=.15f;sample=.25f;
    assert(npc_variant(v,"b",contains,lookup,mode,draw)=="b");
    accelerated=true;v[6].current=.375f;v[6].wide1=.75f;
    sample=.5f;old=draws;
    assert(npc_variant(v,"b",contains,lookup,mode,draw)=="d"&&draws==old+3);
    sample=.5001f;
    assert(npc_variant(v,"b",contains,lookup,mode,draw)=="b");
    sample=0;v[6].current=.375f;
    auto change_sign=[&](float,float){v[6].current=-.375f;return 0.f;};
    assert(npc_variant(v,"b",contains,lookup,mode,change_sign)=="a");
    v[6].current=std::numeric_limits<float>::quiet_NaN();old=draws;
    assert(npc_variant(v,"b",contains,lookup,mode,draw)=="b"&&draws==old+1);
    // Mode is reread independently; normal initial probability .5,
    // normal continuation .35; a later mode change admits the retry.
    v[6].current=.5f;
    int mi=0, di=0;
    auto changing_mode=[&]{return ++mi>=3;};
    auto sequence=[&](float,float){return ++di==1?.5f:.36f;};
    assert(npc_variant(v,"b",contains,lookup,changing_mode,sequence)=="c");
    assert(mi==3&&di==2);
    assert(manager_probability(-1.f)==.5f);
    assert(manager_probability(1.f)==.2f);
    assert(manager_probability(2.f)==.2f);
    assert(std::fabs(manager_probability(.5f)-.35f)<1e-6f);
    assert(std::isnan(manager_probability(std::numeric_limits<float>::quiet_NaN())));
    assert(spread_key(0x12345678,0xdeadbeef,0x00010001)==0x6042444cULL);
    assert(spread_key(0x12345678,0,0)==spread_key(0x0000444c,0,0));
    SpreadCache cache;
    int reads=0, misses=0;
    auto rule=[&]()->std::optional<float>{++reads;return .25f;};
    auto missing=[&]{++misses;};
    v[12].current=.5f;
    const Spread initial{.125f,.125f,.125f};
    assert(cache.get(v,1,2,3,rule,missing)==initial);
    v[12].current=1.f;
    assert(cache.get(v,1,2,3,rule,missing)==initial&&reads==1);
    cache.clear();
    const Spread refreshed{.25f,.25f,.25f};
    assert(cache.get(v,1,2,3,rule,missing)==refreshed&&reads==2);
    auto absent=[&]()->std::optional<float>{++reads;return std::nullopt;};
    const Spread fallback{.13053f,.13053f,.13053f};
    assert(cache.get(v,2,2,3,absent,missing)==fallback&&misses==1);
    assert(cache.get(v,2,2,3,absent,missing)==fallback&&misses==1);
    // Rule lookup may update live accuracy before scaling.
    auto live=[&]()->std::optional<float>{v[12].current=.5f;return .5f;};
    assert(cache.get(v,3,2,3,live,missing)==refreshed);
    std::cout<<"NPC variant direction/mode/chain and attack spread cache scenarios passed\n";
}
