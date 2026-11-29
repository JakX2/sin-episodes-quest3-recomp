#include "sin_compat/original_client_overlay_original_helper_phase1786.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <vector>

namespace source=sin_compat::original_client_overlay_original_helper_phase1786;
static void Put32(std::vector<std::uint8_t>& data,std::size_t at,
                  std::uint32_t value) {
    assert(at<=data.size() && data.size()-at>=4u);
    for(unsigned b=0;b<4u;++b)
        data[at+b]=static_cast<std::uint8_t>(value>>(b*8u));
}
int main() {
    const auto helper=source::OriginalType5HelperWrites();
    assert(helper.IsType5SourceConstruction());
    // Six source writes, not seven: +4 is untouched in type-5 path.
    std::uint32_t written=0u;
    for(const auto& field:helper.words)if(field.written)++written;
    assert(written==6u && !helper.words[1u].written);
    assert(helper.words[0u].value==0x24126CE0u);
    source::ThreeWords length{};
    assert(source::TryPlanLengthChanged(helper,0xF111u,7u,length));
    assert(length.first==0xF111u && length.second==0x7A4u &&
           length.third==7u && length.targetSourceVA==0x240C3500u &&
           !length.CanInvokeRetail());
    const auto unchanged=length;
    assert(!source::TryPlanLengthChanged(helper,0u,16u,length));
    assert(length.first==unchanged.first && length.third==unchanged.third);
    source::ArrayPreparePlan capacity{};
    assert(source::TryPlanArrayPrepare(helper,0xC222u,capacity));
    assert(capacity.call.first==0xC222u && capacity.call.second==0x7A4u &&
           capacity.call.third==15u &&
           capacity.pointerValueToStore==0xC222u &&
           capacity.call.targetSourceVA==0x240C0780u &&
           !capacity.call.CanInvokeRetail());

    std::vector<std::uint8_t> parent(0x7A8u,0u);
    constexpr std::uint32_t base=48u;
    Put32(parent,0x7A4u,base);
    constexpr std::size_t destinationSize=base+15u*32u;
    for(std::uint32_t i=0u;i<15u;++i) {
        source::LayerProxyPlan plan{};
        assert(source::TryPlanLayer(helper,i,parent,destinationSize,
                                    0xAAA1u,0xBBB2u,0xCCC4u,plan));
        assert(plan.originalLayerIndex==i && plan.computedOffset==base+i*32u);
        assert(plan.wrapperSourceVA==(i==0u?0x24127180u:0x24127150u));
        assert(plan.callWordCount==(i==0u?4u:3u));
        assert(plan.rawCallWords[0]==0xAAA1u &&
               plan.rawCallWords[1]==0xBBB2u &&
               plan.rawCallWords[2]==plan.computedOffset);
        assert(plan.rawCallWords[3]==(i==0u?0xCCC4u:0u));
        assert(plan.callbackFieldWritten==(i==0u));
        assert(!plan.CanInvokeRetail());
    }
    source::LayerProxyPlan sentinel{};
    sentinel.originalLayerIndex=99u;
    assert(!source::TryPlanLayer(helper,15u,parent,destinationSize,
                                 1u,2u,3u,sentinel));
    assert(sentinel.originalLayerIndex==99u);
    assert(!source::TryPlanLayer(helper,14u,parent,destinationSize-1u,
                                 1u,2u,3u,sentinel));
    assert(sentinel.originalLayerIndex==99u);
    Put32(parent,0x7A4u,std::numeric_limits<std::uint32_t>::max());
    assert(!source::TryPlanLayer(helper,14u,parent,destinationSize,
                                 1u,2u,3u,sentinel));
    assert(sentinel.originalLayerIndex==99u);
    for(std::size_t field=0u;field<helper.words.size();++field) {
        auto corrupted=helper;
        if(field==1u)corrupted.words[field].written=true;
        else corrupted.words[field].value^=1u;
        assert(!corrupted.IsType5SourceConstruction());
        assert(!source::TryPlanLengthChanged(corrupted,1u,1u,length));
        assert(!source::TryPlanArrayPrepare(corrupted,1u,capacity));
    }
    assert(!source::CanPublishRetailNetworking());
    std::puts("PASS Phase1786 owner-original seven-DWORD helper write map, indeterminate +4, exact 3/3/3/4 dispatch word counts, 15 source paths and negative bounds; retail callbacks OFF");
}
