#include "sin_compat/original_client_world_timed_network_trace_phase1743.hpp"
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
#include <cstring>
namespace timed=sin_compat::original_client_world_timed_network_trace_phase1743;
namespace t=timed::trace;
namespace pre=sin_compat::original_client_world_pre_vector_stage_phase1730;
namespace prefix=sin_compat::original_client_world_finalizer_prefix_phase1734;
namespace tail=t::net::tail;
namespace reg=t::reg;
namespace v=t::v;
std::uint32_t bits(float f) {std::uint32_t n=0;std::memcpy(&n,&f,4);return n;}
struct Watch {unsigned cleanup=0,alloc=0,free=0,events=0,spatial=0;};
void lazy(std::uint32_t va,void* context) noexcept {
    assert(va==0x24271DA0u||va==0x24272B10u);
    ++static_cast<Watch*>(context)->cleanup;
}
bool allocate(std::size_t n,void* context) noexcept {
    assert(n==36u);++static_cast<Watch*>(context)->alloc;return true;
}
void release(std::uint32_t ptr,void* context) noexcept {
    assert(ptr==0u);++static_cast<Watch*>(context)->free;
}
std::uint32_t seed(std::size_t i,void*) noexcept {
    return static_cast<std::uint32_t>((i+0x1234u)&reg::kSerialMask);
}
void event(t::entity::Event e,std::uint32_t ptr,std::uint32_t handle,void* context) noexcept {
    assert(ptr==0x10002000u && handle==reg::MakeHandle(7u,0x111u));
    auto& w=*static_cast<Watch*>(context);
    if(w.events==0)assert(e==t::entity::Event::AssignRefEHandle);
    if(w.events==1)assert(e==t::entity::Event::OnAddEntity);
    ++w.events;
}
bool spatial(std::uint32_t ptr,std::uint16_t* out,void* context) noexcept {
    auto& w=*static_cast<Watch*>(context);
    assert(w.events==2 && ptr==0x10002000u && out!=nullptr);
    ++w.spatial;*out=0x789u;return true;
}
int main() {
    constexpr std::uint32_t ownerToken=0x10002000u,storageToken=0x10010000u;
    std::array<std::uint8_t,1200u> owner{};
    pre::lazy::HostOwnedStatic f{},s{};
    t::prop::vec::HostOwnedSidecar entries{};
    Watch w{};
    assert(pre::MakeInertPreVectorSnapshot(owner.data(),owner.size(),
        f,s,lazy,&w,{}).status==pre::Status::ProducedInertPreVectorSnapshot);
    assert(t::prop::vec::MakeOriginalTwoInsertions(owner.data(),owner.size(),entries,
        ownerToken,storageToken,allocate,&w).status==
        t::prop::vec::Status::ProducedTwoInsertSnapshot);
    assert(prefix::pre::ApplyInertPreFinalizerTail(owner.data(),owner.size(),entries,
        storageToken).status==prefix::pre::Status::ProducedInertPreFinalizerSnapshot);
    assert(prefix::ExtendZeroedCWorldFinalizerPrefix(owner.data(),owner.size(),
        entries,ownerToken,{},{}).status==prefix::Status::ProducedInertPrefixBeforeEngineGlobalRead);
    assert(tail::CompleteGuardedInertSourceConstructorTrace(owner.data(),owner.size(),
        ownerToken,42u,release,&w).status==tail::Status::CompletedInertSourceConstructorTrace);
    t::net::HostOwnedWorldSingleton singleton{};
    t::net::HostOwnedStaticResetFields globals{1u,2u};
    assert(t::net::TagSourceWorldAfterCompletedConstructor(owner.data(),owner.size(),
        singleton,ownerToken).status==t::net::Status::BoundInertWorldVtables);
    assert(t::net::RunInertWorldCreatorNetworkPrelude(owner.data(),owner.size(),
        singleton,ownerToken,globals).status==
        t::net::Status::PreludeAppliedAndRequiresOriginalSharedNetworkInitializer);
    reg::HostOwnedRegistry registry{};
    assert(reg::Init(registry,seed).status==reg::Status::InitializedInertRegistry);
    t::h::HostOwnedLifecycle spatialLifecycle{};
    t::prop::HostOwnedLoopPhase propertyLoop{};
    t::HostOwnedTrace trace{};
    const timed::clock::ObservedGlobals clockGlobals{1,bits(0.015f),1u};
    // Normal freshly constructed world cannot pass through this source
    // fast path without further real engine evidence. No side effects.
    const auto ref=owner;
    auto blocked=timed::RunNetworkTraceWithSourceGuardedClock(
        owner.data(),owner.size(),singleton,entries,ownerToken,storageToken,
        registry,spatialLifecycle,propertyLoop,trace,7u,0x111,event,spatial,clockGlobals,{},&w);
    assert(blocked.clockStatus==timed::clock::Status::BlockedWorldVirtual1A0Unobserved);
    assert(registry.activeCount==0u && w.events==0 && w.spatial==0);
    assert(ref==owner);
    // Explicitly enable the source-authenticated original+0x2E8 early
    // branch. This is a CONTROLLED SCENARIO, not a retail boot claim.
    owner[timed::clock::kOwnerForceClockOffset]=1u;
    auto result=timed::RunNetworkTraceWithSourceGuardedClock(
        owner.data(),owner.size(),singleton,entries,ownerToken,storageToken,
        registry,spatialLifecycle,propertyLoop,trace,7u,0x111,event,spatial,clockGlobals,{},&w);
    assert(result.clockStatus==timed::clock::Status::ComputedSourceTickInterval);
    assert(result.networkResult.status==t::Status::CompletedInertSourceNetworkTrace);
    assert(result.networkResult.observedSourceSpatialHandle==0x789u);
    assert(result.computedTimestampBits[0]==bits(0.03f));
    assert(result.computedTimestampBits[1]==bits(0.03f));
    for(auto offset:t::prop::kPropertyObjectOffsets)
        assert(v::Load32LE(owner.data()+offset+0x28u)==bits(0.03f));
    assert(v::Load32LE(owner.data()+0x50u)==7u && registry.activeCount==1u);
    assert(w.cleanup==2u && w.alloc==1u && w.free==1u && w.events==2u && w.spatial==1u);
    assert(!timed::CanPublishRetailTimedWorld());
    std::puts("PASS Phase1743 source-timed CWorld network host integration: "
              "two original 362B fast-return 2-tick floats and entire "
              "75B entity/spatial/property trace; engine functions BLOCKED");
}
