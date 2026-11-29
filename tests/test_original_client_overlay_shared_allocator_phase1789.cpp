#include "sin_compat/original_client_overlay_shared_allocator_phase1789.hpp"
#include "sin_compat/original_cross_dll_tier0_allocator.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <vector>

namespace overlay=sin_compat::original_client_overlay_shared_allocator_phase1789;
namespace allocator=sin_compat::original_cross_dll_tier0_allocator;

struct HostHeap final {
    bool enableMetadata=false;
    std::uint32_t nextToken=0x10000000u;
    std::uint32_t owner=0x1000A000u;
    std::size_t ownerResolutions=0u,plainCalls=0u,taggedCalls=0u,freeCalls=0u;
    std::map<std::uint32_t,std::uint32_t> live;
    bool metadata_enabled() {++ownerResolutions;return enableMetadata;}
    std::uint32_t make_metadata() {return owner;}
    std::uint32_t allocate_basic(std::uint32_t bytes) {
        ++plainCalls;
        nextToken+=0x1000u;
        assert(live.emplace(nextToken,bytes).second);
        return nextToken;
    }
    std::uint32_t allocate_tagged(std::uint32_t bytes,std::uint32_t context,
                                  std::uint32_t trailing) {
        assert(context==owner && trailing==0u);
        ++taggedCalls;
        nextToken+=0x1000u;
        assert(live.emplace(nextToken,bytes).second);
        return nextToken;
    }
    void deallocate_direct(std::uint32_t token) {
        ++freeCalls;
        assert(live.erase(token)==1u);
    }
};
static void TestSourceBuilderAllocationPath(bool tagged) {
    HostHeap host{};
    host.enableMetadata=tagged;
    allocator::ModuleState state{};
    std::array<std::uint32_t,overlay::kDirectAllocCount> tokens{};
    for(std::size_t i=0u;i<tokens.size();++i)
        tokens[i]=allocator::allocate_from_stack(
            state,host,overlay::kOriginalDirectRequests[i].bytes);
    assert(host.ownerResolutions==1u && host.live.size()==5u);
    assert(state.original.alloc_flags_04==1u);
    assert(state.original.alloc_context_00==(tagged?host.owner:0u));
    assert(host.taggedCalls==(tagged?5u:0u) &&
           host.plainCalls==(tagged?0u:5u));
    for(std::size_t i=0u;i<tokens.size();++i) {
        const auto it=host.live.find(tokens[i]);
        assert(it!=host.live.end() &&
               it->second==overlay::kOriginalDirectRequests[i].bytes);
    }
    overlay::HostOwnershipGraph graph{};
    assert(overlay::TryBuildHostGraph(tokens,graph) && graph.graphValid);
    assert(graph.allocationTokens==tokens);
    assert(!graph.HasOriginalDestructionProof() &&
           !graph.CanInstallEnginePointers() &&
           !graph.CanFreeRetailAllocations());
    for(const auto alias:graph.helperAliasTokens)
        assert(alias==tokens[overlay::kSourceHelperAllocationIndex]);
    // Source builder never directly calls original free wrapper;
    // no free event is attributed to the 621-byte source function.
    assert(host.freeCalls==0u && host.live.size()==5u);
    // TEST HARNESS ONLY: reclaim each of five synthetic blocks ONCE.
    // These are NOT calls discovered in original source builder.
    for(const auto token:tokens)
        allocator::deallocate_from_stack(host,token);
    assert(host.freeCalls==5u && host.live.empty());
}
int main() {
    static_assert(overlay::SourceDirectRequestsConsistent());
    static_assert(overlay::kDirectRequestedBytes==1088u);
    static_assert(overlay::kSourceGeneratedDescriptors==16u);
    static_assert(overlay::kOriginalBuilderAllocatorVA==0x2416FCF0u);
    static_assert(allocator::kClient.original_stack_alloc_va==0x2416F8F0u);
    assert(!overlay::CanPublishRetailNetworking());
    TestSourceBuilderAllocationPath(false);
    TestSourceBuilderAllocationPath(true);
    overlay::HostOwnershipGraph sentinel{};
    sentinel.allocationTokens[0u]=0x12345678u;
    constexpr std::array<std::uint32_t,overlay::kDirectAllocCount> good{{
        0x10001000u,0x10002000u,0x10003000u,0x10004000u,0x10005000u
    }};
    assert(overlay::TryBuildHostGraph(good,sentinel));
    for(std::size_t i=0u;i<good.size();++i) {
        auto wrong=good;
        wrong[i]=0u;
        overlay::HostOwnershipGraph unchanged=sentinel;
        assert(!overlay::TryBuildHostGraph(wrong,unchanged));
        assert(unchanged.allocationTokens==sentinel.allocationTokens);
        wrong=good;
        wrong[i]|=1u;
        assert(!overlay::TryBuildHostGraph(wrong,unchanged));
        assert(unchanged.allocationTokens==sentinel.allocationTokens);
    }
    auto same=good;
    same[4u]=good[1u];
    overlay::HostOwnershipGraph unchanged=sentinel;
    assert(!overlay::TryBuildHostGraph(same,unchanged));
    assert(unchanged.helperAliasTokens==sentinel.helperAliasTokens);
    std::puts("PASS Phase1789 source five direct allocations=1088B, 16 descriptors share ONE 28B helper, reuses original tier0 basic/tagged dispatcher, refuses malformed aliases; native lifetime/free UNKNOWN");
}
