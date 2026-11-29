#pragma once
// Phase1786: original 2006 PE32 28-byte AnimOverlay helper WRITE MAP.
// Source addresses are immutable labels, never callable host pointers.
// The native type-5 path writes helper+0, but leaves helper+4 UNWRITTEN;
// unknown allocation memory is not equivalent to a known zero.
#include "sin_compat/original_client_overlay_proxy_offset.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace sin_compat::original_client_overlay_original_helper_phase1786 {
namespace offset=original_client_overlay_proxy_offset;
inline constexpr std::size_t kHelperBytes=28u;
inline constexpr std::uint32_t kOriginalParentMember=0x7A4u;
inline constexpr std::uint32_t kOriginalElementStride=32u;
inline constexpr std::uint32_t kOriginalElementCount=15u;
inline constexpr std::uint32_t kSourceDefaultDataTableProxyVA=0x24126CE0u;
inline constexpr std::uint32_t kSourceLengthChangedHandlerVA=0x240C3500u;
inline constexpr std::uint32_t kSourceArrayPrepareHandlerVA=0x240C0780u;
inline constexpr std::uint32_t kSourceLengthProxyDispatcherVA=0x24127100u;
inline constexpr std::uint32_t kSourceArrayPrepareDispatcherVA=0x24127120u;
inline constexpr std::uint32_t kSourceLaterVarProxyDispatcherVA=0x24127150u;
inline constexpr std::uint32_t kSourceFirstTableProxyDispatcherVA=0x24127180u;

struct SourceWord final {
    bool written=false;
    std::uint32_t value=0u; // source VA or scalar label, not a process pointer
};
struct HelperWriteMap final {
    // Seven DWORDs at offsets 0x00,04,08,0C,10,14,18. The original
    // allocator's previous contents are unknown; unwritten != zero.
    std::array<SourceWord,7u> words{};
    bool IsType5SourceConstruction() const noexcept {
        return words[0].written && !words[1].written &&
               words[0].value==kSourceDefaultDataTableProxyVA &&
               words[2].written && words[2].value==kSourceLengthChangedHandlerVA &&
               words[3].written && words[3].value==kSourceArrayPrepareHandlerVA &&
               words[4].written && words[4].value==kOriginalElementStride &&
               words[5].written && words[5].value==kOriginalParentMember &&
               words[6].written && words[6].value==kOriginalElementCount;
    }
};

// Verified parent calls the nested type-5 RecvProp builder with
// 0x24126CE0 at source RecvProp +0x24; the 621B builder copies it to
// helper +0 only when source RecvProp type == 5.
inline HelperWriteMap OriginalType5HelperWrites() noexcept {
    HelperWriteMap result{};
    result.words[0]={true,kSourceDefaultDataTableProxyVA};
    result.words[1]={false,0u}; // UNWRITTEN, not a known source zero
    result.words[2]={true,kSourceLengthChangedHandlerVA};
    result.words[3]={true,kSourceArrayPrepareHandlerVA};
    result.words[4]={true,kOriginalElementStride};
    result.words[5]={true,kOriginalParentMember};
    result.words[6]={true,kOriginalElementCount};
    return result;
}

struct ThreeWords final {
    std::uint32_t first=0u,second=0u,third=0u;
    std::uint32_t targetSourceVA=0u;
    bool CanInvokeRetail() const noexcept {return false;}
};

// 0x24127100 calls helper+8 with 3 CDECL stack words:
// [original arg2], helper+0x14, [RecvProxyData+4 decoded length].
inline bool TryPlanLengthChanged(const HelperWriteMap& helper,
                                std::uint32_t incomingSourceToken,
                                std::uint32_t incomingLength,
                                ThreeWords& out) noexcept {
    if(!helper.IsType5SourceConstruction() ||
       incomingLength>kOriginalElementCount)return false; // host gate
    out={incomingSourceToken,kOriginalParentMember,incomingLength,
         kSourceLengthChangedHandlerVA};
    return true;
}

// 0x24127120 calls helper+12 with 3 words: [original arg3],
// helper+0x14, helper+0x18. Then stores arg3 through arg2.
// Pointer identities are tokens and no actual memory writes occur.
struct ArrayPreparePlan final {
    ThreeWords call;
    std::uint32_t pointerValueToStore=0u;
};
inline bool TryPlanArrayPrepare(const HelperWriteMap& helper,
                               std::uint32_t incomingThirdWord,
                               ArrayPreparePlan& out) noexcept {
    if(!helper.IsType5SourceConstruction())return false;
    out={{incomingThirdWord,kOriginalParentMember,kOriginalElementCount,
          kSourceArrayPrepareHandlerVA},incomingThirdWord};
    return true;
}

// 0x24127180 passes FOUR words to helper+0:
// original arg1, original arg2, calculated offset, original arg4.
// 0x24127150 passes THREE words to helper+4 instead; +4 is NOT
// initialized by the proven original type-5 source constructor.
struct LayerProxyPlan final {
    std::uint32_t originalLayerIndex=0u;
    std::uint32_t computedOffset=0u;
    std::array<std::uint32_t,4u> rawCallWords{};
    std::uint32_t callWordCount=0u;
    std::uint32_t wrapperSourceVA=0u;
    bool callbackFieldWritten=false;
    bool CanInvokeRetail() const noexcept {return false;}
};
inline bool TryPlanLayer(const HelperWriteMap& helper,
                        std::uint32_t layerIndex,
                        const std::vector<std::uint8_t>& parentStruct,
                        std::size_t destinationByteCount,
                        std::uint32_t incomingFirstWord,
                        std::uint32_t incomingSecondWord,
                        std::uint32_t incomingFourthWord,
                        LayerProxyPlan& out) noexcept {
    if(!helper.IsType5SourceConstruction() || layerIndex>=kOriginalElementCount)
        return false;
    const auto callbackSlot=layerIndex==0u?
        offset::CallbackSlot::HelperPlus0:offset::CallbackSlot::HelperPlus4;
    const auto calculated=offset::Calculate(
        {layerIndex,kOriginalElementStride,kOriginalParentMember,callbackSlot},
        parentStruct);
    if(!calculated.valid)return false;
    const auto destination=static_cast<std::size_t>(
        calculated.computedOriginalProxyOffset);
    if(destination>destinationByteCount ||
       destinationByteCount-destination<kOriginalElementStride)return false;
    LayerProxyPlan candidate{};
    candidate.originalLayerIndex=layerIndex;
    candidate.computedOffset=calculated.computedOriginalProxyOffset;
    candidate.wrapperSourceVA=layerIndex==0u?
        kSourceFirstTableProxyDispatcherVA:kSourceLaterVarProxyDispatcherVA;
    candidate.callbackFieldWritten=helper.words[layerIndex==0u?0u:1u].written;
    if(layerIndex==0u) {
        candidate.rawCallWords={incomingFirstWord,incomingSecondWord,
                                candidate.computedOffset,incomingFourthWord};
        candidate.callWordCount=4u;
    } else {
        candidate.rawCallWords={incomingFirstWord,incomingSecondWord,
                                candidate.computedOffset,0u};
        candidate.callWordCount=3u;
    }
    out=candidate;
    return true;
}
inline constexpr bool CanPublishRetailNetworking() noexcept {return false;}
static_assert(kHelperBytes==7u*sizeof(std::uint32_t));
static_assert(kOriginalElementCount==offset::kOriginalOverlayCount);
static_assert(kOriginalElementStride==offset::kOriginalOverlayByteStride);
static_assert(!CanPublishRetailNetworking());
} // namespace sin_compat::original_client_overlay_original_helper_phase1786
