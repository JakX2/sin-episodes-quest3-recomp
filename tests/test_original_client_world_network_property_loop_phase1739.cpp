#include "sin_compat/original_client_world_network_property_loop_phase1739.hpp"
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
namespace p=sin_compat::original_client_world_network_property_loop_phase1739;
namespace pre=sin_compat::original_client_world_pre_vector_stage_phase1730;
namespace prefix=sin_compat::original_client_world_finalizer_prefix_phase1734;
namespace leaf=sin_compat::original_client_world_virtual44_leaf_phase1737;
namespace tail=p::net::tail;
namespace vec=p::vec;
namespace v=p::v;
struct Context { unsigned lazy=0,alloc=0,freed=0; };
void lazy(std::uint32_t va,void* context) noexcept {
    assert(va==0x24271DA0u||va==0x24272B10u);
    ++static_cast<Context*>(context)->lazy;
}
bool allocate(std::size_t n,void* context) noexcept {
    assert(n==36u);
    ++static_cast<Context*>(context)->alloc;
    return true;
}
void release(std::uint32_t token,void* context) noexcept {
    assert(token==0u);
    ++static_cast<Context*>(context)->freed;
}
int main() {
    constexpr std::uint32_t ownerToken=0x10002000u;
    constexpr std::uint32_t vectorToken=0x10010000u;
    std::array<std::uint8_t,p::kOwnerBytes> owner{};
    pre::lazy::HostOwnedStatic f{},s{};
    vec::HostOwnedSidecar entries{};
    Context context{};
    assert(pre::MakeInertPreVectorSnapshot(owner.data(),owner.size(),
        f,s,lazy,&context,{}).status==pre::Status::ProducedInertPreVectorSnapshot);
    assert(vec::MakeOriginalTwoInsertions(owner.data(),owner.size(),entries,
        ownerToken,vectorToken,allocate,&context).status==vec::Status::ProducedTwoInsertSnapshot);
    assert(prefix::pre::ApplyInertPreFinalizerTail(owner.data(),owner.size(),
        entries,vectorToken).status==prefix::pre::Status::ProducedInertPreFinalizerSnapshot);
    assert(prefix::ExtendZeroedCWorldFinalizerPrefix(owner.data(),owner.size(),
        entries,ownerToken,{},{}).status==prefix::Status::ProducedInertPrefixBeforeEngineGlobalRead);
    assert(tail::CompleteGuardedInertSourceConstructorTrace(owner.data(),owner.size(),
        ownerToken,97u,release,&context).status==tail::Status::CompletedInertSourceConstructorTrace);
    p::net::HostOwnedWorldSingleton singleton{};
    p::net::HostOwnedStaticResetFields globals{1u,2u};
    assert(p::net::TagSourceWorldAfterCompletedConstructor(owner.data(),owner.size(),
        singleton,ownerToken).status==p::net::Status::BoundInertWorldVtables);
    assert(p::net::RunInertWorldCreatorNetworkPrelude(owner.data(),owner.size(),
        singleton,ownerToken,globals).status==
        p::net::Status::PreludeAppliedAndRequiresOriginalSharedNetworkInitializer);
    assert(leaf::CallInertSourceVirtual44Leaf(owner.data(),owner.size(),ownerToken).status==
        leaf::Status::FirstCallInitialized);
    assert(context.lazy==2u && context.alloc==1u && context.freed==1u);
    p::HostOwnedLoopPhase phase{};
    const std::array<std::uint32_t,2> timeBits{{0x3F800000u,0x7FC00001u}};
    const auto saved=owner;
    assert(p::MirrorZeroedSourceNetworkPropertyLoop(nullptr,owner.size(),
        entries,singleton,ownerToken,vectorToken,phase,timeBits).status==p::Status::RefusedNull);
    assert(p::MirrorZeroedSourceNetworkPropertyLoop(owner.data(),owner.size()-1u,
        entries,singleton,ownerToken,vectorToken,phase,timeBits).status==p::Status::RefusedShort);
    assert(p::MirrorZeroedSourceNetworkPropertyLoop(owner.data(),owner.size(),
        entries,singleton,0x240C8E90u,vectorToken,phase,timeBits).status==p::Status::RefusedInvalidOwnerToken);
    assert(p::MirrorZeroedSourceNetworkPropertyLoop(owner.data(),owner.size(),
        entries,singleton,ownerToken,vectorToken+0x1000u,phase,timeBits).status==
        p::Status::RefusedUnexpectedVectorMetadata);
    v::Store32LE(owner.data()+p::kPropertyObjectOffsets[1],0u);
    assert(p::MirrorZeroedSourceNetworkPropertyLoop(owner.data(),owner.size(),
        entries,singleton,ownerToken,vectorToken,phase,timeBits).status==p::Status::RefusedWrongPropertyVtable);
    owner=saved;
    v::Store32LE(owner.data()+p::kPropertyObjectOffsets[0]+0x18u,2u);
    assert(p::MirrorZeroedSourceNetworkPropertyLoop(owner.data(),owner.size(),
        entries,singleton,ownerToken,vectorToken,phase,timeBits).status==
        p::Status::RefusedUnprovenInitialPropertyState);
    owner=saved;
    assert(!phase.mirrored);
    const auto result=p::MirrorZeroedSourceNetworkPropertyLoop(owner.data(),owner.size(),
        entries,singleton,ownerToken,vectorToken,phase,timeBits);
    assert(result.status==p::Status::HostTimingSuppliedSourceWritesApplied);
    assert(result.originalUnportedClockVA==0x240C88E0u);
    assert(result.sourceRecordCount==2u && phase.mirrored);
    for(std::size_t i=0u;i<2u;++i) {
        const auto prop=p::kPropertyObjectOffsets[i];
        assert(v::Load32LE(owner.data()+prop+0x00u)==p::kPropertyVtableLabels[i]);
        assert(v::Load32LE(owner.data()+prop+0x04u)==ownerToken+p::kOriginalValueOffsets[i]);
        assert(v::Load32LE(owner.data()+prop+0x18u)==2u);
        assert(v::Load32LE(owner.data()+prop+0x28u)==timeBits[i]);
    }
    for(std::size_t i=0u;i<owner.size();++i) {
        bool modified=false;
        for(const auto prop:p::kPropertyObjectOffsets)
            if((i>=prop+4u&&i<prop+8u)||
               (i>=prop+0x18u&&i<prop+0x1Cu)||
               (i>=prop+0x28u&&i<prop+0x2Cu))modified=true;
        if(!modified)assert(owner[i]==saved[i]);
    }
    const auto after=owner;
    assert(p::MirrorZeroedSourceNetworkPropertyLoop(owner.data(),owner.size(),
        entries,singleton,ownerToken,vectorToken,phase,timeBits).status==p::Status::RefusedAlreadyApplied);
    assert(owner==after);
    assert(!p::CanPublishRetailInterpolators());
    std::puts("PASS Phase1739 original 106B CWorld network property walker: "
              "two source vtables, 2x12B records, six ordered DWORD writes, "
              "exact external x87 timing bits, native 0x240C88E0 remains BLOCKED");
}
