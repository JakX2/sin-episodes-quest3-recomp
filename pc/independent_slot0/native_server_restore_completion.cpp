// Completes the independent level-load restore phase, then invokes the
// existing independent server activation. No original DLL function pointers,
// game objects or absolute source addresses are used here.
#include "native_server_restore_completion.h"
#include <cstdint>
#include <cstring>

extern "C" const sin_port::native_level::Api* __cdecl
SiN_GetServerLevelApi(std::uint32_t,std::uint32_t) noexcept;

namespace sin_port::native_restore_completion {
namespace {
constexpr unsigned kRestoreEntityFlagsOffset=0xb8;
constexpr unsigned kRestoreEntityFlagsSize=kRestoreEntityFlagsOffset+sizeof(std::uint32_t);

int complete(native_level::State* state,const native_level::Bindings* owner,
    const Bindings* hooks,Result* output) noexcept {
    if(!output)return 0;
    *output={};
    if(!state||!state->transition)return 0;
    // A previous partial completion may have cleared the restore bit before
    // cleanup/activation failed. Never convert that failed state into success.
    // Reentrant callers are likewise refused, including the inactive path.
    if(state->busy||state->failed)return 0;
    // The original completion helper is idempotent only for a healthy owner.
    if(!*state->transition){output->inactive=output->completed=1;return 1;}
    if(!owner||!hooks||!state->startup||!state->startup->game_init_complete||
       !state->level_ready||state->busy||state->failed||state->activation_attempted||
       !hooks->restore_entity||!hooks->restore_system||
       !owner->entity_scope||!owner->extent||!owner->cleanup||
       state->transition_count<0||state->transition_capacity<0||
       state->transition_count>state->transition_capacity||
       state->transition_count>static_cast<int>(sin_independent::kEntityHandleCapacity)||
       state->transition_grow < -1||
       (state->transition_count&&!state->transition_vector)||
       hooks->entry_count>sin_independent::kEntityHandleCapacity||
       (!hooks->entries&&hooks->entry_count)||
       (state->transition_vector&&state->transition_grow!=-1&&!owner->release))
        return 0;

    // Keep admitted callbacks and their contexts stable through scope close,
    // system restoration, cleanup and activation. Owners may unregister
    // callbacks during entity restore but must pin referenced storage.
    const native_level::Bindings prepared_owner=*owner;
    const Bindings prepared_hooks=*hooks;
    owner=&prepared_owner;
    hooks=&prepared_hooks;

    const unsigned initial_count=static_cast<unsigned>(state->transition_count);
    const sin_independent::EntityHandleView registry(hooks->entries,hooks->entry_count);
    state->busy=true;
    auto abort=[&]() noexcept -> int {
        state->busy=false;
        state->failed=true; // callbacks may have partially mutated the world
        output->aborted=1;
        return 0; // no retry or invented rollback
    };
    auto scoped=[&](int (__cdecl *callback)(void*,void*) noexcept,void* entity) noexcept -> bool {
        if(!owner->entity_scope(owner->context,true))return false;
        ++output->scopes_entered;
        const bool ok=callback(hooks->context,entity)!=0;
        // A callback failure must not leave the engine scope open.
        const bool closed=owner->entity_scope(owner->context,false)!=0;
        if(closed)++output->scopes_closed;
        return ok&&closed;
    };

    // Walk indices in reverse, reloading the current vector pointer and
    // individual handle on each iteration. A snapshot would miss callbacks
    // which modify a handle that has not yet been visited.
    for(unsigned i=initial_count;i>0;--i) {
        if(!state->transition_vector||state->transition_count<static_cast<int>(i)||
           state->transition_capacity<static_cast<int>(i))
            return abort();
        std::uint32_t handle=0;
        std::memcpy(&handle,
            static_cast<const unsigned char*>(state->transition_vector)+(i-1)*sizeof(handle),
            sizeof(handle));
        ++output->handles_seen;
        void* entity=registry.Resolve(handle);
        if(!entity){++output->handles_skipped;continue;}
        unsigned bytes=0;
        if(!owner->extent(owner->context,entity,&bytes)||bytes<kRestoreEntityFlagsSize)
            return abort();
        std::uint32_t flags=0;
        std::memcpy(&flags,static_cast<const unsigned char*>(entity)+kRestoreEntityFlagsOffset,sizeof(flags));
        if((flags&2u)!=0u){++output->handles_skipped;continue;}
        if(!scoped(hooks->restore_entity,entity))return abort();
        ++output->entities_restored;
    }
    // Clear vector ownership after entity restore, preserving externally
    // managed storage on the explicitly indicated sentinel grow mode.
    state->transition_count=0;
    if(state->transition_grow!=-1){
        if(state->transition_vector){
            if(!owner->release(owner->context,state->transition_vector))return abort();
            output->vector_released=1;
        }
        state->transition_vector=nullptr;
        state->transition_capacity=0;
    }
    state->transition_cache=state->transition_vector;

    // The original takes the system-count snapshot only when dispatch
    // starts. Entity restoration and vector release callbacks can register
    // systems; a count captured before them silently drops notifications.
    // Freeze the count for the loop, but keep the entries live.
    const unsigned system_count=state->startup->registry.count;
    if(system_count>native_server_startup::registry_limit)return abort();
    // OnRestore must observe the restore byte still set.
    for(unsigned i=0;i<system_count;++i) {
        void* system=state->startup->registry.systems[i];
        if(!system||!scoped(hooks->restore_system,system))return abort();
        ++output->systems_restored;
    }

    *state->transition=false;
    output->flag_cleared=1;
    if(!owner->cleanup(owner->context))return abort();
    output->cleanup_called=1;

    // Delegate the existing independent server activation, not a guessed
    // replacement for the outer engine interface method.
    state->busy=false;
    const auto* api=SiN_GetServerLevelApi(1,sizeof(native_level::Api));
    if(!api||!api->server_activate||
       !api->server_activate(state,owner,&output->activation))
        return abort();
    output->activated=output->activation.activated;
    output->completed=1;
    return 1;
}
} // namespace
} // namespace sin_port::native_restore_completion

#pragma comment(linker,"/EXPORT:SiN_InvokeServerRestoreCompletion=_SiN_InvokeServerRestoreCompletion")
extern "C" __declspec(dllexport) int __cdecl SiN_InvokeServerRestoreCompletion(
    sin_port::native_level::State* state,
    const sin_port::native_level::Bindings* owner,
    const sin_port::native_restore_completion::Bindings* hooks,
    sin_port::native_restore_completion::Result* output) noexcept {
    return sin_port::native_restore_completion::complete(state,owner,hooks,output);
}
