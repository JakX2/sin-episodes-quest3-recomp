#include "sin_compat/original_client_world_finalizer_tail_phase1735.hpp"
#include "sin_compat/original_client_world_pre_vector_stage_phase1730.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
namespace tail=sin_compat::original_client_world_finalizer_tail_phase1735;
namespace phase=sin_compat::original_client_world_finalizer_prefix_phase1734;
namespace pre=sin_compat::original_client_world_pre_vector_stage_phase1730;
namespace v=tail::v;
namespace vec=tail::vec;
struct Context {
    unsigned cleanupCalls=0,allocations=0,freeRequests=0;
    std::uint8_t* owner=nullptr;
    std::uint32_t expectedTickcount=0;
};
void recordCleanup(std::uint32_t label,void* context) noexcept {
    auto& c=*static_cast<Context*>(context);
    assert(label==0x24271DA0u || label==0x24272B10u);
    ++c.cleanupCalls;
}
bool allowAllocate(std::size_t n,void* context) noexcept {
    auto& c=*static_cast<Context*>(context);
    assert(n==36u);
    ++c.allocations;
    return true;
}
void recordNullFree(std::uint32_t sourceArg,void* context) noexcept {
    auto& c=*static_cast<Context*>(context);
    assert(sourceArg==0u);
    // The source writes the tickcount before calling the wrapper, and
    // clears +0xA8 and sets +0x142 flag only AFTER the wrapper returns.
    assert(v::Load32LE(c.owner+0x88u)==c.expectedTickcount);
    assert(v::Load32LE(c.owner+0xA8u)==0u);
    assert((c.owner[0x142u]&4u)==0u);
    ++c.freeRequests;
}
int main() {
    std::array<std::uint8_t,tail::kOwnerBytes> owner{};
    pre::lazy::HostOwnedStatic f{},s{};
    vec::HostOwnedSidecar sidecar{};
    Context context{};
    context.owner=owner.data();
    const pre::embedded::BssTripleBits bss{};
    constexpr std::uint32_t ownerToken=0x10002000u;
    constexpr std::uint32_t allocationToken=0x10010000u;
    assert(pre::MakeInertPreVectorSnapshot(owner.data(),owner.size(),
        f,s,recordCleanup,&context,bss).status==
        pre::Status::ProducedInertPreVectorSnapshot);
    assert(vec::MakeOriginalTwoInsertions(owner.data(),owner.size(),sidecar,
        ownerToken,allocationToken,allowAllocate,&context).status==
        vec::Status::ProducedTwoInsertSnapshot);
    assert(phase::pre::ApplyInertPreFinalizerTail(owner.data(),owner.size(),
        sidecar,allocationToken).status==
        phase::pre::Status::ProducedInertPreFinalizerSnapshot);
    const v::Vec3Bits first{},second{};
    assert(phase::ExtendZeroedCWorldFinalizerPrefix(owner.data(),owner.size(),
        sidecar,ownerToken,first,second).status==
        phase::Status::ProducedInertPrefixBeforeEngineGlobalRead);
    assert(context.cleanupCalls==2u && context.allocations==1u);
    const auto saved=owner;
    constexpr std::uint32_t tickcount=0x1234ABCDu;
    context.expectedTickcount=tickcount;
    assert(tail::CompleteGuardedInertSourceConstructorTrace(nullptr,owner.size(),
        ownerToken,tickcount,recordNullFree,&context).status==tail::Status::RefusedNull);
    assert(tail::CompleteGuardedInertSourceConstructorTrace(owner.data(),owner.size()-1u,
        ownerToken,tickcount,recordNullFree,&context).status==tail::Status::RefusedShort);
    assert(tail::CompleteGuardedInertSourceConstructorTrace(owner.data(),owner.size(),
        0x240C9F40u,tickcount,recordNullFree,&context).status==
        tail::Status::RefusedInvalidOwnerToken);
    assert(tail::CompleteGuardedInertSourceConstructorTrace(owner.data(),owner.size(),
        ownerToken,tickcount,nullptr,&context).status==
        tail::Status::RefusedMissingAllocatorWitness);
    assert(owner==saved && context.freeRequests==0u);
    v::Store32LE(owner.data()+0xA8u,0x10020000u);
    assert(tail::CompleteGuardedInertSourceConstructorTrace(owner.data(),owner.size(),
        ownerToken,tickcount,recordNullFree,&context).status==
        tail::Status::RefusedNonNullSourceFree);
    v::Store32LE(owner.data()+0xA8u,0u);
    assert(owner==saved && context.freeRequests==0u);
    const auto result=tail::CompleteGuardedInertSourceConstructorTrace(
        owner.data(),owner.size(),ownerToken,tickcount,recordNullFree,&context);
    assert(result.status==tail::Status::CompletedInertSourceConstructorTrace);
    assert(result.syntheticOriginalConstructorReturnToken==ownerToken);
    assert(context.freeRequests==1u);
    assert(v::Load32LE(owner.data()+0x88u)==tickcount);
    assert(v::Load32LE(owner.data()+0xA8u)==0u);
    assert((owner[0x142u]&4u)!=0u);
    assert(v::Load32LE(owner.data()+0x10u)==allocationToken);
    assert(sidecar.words[0][1]==ownerToken+0x220u);
    assert(sidecar.words[1][1]==ownerToken+0x25Cu);
    const auto after=owner;
    assert(tail::CompleteGuardedInertSourceConstructorTrace(owner.data(),owner.size(),
        ownerToken,tickcount,recordNullFree,&context).status==
        tail::Status::RefusedAlreadyApplied);
    assert(context.freeRequests==1u && owner==after);
    assert(!tail::CanPublishRetailCWorld());
    std::puts("PASS Phase1735 original 2006 CWorld guarded constructor FULL "
              "control-flow host trace; gpGlobals tickcount +0x18 copied, "
              "NULL allocator dispatch recorded only, source epilogue owner "
              "token, no actual engine, retail CWorld or Quest gameplay");
}
