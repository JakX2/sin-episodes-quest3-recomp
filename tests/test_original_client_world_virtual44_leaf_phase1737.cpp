#include "sin_compat/original_client_world_virtual44_leaf_phase1737.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
namespace leaf=sin_compat::original_client_world_virtual44_leaf_phase1737;
namespace v=leaf::v;
int main() {
    constexpr std::uint32_t token=0x10002000u;
    for(auto expectedVtable:{leaf::kOldCWorldVtableVA,leaf::kNewCWorldVtableVA}) {
        std::array<std::uint8_t,leaf::kOwnerBytes> owner{};
        owner.fill(0x5Au);
        v::Store32LE(owner.data(),expectedVtable);
        owner[leaf::kLazyFlagOffset]=0u;
        v::Store32LE(owner.data()+leaf::kLazyPointerOffset,0xDEADBEEFu);
        auto before=owner;
        assert(leaf::CallInertSourceVirtual44Leaf(nullptr,owner.size(),token).status==
               leaf::Status::RefusedNull);
        assert(leaf::CallInertSourceVirtual44Leaf(owner.data(),owner.size()-1u,token).status==
               leaf::Status::RefusedShort);
        assert(leaf::CallInertSourceVirtual44Leaf(owner.data(),owner.size(),0x24054E80u).status==
               leaf::Status::RefusedInvalidOwnerToken);
        assert(owner==before);
        const auto first=leaf::CallInertSourceVirtual44Leaf(owner.data(),owner.size(),token);
        assert(first.status==leaf::Status::FirstCallInitialized);
        assert(first.opaqueReturnedSourceSubobjectToken==token+0x10u);
        assert(owner[leaf::kLazyFlagOffset]==1u);
        assert(v::Load32LE(owner.data()+leaf::kLazyPointerOffset)==0u);
        for(std::size_t i=0u;i<owner.size();++i)
            if(i!=0x24u && (i<0x28u || i>=0x2Cu))assert(owner[i]==before[i]);
        v::Store32LE(owner.data()+0x28u,0xCAFEBABEu);
        owner[leaf::kLazyFlagOffset]=2u; // nonzero: do not normalize flag to 1
        before=owner;
        const auto again=leaf::CallInertSourceVirtual44Leaf(owner.data(),owner.size(),token);
        assert(again.status==leaf::Status::AlreadyInitializedUnchanged);
        assert(again.opaqueReturnedSourceSubobjectToken==token+0x10u);
        assert(owner==before);
        v::Store32LE(owner.data(),0x240C8FE0u);
        const auto invalid=leaf::CallInertSourceVirtual44Leaf(owner.data(),owner.size(),token);
        assert(invalid.status==leaf::Status::RefusedInvalidSourceVtable);
        assert(invalid.opaqueReturnedSourceSubobjectToken==0u);
    }
    assert(!leaf::CanPublishRetailSubobject());
    std::puts("PASS Phase1737: original 21B CWorld virtual+0x44 leaf, exact "
              "+0x24 one-time flag, +0x28 reset, +0x10 returned opaque token, "
              "two original vtables, denied invalid inputs, no network/engine execution");
}
