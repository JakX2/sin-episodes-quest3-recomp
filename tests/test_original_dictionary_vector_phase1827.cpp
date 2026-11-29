// Phase1827: original dictionary array source capacity/count logic,
// all outputs into HOST-OWNED uint32_t token storage.
//
// Original x86 functions are NOT called. This covers the 16B
// wrapper/46B inner append/46B grow-count and 110B allocator
// decision prefix, with actual CRT alloc/realloc abstracted.
#include "sin_compat/original_dictionary_vector_phase1827.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
namespace d=sin_compat::original_dictionary_vector_phase1827;
struct Allocator final:d::HostAllocator {
    std::size_t calls=0u;
    std::size_t failAt=static_cast<std::size_t>(-1);
    std::uint32_t lastCapacity=0u;
    bool ReserveHostSourceElementSlots(
          std::uint32_t capacity) noexcept override {
        const auto i=calls++;
        if(i==failAt)return false;
        lastCapacity=capacity;
        return true;
    }
};
static std::array<std::uint32_t,5u> SourceFiveObjects() {
    return {{0x2251BA84u,0x22575288u,0x224E250Cu,
             0x2250967Cu,0x224E1E4Cu}};
}
static void CheckFive() {
    Allocator alloc{};
    d::HostDictionaryArray array(alloc);
    const auto objects=SourceFiveObjects();
    for(std::size_t i=0u;i<objects.size();++i) {
        const auto r=array.AppendSourceObject(objects[i]);
        assert(r.status==d::Status::Completed &&
               r.oldCount==i && r.newCount==i+1u &&
               r.finalCapacity==8u &&
               r.sourceAppendedAtOldCount &&
               r.copiedPointerValue &&
               r.sourceShiftHadZeroElements);
        if(i==0u)assert(r.originalWouldGrow);
        else assert(!r.originalWouldGrow);
    }
    assert(alloc.calls==1u && alloc.lastCapacity==8u);
    assert(array.Size()==5u);
    const auto state=array.Snapshot();
    assert(state.capacity==8u && state.growPolicy==0 &&
           state.count==5u &&
           state.sourcePointerArrayWasAllocated &&
           state.sourceCachedPointerWouldBeSet);
    for(std::size_t i=0u;i<5u;++i)
        assert(array.Read(i)==objects[i]);
    assert(array.Read(5u)==0u);
}
int main() {
    static_assert(d::kOriginalWrapperBytes==16u);
    static_assert(d::kOriginalInnerAppendBytes==46u);
    static_assert(d::kOriginalGrowByOneBytes==46u);
    static_assert(d::kOriginalShiftBytes==53u);
    assert(!d::CanPublishRetailModules());
    CheckFive();
    for(std::size_t i=0u;i<256u;++i)CheckFive();

    // Original zero capacity -> 8 -> 16 -> 32 -> 64 for
    // normal (zero) growth policy. Host bounded at 64 entries.
    {
        Allocator a{};
        d::HostDictionaryArray b(a);
        for(std::uint32_t i=0u;i<64u;++i) {
            const auto outcome=b.AppendSourceObject(0x70000000u+i*4u);
            assert(outcome.status==d::Status::Completed &&
                   outcome.newCount==i+1u &&
                   b.Read(i)==0x70000000u+i*4u);
            const auto wanted=i<8u?8u:i<16u?16u:i<32u?32u:64u;
            assert(outcome.finalCapacity==wanted);
        }
        const auto full=b.AppendSourceObject(0x80000000u);
        assert(full.status==d::Status::Overflow &&
               b.Size()==64u);
        assert(a.calls==4u && a.lastCapacity==64u);
    }
    // Source original allocation failure is NOT an original
    // error return from 16B wrapper. This added host guard
    // preserves count/array state without writing pointer tokens.
    {
        Allocator a{};
        a.failAt=0u;
        d::HostDictionaryArray b(a);
        const auto r=b.AppendSourceObject(0x12345678u);
        assert(r.status==d::Status::HostMemoryUnavailable &&
               r.oldCount==0u && b.Size()==0u &&
               b.Snapshot().capacity==0u);
    }
    {
        Allocator a{};
        a.failAt=1u; // failure at 9th original append
        d::HostDictionaryArray b(a);
        for(std::uint32_t i=0u;i<8u;++i)
            assert(b.AppendSourceObject(0x60000000u+i).status==
                   d::Status::Completed);
        const auto r=b.AppendSourceObject(0x60000008u);
        assert(r.status==d::Status::HostMemoryUnavailable &&
               b.Size()==8u && b.Snapshot().capacity==8u);
        for(std::uint32_t i=0u;i<8u;++i)
            assert(b.Read(i)==0x60000000u+i);
    }
    // Host-only source growth-policy decision: a negative
    // policy refuses only when growth is actually required.
    std::uint32_t capacity=0u;
    assert(d::SourceGrowth(8u,-1,5u,capacity) && capacity==8u);
    assert(!d::SourceGrowth(8u,-1,9u,capacity));
    assert(d::SourceGrowth(8u,3,14u,capacity) && capacity==14u);
    assert(!d::SourceGrowth(64u,0,65u,capacity));
    // Original accepts NULL object pointer token, no fabricated
    // default object.
    {
        Allocator a{};
        d::HostDictionaryArray b(a);
        assert(b.AppendSourceObject(0u).status==d::Status::Completed);
        assert(b.Read(0u)==0u);
    }
    std::puts("PASS Phase1827 complete original dictionary vector count/capacity semantics: 257 five-static-registration batches, 64-value growth, 2 failed allocs, no real CRT or original game DLL");
}
