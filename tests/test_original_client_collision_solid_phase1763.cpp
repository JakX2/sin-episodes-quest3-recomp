#include "sin_compat/original_client_collision_solid_phase1763.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <array>
#include <cstdio>
namespace s=sin_compat::original_client_collision_solid_phase1763;
namespace c=sin_compat::original_client_collision_change_phase1761;
struct Witness final {
 std::array<std::uint8_t,1200u> owner{};
 std::array<std::uint8_t,100u> sub{};
 std::array<s::RegistryObservation,16u> registry{};
 std::array<s::Event,32u> events{};
 unsigned count=0;
 std::uint32_t old=0;
 s::Host h{};
 Witness() {
  owner.fill(0x5Au);sub.fill(0xACu);
  c::Store32(owner.data()+0x140u,0xA0000001u);
  c::Store32(owner.data()+0x14Cu,s::kInvalidHandle);
  c::Store32(sub.data()+0x20u,0u);
  h={owner.data(),owner.size(),sub.data(),sub.size(),registry.data(),registry.size(),&Observe,this};
 }
 static void Observe(void* who,s::Event event) noexcept {
  auto& w=*static_cast<Witness*>(who);
  assert(w.count<w.events.size());
  if(event==s::Event::OriginalVirtualChangeRequest)
   assert(c::Load32(w.sub.data()+0x20u)==w.old);
  else assert((c::Load32(w.owner.data()+0x140u)&0x14000u)==0x14000u);
  w.events[w.count++]=event;
 }
 void Set(std::uint32_t current,std::uint32_t handle=s::kInvalidHandle) {
  c::Store32(sub.data()+0x20u,current);
  c::Store32(owner.data()+0x14Cu,handle);
  c::Store32(owner.data()+0x140u,0xA0000001u);
  old=current;count=0;
 }
 void Verify(unsigned size,std::uint32_t target) const {
  assert(count==size);
  if(size>0){
   assert(events[0]==s::Event::OriginalCollisionInvalidationRequest);
   assert(events[1]==s::Event::OriginalPartitionRefreshRequest);
  }
  assert(c::Load32(sub.data()+0x20u)==target);
  assert(c::Load32(owner.data()+0x140u)==
     (0xA0000001u | (size?0x14000u:0u)));
  assert(sub[0x1Fu]==0xACu && sub[0x24u]==0xACu);
 }
};
int main() {
 Witness w{};
 assert(s::ApplySolid(w.h,0u)==s::Result::Unchanged);
 w.Verify(0u,0u);
 // No owner handle: requested 1 is stored unchanged.
 assert(s::ApplySolid(w.h,1u)==s::Result::Changed);
 w.Verify(3u,1u);
 assert(w.events[2]==s::Event::OriginalVirtualChangeRequest);
 w.Set(6u);assert(s::ApplySolid(w.h,2u)==s::Result::Changed);
 w.Verify(3u,2u);
 // Unknown registry scope: strict refusal before any dirty flags.
 w.Set(0u,0xABC1234u);
 assert(s::ApplySolid(w.h,1u)==s::Result::Refused);
 w.Verify(0u,0u);
 const auto handle=(0x1234u<<12)|7u;
 w.registry[7].serial=0x1234u;
 w.registry[7].entityPresent=true;
 w.registry[7].probeKnown=false;
 w.Set(0u,handle);
 assert(s::ApplySolid(w.h,1u)==s::Result::Refused);
 w.Verify(0u,0u);
 // Valid handle and injected probe result !=1 converts 1 -> 6.
 w.registry[7].probeKnown=true;
 w.registry[7].probeValue=0u;
 w.Set(0u,handle);
 assert(s::ApplySolid(w.h,1u)==s::Result::Changed);
 w.Verify(4u,6u);
 assert(w.events[2]==s::Event::OriginalResolvedEntityProbeRequest);
 assert(w.events[3]==s::Event::OriginalVirtualChangeRequest);
 // Source still invalidates if requested != old but normalized == old.
 w.Set(6u,handle);
 assert(s::ApplySolid(w.h,1u)==s::Result::SideEffectsOnly);
 w.Verify(3u,6u);
 assert(w.events[2]==s::Event::OriginalResolvedEntityProbeRequest);
 // Probe returning exactly 1 accepts requested value 1.
 w.registry[7].probeValue=1u;
 w.Set(6u,handle);
 assert(s::ApplySolid(w.h,1u)==s::Result::Changed);
 w.Verify(4u,1u);
 // Serial mismatch or null registry object: no probe, preserve 1.
 w.registry[7].serial=0x11u;
 w.Set(0u,handle);
 assert(s::ApplySolid(w.h,1u)==s::Result::Changed);
 w.Verify(3u,1u);
 w.registry[7].serial=0x1234u;
 w.registry[7].entityPresent=false;
 w.Set(0u,handle);
 assert(s::ApplySolid(w.h,1u)==s::Result::Changed);
 w.Verify(3u,1u);
 w.Set(0u,handle);
 assert(s::ApplySolid(w.h,2u)==s::Result::Changed);
 w.Verify(3u,2u);
 // Changed owner state must never touch data on invalid host bounds.
 w.Set(0u);
 auto beforeOwner=w.owner;auto beforeSub=w.sub;
 s::Host bad=w.h;bad.entityBytes=0x14fu;
 assert(s::ApplySolid(bad,5u)==s::Result::Refused);
 bad=w.h;bad.collisionBytes=0x23u;
 assert(s::ApplySolid(bad,5u)==s::Result::Refused);
 bad=w.h;bad.observer=nullptr;
 assert(s::ApplySolid(bad,5u)==s::Result::Refused);
 assert(w.owner==beforeOwner && w.sub==beforeSub);
 assert(!s::CanPublishRetailSolidProxy());
 std::puts("PASS Phase1763 source solid setter: old vs requested early exit, "
  "pre-normalization invalidation, host-known serial probe conversion 1->6, "
  "side-effects-only case, virtual prewrite and strict refusal; retail blocked");
}
