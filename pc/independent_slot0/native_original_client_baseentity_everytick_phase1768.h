#pragma once
// Phase1768: the two original 0x241A8CF0 byte custom receive leaves,
// separately compiled host-owned Win32 test fixture. Never call original
// virtual+0x44 or 0x240C8F00: only emit audited ordered requests.
#include "sin_compat/original_client_baseentity_everytick_phase1768.hpp"
#include "native_original_client_baseentity_effects_phase1767.h"
#include "native_original_client_world_recvprops_phase1756.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

namespace sin_independent::native_original_client_baseentity_everytick_phase1768 {
namespace src=sin_compat::original_client_baseentity_everytick_phase1768;
namespace before=sin_independent::native_original_client_baseentity_effects_phase1767;
namespace rx=sin_independent::native_original_client_world_recvprops_phase1756;
struct Event final {src::Kind kind;src::Event event;};
struct Session final {
    src::Host host{};
    std::array<Event,128u> events{};
    unsigned count=0u;
    bool active=false;
};
inline thread_local Session session{};
inline void Record(void* self,src::Kind kind,src::Event ev) noexcept {
    auto* const item=static_cast<Session*>(self);
    if(!item || item->count>=item->events.size())std::abort();
    item->events[item->count++]={kind,ev};
}
inline bool Install(void* entity,std::size_t entityBytes) noexcept {
    if(!before::session.active || !entity ||
       entityBytes!=src::kEntityBytes ||
       entity!=before::session.host.entity ||
       entityBytes!=before::session.host.entityBytes)return false;
    session=Session{};
    session.host={static_cast<std::uint8_t*>(entity),entityBytes,
                  Record,&session};
    session.active=src::Valid(session.host);
    return session.active;
}
inline unsigned ReadEvent(unsigned index) noexcept {
    if(!session.active)return 0u;
    if(index==0u)return session.count;
    if(index>session.count)return 0u;
    const auto& e=session.events[index-1u];
    return 10u*static_cast<unsigned>(e.kind)+
           static_cast<unsigned>(e.event);
}
inline void __cdecl SourceEveryTickToHost(
    const rx::NativeProxyData* input,void* entity,void* output) noexcept {
    if(!session.active || !input || !input->prop ||
       input->prop->type!=rx::RecvType::Int ||
       entity!=session.host.entity)
        std::abort();
    const auto offset=static_cast<std::size_t>(input->prop->fieldOffset);
    src::Kind kind{};
    if(offset==src::kSimulatedOffset)
        kind=src::Kind::SimulatedEveryTick;
    else if(offset==src::kAnimatedOffset)
        kind=src::Kind::AnimatedEveryTick;
    else std::abort();
    if(output!=session.host.entity+offset ||
       src::ApplyEveryTick(session.host,kind,
                           input->value.integer)==src::Result::Refused)
        std::abort();
}
static_assert(sizeof(rx::NativeProxyData)==24u);
static_assert(!src::CanPublishRetailEveryTickProxies());
}
