#include "sin_compat/original_client_overlay_prepare_array_phase1787.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <vector>
namespace source=sin_compat::original_client_overlay_prepare_array_phase1787;
static void Consistent(const source::HostOverlayArray& value) {
    assert(source::Valid(value));
    assert(value.data.size()==value.capacity*32u);
}
int main() {
    static_assert(source::kSourceArrayHeaderBytes==20u);
    static_assert(source::kSourceArrayOffset==0x7A4u);
    static_assert(source::kSourceLiveCountOffset==12u);
    assert(!source::CanPublishRetailNetworking());
    // Allocate 15 x 32B in cold source array-prep, but do NOT modify
    // native logical active count, which is a distinct vector field.
    source::HostOverlayArray cold{};
    source::PrepareResult first{};
    assert(source::TryPrepare(cold,15u,first));
    Consistent(cold);
    assert(first.grewBacking && first.previousCapacity==0u &&
           first.resultingCapacity==15u && first.unchangedLiveCount==0u &&
           first.zeroedBytes==480u && cold.liveCount==0u);
    for(const auto byte:cold.data)assert(byte==0u);

    // Keep active bytes, zero all stale inactive bytes through requested,
    // including the region newly added to the backing allocation.
    source::HostOverlayArray reused{};
    reused.capacity=3u;
    reused.liveCount=2u;
    reused.data.assign(3u*32u,0xA5u);
    source::PrepareResult result{};
    assert(source::TryPrepare(reused,5u,result));
    Consistent(reused);
    assert(result.grewBacking && result.zeroedBytes==96u &&
           reused.capacity==5u && reused.liveCount==2u);
    for(std::size_t i=0u;i<reused.data.size();++i)
        assert(reused.data[i]==(i<64u?0xA5u:0u));

    // Sufficient source capacity must not resize backing. Bytes above
    // the desired length are untouched; logical count is unchanged.
    source::HostOverlayArray within{};
    within.capacity=10u;
    within.liveCount=5u;
    within.data.assign(10u*32u,0x69u);
    assert(source::TryPrepare(within,8u,result));
    Consistent(within);
    assert(!result.grewBacking && result.zeroedBytes==96u &&
           within.capacity==10u && within.liveCount==5u);
    for(std::size_t i=0u;i<within.data.size();++i)
        assert(within.data[i]==((i<160u || i>=256u)?0x69u:0u));
    const auto previous=within.data;
    assert(source::TryPrepare(within,4u,result));
    assert(!result.grewBacking && result.zeroedBytes==0u &&
           within.data==previous && within.liveCount==5u);

    // Source's capacity helper refuses to allocate if mode at +8 is
    // FFFFFFFF, yet the 65B wrapper would still run its clearing path.
    // Fail closed to avoid mimicking that unbounded-memory hazard.
    source::HostOverlayArray external{};
    external.capacity=1u;
    external.liveCount=0u;
    external.growMode=std::numeric_limits<std::uint32_t>::max();
    external.data.assign(32u,0x7Fu);
    source::PrepareResult unchanged{true,123u,456u,789u,999u};
    assert(!source::TryPrepare(external,2u,unchanged));
    assert(external.capacity==1u && external.liveCount==0u &&
           external.data[0u]==0x7Fu && unchanged.previousCapacity==123u &&
           unchanged.zeroedBytes==999u);
    assert(source::TryPrepare(external,1u,result));
    assert(result.zeroedBytes==32u && !result.grewBacking &&
           external.growMode==std::numeric_limits<std::uint32_t>::max());
    for(const auto byte:external.data)assert(byte==0u);

    auto bad=external;
    bad.liveCount=2u;
    assert(!source::TryPrepare(bad,1u,unchanged));
    bad=external;bad.data.resize(31u);
    assert(!source::TryPrepare(bad,1u,unchanged));
    bad=external;bad.capacity=16u;
    assert(!source::TryPrepare(bad,1u,unchanged));
    assert(!source::TryPrepare(external,16u,unchanged));
    assert(unchanged.previousCapacity==123u && unchanged.zeroedBytes==999u);
    cold={};
    assert(source::Valid(cold) && cold.data.empty());
    assert(source::TryPrepare(cold,15u,result));
    assert(cold.capacity==15u && cold.liveCount==0u &&
           result.zeroedBytes==480u);
    std::puts("PASS Phase1787 original 65B overlay prepare + 79B capacity helper: 32B zero-fill, separate active count, growth/no-growth, external-sentinel refusal, safe reset; original allocator OFF");
}
