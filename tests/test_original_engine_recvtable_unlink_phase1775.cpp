#include "sin_compat/original_engine_recvtable_unlink_phase1775.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <vector>
namespace source=sin_compat::original_engine_recvtable_unlink_phase1775;
namespace previous=sin_compat::original_engine_recvtable_registry_phase1774;
int main() {
    previous::HostAppendList input;
    std::uint16_t idx=previous::kInvalid;
    for(std::uint32_t i=0u;i<6u;++i)
        assert(input.TryAppend(0x60000000u+i,idx));
    source::HostUnlinkModel registry;
    assert(!registry.TryUnlink(0u));
    assert(registry.InitializeFrom(input));
    assert(!registry.InitializeFrom(input));
    assert(registry.Head()==0u && registry.Tail()==5u && registry.ActiveCount()==6u);
    assert(registry.CheckLinks());
    assert(!registry.TryUnlink(previous::kInvalid));
    assert(!registry.TryUnlink(100u));
    // Middle: predecessor.next and successor.prev both update.
    assert(registry.TryUnlink(2u));
    assert(registry.ActiveValues()==(std::vector<std::uint32_t>{
        0x60000000u,0x60000001u,0x60000003u,0x60000004u,0x60000005u}));
    assert(registry.At(1u)->next==3u && registry.At(3u)->prev==1u);
    assert(registry.At(2u)->prev==2u && registry.At(2u)->next==2u);
    assert(registry.TryUnlink(2u) && registry.ActiveCount()==5u); // original no-op
    // Head/tail branches, then remaining two links and empty-state.
    assert(registry.TryUnlink(0u));
    assert(registry.Head()==1u && registry.At(1u)->prev==previous::kInvalid);
    assert(registry.TryUnlink(5u));
    assert(registry.Tail()==4u && registry.At(4u)->next==previous::kInvalid);
    assert(registry.TryUnlink(1u));
    assert(registry.TryUnlink(3u));
    assert(registry.TryUnlink(4u));
    assert(registry.Head()==previous::kInvalid &&
           registry.Tail()==previous::kInvalid && registry.ActiveCount()==0u);
    assert(registry.ActiveValues().empty() && registry.CheckLinks());
    assert(registry.TryUnlink(0u) && registry.ActiveCount()==0u);
    // Single-item source list removal, all link fields self-marked.
    previous::HostAppendList single;
    assert(single.TryAppend(0x11112222u,idx));
    source::HostUnlinkModel one;
    assert(one.InitializeFrom(single) && one.TryUnlink(0u));
    assert(one.At(0u)->prev==0u && one.At(0u)->next==0u);
    assert(one.CheckLinks());
    // The test host must not turn a source-address-only model into
    // the real engine-owned allocator or networking lifecycle.
    assert(!source::CanEnableRetailAllocatorAndUnlink());
    std::puts("PASS Phase1775 original 122-byte engine indexed unlink "
              "model: head/tail/middle, 16-bit sentinel, self-mark, "
              "decrement, repeat no-op and invalid-index refusal; retail OFF");
}
