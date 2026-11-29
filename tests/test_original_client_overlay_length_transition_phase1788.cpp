#include "sin_compat/original_client_overlay_length_transition_phase1788.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdio>

namespace source=sin_compat::original_client_overlay_length_transition_phase1788;
using Kind=source::StepKind;
static void Validate(std::uint32_t oldCount,std::uint32_t newCount,
                     std::uint32_t previousCompanionCount) {
    source::TransitionPlan plan{};
    assert(source::TryPlan(oldCount,newCount,previousCompanionCount,plan));
    assert(plan.oldCount==oldCount && plan.requestedCount==newCount &&
           plan.companionPreviousCount==previousCompanionCount);
    if(oldCount==newCount) {
        assert(!plan.changed && plan.orderedCalls.empty());
        return;
    }
    assert(plan.changed && !plan.CanExecuteRetailCallbacks());
    assert(plan.orderedCalls.size()==oldCount+newCount+2u);
    std::size_t at=0u;
    for(std::uint32_t i=0u;i<oldCount;++i) {
        const auto step=plan.orderedCalls[at++];
        assert(step.kind==Kind::DetachPreviousLayer &&
               step.sourceVA==0x240C04E0u &&
               step.indexOrStart==i && step.count==1u);
    }
    const auto first=plan.orderedCalls[at++];
    const auto companion=plan.orderedCalls[at++];
    if(newCount>oldCount) {
        assert(first.kind==Kind::InsertOverlayItems &&
               first.sourceVA==0x240C07D0u &&
               first.indexOrStart==oldCount &&
               first.count==newCount-oldCount);
        assert(companion.kind==Kind::InsertCompanionItems &&
               companion.sourceVA==0x240C2890u &&
               companion.indexOrStart==previousCompanionCount &&
               companion.count==newCount-oldCount);
    } else {
        assert(first.kind==Kind::RemoveOverlayItems &&
               first.sourceVA==0x240C3500u &&
               first.indexOrStart==newCount &&
               first.count==oldCount-newCount);
        assert(companion.kind==Kind::RemoveCompanionItems &&
               companion.sourceVA==0x240C06E0u &&
               companion.indexOrStart==newCount &&
               companion.count==oldCount-newCount);
    }
    for(std::uint32_t i=0u;i<newCount;++i) {
        const auto step=plan.orderedCalls[at++];
        assert(step.kind==Kind::RebuildLayer &&
               step.sourceVA==0x24061220u &&
               step.indexOrStart==i && step.count==1u);
    }
    assert(at==plan.orderedCalls.size());
}
int main() {
    static_assert(source::kOriginalOverlayItemStride==32u);
    static_assert(source::kOriginalCompanionItemStride==68u);
    static_assert(source::kOriginalRegisteredLayerStride==12u);
    assert(!source::CanPublishRetailNetworking());
    for(std::uint32_t old=0u;old<=15u;++old)
        for(std::uint32_t requested=0u;requested<=15u;++requested)
            Validate(old,requested,old);
    Validate(2u,7u,9u); // original +0x7C4 companion count != +0x7B0
    source::TransitionPlan sentinel{};
    sentinel.oldCount=99u;
    sentinel.requestedCount=77u;
    assert(!source::TryPlan(16u,1u,1u,sentinel));
    assert(!source::TryPlan(1u,16u,1u,sentinel));
    assert(!source::TryPlan(0u,2u,4097u,sentinel));
    assert(sentinel.oldCount==99u && sentinel.requestedCount==77u);
    std::puts("PASS Phase1788 original 353B length handler call plan, 256 valid transitions, detach / 32B+68B vector change / rebuild ordering, invalid count refusal; gameplay callbacks OFF");
}
