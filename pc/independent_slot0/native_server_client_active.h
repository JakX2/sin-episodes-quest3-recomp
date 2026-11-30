#pragma once
// Independently authored, test-only ServerGameClients003::ClientActive
// choreography. The verified Source 2004 interface supplies
// ClientActive(edict_t*, bool). This explicit-argument export is NOT
// that original thiscall ABI and must NOT be installed into its vtable.
#include "native_server_restore_completion.h"
#include "native_server_simthink_sort.h"
#include "native_server_client_player_resolve.h"
#include "native_server_base_client_active.h"

namespace sin_port::native_client_active {
inline constexpr char export_name[]="SiN_InvokeIndependentServerClientActive";

struct State {
    // Per-session refusal after a partially failed callback. A normal
    // successful active-player notification may run again for a new client.
    bool busy=false;
    bool failed=false;
    unsigned successful_calls=0;
    native_base_client_active::State base{};
};

// The native base route reuses the same owned identity registry as the
// post-restore player lookup. Only actual player behavior stays host-bound.
struct BaseOperations {
    void* context;
    int (__cdecl *as_player)(void*,void*,void**) noexcept;
    int (__cdecl *activate)(void*,void*) noexcept;
    int (__cdecl *fresh_game)(void*,void*) noexcept;
};

// Each leaf requires a functioning authoritative owner implementation.
// No "success" placeholders may be bound in place of game behavior.
struct Bindings {
    void* context;
    int (__cdecl *base_client_active)(void*,void* edict,bool loaded_game) noexcept;
    int (__cdecl *sort_simulation_thinks)(void*) noexcept;
    // Either one authoritative host sort callback OR the independent
    // owned-index sorting state and its time resolver, never both.
    native_simthink::State* native_sort_state;
    const native_simthink::Bindings* native_sort_bindings;
    // The host implements the engine's null-edict fallback and the
    // Edict->GetUnknown/GetBaseEntity resolution. nullptr player is
    // a valid result, forwarded to both following notifications.
    int (__cdecl *resolve_player)(void*,void* edict,void** player) noexcept;
    // Alternative independently owned identity graph. Never combine with
    // a foreign player resolver: only one owner supplies the player.
    const native_client_player::Registry* native_players;
    const native_client_player::Bindings* native_player_bindings;
    int (__cdecl *refresh_looping_sounds)(void*,void* player) noexcept;
    int (__cdecl *scene_client_active)(void*,void* player) noexcept;
    const native_restore_completion::Bindings* restore;
    // Exclusive alternative to base_client_active. Requires native_players
    // and native_player_bindings, and the same registry for both lookups.
    const BaseOperations* native_base=nullptr;
};

struct Result {
    unsigned completed,aborted,base_called,restore_called,sorted,
        native_sort_used,player_resolved,sound_checked,scene_notified,
        native_player_used;
    void* player;
    native_restore_completion::Result restore;
    native_simthink::Result sort;
    native_client_player::Result player_lookup;
    unsigned native_base_used;
    native_base_client_active::Result base;
};

// Integration-only status API: no claim to the retail virtual method
// ABI or actual game engine execution.
using Invoke=int (__cdecl *)(State*,native_level::State*,
    const native_level::Bindings*,void* edict,bool loaded_game,
    const Bindings*,Result*) noexcept;
}
