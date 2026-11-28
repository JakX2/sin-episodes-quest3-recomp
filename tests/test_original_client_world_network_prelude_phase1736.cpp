#include "sin_compat/original_client_world_network_prelude_phase1736.hpp"
#include "sin_compat/original_client_world_pre_vector_stage_phase1730.hpp"
#include "sin_compat/original_client_world_finalizer_prefix_phase1734.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
namespace n=sin_compat::original_client_world_network_prelude_phase1736;
namespace pre=sin_compat::original_client_world_pre_vector_stage_phase1730;
namespace prefix=sin_compat::original_client_world_finalizer_prefix_phase1734;
namespace tail=n::tail;
namespace v=n::v;
namespace vec=n::vec;
struct Context {
    unsigned cleanupCalls=0u;
    unsigned allocations=0u;
    unsigned freeWitnesses=0u;
};
void recordCleanup(std::uint32_t va,void* context) noexcept {
    assert(va==0x24271DA0u || va==0x24272B10u);
    ++static_cast<Context*>(context)->cleanupCalls;
}
bool allocate(std::size_t n,void* context) noexcept {
    assert(n==36u);
    ++static_cast<Context*>(context)->allocations;
    return true;
}
void recordFree(std::uint32_t arg,void* context) noexcept {
    assert(arg==0u);
    ++static_cast<Context*>(context)->freeWitnesses;
}
int main() {
    std::array<std::uint8_t,n::kOwnerBytes> owner{};
    pre::lazy::HostOwnedStatic f{},s{};
    vec::HostOwnedSidecar sidecar{};
    Context context{};
    constexpr std::uint32_t ownerToken=0x10002000u;
    constexpr std::uint32_t storageToken=0x10010000u;
    assert(pre::MakeInertPreVectorSnapshot(owner.data(),owner.size(),
        f,s,recordCleanup,&context,{}).status==
        pre::Status::ProducedInertPreVectorSnapshot);
    assert(vec::MakeOriginalTwoInsertions(owner.data(),owner.size(),sidecar,
        ownerToken,storageToken,allocate,&context).status==
        vec::Status::ProducedTwoInsertSnapshot);
    assert(prefix::pre::ApplyInertPreFinalizerTail(owner.data(),owner.size(),
        sidecar,storageToken).status==
        prefix::pre::Status::ProducedInertPreFinalizerSnapshot);
    assert(prefix::ExtendZeroedCWorldFinalizerPrefix(owner.data(),owner.size(),
        sidecar,ownerToken,{},{}).status==
        prefix::Status::ProducedInertPrefixBeforeEngineGlobalRead);
    assert(tail::CompleteGuardedInertSourceConstructorTrace(owner.data(),
        owner.size(),ownerToken,0xF1234567u,recordFree,&context).status==
        tail::Status::CompletedInertSourceConstructorTrace);
    assert(context.cleanupCalls==2u && context.allocations==1u &&
           context.freeWitnesses==1u);
    n::HostOwnedWorldSingleton singleton{};
    n::HostOwnedStaticResetFields globals{0xDEADBEEFu,0x12345678u};
    n::v::Store32LE(owner.data()+0x480u,0xFEEDFACEu);
    auto old=owner;
    assert(n::TagSourceWorldAfterCompletedConstructor(nullptr,owner.size(),
        singleton,ownerToken).status==n::Status::RefusedNull);
    assert(n::TagSourceWorldAfterCompletedConstructor(owner.data(),owner.size()-1,
        singleton,ownerToken).status==n::Status::RefusedShort);
    assert(n::TagSourceWorldAfterCompletedConstructor(owner.data(),owner.size(),
        singleton,0x240C9F40u).status==n::Status::RefusedUnsafeOwnerToken);
    assert(n::RunInertWorldCreatorNetworkPrelude(owner.data(),owner.size(),
        singleton,ownerToken,globals).status==n::Status::RefusedUnboundSingleton);
    assert(owner==old && singleton.stage==n::Stage::Unbound);
    const auto tagged=n::TagSourceWorldAfterCompletedConstructor(owner.data(),
        owner.size(),singleton,ownerToken);
    assert(tagged.status==n::Status::BoundInertWorldVtables);
    assert(singleton.syntheticOwnerToken==ownerToken &&
           singleton.stage==n::Stage::WorldTagged);
    for(std::size_t i=0u;i<4u;++i)
        assert(v::Load32LE(owner.data()+i*4u)==n::kBootstrapWorldVTables[i]);
    for(std::size_t i=16u;i<owner.size();++i)assert(owner[i]==old[i]);
    const auto posttag=owner;
    assert(n::TagSourceWorldAfterCompletedConstructor(owner.data(),owner.size(),
        singleton,ownerToken).status==n::Status::RefusedStageAlreadyAdvanced);
    assert(n::RunInertWorldCreatorNetworkPrelude(owner.data(),owner.size(),
        singleton,ownerToken+0x1000u,globals).status==
        n::Status::RefusedWrongSingletonToken);
    v::Store32LE(owner.data()+0u,0u);
    assert(n::RunInertWorldCreatorNetworkPrelude(owner.data(),owner.size(),
        singleton,ownerToken,globals).status==n::Status::RefusedUnexpectedWorldVtable);
    assert(globals.first==0xDEADBEEFu && globals.second==0x12345678u);
    owner=posttag;
    auto prelude=n::RunInertWorldCreatorNetworkPrelude(owner.data(),owner.size(),
        singleton,ownerToken,globals);
    assert(prelude.status==n::Status::PreludeAppliedAndRequiresOriginalSharedNetworkInitializer);
    assert(prelude.blockedOriginalNetworkVA==0x240C8FE0u);
    assert(prelude.blockedNetworkableReturnOffset==8u);
    assert(globals.first==0u && globals.second==0u);
    assert(v::Load32LE(owner.data()+0x480u)==0u);
    assert(singleton.stage==n::Stage::PreludeApplied);
    for(std::size_t i=0u;i<owner.size();++i)
        if(i<0x480u || i>=0x484u)assert(owner[i]==posttag[i]);
    const auto final=owner;
    assert(n::RunInertWorldCreatorNetworkPrelude(owner.data(),owner.size(),
        singleton,ownerToken,globals).status==n::Status::RefusedStageAlreadyAdvanced);
    assert(owner==final);
    assert(!n::CanPublishRetailWorldNetworkable());
    std::puts("PASS Phase1736: authenticated world bootstrap four vtable labels, "
              "two distinct original 11B global resets, +0x480 clear and "
              "source 75B initializer blocked, no retail CWorld networkable");
}
