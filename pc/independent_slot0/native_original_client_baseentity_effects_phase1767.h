#pragma once
// Phase1767 fixture-only m_fEffects CDECL receive adapter. The original
// 0x240C90B0 renderer invalidation must never execute here.
#include "sin_compat/original_client_baseentity_effects_phase1767.hpp"
#include "native_original_client_baseentity_simtime_phase1766.h"
#include "native_original_client_baseentity_default_int_phase1765.h"
#include "native_original_client_world_recvprops_phase1756.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

namespace sin_independent::native_original_client_baseentity_effects_phase1767 {
namespace src=sin_compat::original_client_baseentity_effects_phase1767;
namespace before=sin_independent::native_original_client_baseentity_default_int_phase1765;
namespace rx=sin_independent::native_original_client_world_recvprops_phase1756;
struct Session final {
    src::Host host{};
    std::array<src::Event,64u> events{};
    unsigned count=0u;
    bool active=false;
};
inline thread_local Session session{};
inline void Observe(void* user,src::Event kind) noexcept {
    auto* const item=static_cast<Session*>(user);
    if(!item || item->count>=item->events.size())std::abort();
    item->events[item->count++]=kind;
}
inline bool Install(void* entity,std::size_t entityBytes) noexcept {
    if(!before::session.active || !entity ||
       entityBytes!=src::kEntityBytes ||
       entity!=before::session.owner ||
       entityBytes!=before::session.ownerBytes)return false;
    session=Session{};
    session.host={static_cast<std::uint8_t*>(entity),entityBytes,
                  Observe,&session};
    session.active=src::Valid(session.host);
    return session.active;
}
inline unsigned ReadEvent(unsigned index) noexcept {
    if(!session.active)return 0u;
    if(index==0u)return session.count;
    if(index>session.count)return 0u;
    return static_cast<unsigned>(session.events[index-1u]);
}
inline void __cdecl SourceEffectsToHost(
    const rx::NativeProxyData* data,void* entity,void* output) noexcept {
    if(!session.active || !data || !data->prop ||
       data->prop->type!=rx::RecvType::Int ||
       data->prop->fieldOffset!=static_cast<std::int32_t>(
                                             src::kEffectsFieldOffset) ||
       entity!=session.host.entity ||
       output!=session.host.entity+src::kEffectsFieldOffset ||
       src::ApplyEffects(session.host,data->value.integer)==src::Result::Refused)
        std::abort();
}
static_assert(sizeof(rx::NativeProxyData)==24u);
static_assert(!src::CanPublishRetailEffectsProxy());
}
