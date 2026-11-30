#pragma once
// Original-free deterministic SimThink index order + inverse-position repair.
// This is an independently owned host-state algorithm, NOT the source engine's
// original qsort/comparator ABI or a retail global-list view.
#include <cstdint>

namespace sin_port::native_simthink {
inline constexpr char export_name[]="SiN_InvokeIndependentSimThinkSort";
inline constexpr unsigned maximum_entities=4096;

struct State {
    std::uint16_t* active_indices;
    unsigned count,capacity;
    std::uint16_t* inverse_positions;
    unsigned inverse_capacity;
    // Refuse nested calls from a host time resolver before any live-list
    // mutation. This state must remain pinned throughout the invocation.
    bool busy=false;
};
struct Bindings {
    void* context;
    // Host obtains a single stable next-think time for each live index.
    // The original comparator resolves entity/time on each comparison;
    // stable values are an explicit scope restriction for this native path.
    int (__cdecl *next_think_time)(void*,std::uint16_t,float*) noexcept;
};
struct Result {
    unsigned completed,visited,sorted,reversed,equal_time_pairs,
        tie_order_not_original_verified;
};
using Invoke=int (__cdecl *)(State*,const Bindings*,Result*) noexcept;
}
