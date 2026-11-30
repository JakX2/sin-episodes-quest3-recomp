#pragma once
// Independent, opt-in player activation model. Not a retail vtable method.
#include "native_server_client_player_resolve.h"

namespace sin_port::native_base_client_active {
namespace cp=sin_port::native_client_player;
struct State {bool busy=false,failed=false;};
struct Bindings {
    void* context;
    const cp::Registry* players;
    const cp::Bindings* lookup;
    cp::Invoke resolve;
    int (__cdecl *as_player)(void*,void*,void**) noexcept;
    int (__cdecl *activate)(void*,void*) noexcept;
    int (__cdecl *fresh_game)(void*,void*) noexcept;
};
struct Result {
    unsigned completed,aborted,converted,activated,fresh_game_called;
    cp::Result lookup;
    void* player;
};
// All contexts and referenced storage are pinned by the owner. Missing or
// non-player identities are refused in this model; retail null semantics
// are unverified. A callback failure latches the state until teardown.
inline int invoke(State* state,const Bindings* hooks,void* edict,
                  bool loaded_game,Result* result) noexcept {
    if(!result)return 0;
    *result={};
    if(!state||state->busy||state->failed||!hooks||!hooks->players||
       !hooks->resolve||!hooks->as_player||!hooks->activate||
       (!loaded_game&&!hooks->fresh_game)||
       (!edict&&(!hooks->lookup||!hooks->lookup->null_edict)))return 0;
    const Bindings b=*hooks;
    const cp::Bindings lookup=b.lookup?*b.lookup:cp::Bindings{};
    const auto* entries=b.players->entries;
    const auto count=b.players->count;
    const auto stable=[&]() noexcept {
        return b.players->entries==entries&&b.players->count==count;
    };
    state->busy=true;
    const auto abort=[&]() noexcept {
        state->busy=false;state->failed=true;result->aborted=1;return 0;
    };
    if(!b.resolve(b.players,edict,&lookup,&result->lookup)||
       !result->lookup.completed||!result->lookup.player||!stable())return abort();
    void* player=nullptr;
    if(!b.as_player(b.context,result->lookup.player,&player)||!player||!stable())
        return abort();
    result->converted=1;result->player=player;
    if(!b.activate(b.context,player))return abort();
    result->activated=1;
    if(!stable())return abort();
    if(!loaded_game) {
        if(!b.fresh_game(b.context,player))return abort();
        result->fresh_game_called=1;
        if(!stable())return abort();
    }
    state->busy=false;result->completed=1;return 1;
}
} // namespace sin_port::native_base_client_active
