#pragma once
// Phase1763 fixture-only CDECL adapter: source PE32 solid recv callback.
// Real engine entity registry and virtual callbacks must remain disabled.
#include "sin_compat/original_client_collision_solid_phase1763.hpp"
#include "native_original_client_collision_solidflags_phase1762.h"
#include "native_original_client_world_recvprops_phase1756.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
namespace sin_independent::native_original_client_collision_solid_phase1763 {
namespace src=sin_compat::original_client_collision_solid_phase1763;
namespace before=sin_independent::native_original_client_collision_solidflags_phase1762;
namespace rx=sin_independent::native_original_client_world_recvprops_phase1756;
struct Session final {
    src::Host host{};
    std::array<src::RegistryObservation,16u> registry{};
    std::array<src::Event,128u> events{};
    unsigned n=0u;
    bool active=false;
};
inline thread_local Session session{};
inline void Record(void* self,src::Event e) noexcept {
    auto* const item=static_cast<Session*>(self);
    if(!item || item->n>=item->events.size())std::abort();
    item->events[item->n++]=e;
}
inline bool Install(void* owner,std::size_t ownerBytes) noexcept {
    if(!before::session.active || !owner ||
       ownerBytes!=before::c16::kOwnerTotalBytes ||
       before::session.host.entity!=owner ||
       before::session.host.entityBytes!=ownerBytes)
       return false;
    session=Session{};
    auto* bytes=static_cast<std::uint8_t*>(owner);
    session.host={bytes,ownerBytes,
        bytes+before::c16::kCollisionObjectOffset,
        src::c::kCollisionObjectBytes,
        session.registry.data(),session.registry.size(),&Record,&session};
    session.active=src::Valid(session.host);
    return session.active;
}
inline bool ConfigureProbe(unsigned mode) noexcept {
    if(!session.active || mode>4u)return false;
    // Mode 0: empty entry; 1: match/probe==1; 2: match/probe!=1;
    // Mode 3: match/unknown probe; 4: stale serial, never probe.
    session.registry.fill(src::RegistryObservation{});
    auto& e=session.registry[7u];
    e.serial=mode==4u?0x1233u:0x1234u;
    e.entityPresent=(mode!=0u);
    e.probeKnown=(mode==1u || mode==2u || mode==4u);
    e.probeValue=mode==1u?1u:0u;
    session.n=0u;
    return true;
}
inline unsigned ReadEvent(unsigned index) noexcept {
    if(!session.active)return 0u;
    if(index==0u)return session.n;
    if(index>session.n)return 0u;
    return static_cast<unsigned>(session.events[index-1u]);
}
inline void __cdecl SourceSolidToHost(
    const rx::NativeProxyData* data,void* pStruct,void* pOut) noexcept {
    if(!session.active || !data ||
       pStruct!=session.host.collision ||
       pOut!=session.host.collision+src::kFieldOffset ||
       !src::Valid(session.host) ||
       src::ApplySolid(session.host,data->value.integer)==src::Result::Refused)
        std::abort();
}
static_assert(sizeof(rx::NativeProxyData)==24u);
static_assert(!src::CanPublishRetailSolidProxy());
}
