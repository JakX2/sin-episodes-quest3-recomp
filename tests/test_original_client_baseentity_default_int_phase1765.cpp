#include "sin_compat/original_client_baseentity_default_int_phase1765.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
namespace p=sin_compat::original_client_baseentity_default_int_phase1765;
static std::uint32_t Read32(const void* ptr) {
 std::uint32_t word=0u;std::memcpy(&word,ptr,4u);return word;
}
int main() {
 std::array<std::uint8_t,p::kOwnerSize> owner{};
 assert(p::kFields.size()==8u);
 unsigned dwords=0u,bytes=0u;
 for(const auto& prop:p::kFields) {
  owner.fill(0x7Au);
  const auto* const item=p::BySlot(prop.baseSlot);
  assert(item && p::Valid(*item) && item->baseSlot==prop.baseSlot);
  const auto fieldOffset=static_cast<std::size_t>(item->offset);
  const std::uint32_t received=0xE2A3B4C5u+
      static_cast<std::uint32_t>(prop.baseSlot);
  assert(p::TryApply(prop.baseSlot,received,owner.data(),owner.size()));
  assert(owner[fieldOffset-1u]==0x7Au);
  assert(owner[fieldOffset+item->width]==0x7Au);
  if(item->width==4u) {
   ++dwords;
   assert(Read32(owner.data()+fieldOffset)==received);
  } else {
   ++bytes;
   assert(item->width==1u && owner[fieldOffset]==
          static_cast<std::uint8_t>(received));
  }
  for(std::size_t i=0u;i<owner.size();++i)
   if(i<fieldOffset || i>=fieldOffset+item->width)
    assert(owner[i]==0x7Au);
  const auto unchanged=owner;
  assert(!p::TryApply(prop.baseSlot,received,owner.data(),
                      fieldOffset+item->width-1u));
  assert(!p::TryApply(prop.baseSlot,received,nullptr,owner.size()));
  assert(!p::TryApply(prop.baseSlot,received,owner.data(),owner.size()+1u));
  assert(owner==unchanged);
 }
 assert(dwords==7u && bytes==1u);
 owner.fill(0x7Au);
 for(unsigned slot=0u;slot<24u;++slot)
  if(!p::BySlot(slot)) {
   assert(!p::TryApply(slot,0xF00DBAAAu,owner.data(),owner.size()));
  }
 assert(owner[0u]==0x7Au && owner[owner.size()-1u]==0x7Au);
 assert(p::BySlot(24u)==nullptr);
 assert(!p::CanPublishRetailBaseDefaults());
 std::puts("PASS Phase1765 original eight defaults: 7 DWORD+1 BYTE, "
           "exact 24x field index/offset/width, byte low-bit truncation, "
           "unmodified adjacent bytes, strict malformed host refusal, "
           "retail engine BLOCKED");
}
