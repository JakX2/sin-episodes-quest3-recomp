#include "sin_compat/original_client_baseentity_move_phase1769.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
namespace move=sin_compat::original_client_baseentity_move_phase1769;
namespace mem=sin_compat::original_client_collision_change_phase1761;
int main() {
 std::array<std::uint8_t,move::kEntityBytes> entity{};
 entity.fill(0x5Du);
 auto* const owner=entity.data();
 assert(move::Valid(owner,entity.size()));
 assert(move::TryApplyMoveCollide(owner,entity.size(),0xCAFEBABEu));
 assert(mem::Load32(owner+move::kMoveCollideOffset)==0xCAFEBABEu);
 assert(move::TryApplyMoveType(owner,entity.size(),0xDEADBEEFu));
 assert(mem::Load32(owner+move::kMoveTypeOffset)==0xDEADBEEFu);
 assert(mem::Load32(owner+move::kMoveCollideOffset)==0u);
 assert(move::TryApplyMoveCollide(owner,entity.size(),0x10101010u));
 assert(mem::Load32(owner+move::kMoveCollideOffset)==0x10101010u);
 // Even unchanged move type resets a previously updated collide field.
 assert(move::TryApplyMoveType(owner,entity.size(),0xDEADBEEFu));
 assert(mem::Load32(owner+move::kMoveTypeOffset)==0xDEADBEEFu &&
        mem::Load32(owner+move::kMoveCollideOffset)==0u);
 for(std::uint32_t n=0u;n<16384u;++n) {
  const auto collide=(n*0x9E3779B9u)^0xCAFEBABEu;
  const auto type=(n<<1u)^0x55AA0020u;
  assert(move::TryApplyMoveCollide(owner,entity.size(),collide));
  assert(mem::Load32(owner+move::kMoveCollideOffset)==collide);
  assert(move::TryApplyMoveType(owner,entity.size(),type));
  assert(mem::Load32(owner+move::kMoveTypeOffset)==type &&
         mem::Load32(owner+move::kMoveCollideOffset)==0u);
  assert(owner[move::kMoveTypeOffset-1u]==0x5Du &&
         owner[move::kMoveCollideOffset+4u]==0x5Du);
 }
 const auto snapshot=entity;
 assert(!move::TryApplyMoveType(nullptr,entity.size(),2u));
 assert(!move::TryApplyMoveCollide(nullptr,entity.size(),2u));
 assert(!move::TryApplyMoveType(owner,move::kMoveCollideOffset+3u,2u));
 assert(!move::TryApplyMoveCollide(owner,move::kMoveCollideOffset+3u,2u));
 assert(!move::TryApplyMoveType(owner,entity.size()+1u,2u));
 assert(!move::TryApplyMoveCollide(owner,entity.size()+1u,2u));
 assert(entity==snapshot);
 assert(!move::CanPublishRetailMoveProxies());
 std::puts("PASS Phase1769 original BaseEntity movetype/movecollide: "
           "16,384 ordered pairs, unconditional move type->collide reset, "
           "strict owner length and neighboring byte isolation; "
           "no engine calls, retail RecvTable BLOCKED");
}
