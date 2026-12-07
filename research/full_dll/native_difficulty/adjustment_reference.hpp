#pragma once
#include <array>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace sin_native_difficulty {
// Original 28-byte record fields, represented as native values.
struct Variable {
    float current, endpoint0, endpoint1, bound0, bound1, wide0, wide1;
};
inline constexpr float max_float = std::numeric_limits<float>::max();
inline constexpr std::array<std::string_view,14> variable_names{
    "DAMAGE_TAKEN_SCALE","DAMAGE_DONE_SCALE","AMMO_QUANTITY_SCALE",
    "NUM_FORCED_HEALTH_KITS","PERCENT_HEALTH_KITS_DROP","PERCENT_NPC_2ND_FIRE",
    "PERCENT_NPC_MAKE_DIFFERENT","PERCENT_NPC_CHANGE_SPAWN_NUM",
    "PERCENT_NPC_WEARS_HELMET","PERCENT_NPC_HELMET_SHOT_OFF",
    "PERCENT_NPC_TAKES_COVER","RANDOM_NPC_WAIT_BEFORE_SHOOT",
    "PERCENT_NPC_ACCURATE","PERCENT_NPC_MOBILE"
};
inline constexpr std::array<Variable,14> initial_variables{{
    {1.075f,.75f,1.4f,.5f,1.5f,0.f,2.f},
    {1.f,1.f,1.f,.5f,1.5f,.5f,1.5f},
    {1.f,1.f,1.f,1.5f,.5f,1.5f,.5f},
    {0.f,0.f,0.f,0.f,max_float,0.f,max_float},
    {.4f,.5f,.3f,.8f,.2f,.9f,0.f},
    {.25f,0.f,.5f,0.f,.7f,0.f,1.f},
    {.15f,-.1f,.4f,-.5f,.5f,-.75f,.75f},
    {.15f,-.1f,.4f,-.5f,.5f,-.75f,.75f},
    {.3500000238418579f,.1f,.6f,0.f,.8f,0.f,1.f},
    {.6000000238418579f,.8f,.4f,.9f,.3f,1.f,.2f},
    {.2f,.2f,.2f,0.f,1.f,0.f,1.f},
    {0.f,.1f,-.1f,.25f,-.15f,.3f,-.2f},
    {.75f,1.f,.5f,1.f,.3f,1.f,0.f},
    {.5f,.3f,.7f,.2f,.8f,0.f,1.f}
}};
inline constexpr std::array<std::size_t,10> adjustment_variable{4,0,5,7,6,8,9,11,12,13};
inline constexpr std::array<std::array<float,5>,10> adjustment_delta{{
    {{-.07f,-.04f,0.f,.05f,.1f}},
    {{.07f,.04f,0.f,-.05f,-.1f}},
    {{.07f,.04f,0.f,-.05f,-.1f}},
    {{.07f,.04f,0.f,-.05f,-.1f}},
    {{.07f,.04f,0.f,-.05f,-.1f}},
    {{.15f,.1f,0.f,-.1f,-.15f}},
    {{-.15f,-.1f,0.f,.1f,.15f}},
    {{-.015f,-.01f,0.f,.01f,.02f}},
    {{-.12f,-.07f,0.f,.1f,.15f}},
    {{.05f,.02f,0.f,-.02f,-.05f}}
}};

// 0x222d3490: interpolation does not clamp t.
inline void interpolate(std::array<Variable,14>& variables,float t) {
    for(auto& v: variables) {
        v.current = static_cast<float>((1.L-t)*v.endpoint0 + static_cast<long double>(t)*v.endpoint1);
    }
}

// 0x222d3550: orientation derives from wide pair, even when normal
// pair selected. Write current before returning significant-change flag.
inline bool apply_delta(Variable& v,float delta,bool wide) {
    float lower = wide ? v.wide0 : v.bound0;
    float upper = wide ? v.wide1 : v.bound1;
    if(v.wide0 > v.wide1) { const float temp=lower; lower=upper; upper=temp; }
    const long double old=v.current;
    const long double sum=old+delta;
    float next;
    if(sum > upper) next=upper;
    else {
        next=static_cast<float>(sum);
        if(next < lower) next=lower;
    }
    v.current=next;
    constexpr float epsilon=.0001f;
    return static_cast<long double>(next)<old-epsilon ||
           static_cast<long double>(next)>old+epsilon;
}

// 0x222ba470 / 0x222d3600: notify only after significant change.
// Direction flags are existing +0x8c/+0x8d; don't infer semantics.
template<class Notify>
bool apply_adjustment(std::array<Variable,14>& variables,std::size_t adjustment,
                      std::size_t level,bool flag8c,bool flag8d,Notify notify) {
    const auto index=adjustment_variable.at(adjustment);
    const auto delta=adjustment_delta.at(adjustment).at(level);
    const bool changed=apply_delta(variables.at(index),delta,level>2?flag8c:flag8d);
    if(changed) notify(index);
    return changed;
}
} // namespace sin_native_difficulty
