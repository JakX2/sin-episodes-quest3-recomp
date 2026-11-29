#pragma once
// Phase1764: original two final DT_CollisionProperty Vec3 receive leaves,
// separately compiled host-only MSVC PE32 fixture, no real engine callbacks.
// Original getters are source-proven constant LEA, and original sqrt
// initial target is x87 FSQRT. Runtime pointer/fp-control are not bound;
// the test host explicitly approves a finite candidate radius.
#include "sin_compat/original_client_collision_bounds_phase1764.hpp"
#include "native_original_client_collision_solid_phase1763.h"
#include "native_original_client_world_recvprops_phase1756.h"
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace sin_independent::native_original_client_collision_bounds_phase1764 {
namespace src=sin_compat::original_client_collision_bounds_phase1764;
namespace before=sin_independent::native_original_client_collision_solid_phase1763;
namespace rx=sin_independent::native_original_client_world_recvprops_phase1756;
struct Session final {
    src::Host host{};
    std::array<src::Event,128u> events{};
    unsigned count=0u;
    bool active=false;
    bool allowHostRadius=true;
};
inline thread_local Session session{};
inline void Record(void* ptr,src::Event kind) noexcept {
    auto* const entry=static_cast<Session*>(ptr);
    if(!entry || entry->count>=entry->events.size())std::abort();
    entry->events[entry->count++]=kind;
}
inline bool ComputeHostRadius(void* ptr,const std::uint32_t* mn,
                              const std::uint32_t* mx,
                              std::uint32_t* output) noexcept {
    const auto* const entry=static_cast<Session*>(ptr);
    if(!entry || !entry->active || !entry->allowHostRadius ||
       !mn || !mx || !output)return false;
    double sum=0.0;
    for(unsigned i=0u;i<3u;++i) {
        float a=0.f,b=0.f;
        std::memcpy(&a,&mn[i],4u);
        std::memcpy(&b,&mx[i],4u);
        if(!std::isfinite(a) || !std::isfinite(b))return false;
        const double diff=static_cast<double>(b)-a;
        sum+=diff*diff;
    }
    const float input=static_cast<float>(sum);
    if(!std::isfinite(input))return false;
    const float radius=0.5f*std::sqrt(input);
    if(!std::isfinite(radius))return false;
    std::memcpy(output,&radius,4u);
    return true;
}
inline bool Install(void* owner,std::size_t ownerBytes) noexcept {
    if(!before::session.active || !owner ||
       ownerBytes!=before::before::c16::kOwnerTotalBytes ||
       before::session.host.entity!=owner ||
       before::session.host.entityBytes!=ownerBytes)
        return false;
    session=Session{};
    auto* const bytes=static_cast<std::uint8_t*>(owner);
    session.host={bytes,ownerBytes,
       bytes+before::before::c16::kCollisionObjectOffset,
       src::c::kCollisionObjectBytes,&Record,&session,
       &ComputeHostRadius,&session};
    session.active=src::Valid(session.host);
    return session.active;
}
inline unsigned ReadEvent(unsigned index) noexcept {
    if(!session.active)return 0u;
    if(index==0u)return session.count;
    if(index>session.count)return 0u;
    return static_cast<unsigned>(session.events[index-1u]);
}
inline bool SetRadiusKnown(bool known) noexcept {
    if(!session.active)return false;
    session.allowHostRadius=known;
    return true;
}
inline bool Trusted(const rx::NativeProxyData* input,void* structPtr,
                    void* output,std::uint32_t offset) noexcept {
    return session.active && input &&
        structPtr==session.host.collision &&
        output==session.host.collision+offset && src::Valid(session.host);
}
inline void __cdecl SourceMinsToHost(const rx::NativeProxyData* input,
                                     void* structure,void* output) noexcept {
    if(!Trusted(input,structure,output,src::kMinsOffset))std::abort();
    std::uint32_t val[3]{};
    std::memcpy(val,&input->value,12u);
    if(src::ApplyMins(session.host,val)==src::Result::Refused)std::abort();
}
inline void __cdecl SourceMaxsToHost(const rx::NativeProxyData* input,
                                     void* structure,void* output) noexcept {
    if(!Trusted(input,structure,output,src::kMaxsOffset))std::abort();
    std::uint32_t val[3]{};
    std::memcpy(val,&input->value,12u);
    if(src::ApplyMaxs(session.host,val)==src::Result::Refused)std::abort();
}
static_assert(sizeof(rx::NativeProxyData)==24u);
static_assert(!src::CanPublishRetailBoundsProxies());
}
