#include "sin_compat/original_engine_recvtable_allocator_phase1776.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <vector>
namespace source=sin_compat::original_engine_recvtable_allocator_phase1776;
int main() {
    std::uint16_t slot=source::kInvalid;
    // Source 105B growth: capacity 0->4 and doubling 4->8->16.
    source::HostAllocatorList doubled;
    assert(doubled.CheckLinks() && doubled.Capacity()==0u);
    for(std::uint32_t i=0u;i<10u;++i) {
        assert(doubled.TryAppend(0x70000000u+i,slot));
        assert(slot==i && !doubled.LastAllocationReusedSlot());
        assert(doubled.Capacity()==(i<4u?4u:(i<8u?8u:16u)));
    }
    assert(doubled.HighWater()==10u && doubled.ActiveCount()==10u);
    assert(doubled.CheckLinks());
    // Unlink source does not immediately add the removed slot to freeHead.
    assert(doubled.TryUnlink(3u));
    assert(doubled.At(3u)->prev==3u && doubled.At(3u)->next==3u);
    assert(doubled.TryUnlink(3u));
    assert(doubled.FreeHead()==source::kInvalid);
    assert(doubled.TryAppend(0xABC12340u,slot));
    assert(slot==10u && !doubled.LastAllocationReusedSlot());
    assert(doubled.CheckLinks());
    auto stalePayload=doubled.At(0u)->tableValue;
    assert(doubled.TryResetFreeChain());
    assert(doubled.CheckLinks() && doubled.ActiveCount()==0u);
    assert(doubled.Head()==source::kInvalid && doubled.Tail()==source::kInvalid);
    assert(doubled.FreeHead()==0u && doubled.At(0u)->tableValue==stalePayload);
    assert(doubled.At(0u)->prev==0u && doubled.At(0u)->next==1u);
    assert(doubled.At(10u)->prev==10u && doubled.At(10u)->next==source::kInvalid);
    assert(doubled.TryAppend(0xF0001111u,slot));
    assert(slot==0u && doubled.LastAllocationReusedSlot());
    assert(doubled.FreeHead()==1u && doubled.At(0u)->tableValue==0xF0001111u);
    assert(doubled.TryAppend(0xF0002222u,slot));
    assert(slot==1u && doubled.LastAllocationReusedSlot());
    assert(doubled.FreeHead()==2u && doubled.CheckLinks());
    // Positive source growth increment: initial 4, then 4+3=7, 7+3=10.
    source::HostAllocatorList additive(3u);
    for(std::uint32_t i=0u;i<10u;++i) {
        assert(additive.TryAppend(0x40000000u+i,slot));
        assert(additive.Capacity()==(i<4u?4u:(i<7u?7u:10u)));
    }
    assert(additive.CheckLinks());
    // Growth +0x08 == -1 is a source early return. The host refuses
    // unbacked allocation but permits already reserved slots and reuse.
    source::HostAllocatorList fixed(source::kFixedCapacity,2u);
    assert(fixed.TryAppend(1u,slot) && slot==0u);
    assert(fixed.TryAppend(2u,slot) && slot==1u);
    const auto oldIndex=slot;
    assert(!fixed.TryAppend(3u,slot) && slot==oldIndex);
    assert(fixed.HighWater()==2u && fixed.Capacity()==2u);
    assert(fixed.TryResetFreeChain());
    assert(fixed.TryAppend(4u,slot) && slot==0u && fixed.LastAllocationReusedSlot());
    assert(fixed.TryAppend(5u,slot) && slot==1u && fixed.LastAllocationReusedSlot());
    assert(!fixed.TryAppend(6u,slot));
    assert(fixed.CheckLinks());
    source::HostAllocatorList zeroFixed(source::kFixedCapacity);
    assert(!zeroFixed.TryAppend(1u,slot) && zeroFixed.HighWater()==0u);
    assert(zeroFixed.TryResetFreeChain());
    assert(zeroFixed.FreeHead()==source::kInvalid && zeroFixed.CheckLinks());
    // Deterministic lifecycle stress: append, unlink, and reset must keep
    // tail order, self-marked detached slots, and the free chain distinct.
    source::HostAllocatorList varied(7u);
    struct Known {std::uint16_t index;std::uint32_t token;};
    std::vector<Known> expected;
    std::uint32_t rng=0x5EED1776u;
    for(std::uint32_t step=0u;step<3500u;++step) {
        rng^=rng<<13; rng^=rng>>17; rng^=rng<<5;
        const auto command=rng%17u;
        if(command==0u) {
            assert(varied.TryResetFreeChain());
            expected.clear();
        } else if(command<=5u && !expected.empty()) {
            const auto victim=static_cast<std::size_t>(rng%expected.size());
            assert(varied.TryUnlink(expected[victim].index));
            assert(varied.TryUnlink(expected[victim].index));
            expected.erase(expected.begin()+static_cast<std::ptrdiff_t>(victim));
        } else {
            const std::uint32_t token=0x90000000u+step;
            assert(varied.TryAppend(token,slot));
            expected.push_back({slot,token});
        }
        assert(varied.CheckLinks());
        const auto observed=varied.ActiveValues();
        assert(observed.size()==expected.size());
        for(std::size_t j=0u;j<expected.size();++j)
            assert(observed[j]==expected[j].token);
    }
    // Source original 8B slots cannot index 0xFFFF: host fails closed at
    // 65,535 allocated nodes without allowing short high-water rollover.
    source::HostAllocatorList bounded;
    for(std::uint32_t i=0u;i<source::kMaxHostSlots;++i)
        assert(bounded.TryAppend(0x51000000u+i,slot));
    assert(bounded.HighWater()==source::kMaxHostSlots);
    assert(bounded.Capacity()==source::kMaxHostSlots);
    assert(bounded.ActiveCount()==source::kMaxHostSlots);
    assert(bounded.CheckLinks());
    assert(!bounded.TryAppend(0x5F000000u,slot));
    assert(bounded.TryResetFreeChain());
    assert(bounded.FreeHead()==0u && bounded.CheckLinks());
    assert(bounded.TryAppend(0x5F000001u,slot));
    assert(slot==0u && bounded.LastAllocationReusedSlot());
    assert(bounded.HighWater()==source::kMaxHostSlots && bounded.CheckLinks());
    // No original memory pointers, network table publication or engine heap.
    assert(!source::CanPublishRetailAllocator());
    std::puts("PASS Phase1776 source-shaped engine capacity doubling/additive, "
              "fixed-capacity refusal, unlink distinction, reset/free-chain "
              "reallocation and 16-bit high-water limit; retail DISABLED");
}
