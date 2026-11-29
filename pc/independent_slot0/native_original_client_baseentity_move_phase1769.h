#pragma once
// Phase1769: exact original 28B movetype and 18B movecollide CDECL
// callbacks, isolated to host-owned 1200-byte synthetic PE32 fixture.
// No engine, virtual service or retail network decoder required.
#include "sin_compat/original_client_baseentity_move_phase1769.hpp"
#include "native_original_client_baseentity_everytick_phase1768.h"
#include "native_original_client_world_recvprops_phase1756.h"
#include <cstddef>
#include <cstdint>
#include <cstdlib>

namespace sin_independent::native_original_client_baseentity_move_phase1769 {
namespace src=sin_compat::original_client_baseentity_move_phase1769;
namespace before=sin_independent::native_original_client_baseentity_everytick_phase1768;
namespace rx=sin_independent::native_original_client_world_recvprops_phase1756;
struct Session final {
    std::uint8_t* entity=nullptr;
    std::size_t entityBytes=0u;
    bool active=false;
};
inline thread_local Session session{};
inline bool Install(void* entity,std::size_t entityBytes) noexcept {
    if(!before::session.active || !entity ||
       entityBytes!=src::kEntityBytes ||
       entity!=before::session.host.entity ||
       entityBytes!=before::session.host.entityBytes)return false;
    session={static_cast<std::uint8_t*>(entity),entityBytes,true};
    return true;
}
inline bool Trusted(const rx::NativeProxyData* input,void* entity,
                    void* output) noexcept {
    return session.active && input && input->prop &&
           input->prop->type==rx::RecvType::Int &&
           input->prop->fieldOffset==0 &&
           entity==session.entity && output==session.entity;
}
inline void __cdecl SourceMoveTypeToHost(
    const rx::NativeProxyData* input,void* entity,void* output) noexcept {
    if(!Trusted(input,entity,output) ||
       !src::TryApplyMoveType(entity,session.entityBytes,
                              input->value.integer))
        std::abort();
}
inline void __cdecl SourceMoveCollideToHost(
    const rx::NativeProxyData* input,void* entity,void* output) noexcept {
    if(!Trusted(input,entity,output) ||
       !src::TryApplyMoveCollide(entity,session.entityBytes,
                                 input->value.integer))
        std::abort();
}
static_assert(sizeof(rx::NativeProxyData)==24u);
static_assert(!src::CanPublishRetailMoveProxies());
}
