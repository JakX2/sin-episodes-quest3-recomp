#pragma once
// Original-free, independently owned edict -> server-unknown -> player view.
// Source-era ClientActive gets an edict (possibly null), then the server
// unknown object's GetBaseEntity result. This host model represents those
// identities in caller-owned entries and never dereferences retail memory.
// It is NOT the original Source edict/IServerUnknown layout or vtable ABI.
namespace sin_port::native_client_player {
inline constexpr char export_name[]="SiN_InvokeIndependentClientPlayerResolve";
inline constexpr unsigned maximum_entries=4096;

struct Entry {
    void* edict;
    void* server_unknown;
    void* base_entity;
};
struct Registry {
    const Entry* entries;
    unsigned count;
};
struct Bindings {
    void* context;
    // The engine equivalent of PEntityOfEntIndex(0) is only needed when
    // ClientActive's edict argument is null. The host owns that lookup.
    int (__cdecl *null_edict)(void*,void** edict) noexcept;
};
struct Result {
    unsigned completed,fallback_called,entry_found,unknown_present;
    void* player;
};
using Invoke=int (__cdecl *)(const Registry*,void*,const Bindings*,Result*) noexcept;
} // namespace sin_port::native_client_player
