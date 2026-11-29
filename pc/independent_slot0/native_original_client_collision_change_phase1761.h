#pragma once
// Phase1761: four original collision receive predicates in the fixture
// PE32 client DLL, isolated from real engine pointers and registrations.
// Real collision invalidation/partition functions remain UNIMPLEMENTED.
#include "sin_compat/original_client_collision_change_phase1761.hpp"
#include "native_original_client_world_recvprops_phase1756.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
namespace sin_independent::native_original_client_collision_change_phase1761 {
namespace src=sin_compat::original_client_collision_change_phase1761;
namespace rx=sin_independent::native_original_client_world_recvprops_phase1756;
inline constexpr std::size_t kOwnerTotalBytes=1200u;
inline constexpr std::size_t kCollisionObjectOffset=0x16Cu;
inline constexpr std::size_t kMaxEvents=64u;
struct Session final {
    src::Host host{};
    std::array<src::Event,kMaxEvents> events{};
    unsigned eventCount=0u;
    bool active=false;
};
inline thread_local Session session{};
inline void Record(void* ptr,src::Event event) noexcept {
    auto* const item=static_cast<Session*>(ptr);
    if(!item || item->eventCount>=kMaxEvents)std::abort();
    item->events[item->eventCount++]=event;
}
inline bool Install(void* owner,std::size_t ownerBytes) noexcept {
    if(!owner || ownerBytes!=kOwnerTotalBytes)return false;
    session=Session{};
    auto* const bytes=static_cast<std::uint8_t*>(owner);
    session.host={bytes,ownerBytes,bytes+kCollisionObjectOffset,
                  src::kCollisionObjectBytes,&Record,&session};
    session.active=src::Valid(session.host);
    return session.active;
}
inline unsigned ReadEvent(unsigned index) noexcept {
    if(!session.active)return 0u;
    if(index==0u)return session.eventCount;
    if(index>session.eventCount)return 0u;
    return session.events[index-1u]==src::Event::OriginalInvalidationRequest?
        1u:2u;
}
inline bool Trusted(const rx::NativeProxyData* data,
                    void* structure,void* output,
                    std::uint32_t expectedOffset) noexcept {
    return session.active && data &&
           structure==session.host.collision &&
           output==session.host.collision+expectedOffset &&
           src::Valid(session.host);
}
inline void __cdecl SourceSurroundTypeToHost(
    const rx::NativeProxyData* data,void* structure,void* output) noexcept {
    if(!Trusted(data,structure,output,src::kSurroundTypeOffset) ||
       src::ApplySurroundType(session.host,data->value.integer)==src::Result::Refused)
        std::abort();
}
inline void __cdecl SourceTriggerBloatToHost(
    const rx::NativeProxyData* data,void* structure,void* output) noexcept {
    if(!Trusted(data,structure,output,src::kTriggerBloatOffset) ||
       src::ApplyTriggerBloat(session.host,data->value.integer)==src::Result::Refused)
        std::abort();
}
inline void __cdecl SourceSpecifiedVectorToHost(
    const rx::NativeProxyData* data,void* structure,void* output) noexcept {
    if(!session.active || !data || structure!=session.host.collision ||
       !src::Valid(session.host))std::abort();
    const auto* const dest=static_cast<std::uint8_t*>(output);
    std::uint32_t target=0u;
    if(dest==session.host.collision+src::kSpecifiedMinsOffset)
        target=src::kSpecifiedMinsOffset;
    else if(dest==session.host.collision+src::kSpecifiedMaxsOffset)
        target=src::kSpecifiedMaxsOffset;
    else std::abort();
    std::uint32_t bits[3]{};
    std::memcpy(bits,&data->value,sizeof(bits));
    if(src::ApplySpecifiedVector(session.host,target,bits)==src::Result::Refused)
        std::abort();
}
static_assert(sizeof(rx::NativeProxyData)==24u);
static_assert(kCollisionObjectOffset+src::kCollisionObjectBytes <= kOwnerTotalBytes);
static_assert(!src::CanPublishRetailCollisionChangeProxies());
} // namespace
