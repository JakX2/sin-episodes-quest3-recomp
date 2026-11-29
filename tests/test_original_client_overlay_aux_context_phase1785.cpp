#include "sin_compat/original_client_overlay_aux_context_phase1785.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

namespace aux=sin_compat::original_client_overlay_aux_context_phase1785;
namespace proxy=sin_compat::original_client_overlay_proxy_offset;
static void Put32(std::vector<std::uint8_t>& dst,std::size_t at,
                  std::uint32_t x) {
    assert(at<=dst.size() && dst.size()-at>=4u);
    for(unsigned i=0u;i<4u;++i)
        dst[at+i]=static_cast<std::uint8_t>(x>>(i*8u));
}
int main() {
    static_assert(!std::is_copy_constructible_v<aux::OwnedHostContext>);
    static_assert(std::is_nothrow_move_constructible_v<aux::OwnedHostContext>);
    static_assert(aux::kSourceAuxContextBytes==28u);
    assert(!aux::CanExposeToRetailEngine());
    aux::OwnedHostContext context;
    assert(context.Alive());
    const auto image=context.SnapshotForTest();
    for(std::size_t i=0;i<8u;++i)assert(image[i]==0u); // never native callbacks
    assert(image[16u]==0x20u && image[20u]==0xA4u && image[21u]==0x07u);
    // Nonzero callback-like addresses and incorrect helper ABI are refused.
    for(const std::size_t field:{std::size_t{0u},std::size_t{4u},
                                 std::size_t{16u},std::size_t{20u}}) {
        auto corrupted=image;
        corrupted[field]^=1u;
        auto bad=aux::OwnedHostContext::FromRawTestImage(corrupted);
        assert(bad.Alive());
        std::vector<std::uint8_t> baseline(
            aux::kSourceParentMemberOffset+4u,0u);
        aux::HostPlan unchanged{99u,123u,proxy::CallbackSlot::HelperPlus4};
        assert(!bad.TryPlan(0u,baseline,2048u,unchanged));
        assert(unchanged.index==99u && unchanged.destinationOffset==123u);
    }
    const auto parentSize=std::size_t(aux::kSourceParentMemberOffset)+4u;
    std::vector<std::uint8_t> parent(parentSize,0u);
    constexpr std::uint32_t base=128u;
    Put32(parent,aux::kSourceParentMemberOffset,base);
    constexpr std::size_t destinationSize=base+aux::kSourceLayerCount*aux::kSourceLayerStride;
    std::vector<aux::HostPlan> plans;
    assert(context.TryPlanAll(parent,destinationSize,plans));
    assert(plans.size()==15u);
    for(std::uint32_t i=0u;i<15u;++i) {
        assert(plans[i].index==i);
        assert(plans[i].destinationOffset==base+i*0x20u);
        assert(plans[i].callback==(i==0u?proxy::CallbackSlot::HelperPlus0:
                                                proxy::CallbackSlot::HelperPlus4));
        assert(!plans[i].CanInvokeRetailCallback());
    }
    // The last 32B layer must fit in full; a 1-byte truncation is rejected.
    std::vector<aux::HostPlan> sentinel{aux::HostPlan{99u,123u,proxy::CallbackSlot::HelperPlus4}};
    assert(!context.TryPlanAll(parent,destinationSize-1u,sentinel));
    assert(sentinel.size()==1u && sentinel[0].index==99u && sentinel[0].destinationOffset==123u);
    auto untouched=sentinel[0];
    assert(!context.TryPlan(15u,parent,destinationSize,untouched));
    assert(untouched.index==99u && untouched.destinationOffset==123u);
    auto shortParent=parent;
    shortParent.resize(aux::kSourceParentMemberOffset+3u);
    assert(!context.TryPlan(0u,shortParent,destinationSize,untouched));
    assert(untouched.index==99u);
    Put32(parent,aux::kSourceParentMemberOffset,std::numeric_limits<std::uint32_t>::max());
    assert(!context.TryPlan(14u,parent,destinationSize,untouched));
    assert(untouched.index==99u);
    // Even layer zero (no add overflow) needs a bounded host destination.
    assert(!context.TryPlan(0u,parent,destinationSize,untouched));
    Put32(parent,aux::kSourceParentMemberOffset,base);
    // Move transfers ownership; moved-from and reset context are unusable.
    aux::OwnedHostContext moved(std::move(context));
    assert(!context.Alive() && moved.Alive());
    assert(!context.TryPlan(0u,parent,destinationSize,untouched));
    assert(moved.TryPlan(14u,parent,destinationSize,untouched));
    assert(untouched.index==14u);
    moved.Reset();
    assert(!moved.Alive());
    assert(!moved.TryPlan(0u,parent,destinationSize,untouched));
    assert(untouched.index==14u);
    // Fresh context behaves deterministically after teardown/rebuild.
    aux::OwnedHostContext rebuilt;
    std::vector<aux::HostPlan> again;
    assert(rebuilt.TryPlanAll(parent,destinationSize,again));
    for(std::size_t i=0u;i<again.size();++i)
        assert(again[i].destinationOffset==plans[i].destinationOffset &&
               again[i].callback==plans[i].callback);
    std::puts("PASS Phase1785 28B test-owned overlay aux context: 15 indexed paths, +0/+4 proxy split, bounded 32B spans, transactional refusal, move/reset/reuse, native callbacks OFF");
    return 0;
}
