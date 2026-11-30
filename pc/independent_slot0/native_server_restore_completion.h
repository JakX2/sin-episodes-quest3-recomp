#pragma once
// Original-free independent server restoration completion.
// This is an opt-in native test export, not the original engine's
// ServerGameClients003 slot2 ABI. Do not install it as a retail callback.
#include "native_server_level.h"
#include "server_entity_handle_core.h"

namespace sin_port::native_restore_completion {
inline constexpr char export_name[]="SiN_InvokeServerRestoreCompletion";

// The owner supplies a live independently maintained handle registry and
// real callbacks. A non-null no-op replacement is NOT valid restoration.
struct Bindings {
    void* context;
    const sin_independent::EntityHandleEntry* entries;
    unsigned entry_count;
    int (__cdecl *restore_entity)(void*,void*) noexcept;
    int (__cdecl *restore_system)(void*,void*) noexcept;
};

struct Result {
    unsigned completed,inactive,aborted,handles_seen,handles_skipped,
        entities_restored,systems_restored,scopes_entered,scopes_closed,
        vector_released,flag_cleared,cleanup_called,activated;
    native_level::Result activation;
};

// All state pointers must reference one independent owner. This function
// neither reads nor patches original server DLL memory.
using Invoke=int (__cdecl *)(native_level::State*,const native_level::Bindings*,
    const Bindings*,Result*) noexcept;
}
