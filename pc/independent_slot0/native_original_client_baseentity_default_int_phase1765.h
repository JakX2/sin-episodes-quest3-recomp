#pragma once
// Phase1765: source-authenticated 7 DWORD + 1 byte default RecvProxy.
// Strictly test-only CDECL callbacks on host-owned 1200-byte entity.
// No engine network decoder; ordinary client.dll stays unchanged.
#include "sin_compat/original_client_baseentity_default_int_phase1765.hpp"
#include "native_original_client_collision_bounds_phase1764.h"
#include "native_original_client_world_recvprops_phase1756.h"
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace sin_independent::native_original_client_baseentity_default_int_phase1765 {
namespace src=sin_compat::original_client_baseentity_default_int_phase1765;
namespace before=sin_independent::native_original_client_collision_bounds_phase1764;
namespace rx=sin_independent::native_original_client_world_recvprops_phase1756;
struct Session final {
    std::uint8_t* owner=nullptr;
    std::size_t ownerBytes=0u;
    bool active=false;
};
inline thread_local Session session{};
inline bool Install(void* entity,std::size_t length) noexcept {
    if(!before::session.active || !entity ||
       length!=src::kOwnerSize ||
       entity!=before::session.host.entity ||
       length!=before::session.host.entityBytes)return false;
    session={static_cast<std::uint8_t*>(entity),length,true};
    return true;
}
inline const src::Field* VerifySourceOutput(
    const rx::NativeProxyData* data,void* entity,void* output,
    std::uint8_t expectedWidth) noexcept {
    if(!session.active || !data || !data->prop ||
       entity!=session.owner || !output)return nullptr;
    for(const auto& prop:src::kFields) {
        if(prop.width!=expectedWidth)continue;
        if(data->prop->fieldOffset!=static_cast<std::int32_t>(prop.offset))
            continue;
        if(output!=session.owner+prop.offset)continue;
        if(prop.offset+prop.width>session.ownerBytes)continue;
        return &prop;
    }
    return nullptr;
}
inline void __cdecl SourceDefaultDwordToHost(
    const rx::NativeProxyData* data,void* entity,void* output) noexcept {
    if(!VerifySourceOutput(data,entity,output,4u))std::abort();
    std::memcpy(output,&data->value.integer,4u);
}
inline void __cdecl SourceDefaultByteToHost(
    const rx::NativeProxyData* data,void* entity,void* output) noexcept {
    if(!VerifySourceOutput(data,entity,output,1u))std::abort();
    *static_cast<std::uint8_t*>(output)=
        static_cast<std::uint8_t>(data->value.integer);
}
static_assert(sizeof(rx::NativeProxyData)==24u);
static_assert(!src::CanPublishRetailBaseDefaults());
}
