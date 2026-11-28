#include "sin_compat/original_client_world_network_trace_phase1742.hpp"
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
namespace t=sin_compat::original_client_world_network_trace_phase1742;
namespace pre=sin_compat::original_client_world_pre_vector_stage_phase1730;
namespace prefix=sin_compat::original_client_world_finalizer_prefix_phase1734;
namespace tail=t::net::tail;
namespace v=t::v;
namespace vec=t::prop::vec;
namespace reg=t::reg;
struct Observer {
    unsigned cleanups=0u,allocs=0u,frees=0u,entityEvents=0u,spatialCreates=0u;
    std::array<t::entity::Event,4> order{};
    const reg::HostOwnedRegistry* registry=nullptr;
    std::size_t entityIndex=0u;
    std::uint32_t expectedOwner=0u;
    bool allowSpatial=true;
};
void lazy(std::uint32_t va,void* context) noexcept {
    assert(va==0x24271DA0u||va==0x24272B10u);
    ++static_cast<Observer*>(context)->cleanups;
}
bool allocate(std::size_t n,void* context) noexcept {
    assert(n==36u);
    ++static_cast<Observer*>(context)->allocs;
    return true;
}
void release(std::uint32_t bits,void* context) noexcept {
    assert(bits==0u);
    ++static_cast<Observer*>(context)->frees;
}
std::uint32_t serial(std::size_t index,void*) noexcept {
    return static_cast<std::uint32_t>((index*13u+9u)&reg::kSerialMask);
}
void event(t::entity::Event e,std::uint32_t owner,std::uint32_t packed,void* context) noexcept {
    auto& o=*static_cast<Observer*>(context);
    assert(o.entityEvents<4u && owner==o.expectedOwner);
    assert(o.registry->slots[o.entityIndex].entityToken==owner);
    assert(packed==reg::MakeHandle(o.entityIndex,o.registry->slots[o.entityIndex].serial));
    o.order[o.entityEvents++]=e;
}
bool spatial(std::uint32_t owner,std::uint16_t* output,void* context) noexcept {
    auto& o=*static_cast<Observer*>(context);
    assert(owner==o.expectedOwner && output!=nullptr);
    assert(o.entityEvents==2u); // original entity callbacks FIRST
    assert(o.order[0]==t::entity::Event::AssignRefEHandle &&
           o.order[1]==t::entity::Event::OnAddEntity);
    ++o.spatialCreates;
    if(!o.allowSpatial)return false;
    *output=0x137u;
    return true;
}
int main() {
    constexpr std::uint32_t ownerToken=0x10002000u;
    constexpr std::uint32_t vectorToken=0x10010000u;
    constexpr std::size_t index=9u;
    constexpr std::int32_t serialForce=0x135u;
    std::array<std::uint8_t,t::kOwnerBytes> owner{};
    pre::lazy::HostOwnedStatic f{},s{};
    vec::HostOwnedSidecar entries{};
    Observer obs{};
    obs.expectedOwner=ownerToken;
    assert(pre::MakeInertPreVectorSnapshot(owner.data(),owner.size(),
        f,s,lazy,&obs,{}).status==pre::Status::ProducedInertPreVectorSnapshot);
    assert(vec::MakeOriginalTwoInsertions(owner.data(),owner.size(),entries,
        ownerToken,vectorToken,allocate,&obs).status==vec::Status::ProducedTwoInsertSnapshot);
    assert(prefix::pre::ApplyInertPreFinalizerTail(owner.data(),owner.size(),
        entries,vectorToken).status==prefix::pre::Status::ProducedInertPreFinalizerSnapshot);
    assert(prefix::ExtendZeroedCWorldFinalizerPrefix(owner.data(),owner.size(),
        entries,ownerToken,{},{}).status==prefix::Status::ProducedInertPrefixBeforeEngineGlobalRead);
    assert(tail::CompleteGuardedInertSourceConstructorTrace(owner.data(),owner.size(),
        ownerToken,123u,release,&obs).status==tail::Status::CompletedInertSourceConstructorTrace);
    t::net::HostOwnedWorldSingleton singleton{};
    t::net::HostOwnedStaticResetFields globals{8u,16u};
    assert(t::net::TagSourceWorldAfterCompletedConstructor(owner.data(),owner.size(),
        singleton,ownerToken).status==t::net::Status::BoundInertWorldVtables);
    assert(t::net::RunInertWorldCreatorNetworkPrelude(owner.data(),owner.size(),
        singleton,ownerToken,globals).status==
        t::net::Status::PreludeAppliedAndRequiresOriginalSharedNetworkInitializer);
    reg::HostOwnedRegistry registry{};
    assert(reg::Init(registry,serial).status==reg::Status::InitializedInertRegistry);
    obs.registry=&registry;obs.entityIndex=index;
    t::h::HostOwnedLifecycle spatialLifecycle{};
    t::prop::HostOwnedLoopPhase propertyLoop{};
    t::HostOwnedTrace trace{};
    const std::array<std::uint32_t,2> timeBits{{0x3f800000u,0x80000000u}};
    const auto saved=owner;
    assert(t::RunInertWholeOriginalWorldNetworkTrace(nullptr,owner.size(),
        singleton,entries,ownerToken,vectorToken,registry,spatialLifecycle,propertyLoop,
        trace,index,serialForce,event,spatial,timeBits,&obs).status==t::Status::RefusedNull);
    assert(t::RunInertWholeOriginalWorldNetworkTrace(owner.data(),owner.size()-1u,
        singleton,entries,ownerToken,vectorToken,registry,spatialLifecycle,propertyLoop,
        trace,index,serialForce,event,spatial,timeBits,&obs).status==t::Status::RefusedShort);
    assert(t::RunInertWholeOriginalWorldNetworkTrace(owner.data(),owner.size(),
        singleton,entries,ownerToken,vectorToken,registry,spatialLifecycle,propertyLoop,
        trace,2048u,serialForce,event,spatial,timeBits,&obs).status==t::Status::RefusedNetworkIndex);
    assert(t::RunInertWholeOriginalWorldNetworkTrace(owner.data(),owner.size(),
        singleton,entries,ownerToken,vectorToken,registry,spatialLifecycle,propertyLoop,
        trace,index,serialForce,nullptr,spatial,timeBits,&obs).status==t::Status::RefusedNoHostEngineWitness);
    assert(owner==saved && registry.activeCount==0u && obs.entityEvents==0u);
    auto result=t::RunInertWholeOriginalWorldNetworkTrace(owner.data(),owner.size(),
        singleton,entries,ownerToken,vectorToken,registry,spatialLifecycle,propertyLoop,
        trace,index,serialForce,event,spatial,timeBits,&obs);
    assert(result.status==t::Status::CompletedInertSourceNetworkTrace);
    assert(result.sourceEntityHandle==reg::MakeHandle(index,static_cast<std::uint32_t>(serialForce)));
    assert(result.observedSourceSpatialHandle==0x137u);
    assert(result.sourceBlockedRealClockVA==0x240C88E0u);
    assert(trace.stage==t::Stage::CompleteInertTrace && trace.sourceEntryHandle==result.sourceEntityHandle);
    assert(registry.activeCount==1u && reg::Lookup(registry,result.sourceEntityHandle)==ownerToken);
    assert(obs.entityEvents==2u && obs.spatialCreates==1u);
    assert(t::h::Load16LE(owner.data()+0x192u)==0x137u);
    assert(owner[0x24u]==1u && v::Load32LE(owner.data()+0x28u)==0u);
    for(std::size_t j=0u;j<2u;++j) {
        const auto prop=t::prop::kPropertyObjectOffsets[j];
        assert(v::Load32LE(owner.data()+prop+0x18u)==2u);
        assert(v::Load32LE(owner.data()+prop+0x28u)==timeBits[j]);
    }
    assert(v::Load32LE(owner.data()+0x50u)==index);
    assert(t::RunInertWholeOriginalWorldNetworkTrace(owner.data(),owner.size(),
        singleton,entries,ownerToken,vectorToken,registry,spatialLifecycle,propertyLoop,
        trace,index,serialForce,event,spatial,timeBits,&obs).status==t::Status::RefusedAlreadyAttempted);
    assert(obs.cleanups==2u && obs.allocs==1u && obs.frees==1u);
    assert(!t::CanPublishRetailNetworkable());
    std::puts("PASS Phase1742 75B CWorld original network initializer HOST TRACE: "
              "constructor, singleton, network prelude, CBaseEntityList "
              "callbacks, spatial handle, virtual44, two clock-bound property "
              "records, final network index and source true; retail engine BLOCKED");
}
