#include "sin_compat/original_client_baseentity_effects_phase1767.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
namespace e=sin_compat::original_client_baseentity_effects_phase1767;
namespace mem=sin_compat::original_client_collision_change_phase1761;
struct Witness final {
 std::array<std::uint8_t,e::kEntityBytes> entity{};
 unsigned requests=0u;
 std::uint32_t expectedCurrent=0u;
 e::Host host{};
 Witness() {
  entity.fill(0x5Au);
  host={entity.data(),entity.size(),Observe,this};
 }
 static void Observe(void* user,e::Event event) noexcept {
  auto& w=*static_cast<Witness*>(user);
  assert(event==e::Event::OriginalEffectInvalidationRequest);
  assert(mem::Load32(w.entity.data()+e::kEffectsFieldOffset)==
         w.expectedCurrent);
  ++w.requests;
 }
};
int main(){
 Witness w{};
 const auto initial=mem::Load32(w.entity.data()+e::kEffectsFieldOffset);
 w.expectedCurrent=initial;
 assert(e::ApplyEffects(w.host,initial)==e::Result::Unchanged);
 assert(w.requests==0u);
 const std::uint32_t values[]{
  0u,1u,2u,3u,4u,0x20u,0x80u,0x100u,0xFFFFu,
  0x80000000u,0xFFFFFFFFu,0x12345678u,0xA0000001u
 };
 for(const auto value:values) {
  const auto old=mem::Load32(w.entity.data()+e::kEffectsFieldOffset);
  const auto previous=w.requests;
  w.expectedCurrent=value;
  const auto r=e::ApplyEffects(w.host,value);
  assert(r==(value==old?e::Result::Unchanged:e::Result::Changed));
  assert(mem::Load32(w.entity.data()+e::kEffectsFieldOffset)==value);
  assert(w.requests==previous+(value!=old));
  assert(w.entity[e::kEffectsFieldOffset-1u]==0x5Au &&
         w.entity[e::kEffectsFieldOffset+4u]==0x5Au);
  assert(e::ApplyEffects(w.host,value)==e::Result::Unchanged);
  assert(w.requests==previous+(value!=old));
 }
 for(std::uint32_t bits=0;bits<8192u;++bits) {
  const auto value=(bits*0x9E3779B9u)^0xCAFEBABEu;
  const auto old=mem::Load32(w.entity.data()+e::kEffectsFieldOffset);
  const auto prev=w.requests;
  w.expectedCurrent=value;
  const auto result=e::ApplyEffects(w.host,value);
  assert(result==(value==old?e::Result::Unchanged:e::Result::Changed));
  assert(w.requests==prev+(value!=old));
 }
 const auto snapshot=w.entity;
 const auto count=w.requests;
 e::Host invalid=w.host;invalid.entityBytes=e::kEffectsFieldOffset+3u;
 assert(e::ApplyEffects(invalid,0xFEEDu)==e::Result::Refused);
 invalid=w.host;invalid.entityBytes=e::kEntityBytes+1u;
 assert(e::ApplyEffects(invalid,0xFEEDu)==e::Result::Refused);
 invalid=w.host;invalid.entity=nullptr;
 assert(e::ApplyEffects(invalid,0xFEEDu)==e::Result::Refused);
 invalid=w.host;invalid.observer=nullptr;
 assert(e::ApplyEffects(invalid,0xFEEDu)==e::Result::Refused);
 assert(w.entity==snapshot && w.requests==count);
 assert(!e::CanPublishRetailEffectsProxy());
 std::puts("PASS Phase1767 original effects: 8192 values plus boundary "
           "examples, changed DWORD writes only to BaseEntity+0x78, "
           "one ordered engine invalidation REQUEST per change, "
           "strict unchanged and host refusal, retail BLOCKED");
}
