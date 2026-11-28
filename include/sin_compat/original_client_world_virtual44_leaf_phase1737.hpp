#pragma once
// Phase1737: reconstruct original 21-byte virtual 0x24054E80 used at
// CWorld primary vtable byte +0x44, in both pre-bootstrap CWorld
// (0x242895EC) and post-bootstrap world (0x2429632C) vtables.
// This helper is a source-authenticated STANDALONE LEAF, NOT permission
// to execute common network initializer 0x240C8FE0: that initializer
// performs engine callbacks before it calls this leaf.
// All returned pointers here are synthetic x86-style integer LABELS.
#include <cstddef>
#include <cstdint>
#include "sin_compat/original_client_world_network_prelude_phase1736.hpp"

namespace sin_compat::original_client_world_virtual44_leaf_phase1737 {
namespace vec=sin_compat::original_client_world_two_vector_entries_phase1731;
namespace v=sin_compat::original_client_world_vec3_setters_phase1733;
inline constexpr std::size_t kOwnerBytes=1200u;
inline constexpr std::uint32_t kOriginalMethodVA=0x24054E80u;
inline constexpr std::size_t kOriginalMethodBytes=21u;
inline constexpr std::uint32_t kOldCWorldVtableVA=0x242895ECu;
inline constexpr std::uint32_t kNewCWorldVtableVA=0x2429632Cu;
inline constexpr std::size_t kVirtualByteOffset=0x44u;
inline constexpr std::size_t kLazyFlagOffset=0x24u;
inline constexpr std::size_t kLazyPointerOffset=0x28u;
inline constexpr std::size_t kReturnedSubobjectOffset=0x10u;

enum class Status:std::uint8_t {
    FirstCallInitialized,
    AlreadyInitializedUnchanged,
    RefusedNull,
    RefusedShort,
    RefusedInvalidOwnerToken,
    RefusedInvalidSourceVtable
};
struct Result final {
    Status status;
    std::uint32_t opaqueReturnedSourceSubobjectToken;
};
inline Result CallInertSourceVirtual44Leaf(
    std::uint8_t* owner,std::size_t bytes,
    std::uint32_t syntheticOwnerToken) noexcept {
    if(owner==nullptr)return {Status::RefusedNull,0u};
    if(bytes<kOwnerBytes)return {Status::RefusedShort,0u};
    if(!vec::SafeSyntheticToken(syntheticOwnerToken))
        return {Status::RefusedInvalidOwnerToken,0u};
    const auto vt=v::Load32LE(owner);
    if(vt!=kOldCWorldVtableVA && vt!=kNewCWorldVtableVA)
        return {Status::RefusedInvalidSourceVtable,0u};
    // Original code: cmp byte [ecx+0x24],0; lea eax,[ecx+0x10];
    // jne ret; mov byte [ecx+0x24],1; mov dword [ecx+0x28],0; ret.
    if(owner[kLazyFlagOffset]==0u) {
        owner[kLazyFlagOffset]=1u;
        v::Store32LE(owner+kLazyPointerOffset,0u);
        return {Status::FirstCallInitialized,
                syntheticOwnerToken+static_cast<std::uint32_t>(kReturnedSubobjectOffset)};
    }
    return {Status::AlreadyInitializedUnchanged,
            syntheticOwnerToken+static_cast<std::uint32_t>(kReturnedSubobjectOffset)};
}
inline constexpr bool CanPublishRetailSubobject() noexcept{return false;}
static_assert(kLazyPointerOffset+4u<=kOwnerBytes);
static_assert(kReturnedSubobjectOffset<kOwnerBytes);
static_assert(!CanPublishRetailSubobject());
} // namespace sin_compat::original_client_world_virtual44_leaf_phase1737
