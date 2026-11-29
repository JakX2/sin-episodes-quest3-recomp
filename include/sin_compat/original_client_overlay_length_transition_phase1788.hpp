#pragma once
// Phase1788: source-authenticated operation ORDER of original 353B
// 0x240C3500 animation-overlay length handler. INERT plan only.
// Real game methods, virtual calls and 32B/68B vector helpers remain OFF.
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace sin_compat::original_client_overlay_length_transition_phase1788 {
inline constexpr std::uint32_t kOriginalHandlerVA=0x240C3500u;
inline constexpr std::uint32_t kOriginalDetachVA=0x240C04E0u;
inline constexpr std::uint32_t kOriginalInsertOverlayVA=0x240C07D0u;
inline constexpr std::uint32_t kOriginalInsertCompanionVA=0x240C2890u;
inline constexpr std::uint32_t kOriginalEraseCompanionVA=0x240C06E0u;
inline constexpr std::uint32_t kOriginalRebuildLayerVA=0x24061220u;
inline constexpr std::uint32_t kOriginalOverlayMemberOffset=0x7A4u;
inline constexpr std::uint32_t kOriginalOverlayCountOffset=0x7B0u;
inline constexpr std::uint32_t kOriginalCompanionMemberOffset=0x7B8u;
inline constexpr std::uint32_t kOriginalCompanionCountOffset=0x7C4u;
inline constexpr std::uint32_t kOriginalRegisteredLayerCountOffset=0x794u;
inline constexpr std::uint32_t kOriginalOverlayItemStride=32u;
inline constexpr std::uint32_t kOriginalCompanionItemStride=68u;
inline constexpr std::uint32_t kOriginalRegisteredLayerStride=12u;
inline constexpr std::uint32_t kSourceOverlayLimit=15u;

enum class StepKind : std::uint8_t {
    DetachPreviousLayer,
    InsertOverlayItems,
    InsertCompanionItems,
    RemoveOverlayItems,
    RemoveCompanionItems,
    RebuildLayer,
};
struct Step final {
    StepKind kind=StepKind::DetachPreviousLayer;
    std::uint32_t sourceVA=0u;
    std::uint32_t indexOrStart=0u;
    std::uint32_t count=0u;
};
struct TransitionPlan final {
    std::uint32_t oldCount=0u;
    std::uint32_t requestedCount=0u;
    std::uint32_t companionPreviousCount=0u;
    bool changed=false;
    std::vector<Step> orderedCalls;
    bool CanExecuteRetailCallbacks() const noexcept {return false;}
};

// Source handler first exits if counts are equal. Otherwise it detaches
// each old 32B layer, grows/shrinks the 32B overlay plus 68B companion,
// and rebuilds all requested layers through original gameplay methods.
// The companion append offset is read from parent+0x7C4, independent
// of the old overlay count at +0x7B0. This host model never calls them.
inline bool TryPlan(std::uint32_t oldCount,std::uint32_t requestedCount,
                    std::uint32_t companionPreviousCount,
                    TransitionPlan& output) {
    if(oldCount>kSourceOverlayLimit || requestedCount>kSourceOverlayLimit ||
       companionPreviousCount>4096u)return false; // host safety gate
    TransitionPlan candidate{};
    candidate.oldCount=oldCount;
    candidate.requestedCount=requestedCount;
    candidate.companionPreviousCount=companionPreviousCount;
    if(oldCount==requestedCount) {
        output=std::move(candidate);
        return true;
    }
    candidate.changed=true;
    candidate.orderedCalls.reserve(static_cast<std::size_t>(oldCount)+
                                   static_cast<std::size_t>(requestedCount)+2u);
    for(std::uint32_t i=0u;i<oldCount;++i)
        candidate.orderedCalls.push_back(
            {StepKind::DetachPreviousLayer,kOriginalDetachVA,i,1u});
    if(requestedCount>oldCount) {
        const auto extra=requestedCount-oldCount;
        candidate.orderedCalls.push_back(
            {StepKind::InsertOverlayItems,kOriginalInsertOverlayVA,oldCount,extra});
        candidate.orderedCalls.push_back(
            {StepKind::InsertCompanionItems,kOriginalInsertCompanionVA,
             companionPreviousCount,extra});
    } else {
        const auto removed=oldCount-requestedCount;
        // Tail removal: original generic relocation condition evaluates
        // to zero remaining items for this specific count-change path.
        candidate.orderedCalls.push_back(
            {StepKind::RemoveOverlayItems,kOriginalHandlerVA,requestedCount,removed});
        candidate.orderedCalls.push_back(
            {StepKind::RemoveCompanionItems,kOriginalEraseCompanionVA,
             requestedCount,removed});
    }
    for(std::uint32_t i=0u;i<requestedCount;++i)
        candidate.orderedCalls.push_back(
            {StepKind::RebuildLayer,kOriginalRebuildLayerVA,i,1u});
    output=std::move(candidate);
    return true;
}
inline constexpr bool CanPublishRetailNetworking() noexcept {return false;}
static_assert(kOriginalOverlayMemberOffset+12u==kOriginalOverlayCountOffset);
static_assert(kOriginalCompanionMemberOffset+12u==kOriginalCompanionCountOffset);
static_assert(!CanPublishRetailNetworking());
} // namespace sin_compat::original_client_overlay_length_transition_phase1788
