#pragma once
// Phase1787: bounded HOST model of original 65B 0x240C0780 callback
// and its 79B 0x240C0270 backing-capacity helper. The source grows
// a 0x20-byte-item buffer, clears [old active count, requested count)
// and DOES NOT change logical item count at native vector+0x0C.
// No Source allocator/process pointers or 353B gameplay handler invoked.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

namespace sin_compat::original_client_overlay_prepare_array_phase1787 {
inline constexpr std::uint32_t kSourceGrowZeroVA=0x240C0780u;
inline constexpr std::uint32_t kSourceCapacityHelperVA=0x240C0270u;
inline constexpr std::uint32_t kSourceArrayOffset=0x7A4u;
inline constexpr std::uint32_t kSourcePointerOffset=0u;
inline constexpr std::uint32_t kSourceCapacityOffset=4u;
inline constexpr std::uint32_t kSourceGrowModeOffset=8u;
inline constexpr std::uint32_t kSourceLiveCountOffset=12u;
inline constexpr std::uint32_t kSourceDataMirrorOffset=16u;
inline constexpr std::size_t kSourceArrayHeaderBytes=20u;
inline constexpr std::size_t kSourceLayerBytes=32u;
inline constexpr std::uint32_t kOwnerOverlayMaximum=15u;

struct HostOverlayArray final {
    // Host substitutes for original native vector+0x04, +0x08, +0x0C.
    // Data memory is host-owned; original +0/+0x10 pointers are NOT made.
    std::uint32_t capacity=0u;
    std::uint32_t growMode=0u;
    std::uint32_t liveCount=0u;
    std::vector<std::uint8_t> data;
};
struct PrepareResult final {
    bool grewBacking=false;
    std::uint32_t previousCapacity=0u;
    std::uint32_t resultingCapacity=0u;
    std::uint32_t unchangedLiveCount=0u;
    std::size_t zeroedBytes=0u;
    bool CanUseRetailAllocator() const noexcept {return false;}
};
inline bool Valid(const HostOverlayArray& value) noexcept {
    return value.capacity<=kOwnerOverlayMaximum &&
           value.liveCount<=value.capacity &&
           value.data.size()==static_cast<std::size_t>(value.capacity)*kSourceLayerBytes;
}

// Safely model 65B source behavior transactionally. Unlike the 2006
// original, a requested grow when the source's external buffer sentinel
// is set FAILS rather than allowing an unchecked memset past capacity.
inline bool TryPrepare(HostOverlayArray& array,std::uint32_t requestedCount,
                       PrepareResult& output) {
    if(!Valid(array)||requestedCount>kOwnerOverlayMaximum)return false;
    PrepareResult candidate{};
    candidate.previousCapacity=array.capacity;
    candidate.resultingCapacity=array.capacity;
    candidate.unchangedLiveCount=array.liveCount;
    if(requestedCount<=array.liveCount) {
        output=candidate;
        return true;
    }
    if(requestedCount>array.capacity &&
       array.growMode==std::numeric_limits<std::uint32_t>::max())return false;
    HostOverlayArray staged=array;
    if(requestedCount>staged.capacity) {
        staged.data.resize(static_cast<std::size_t>(requestedCount)*kSourceLayerBytes,0u);
        staged.capacity=requestedCount;
        candidate.grewBacking=true;
    }
    std::fill(staged.data.begin()+static_cast<std::size_t>(array.liveCount)*kSourceLayerBytes,
              staged.data.begin()+static_cast<std::size_t>(requestedCount)*kSourceLayerBytes,
              static_cast<std::uint8_t>(0u));
    candidate.resultingCapacity=staged.capacity;
    candidate.zeroedBytes=static_cast<std::size_t>(requestedCount-array.liveCount)*kSourceLayerBytes;
    array=std::move(staged);
    output=candidate;
    return true;
}
inline constexpr bool CanPublishRetailNetworking() noexcept {return false;}
static_assert(kSourceLayerBytes==0x20u);
static_assert(kSourceArrayOffset+kSourceLiveCountOffset==0x7B0u);
static_assert(!CanPublishRetailNetworking());
} // namespace sin_compat::original_client_overlay_prepare_array_phase1787
