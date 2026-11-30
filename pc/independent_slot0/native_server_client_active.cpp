// Independent test-only composition of active-client and savegame restore
// stages. The verified Source-era client activation contract uses this order.
// Requires real host bindings for each remaining engine/game callback.
// No retail code address, imported game DLL or vtable mutation.
#include "native_server_client_active.h"
#include <cstdint>

extern "C" int __cdecl SiN_InvokeServerRestoreCompletion(
    sin_port::native_level::State*,
    const sin_port::native_level::Bindings*,
    const sin_port::native_restore_completion::Bindings*,
    sin_port::native_restore_completion::Result*) noexcept;
extern "C" int __cdecl SiN_InvokeIndependentSimThinkSort(
    sin_port::native_simthink::State*,
    const sin_port::native_simthink::Bindings*,
    sin_port::native_simthink::Result*) noexcept;
extern "C" int __cdecl SiN_InvokeIndependentClientPlayerResolve(
    const sin_port::native_client_player::Registry*,
    void*,const sin_port::native_client_player::Bindings*,
    sin_port::native_client_player::Result*) noexcept;

namespace sin_port::native_client_active {
namespace {
int invoke(State* lifecycle,native_level::State* level,
           const native_level::Bindings* owner,void* edict,bool loaded_game,
           const Bindings* hooks,Result* result) noexcept {
    if(!result)return 0;
    *result={};
    if(!lifecycle||!level||!owner||!hooks||!hooks->restore||
       lifecycle->busy||lifecycle->failed||level->failed||level->busy||
       !level->transition||!level->startup||
       !level->startup->game_init_complete||!level->level_ready||
       // Exactly one base activation route. The native base shares the
       // later owned identity graph and uses the DLL's own resolver.
       (static_cast<bool>(hooks->base_client_active)==static_cast<bool>(hooks->native_base))||
       (hooks->native_base&&(!hooks->native_players||!hooks->native_player_bindings||
        !hooks->native_base->as_player||!hooks->native_base->activate||
        (!loaded_game&&!hooks->native_base->fresh_game)||
        (!edict&&!hooks->native_player_bindings->null_edict)||
        lifecycle->base.busy||lifecycle->base.failed))||
       // One unambiguous sorting route only. Native state is never
       // silently ignored in favor of a foreign callback.
       (!hooks->sort_simulation_thinks &&
        (!hooks->native_sort_state||!hooks->native_sort_bindings))||
       (hooks->sort_simulation_thinks &&
        (hooks->native_sort_state||hooks->native_sort_bindings))||
       (!hooks->resolve_player &&
        (!hooks->native_players||!hooks->native_player_bindings))||
       (hooks->resolve_player &&
        (hooks->native_players||hooks->native_player_bindings))||
       !hooks->refresh_looping_sounds||!hooks->scene_client_active)
        return 0;

    // Owner callbacks below are allowed to register or uninstall hooks.
    // Copy the admitted callback table before making any calls, so a
    // valid entry-time binding cannot turn into a null later-stage call.
    // The host still pins each referenced callback context/state.
    const Bindings prepared=*hooks;
    hooks=&prepared;
    const auto player_lookup=hooks->native_player_bindings?
        *hooks->native_player_bindings:native_client_player::Bindings{};

    lifecycle->busy=true;
    auto abort=[&]() noexcept -> int {
        lifecycle->busy=false;
        lifecycle->failed=true;
        // A callback may already have changed game state. Refuse retries.
        level->failed=true;
        result->aborted=1;
        return 0;
    };

    // ClientActive's base game/player behavior precedes completion of
    // pending savegame restoration. Select the independent model or the
    // authoritative host callback, never both.
    if(hooks->native_base) {
        const auto& base=*hooks->native_base;
        const native_base_client_active::Bindings bindings{
            base.context,hooks->native_players,&player_lookup,
            SiN_InvokeIndependentClientPlayerResolve,base.as_player,
            base.activate,base.fresh_game};
        result->native_base_used=1;
        if(!native_base_client_active::invoke(&lifecycle->base,&bindings,
                edict,loaded_game,&result->base))return abort();
    } else if(!hooks->base_client_active(hooks->context,edict,loaded_game))
        return abort();
    result->base_called=1;

    // The independently owned saved-entity and game-system work completes
    // here before sort, sound and scene notifications. In the non-restore
    // path the inner function is a healthy no-op, not another activation.
    if(!SiN_InvokeServerRestoreCompletion(level,owner,hooks->restore,
                                          &result->restore))
        return abort();
    result->restore_called=1;

    if(hooks->native_sort_state) {
        if(!SiN_InvokeIndependentSimThinkSort(hooks->native_sort_state,
                hooks->native_sort_bindings,&result->sort))
            return abort();
        result->native_sort_used=1;
    } else if(!hooks->sort_simulation_thinks(hooks->context))
        return abort();
    result->sorted=1;

    void* player=nullptr;
    if(hooks->native_players) {
        if(!SiN_InvokeIndependentClientPlayerResolve(hooks->native_players,
                edict,&player_lookup,&result->player_lookup))
            return abort();
        player=result->player_lookup.player;
        result->native_player_used=1;
    } else if(!hooks->resolve_player(hooks->context,edict,&player))
        return abort();
    result->player=player;
    result->player_resolved=1;

    if(!hooks->refresh_looping_sounds(hooks->context,player))
        return abort();
    result->sound_checked=1;

    if(!hooks->scene_client_active(hooks->context,player))
        return abort();
    result->scene_notified=1;

    lifecycle->busy=false;
    ++lifecycle->successful_calls;
    result->completed=1;
    return 1;
}
} // namespace
} // namespace sin_port::native_client_active

#pragma comment(linker,"/EXPORT:SiN_InvokeIndependentServerClientActive=_SiN_InvokeIndependentServerClientActive")
extern "C" __declspec(dllexport) int __cdecl SiN_InvokeIndependentServerClientActive(
    sin_port::native_client_active::State* lifecycle,
    sin_port::native_level::State* level,
    const sin_port::native_level::Bindings* owner,
    void* edict,bool loaded_game,
    const sin_port::native_client_active::Bindings* hooks,
    sin_port::native_client_active::Result* result) noexcept {
    return sin_port::native_client_active::invoke(
        lifecycle,level,owner,edict,loaded_game,hooks,result);
}
