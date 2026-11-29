#pragma once
// Phase1762: fixture-only native x86 CDECL adapter for original 18B
// receive stub -> 115B solidflags setter semantics. NO retail engine calls.
#include "sin_compat/original_client_collision_solidflags_phase1762.hpp"
#include "native_original_client_world_recvprops_phase1756.h"
#include "native_original_client_collision_change_phase1761.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
namespace sin_independent::native_original_client_collision_solidflags_phase1762 {
namespace src=sin_compat::original_client_collision_solidflags_phase1762;
namespace c16=sin_independent::native_original_client_collision_change_phase1761;
namespace rx=sin_independent::native_original_client_world_recvprops_phase1756;
inline constexpr std::size_t kMaxEvents=256u;
struct Session final {
    src::Host host{};
    std::array<src::Event,kMaxEvents> events{};
    unsigned n=0u;
    bool active=false;
};
inline thread_local Session session{};
inline void Record(void* self,src::Event kind) noexcept {
    auto* const item=static_cast<Session*>(self);
    if(!item || item->n>=kMaxEvents)std::abort();
    item->events[item->n++]=kind;
}
inline bool Install(void* owner,std::size_t ownerBytes) noexcept {
    if(!owner || ownerBytes!=c16::kOwnerTotalBytes) return false;
    // Never accept an independent pointer with unknown length. The
    // surrounding independently installed synthetic test fixture owns it.
    if(!c16::session.active || c16::session.host.entity!=owner ||
       c16::session.host.entityBytes!=ownerBytes)return false;
    session=Session{};
    auto* bytes=static_cast<std::uint8_t*>(owner);
    session.host={bytes,ownerBytes,bytes+c16::kCollisionObjectOffset,
        src::previous::kCollisionObjectBytes,&Record,&session};
    session.active=src::Valid(session.host);
    return session.active;
}
inline unsigned ReadEvent(unsigned index) noexcept {
    if(!session.active)return 0u;
    if(index==0u)return session.n;
    if(index>session.n)return 0u;
    return static_cast<unsigned>(session.events[index-1u]);
}
inline void __cdecl SourceSolidFlagsToHost(
    const rx::NativeProxyData* data,void* pStruct,void* output) noexcept {
    // The original CDECL adapter ignores its third pOut argument. Our
    // host-only fixture requires it to designate the bounded WORD field
    // so accidental miswired calls fail closed rather than use game memory.
    if(!session.active || !data ||
       pStruct!=session.host.collision ||
       output!=session.host.collision+src::kFieldOffset ||
       !src::Valid(session.host) ||
       src::ApplySolidFlags(session.host,data->value.integer)==src::Result::Refused)
        std::abort();
}
static_assert(sizeof(rx::NativeProxyData)==24u);
static_assert(!src::CanPublishRetailSolidFlagsProxy());
} // namespace
