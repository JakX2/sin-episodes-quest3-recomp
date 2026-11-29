#include "sin_compat/original_client_baseentity_simtime_phase1766.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
namespace st=sin_compat::original_client_baseentity_simtime_phase1766;
namespace at=sin_compat::original_client_nested_leaf_proxies_phase1760;
static std::uint32_t Bits(float f) {
 std::uint32_t u=0u;std::memcpy(&u,&f,4u);return u;
}
static std::uint32_t Read(const std::uint8_t* p) {
 std::uint32_t u=0u;std::memcpy(&u,p,4u);return u;
}
int main() {
 std::array<std::uint8_t,st::kBaseEntityBytes> entity{};
 std::uint32_t comparisons=0u;
 const std::int32_t encoded[]={
  -503,-260,-257,-256,-253,-129,-128,-127,-1,0,1,2,63,
  99,100,127,128,129,130,253,254,255,256,257,260,503
 };
 const std::int32_t ticks[]={
  -16384,-9999,-1025,-257,-256,-255,-151,-127,-101,-100,
  -99,-1,0,1,99,100,101,127,151,255,256,257,999,1024,
  9999,16384
 };
 for(const auto tick:ticks)
 for(const auto value:encoded) {
  entity.fill(0x71u);
  const auto okay=st::TryWriteSimulationTime(
     value,tick,0.015f,entity.data(),entity.size());
  float expected=0.f;
  const auto reference=at::TryDecodeAnimationTime(value,tick,0.015f,expected);
  assert(okay==reference);
  if(!okay)continue;
  ++comparisons;
  assert(Read(entity.data()+st::kSimulationTimeOffset)==Bits(expected));
  assert(entity[st::kSimulationTimeOffset-1u]==0x71u);
  assert(entity[st::kSimulationTimeOffset+4u]==0x71u);
  // Source simulation-time receiver must never modify anim time +0x64.
  for(std::size_t k=0u;k<entity.size();++k) {
   if(k<st::kSimulationTimeOffset ||
      k>=st::kSimulationTimeOffset+4u)assert(entity[k]==0x71u);
  }
  const auto snapshot=entity;
  assert(!st::TryWriteSimulationTime(value,tick,0.015f,nullptr,
                                     entity.size()));
  assert(!st::TryWriteSimulationTime(value,tick,0.015f,entity.data(),
                                     st::kSimulationTimeOffset+3u));
  assert(!st::TryWriteSimulationTime(value,tick,0.015f,entity.data(),
                                     st::kBaseEntityBytes+1u));
  assert(entity==snapshot);
 }
 assert(comparisons>500u);
 entity.fill(0xB6u);
 const auto sentinel=entity;
 assert(!st::TryWriteSimulationTime(255,123,0.f,entity.data(),entity.size()));
 assert(!st::TryWriteSimulationTime(255,123,-1.f,entity.data(),entity.size()));
 assert(!st::TryWriteSimulationTime(255,123,
     std::numeric_limits<float>::quiet_NaN(),entity.data(),entity.size()));
 assert(!st::TryWriteSimulationTime(255,
     std::numeric_limits<std::int32_t>::max(),0.015f,
     entity.data(),entity.size()));
 assert(!st::TryWriteSimulationTime(255,
     std::numeric_limits<std::int32_t>::min(),0.015f,
     entity.data(),entity.size()));
 assert(entity==sentinel);
 assert(!st::CanPublishRetailSimulationTimeProxy());
 std::printf("PASS Phase1766 %u original-window simulation-time cases: "
             "100/256 tick unwrapping reuses 1617-tested animation decoder, "
             "writes only BaseEntity+0x6C, strict clock/owner refusal; "
             "retail network BLOCKED\n",comparisons);
}
