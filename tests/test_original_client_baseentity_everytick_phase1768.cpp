#include "sin_compat/original_client_baseentity_everytick_phase1768.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
namespace tick=sin_compat::original_client_baseentity_everytick_phase1768;
struct Witness final {
 std::array<std::uint8_t,tick::kEntityBytes> entity{};
 std::array<tick::Event,128u> events{};
 std::array<tick::Kind,128u> kinds{};
 unsigned n=0u;
 tick::Kind requested=tick::Kind::SimulatedEveryTick;
 std::uint8_t expectedLow=0u;
 tick::Host host{};
 Witness() {
  entity.fill(0x5Bu);
  entity[tick::kSimulatedOffset]=0u;
  entity[tick::kAnimatedOffset]=0u;
  host={entity.data(),entity.size(),Observe,this};
 }
 static void Observe(void* user,tick::Kind kind,tick::Event ev) noexcept {
  auto& w=*static_cast<Witness*>(user);
  assert(w.n<w.events.size() && kind==w.requested);
  const auto fieldOffset=tick::Offset(kind);
  if(fieldOffset>=w.entity.size())std::abort();
  assert(w.entity[fieldOffset]==w.expectedLow);
  w.events[w.n]=ev;
  w.kinds[w.n]=kind;
  ++w.n;
 }
 tick::Result Call(tick::Kind kind,std::uint32_t val) {
  requested=kind;
  expectedLow=static_cast<std::uint8_t>(val);
  const auto fieldOffset=tick::Offset(kind);
  if(fieldOffset>=entity.size())std::abort();
  const auto old=entity[fieldOffset];
  const auto priorCount=n;
  const auto actual=tick::ApplyEveryTick(host,kind,val);
  const auto normalized=val!=0u?1u:0u;
  const auto expected=old==normalized?tick::Result::Unchanged:
                      old==expectedLow?tick::Result::SideEffectsOnly:
                      tick::Result::Changed;
  assert(actual==expected);
  assert(entity[fieldOffset]==(old==normalized?old:expectedLow));
  if(old==normalized)assert(n==priorCount);
  else {
   assert(n==priorCount+3u);
   assert(events[priorCount]==tick::Event::OriginalLowByteCommitted);
   assert(events[priorCount+1u]==tick::Event::OriginalVirtualDataGetterRequest);
   assert(events[priorCount+2u]==tick::Event::OriginalRelatedObjectRefreshRequest);
   for(unsigned k=priorCount;k<n;++k)assert(kinds[k]==kind);
  }
  assert(entity[tick::kSimulatedOffset-1u]==0x5Bu &&
         entity[tick::kAnimatedOffset+1u]==0x5Bu);
  return actual;
 }
 void Clear() {n=0u;}
};
int main(){
 Witness w{};
 using tick::Kind;
 assert(w.Call(Kind::SimulatedEveryTick,0u)==tick::Result::Unchanged);
 assert(w.Call(Kind::SimulatedEveryTick,1u)==tick::Result::Changed);
 w.Clear();
 assert(w.Call(Kind::SimulatedEveryTick,2u)==tick::Result::Unchanged);
 assert(w.n==0u);
 assert(w.Call(Kind::SimulatedEveryTick,0u)==tick::Result::Changed);
 w.Clear();
 assert(w.Call(Kind::SimulatedEveryTick,0x100u)==tick::Result::SideEffectsOnly);
 assert(w.n==3u && w.entity[tick::kSimulatedOffset]==0u);
 w.Clear();
 assert(w.Call(Kind::SimulatedEveryTick,0x102u)==tick::Result::Changed);
 w.Clear();
 assert(w.Call(Kind::SimulatedEveryTick,2u)==tick::Result::SideEffectsOnly);
 w.Clear();
 assert(w.Call(Kind::SimulatedEveryTick,1u)==tick::Result::Changed);
 w.Clear();
 assert(w.Call(Kind::SimulatedEveryTick,0x101u)==tick::Result::Unchanged);
 assert(w.n==0u);
 assert(w.entity[tick::kAnimatedOffset]==0u);
 assert(w.Call(Kind::AnimatedEveryTick,0x100u)==tick::Result::SideEffectsOnly);
 w.Clear();
 assert(w.Call(Kind::AnimatedEveryTick,0x101u)==tick::Result::Changed);
 assert(w.entity[tick::kSimulatedOffset]==1u);
 // Deterministic stress of original bool-compare vs low-byte write.
 for(std::uint32_t i=0u;i<8192u;++i) {
  w.Clear();
  const auto kind=(i&1u)?Kind::AnimatedEveryTick:Kind::SimulatedEveryTick;
  const auto value=(i*0x9E3779B9u)^0xCAFEBABEu;
  w.Call(kind,value);
 }
 w.Clear();
 const auto snapshot=w.entity;
 tick::Host bad=w.host;bad.entityBytes=tick::kAnimatedOffset;
 assert(tick::ApplyEveryTick(bad,Kind::SimulatedEveryTick,0u)==tick::Result::Refused);
 bad=w.host;bad.entityBytes=tick::kEntityBytes+1u;
 assert(tick::ApplyEveryTick(bad,Kind::AnimatedEveryTick,0u)==tick::Result::Refused);
 bad=w.host;bad.entity=nullptr;
 assert(tick::ApplyEveryTick(bad,Kind::SimulatedEveryTick,0u)==tick::Result::Refused);
 bad=w.host;bad.observer=nullptr;
 assert(tick::ApplyEveryTick(bad,Kind::AnimatedEveryTick,0u)==tick::Result::Refused);
 assert(tick::ApplyEveryTick(w.host,static_cast<Kind>(7u),1u)==tick::Result::Refused);
 assert(w.entity==snapshot && w.n==0u);
 assert(!tick::CanPublishRetailEveryTickProxies());
 std::puts("PASS Phase1768 two original every-tick custom receive fields: "
           "8192 mixed DWORD cases, raw-old-byte versus normalized bool "
           "comparison, low-byte write, side-effects-only semantics, "
           "virtual+0x44 and related refresh requests, host refusal; "
           "retail engine BLOCKED");
}
