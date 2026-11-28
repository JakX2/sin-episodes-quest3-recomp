// Standalone native Windows/Linux CWorld reconstruction smoke harness.
// This does not load retail DLL code. The original source 75B network
// initializer still contains an intentional UNMODELED engine-manager gap.
#include "sin_compat/original_client_world_spatial_handle_phase1738.hpp"
#include "sin_compat/original_client_world_virtual44_leaf_phase1737.hpp"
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
namespace h=sin_compat::original_client_world_spatial_handle_phase1738;
namespace leaf=sin_compat::original_client_world_virtual44_leaf_phase1737;
namespace n=h::net;
namespace pre=sin_compat::original_client_world_pre_vector_stage_phase1730;
namespace prefix=sin_compat::original_client_world_finalizer_prefix_phase1734;
namespace tail=n::tail;
namespace v=h::v;
namespace vec=h::vec;
struct Recorder { unsigned lazy=0,allocation=0,free=0,spatialCreate=0,spatialDestroy=0; };
void lazy(std::uint32_t va,void* context) noexcept {
    assert(va==0x24271DA0u || va==0x24272B10u);
    ++static_cast<Recorder*>(context)->lazy;
}
bool allocate(std::size_t nbytes,void* context) noexcept {
    assert(nbytes==36u);
    ++static_cast<Recorder*>(context)->allocation;
    return true;
}
void release(std::uint32_t token,void* context) noexcept {
    assert(token==0u);
    ++static_cast<Recorder*>(context)->free;
}
bool spatialCreate(std::uint32_t owner,std::uint16_t* out,void* context) noexcept {
    assert(owner==0x10002000u && out!=nullptr);
    ++static_cast<Recorder*>(context)->spatialCreate;
    *out=0x0137u;
    return true;
}
bool spatialDestroy(std::uint16_t handle,void* context) noexcept {
    assert(handle==0x0137u);
    ++static_cast<Recorder*>(context)->spatialDestroy;
    return true;
}
int main() {
    constexpr std::uint32_t ownerToken=0x10002000u;
    constexpr std::uint32_t sidecarToken=0x10010000u;
    std::array<std::uint8_t,1200u> owner{};
    pre::lazy::HostOwnedStatic f{},s{};
    vec::HostOwnedSidecar entries{};
    Recorder record{};
    assert(pre::MakeInertPreVectorSnapshot(owner.data(),owner.size(),
        f,s,lazy,&record,{}).status==pre::Status::ProducedInertPreVectorSnapshot);
    assert(vec::MakeOriginalTwoInsertions(owner.data(),owner.size(),entries,
        ownerToken,sidecarToken,allocate,&record).status==vec::Status::ProducedTwoInsertSnapshot);
    assert(prefix::pre::ApplyInertPreFinalizerTail(owner.data(),owner.size(),
        entries,sidecarToken).status==prefix::pre::Status::ProducedInertPreFinalizerSnapshot);
    assert(prefix::ExtendZeroedCWorldFinalizerPrefix(owner.data(),owner.size(),
        entries,ownerToken,{},{}).status==prefix::Status::ProducedInertPrefixBeforeEngineGlobalRead);
    assert(tail::CompleteGuardedInertSourceConstructorTrace(owner.data(),owner.size(),
        ownerToken,33u,release,&record).status==tail::Status::CompletedInertSourceConstructorTrace);
    assert(record.lazy==2u && record.allocation==1u && record.free==1u);
    assert(v::Load32LE(owner.data()+0x88u)==33u);
    n::HostOwnedWorldSingleton singleton{};
    n::HostOwnedStaticResetFields globals{1u,2u};
    assert(n::TagSourceWorldAfterCompletedConstructor(owner.data(),owner.size(),
        singleton,ownerToken).status==n::Status::BoundInertWorldVtables);
    assert(n::RunInertWorldCreatorNetworkPrelude(owner.data(),owner.size(),
        singleton,ownerToken,globals).status==
        n::Status::PreludeAppliedAndRequiresOriginalSharedNetworkInitializer);
    assert(globals.first==0u && globals.second==0u);
    // DO NOT claim the original 75B network initializer ran: its real
    // entity registry and spatial engine interface calls are blocked.
    // Independently exercise its authenticated spatial handle callback
    // and virtual+0x44 leaf contracts on the same host-owned state.
    h::HostOwnedLifecycle lifecycle{};
    assert(h::RecordSourceCreateHandle(owner.data(),owner.size(),ownerToken,
        lifecycle,spatialCreate,&record).status==h::Status::CreatedInertHandle);
    assert(v::Load32LE(owner.data()+0x16Cu+4u)==ownerToken);
    assert(h::Load16LE(owner.data()+0x192u)==0x0137u);
    const auto ret=leaf::CallInertSourceVirtual44Leaf(owner.data(),owner.size(),ownerToken);
    assert(ret.status==leaf::Status::FirstCallInitialized);
    assert(ret.opaqueReturnedSourceSubobjectToken==ownerToken+0x10u);
    assert(owner[0x24u]==1u && v::Load32LE(owner.data()+0x28u)==0u);
    assert(h::RecordSourceDestroyHandle(owner.data(),owner.size(),ownerToken,
        lifecycle,spatialDestroy,&record).status==h::Status::DestroyedInertHandle);
    assert(h::Load16LE(owner.data()+0x192u)==h::kInvalidHandle);
    assert(record.spatialCreate==1u && record.spatialDestroy==1u);
    assert(!h::CanPublishRetailSpatialPartitionHandle());
    assert(!n::CanPublishRetailWorldNetworkable());
    std::puts("PASS Phase1738 Windows/Linux inert CWorld host integration: "
              "constructor, singleton, network prelude, spatial handle "
              "create/destroy, virtual44 leaf. Original engine initializer BLOCKED.");
}
