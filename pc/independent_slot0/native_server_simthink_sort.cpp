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
    std::uint16_t original_inverse;
};
int run(State* state,const Bindings* hooks,Result* result) noexcept {
    if(!result)return 0;
    *result={};
    if(!state||state->count>maximum_entities||
       state->count>state->capacity||
       state->inverse_capacity>maximum_entities||
       (state->count&&(!state->active_indices||!state->inverse_positions))||
       (state->count>1&&(!hooks||!hooks->next_think_time))||
       state->busy)
        return 0;

    // An owner's time resolver may synchronously recurse into this
    // export. Keep the current sort's live arrays stable and refuse any
    // second invocation until the first has finished or failed.
    struct BusyGuard {
        State* state;
        explicit BusyGuard(State* s) noexcept : state(s) {state->busy=true;}
        ~BusyGuard() noexcept {state->busy=false;}
        BusyGuard(const BusyGuard&)=delete;
        BusyGuard& operator=(const BusyGuard&)=delete;
    } busy_guard(state);

    // Snapshot the descriptor BEFORE any owner callback. A think-time
    // resolver can synchronously register/remove an entity and resize its
    // index arrays. Never use a callback-mutated count or pointer to write
    // past our fixed-size temporary buffer or into a replacement list.
    const unsigned count=state->count;
    const unsigned capacity=state->capacity;
    const unsigned inverse_capacity=state->inverse_capacity;
    auto* const indices=state->active_indices;
    auto* const inverse=state->inverse_positions;
    const auto descriptor_matches=[&]() noexcept {
        return state->count==count && state->capacity==capacity &&
               state->inverse_capacity==inverse_capacity &&
               state->active_indices==indices && state->inverse_positions==inverse;
    };
    // Validate all indices first. No modification happens until sorting
    // and callback validation are completely finished.
    std::array<bool,maximum_entities> seen{};
    std::array<Item,maximum_entities> items{};
    for(unsigned i=0;i<count;++i) {
        const auto index=indices[i];
        if(index>=inverse_capacity || seen[index])return 0;
        seen[index]=true;
        items[i].index=index;
        items[i].original_position=i;
        items[i].original_inverse=inverse[index];
    }
    result->visited=count;
    if(count>1) {
        // Pin the admitted callback table for this invocation. The owner
        // still pins the context lifetime even if it unregisters the hook.
        const Bindings prepared=*hooks;
        hooks=&prepared;
        for(unsigned i=0;i<count;++i) {
            float time=0;
            if(!hooks->next_think_time(hooks->context,items[i].index,&time)||
               !std::isfinite(time) || !descriptor_matches())
                return 0;
            items[i].time=time;
        }
        // Unique finite times preserve the original numeric ordering.
        // Ties use a deterministic input-order policy; the old CRT qsort
        // tie permutation is not proven. Flag that evidence gap.
        std::sort(items.begin(),items.begin()+count,
            [](const Item& a,const Item& b) noexcept {
                if(a.time<b.time)return true;
                if(a.time>b.time)return false;
                return a.original_position<b.original_position;
            });
        for(unsigned i=1;i<count;++i) {
            if(items[i-1].time==items[i].time) {
                ++result->equal_time_pairs;
                result->tie_order_not_original_verified=1;
            }
        }
        result->sorted=1;
    }
    // Host callbacks must not mutate the list, inverse-map slots or
    // storage descriptor while retrieving timestamps. Refuse changes
    // without committing any sorted elements to the active list.
    if(!descriptor_matches())return 0;
    for(unsigned i=0;i<count;++i) {
        const auto& item=items[i];
        if(indices[item.original_position]!=item.index ||
           inverse[item.index]!=item.original_inverse)
            return 0;
    }
    for(unsigned i=0;i<count;++i)
        indices[i]=items[i].index;
    for(unsigned i=0;i<count;++i) {
        inverse[items[i].index]=static_cast<std::uint16_t>(i);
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
