// Independently authored player resolution from caller-owned identity graph.
// No retail edict memory, unknown vtable, Source DLL state or hardcoded RVA.
#include "native_server_client_player_resolve.h"

namespace sin_port::native_client_player {
namespace {
int resolve(const Registry* registry,void* supplied_edict,
            const Bindings* hooks,Result* result) noexcept {
    if(!result)return 0;
    *result={};
    if(!registry||registry->count>maximum_entries||
       (registry->count&&!registry->entries))
        return 0;
    // Snapshot the registry bounds/pointer before invoking the host's
    // null-edict fallback. A reentrant host may mutate the owner registry:
    // never iterate a substituted storage buffer with an unchecked count.
    const auto* const entries=registry->entries;
    const unsigned count=registry->count;
    void* selected=supplied_edict;
    if(!selected) {
        if(!hooks||!hooks->null_edict||
           !hooks->null_edict(hooks->context,&selected))
            return 0;
        result->fallback_called=1;
        if(registry->entries!=entries||registry->count!=count)return 0;
    }
    // The verified outer caller accepts an engine-selected null edict
    // and subsequently passes null to both post-activation hooks.
    if(!selected){result->completed=1;return 1;}

    // Refuse ambiguous or missing owned identity. A copied raw edict
    // pointer or an unverified original unknown vtable is not enough.
    const Entry* selected_entry=nullptr;
    for(unsigned i=0;i<count;++i) {
        const auto& entry=entries[i];
        if(entry.edict!=selected)continue;
        if(selected_entry)return 0;
        selected_entry=&entry;
    }
    if(!selected_entry)return 0;
    result->entry_found=1;
    // The source callback checks the edict's unknown pointer before its
    // GetBaseEntity virtual call. A null unknown produces a null player.
    if(selected_entry->server_unknown) {
        result->unknown_present=1;
        result->player=selected_entry->base_entity;
    }
    result->completed=1;
    return 1;
}
} // namespace
} // namespace sin_port::native_client_player

#pragma comment(linker,"/EXPORT:SiN_InvokeIndependentClientPlayerResolve=_SiN_InvokeIndependentClientPlayerResolve")
extern "C" __declspec(dllexport) int __cdecl SiN_InvokeIndependentClientPlayerResolve(
    const sin_port::native_client_player::Registry* registry,
    void* supplied_edict,
    const sin_port::native_client_player::Bindings* hooks,
    sin_port::native_client_player::Result* result) noexcept {
    return sin_port::native_client_player::resolve(registry,supplied_edict,hooks,result);
}
