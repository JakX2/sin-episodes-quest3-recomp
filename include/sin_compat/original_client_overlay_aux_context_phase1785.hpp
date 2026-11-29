#pragma once
// Phase1785: TEST-OWNED 28B auxiliary context for the original SiN 2006
// m_AnimOverlay ReceiveProxy arithmetic. We only model SOURCE-AUTHENTICATED
// fields: callbacks at +0/+4 (kept NULL), 32B stride at +0x10, and the
// parent field offset at +0x14 (0x7A4). Other bytes are unknown and ZERO
// only in this synthetic host fixture. No original callable pointers exist.
// This context never owns a real RecvProp, RecvTable, or game allocation.
#include "sin_compat/original_client_overlay_proxy_offset.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

namespace sin_compat::original_client_overlay_aux_context_phase1785 {
namespace proxy=sin_compat::original_client_overlay_proxy_offset;
inline constexpr std::size_t kSourceAuxContextBytes=28u;
inline constexpr std::uint32_t kSourceParentMemberOffset=0x7A4u;
inline constexpr std::uint32_t kSourceLayerCount=15u;
inline constexpr std::uint32_t kSourceLayerStride=0x20u;
inline constexpr std::uint32_t kSourceCallbackFirstOffset=0u;
inline constexpr std::uint32_t kSourceCallbackLaterOffset=4u;
inline constexpr std::uint32_t kSourceStrideFieldOffset=16u;
inline constexpr std::uint32_t kSourceParentFieldOffset=20u;

struct HostPlan final {
    std::uint32_t index=0u;
    std::uint32_t destinationOffset=0u;
    proxy::CallbackSlot callback=proxy::CallbackSlot::HelperPlus0;
    bool CanInvokeRetailCallback() const noexcept {return false;}
};

// Move-only RAII owner of a synthetic 28B image. Reset/move immediately
// invalidates further proxy planning by its old owner. This is host policy,
// NOT a claim about 2006 heap ownership or native teardown behavior.
class OwnedHostContext final {
public:
    OwnedHostContext():image_(std::make_unique<Image>()) {
        image_->fill(0u);
        Put32(*image_,kSourceStrideFieldOffset,kSourceLayerStride);
        Put32(*image_,kSourceParentFieldOffset,kSourceParentMemberOffset);
    }
    OwnedHostContext(const OwnedHostContext&)=delete;
    OwnedHostContext& operator=(const OwnedHostContext&)=delete;
    OwnedHostContext(OwnedHostContext&&) noexcept=default;
    OwnedHostContext& operator=(OwnedHostContext&&) noexcept=default;
    // Feed malformed TEST-OWNED bytes into the failure gate. No executable
    // callback is ever interpreted as a host function pointer.
    static OwnedHostContext FromRawTestImage(
            const std::array<std::uint8_t,kSourceAuxContextBytes>& raw) {
        OwnedHostContext fixture;
        *fixture.image_=raw;
        return fixture;
    }
    bool Alive() const noexcept {return bool(image_);}
    void Reset() noexcept {image_.reset();}

    bool TryPlan(std::uint32_t index,
                 const std::vector<std::uint8_t>& parentStruct,
                 std::size_t boundedDestinationBytes,
                 HostPlan& output) const noexcept {
        if(!image_ || index>=kSourceLayerCount ||
           Get32(*image_,kSourceCallbackFirstOffset)!=0u ||
           Get32(*image_,kSourceCallbackLaterOffset)!=0u ||
           Get32(*image_,kSourceStrideFieldOffset)!=kSourceLayerStride ||
           Get32(*image_,kSourceParentFieldOffset)!=kSourceParentMemberOffset)
            return false;
        const auto callback=index==0u?
            proxy::CallbackSlot::HelperPlus0:
            proxy::CallbackSlot::HelperPlus4;
        const proxy::Input input{index,Get32(*image_,kSourceStrideFieldOffset),
                                 Get32(*image_,kSourceParentFieldOffset),callback};
        const auto result=proxy::Calculate(input,parentStruct);
        if(!result.valid || result.CanInvokeRetailCallback())return false;
        const auto at=static_cast<std::size_t>(result.computedOriginalProxyOffset);
        if(at>boundedDestinationBytes ||
           boundedDestinationBytes-at<kSourceLayerStride)return false;
        output=HostPlan{index,result.computedOriginalProxyOffset,callback};
        return true;
    }
    bool TryPlanAll(const std::vector<std::uint8_t>& parentStruct,
                    std::size_t boundedDestinationBytes,
                    std::vector<HostPlan>& output) const {
        std::vector<HostPlan> candidate;
        candidate.reserve(kSourceLayerCount);
        for(std::uint32_t i=0u;i<kSourceLayerCount;++i) {
            HostPlan plan{};
            if(!TryPlan(i,parentStruct,boundedDestinationBytes,plan))return false;
            candidate.push_back(plan);
        }
        output=std::move(candidate);
        return true;
    }
    std::array<std::uint8_t,kSourceAuxContextBytes> SnapshotForTest() const noexcept {
        return image_?*image_:Image{};
    }
private:
    using Image=std::array<std::uint8_t,kSourceAuxContextBytes>;
    static void Put32(Image& data,std::size_t at,std::uint32_t value) noexcept {
        for(std::size_t i=0u;i<4u;++i)
            data[at+i]=static_cast<std::uint8_t>(value>>(i*8u));
    }
    static std::uint32_t Get32(const Image& data,std::size_t at) noexcept {
        std::uint32_t result=0u;
        for(std::size_t i=0u;i<4u;++i)
            result|=std::uint32_t(data[at+i])<<(i*8u);
        return result;
    }
    std::unique_ptr<Image> image_;
};
inline constexpr bool CanExposeToRetailEngine() noexcept {return false;}
static_assert(sizeof(std::array<std::uint8_t,kSourceAuxContextBytes>)==28u);
static_assert(kSourceLayerCount==proxy::kOriginalOverlayCount);
static_assert(kSourceLayerStride==proxy::kOriginalOverlayByteStride);
static_assert(kSourceStrideFieldOffset==proxy::kOriginalAuxMetadataStrideOffset);
static_assert(kSourceParentFieldOffset==proxy::kOriginalAuxMetadataParentFieldOffset);
static_assert(!CanExposeToRetailEngine());
}
