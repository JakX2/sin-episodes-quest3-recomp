#include "sin_compat/original_client_collision_bounds_phase1764.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
namespace b=sin_compat::original_client_collision_bounds_phase1764;
namespace c=sin_compat::original_client_collision_change_phase1761;
static std::uint32_t Bits(float f) {
 std::uint32_t w=0u;std::memcpy(&w,&f,4u);return w;
}
static float FromBits(std::uint32_t x) {
 float f=0.f;std::memcpy(&f,&x,4u);return f;
}
struct Witness final {
 std::array<std::uint8_t,1200u> owner{};
 std::array<std::uint8_t,100u> collision{};
 std::array<b::Event,32u> events{};
 unsigned n=0u;
 bool allowRadius=true;
 b::Host host{};
 Witness() {
  owner.fill(0xB6u);collision.fill(0xA5u);
  c::Store32(owner.data()+0x140u,0xA0000001u);
  c::Store32(collision.data()+b::kRadiusOffset,Bits(-99.f));
  std::uint32_t z[3]{Bits(0.f),Bits(0.f),Bits(0.f)};
  std::memcpy(collision.data()+b::kMinsOffset,z,12u);
  std::memcpy(collision.data()+b::kMaxsOffset,z,12u);
  host={owner.data(),owner.size(),collision.data(),collision.size(),
        Record,this,Resolve,this};
 }
 static bool Resolve(void* userdata,const std::uint32_t* mn,
                     const std::uint32_t* mx,std::uint32_t* result) noexcept {
  auto& w=*static_cast<Witness*>(userdata);
  if(!w.allowRadius || !result || !mn || !mx)return false;
  long double squares=0.0L;
  for(unsigned j=0u;j<3u;++j) {
   const float a=FromBits(mn[j]),z=FromBits(mx[j]);
   if(!std::isfinite(a) || !std::isfinite(z))return false;
   const long double d=static_cast<long double>(z)-a;
   squares+=d*d;
  }
  // The actual runtime imported sqrt is not executed. This is only
  // a host-approved candidate with the source 0.5 half-diagonal factor.
  const float input=static_cast<float>(squares);
  if(!std::isfinite(input))return false;
  const float radius=0.5f*std::sqrt(input);
  if(!std::isfinite(radius))return false;
  *result=Bits(radius);
  return true;
 }
 static void Record(void* userdata,b::Event event) noexcept {
  auto& w=*static_cast<Witness*>(userdata);
  assert(w.n<w.events.size());
  w.events[w.n++]=event;
  if(event==b::Event::OriginalInvalidationRequest ||
     event==b::Event::OriginalPartitionRefreshRequest)
     assert((c::Load32(w.owner.data()+c::kEntityDirtyFlagsOffset)&0x14000u)==0x14000u);
 }
 void ResetEvents() {
  n=0u;
  c::Store32(owner.data()+0x140u,0xA0000001u);
 }
 void CheckFour(b::Event first,float expectedRadius) const {
  assert(n==4u);
  assert(events[0]==first);
  assert(events[1]==b::Event::RadiusCommitted);
  assert(events[2]==b::Event::OriginalInvalidationRequest);
  assert(events[3]==b::Event::OriginalPartitionRefreshRequest);
  assert(c::Load32(collision.data()+b::kRadiusOffset)==Bits(expectedRadius));
  assert(c::Load32(owner.data()+0x140u)==(0xA0000001u|0x14000u));
  assert(collision[0x07u]==0xA5u && collision[0x20u]==0xA5u &&
         collision[0x2Bu]==0xA5u && collision[0x30u]==0xA5u);
 }
};
int main(){
 Witness w{};
 std::uint32_t zero[3]{Bits(0.f),Bits(0.f),Bits(0.f)};
 std::uint32_t mn[3]{Bits(-3.f),Bits(-4.f),Bits(0.f)};
 std::uint32_t mx[3]{Bits(3.f),Bits(4.f),Bits(0.f)};
 assert(b::ApplyMins(w.host,zero)==b::Result::Unchanged);
 assert(w.n==0u);
 assert(b::ApplyMins(w.host,mn)==b::Result::Changed);
 w.CheckFour(b::Event::OriginalMinWrite,2.5f);
 assert(c::Load32(w.collision.data()+0x08u)==mn[0] &&
        c::Load32(w.collision.data()+0x10u)==mn[2]);
 w.ResetEvents();
 assert(b::ApplyMaxs(w.host,mx)==b::Result::Changed);
 w.CheckFour(b::Event::OriginalMaxWrite,5.0f);
 assert(c::Load32(w.collision.data()+0x14u)==mx[0] &&
        c::Load32(w.collision.data()+0x1Cu)==mx[2]);
 assert(b::ApplyMaxs(w.host,mx)==b::Result::Unchanged && w.n==4u);
 // Both stored vectors change when the shared helper is invoked directly.
 w.ResetEvents();
 assert(b::ApplyPair(w.host,zero,zero)==b::Result::Changed);
 assert(w.n==5u && w.events[0]==b::Event::OriginalMinWrite &&
        w.events[1]==b::Event::OriginalMaxWrite &&
        w.events[2]==b::Event::RadiusCommitted &&
        w.events[3]==b::Event::OriginalInvalidationRequest &&
        w.events[4]==b::Event::OriginalPartitionRefreshRequest);
 assert(c::Load32(w.collision.data()+b::kRadiusOffset)==Bits(0.f));
 // Numeric equality is not bitwise: +/-0 should not cause an update.
 w.ResetEvents();
 std::uint32_t signedZero[3]{Bits(-0.f),Bits(+0.f),Bits(-0.f)};
 assert(b::ApplyMins(w.host,signedZero)==b::Result::Unchanged);
 assert(w.n==0u && c::Load32(w.collision.data()+0x08u)==Bits(+0.f));
 // Refuse unknown source sqrt *before* writing any vector or dirty flag.
 const auto oldOwner=w.owner;
 const auto oldSub=w.collision;
 w.allowRadius=false;
 assert(b::ApplyMins(w.host,mn)==b::Result::Refused);
 assert(w.owner==oldOwner && w.collision==oldSub && w.n==0u);
 w.allowRadius=true;
 b::Host bad=w.host;bad.collisionBytes=0x2fu;
 assert(b::ApplyMins(bad,mn)==b::Result::Refused);
 bad=w.host;bad.entityBytes=0x143u;
 assert(b::ApplyMaxs(bad,mx)==b::Result::Refused);
 bad=w.host;bad.radiusResolver=nullptr;
 assert(b::ApplyMins(bad,mn)==b::Result::Refused);
 bad=w.host;bad.observer=nullptr;
 assert(b::ApplyMaxs(bad,mx)==b::Result::Refused);
 std::uint32_t nanvec[3]{0x7FC00010u,Bits(0.f),Bits(0.f)};
 assert(b::ApplyMins(w.host,nanvec)==b::Result::Refused);
 assert(w.owner==oldOwner && w.collision==oldSub && w.n==0u);
 assert(!b::CanPublishRetailBoundsProxies());
 std::puts("PASS Phase1764 source bounds: original getter and 2xVec3 behavior; "
           "host-approved half diagonal 0.5, changed min/max and direct pair, "
           "numeric signed zero, unknown sqrt refusal, 0x14000 invalidation "
           "requests; retail engine BLOCKED");
}
