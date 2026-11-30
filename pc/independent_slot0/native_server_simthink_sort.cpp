// Deterministic owner-state reconstruction of the SimThink sorting stage.
// Original Source calls a 16-bit-index qsort then rewrites its inverse map.
// We instead preflight/snapshot owner-authoritative times and sort a local
// copy, refusing invalid data without partially changing live list entries.
// Equal-time order is stable here but NOT claimed equivalent to original CRT.
#include "native_server_simthink_sort.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace sin_port::native_simthink {
namespace {
struct Item {
    float time;
    std::uint16_t index;
    unsigned original_position;
};
int run(State* state,const Bindings* hooks,Result* result) noexcept {
    if(!result)return 0;
    *result={};
    if(!state||state->count>maximum_entities||
       state->count>state->capacity||
       state->inverse_capacity>maximum_entities||
       (state->count&&(!state->active_indices||!state->inverse_positions))||
       (state->count>1&&(!hooks||!hooks->next_think_time)))
        return 0;

    // Validate all indices first. No modification happens until sorting
    // and callback validation are completely finished.
    std::array<bool,maximum_entities> seen{};
    std::array<Item,maximum_entities> items{};
    for(unsigned i=0;i<state->count;++i) {
        const auto index=state->active_indices[i];
        if(index>=state->inverse_capacity || seen[index])return 0;
        seen[index]=true;
        items[i].index=index;
        items[i].original_position=i;
    }
    result->visited=state->count;
    if(state->count>1) {
        for(unsigned i=0;i<state->count;++i) {
            float time=0;
            if(!hooks->next_think_time(hooks->context,items[i].index,&time)||
               !std::isfinite(time))
                return 0;
            items[i].time=time;
        }
        // Unique finite times preserve the original numeric ordering.
        // Ties use a deterministic input-order policy; the old CRT qsort
        // tie permutation is not proven. Flag that evidence gap.
        std::sort(items.begin(),items.begin()+state->count,
            [](const Item& a,const Item& b) noexcept {
                if(a.time<b.time)return true;
                if(a.time>b.time)return false;
                return a.original_position<b.original_position;
            });
        for(unsigned i=1;i<state->count;++i) {
            if(items[i-1].time==items[i].time) {
                ++result->equal_time_pairs;
                result->tie_order_not_original_verified=1;
            }
        }
        result->sorted=1;
    }
    // Host callbacks must not mutate the index list while we are
    // retrieving timestamps. The original sorting code owns the live
    // iteration; this bounded replacement refuses a changed owner list
    // rather than overwriting an intervening mutation.
    for(unsigned i=0;i<state->count;++i) {
        const auto& item=items[i];
        if(state->active_indices[item.original_position]!=item.index)return 0;
    }
    for(unsigned i=0;i<state->count;++i)
        state->active_indices[i]=items[i].index;
    for(unsigned i=0;i<state->count;++i) {
        state->inverse_positions[items[i].index]=static_cast<std::uint16_t>(i);
        ++result->reversed;
    }
    result->completed=1;
    return 1;
}
} // namespace
} // namespace sin_port::native_simthink

#pragma comment(linker,"/EXPORT:SiN_InvokeIndependentSimThinkSort=_SiN_InvokeIndependentSimThinkSort")
extern "C" __declspec(dllexport) int __cdecl SiN_InvokeIndependentSimThinkSort(
    sin_port::native_simthink::State* state,
    const sin_port::native_simthink::Bindings* hooks,
    sin_port::native_simthink::Result* result) noexcept {
    return sin_port::native_simthink::run(state,hooks,result);
}
