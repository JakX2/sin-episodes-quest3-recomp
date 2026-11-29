#pragma once
// Phase1827: original SiN Episodes 2006 PE32 dictionary registration
// vector APPEND behavior behind vtable +0x24 at 0x22278BD0.
//
// Source original complete functions:
// wrapper 0x22278BD0 16B -> inner append 0x22278BE0 46B ->
// increment+capacity 0x22278C50 46B -> shift 0x22278C10 53B
// and capacity allocator helper 0x22278C80 110B.
//
// Real Source C++ vector subobject this =
// DWORD[0x2251BA80] + 0x24 = 0x2251BAB4;
//   +0x00 32-bit array pointer (host does not reproduce allocator)
//   +0x04 32-bit capacity
//   +0x08 signed grow-by policy
//   +0x0C 32-bit count
//   +0x10 cached array pointer
//
// For the original 5 dictionary singleton registrations the
// source count starts zero and default growth policy is zero:
// first append requests capacity EIGHT, five entries fit, no
// shift or further allocation. We model bounds and token stores;
// original CRT allocation/realloc bytes are NOT reproduced.
//
// Every original source pointer is an INERT 32-bit integer label.
// This is host-owned storage ONLY and cannot run original game DLLs.
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace sin_compat::original_dictionary_vector_phase1827 {
inline constexpr std::uint32_t kOriginalProviderGlobalVA=0x2251BA80u;
inline constexpr std::uint32_t kOriginalProviderObjectVA=0x2251BA90u;
inline constexpr std::uint32_t kOriginalProviderVtableVA=0x22454CBCu;
inline constexpr std::uint32_t kOriginalArrayOwnerVA=0x2251BAB4u;
inline constexpr std::uint32_t kOriginalWrapperVA=0x22278BD0u;
inline constexpr std::size_t kOriginalWrapperBytes=16u;
inline constexpr std::uint32_t kOriginalInnerAppendVA=0x22278BE0u;
inline constexpr std::size_t kOriginalInnerAppendBytes=46u;
inline constexpr std::uint32_t kOriginalShiftVA=0x22278C10u;
inline constexpr std::size_t kOriginalShiftBytes=53u;
inline constexpr std::uint32_t kOriginalGrowByOneVA=0x22278C50u;
inline constexpr std::size_t kOriginalGrowByOneBytes=46u;
inline constexpr std::uint32_t kOriginalCapacityGrowVA=0x22278C80u;
inline constexpr std::size_t kOriginalCapacityGrowBytes=110u;
inline constexpr std::uint32_t kOriginalArrayPointerFieldVA=0x2251BAB4u;
inline constexpr std::uint32_t kOriginalCapacityFieldVA=0x2251BAB8u;
inline constexpr std::uint32_t kOriginalGrowPolicyFieldVA=0x2251BABCu;
inline constexpr std::uint32_t kOriginalCountFieldVA=0x2251BAC0u;
inline constexpr std::uint32_t kOriginalCachedPointerFieldVA=0x2251BAC4u;
inline constexpr std::size_t kOriginalStaticDictionaryObjects=5u;
inline constexpr std::size_t kMaxHostArrayEntries=64u;
inline constexpr std::uint32_t kInitialOriginalGrowCapacity=8u;
inline constexpr bool kOriginalCrtAllocatorReconstructed=false;
inline constexpr bool kOriginalNativeModuleRunnable=false;
static_assert(kOriginalProviderObjectVA+0x24u==kOriginalArrayOwnerVA);
static_assert(kOriginalCountFieldVA-kOriginalArrayPointerFieldVA==12u);

struct OriginalLayoutSnapshot final {
    std::uint32_t capacity=0u;
    std::int32_t growPolicy=0;
    std::uint32_t count=0u;
    bool sourcePointerArrayWasAllocated=false;
    bool sourceCachedPointerWouldBeSet=false;
};
enum class Status :std::uint8_t {
    Completed, HostMemoryUnavailable, Overflow, UnsupportedSourcePolicy
};
struct Result final {
    Status status=Status::HostMemoryUnavailable;
    std::uint32_t oldCount=0u;
    std::uint32_t newCount=0u;
    std::uint32_t finalCapacity=0u;
    bool originalWouldGrow=false;
    bool sourceAppendedAtOldCount=false;
    bool copiedPointerValue=false;
    bool sourceShiftHadZeroElements=true;
};
class HostAllocator {
public:
    virtual ~HostAllocator()=default;
    virtual bool ReserveHostSourceElementSlots(
        std::uint32_t newCapacity) noexcept=0;
};
// Original zero-capacity source append initializes capacity8.
// Normal zero growPolicy doubles nonzero capacity (when more slots
// required). Positive growPolicy increments capacity in steps.
// Negative -1 is an original special-case allocator path with
// different behavior; we refuse safely rather than guessing.
inline bool SourceGrowth(std::uint32_t oldCapacity,
                         std::int32_t growPolicy,
                         std::uint32_t need,
                         std::uint32_t& newCapacity) noexcept {
    newCapacity=oldCapacity;
    if(need<=newCapacity)return true;
    if(growPolicy<0)return false;
    while(newCapacity<need) {
        const auto candidate=newCapacity==0u?kInitialOriginalGrowCapacity:
            growPolicy>0?
                newCapacity+static_cast<std::uint32_t>(growPolicy):
                newCapacity*2u;
        if(candidate<=newCapacity || candidate>kMaxHostArrayEntries)
            return false;
        newCapacity=candidate;
    }
    return true;
}
class HostDictionaryArray final {
public:
    explicit HostDictionaryArray(HostAllocator& allocator) noexcept
        :allocator_(allocator){}
    Result AppendSourceObject(std::uint32_t opaqueOriginalObjectVA) noexcept {
        Result r{};
        r.oldCount=state_.count;
        if(state_.count>=kMaxHostArrayEntries ||
           state_.count==std::numeric_limits<std::uint32_t>::max()) {
            r.status=Status::Overflow;
            return r;
        }
        const auto required=state_.count+1u;
        std::uint32_t candidateCapacity=state_.capacity;
        if(!SourceGrowth(state_.capacity,state_.growPolicy,
                         required,candidateCapacity)) {
            r.status=Status::UnsupportedSourcePolicy;
            return r;
        }
        r.originalWouldGrow=candidateCapacity!=state_.capacity;
        if(r.originalWouldGrow) {
            // Original 0x22278C80 calls CRT allocation or
            // reallocation. We use a HOST callback and only
            // commit new capacity after it succeeds.
            if(!allocator_.ReserveHostSourceElementSlots(candidateCapacity)) {
                r.status=Status::HostMemoryUnavailable;
                return r;
            }
            state_.capacity=candidateCapacity;
            state_.sourcePointerArrayWasAllocated=true;
        }
        // Original 0x22278C50 increments count BEFORE the caller
        // 0x22278BE0 assigns *sourceArg to [array+oldCount*4].
        // Source shift helper 0x22278C10 receives (oldCount,1)
        // after count increment; remaining-to-shift=0, so no move.
        state_.count=required;
        values_[r.oldCount]=opaqueOriginalObjectVA;
        state_.sourceCachedPointerWouldBeSet=
            state_.sourcePointerArrayWasAllocated;
        r.newCount=state_.count;
        r.finalCapacity=state_.capacity;
        r.sourceAppendedAtOldCount=true;
        r.copiedPointerValue=true;
        r.status=Status::Completed;
        return r;
    }
    OriginalLayoutSnapshot Snapshot() const noexcept {return state_;}
    std::uint32_t Read(std::size_t index) const noexcept {
        return index<state_.count?values_[index]:0u;
    }
    std::size_t Size() const noexcept {return state_.count;}
private:
    HostAllocator& allocator_;
    OriginalLayoutSnapshot state_{};
    std::array<std::uint32_t,kMaxHostArrayEntries> values_{};
};
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(!CanPublishRetailModules() &&
              !kOriginalCrtAllocatorReconstructed &&
              !kOriginalNativeModuleRunnable);
} // namespace
