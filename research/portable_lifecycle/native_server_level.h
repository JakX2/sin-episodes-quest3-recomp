#pragma once
// Portable fixture only: logical fields consumed by ClientActive and restore.
// This is not the native_level ABI, and cannot be used in a real DLL build.
#include <cstdint>
namespace sin_port::native_server_startup {
inline constexpr unsigned registry_limit=64;
struct Registry {unsigned count=0;void* systems[registry_limit]{};};
struct State {bool game_init_complete=true;Registry registry{};};
}
namespace sin_port::native_level {
using Startup=native_server_startup::State;
struct State {
    Startup* startup;
    bool* transition;
    void* transition_vector=nullptr;
    int transition_capacity=0,transition_grow=0,transition_count=0;
    void* transition_cache=nullptr;
    bool busy=false,level_ready=true,activation_attempted=false,activated=false,failed=false;
};
struct Bindings {
    void* context;
    int (__cdecl *entity_scope)(void*,bool) noexcept;
    int (__cdecl *extent)(void*,void*,unsigned*) noexcept;
    int (__cdecl *cleanup)(void*) noexcept;
    int (__cdecl *release)(void*,void*) noexcept;
};
struct Result {unsigned completed=0,activated=0;};
struct Api {int (__cdecl *server_activate)(State*,const Bindings*,Result*) noexcept;};
}
