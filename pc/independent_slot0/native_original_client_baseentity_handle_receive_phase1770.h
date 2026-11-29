#pragma once
// Phase1770: source-identical 49-byte EHANDLE callback behavior for
// three DT_BaseEntity fields. The original CDECL callback consumes
// pData->value.integer and pOut. No engine entity registry is called.
// This host adaptation additionally requires a previously installed,
// exactly 1200-byte synthetic entity and correctly bounded pOut.
#include "sin_compat/original_client_baseentity_handle_receive_phase1770.hpp"
#include "native_original_client_baseentity_move_phase1769.h"
#include "native_original_client_world_recvprops_phase1756.h"
#include <cstddef>
#include <cstdint>
#include <cstdlib>

namespace sin_independent::native_original_client_baseentity_handle_receive_phase1770 {
namespace src=sin_compat::original_client_baseentity_handle_receive_phase1770;
namespace before=sin_independent::native_original_client_baseentity_move_phase1769;
namespace rx=sin_independent::native_original_client_world_recvprops_phase1756;
struct Session final {
    std::uint8_t* entity=nullptr;
    std::size_t entityBytes=0u;
    bool active=false;
};
inline thread_local Session session{};
inline bool Install(void* entity,std::size_t bytes) noexcept {
    if(!before::session.active || !entity ||
       bytes!=src::kSyntheticOwnerBytes ||
       entity!=before::session.entity ||
       bytes!=before::session.entityBytes)return false;
    session={static_cast<std::uint8_t*>(entity),bytes,true};
    return true;
}
inline const src::Field* VerifyField(
    const rx::NativeProxyData* data,
    void* entity,void* output,bool moveParent) noexcept {
    if(!session.active || !data || !data->prop ||
       data->prop->type!=rx::RecvType::Int ||
       entity!=session.entity || !output)return nullptr;
    for(const auto& item:src::kFields) {
        if((item.kind==src::Kind::MoveParent)!=moveParent)continue;
        if(data->prop->fieldOffset!=static_cast<std::int32_t>(item.offset))
            continue;
        if(output!=session.entity+item.offset)continue;
        if(item.offset+4u>session.entityBytes)continue;
        return &item;
    }
    return nullptr;
}
inline void __cdecl SourceOwnerEffectHandleToHost(
    const rx::NativeProxyData* data,void* entity,void* output) noexcept {
    const auto* const item=VerifyField(data,entity,output,false);
    if(!item || !src::TryApply(item->baseSlot,data->value.integer,
                               entity,session.entityBytes))
        std::abort();
}
inline void __cdecl SourceMoveParentHandleToHost(
    const rx::NativeProxyData* data,void* entity,void* output) noexcept {
    const auto* const item=VerifyField(data,entity,output,true);
    if(!item || !src::TryApply(item->baseSlot,data->value.integer,
                               entity,session.entityBytes))
        std::abort();
}
static_assert(sizeof(rx::NativeProxyData)==24u);
static_assert(!src::CanPublishRetailHandleProxies());
}
