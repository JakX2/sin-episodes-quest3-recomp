#include "sin_compat/original_engine_recvtable_teardown_phase1777.hpp"
#include "sin_compat/original_engine_recvtable_allocator_phase1776.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <vector>
namespace source=sin_compat::original_engine_recvtable_teardown_phase1777;
namespace collect=sin_compat::original_engine_class_collector_phase1773;
namespace alloc=sin_compat::original_engine_recvtable_allocator_phase1776;

int main() {
    std::vector<collect::HostRecvTable> tables(5u);
    tables[0].properties={{5u,3u},{5u,4u}};
    tables[1].properties={{5u,3u},{4u,collect::kNone}};
    tables[3].properties={{5u,0u}}; // cycle must not reinitialize/clear twice
    tables[4].properties={{5u,3u}}; // shared branch
    std::vector<collect::HostClassNode> classes={
        {0u,collect::kNone},{1u,0u},{2u,1u}};
    collect::Collection created;
    assert(collect::TryCollect(classes,2u,tables,created));
    assert(created.stagedTables.size()==3u);
    assert(created.newlyInitialized==
           (std::vector<std::uint32_t>{2u,1u,3u,0u,4u}));
    std::vector<std::uint32_t> metadata(5u,0xF1230000u);
    alloc::HostAllocatorList list;
    std::uint16_t out=alloc::kInvalid;
    for(const auto index:created.newlyInitialized)
        assert(list.TryAppend(index+1u,out));
    assert(list.ActiveCount()==5u && list.CheckLinks());
    // Registry source holds one pointer per newly initialized table.
    std::vector<std::uint32_t> registry;
    for(const auto label:list.ActiveValues())registry.push_back(label-1u);
    source::ClearResult cleared;
    assert(source::TryClearRegistered(tables,metadata,registry,cleared));
    assert(cleared.newlyCleared==created.newlyInitialized);
    for(std::size_t i=0u;i<tables.size();++i) {
        assert(!tables[i].initialized);
        assert(metadata[i]==0u);
    }
    assert(source::TryClearRegistered(tables,metadata,registry,cleared));
    assert(cleared.newlyCleared.empty()); // repeated source teardown no-op
    // Without a registry reset, slots are still occupied. Source cleanup
    // chooses whether to reset based on its caller's boolean argument.
    assert(list.ActiveCount()==5u && list.FreeHead()==alloc::kInvalid);
    assert(list.TryResetFreeChain());
    assert(list.ActiveCount()==0u && list.FreeHead()==0u);
    // Reinitialization after teardown must visit all five again, then
    // use source reset-generated free chain rather than grow high-water.
    assert(collect::TryCollect(classes,2u,tables,created));
    assert(created.newlyInitialized.size()==5u);
    const auto highWater=list.HighWater();
    for(const auto index:created.newlyInitialized) {
        assert(list.TryAppend(index+1u,out));
        assert(list.LastAllocationReusedSlot());
    }
    assert(list.HighWater()==highWater && list.CheckLinks());
    metadata.assign(5u,0xA1230000u);
    registry.clear();
    for(const auto label:list.ActiveValues())registry.push_back(label-1u);
    assert(source::TryClearRegistered(tables,metadata,registry,cleared));
    assert(cleared.newlyCleared.size()==5u);
    // An unprocessed table has no side effects even with a malformed
    // nested pointer. Source returns immediately at +0x11=0.
    std::vector<collect::HostRecvTable> ignored(1u);
    ignored[0].properties={{5u,999u}};
    std::vector<std::uint32_t> status(1u,0xABCD1234u);
    assert(source::TryClearRegistered(ignored,status,{0u},cleared));
    assert(cleared.newlyCleared.empty() && status[0]==0xABCD1234u);
    ignored[0].initialized=true;
    assert(!source::TryClearRegistered(ignored,status,{0u},cleared));
    assert(ignored[0].initialized && status[0]==0xABCD1234u);
    assert(!source::TryClearRegistered(ignored,status,{999u},cleared));
    std::vector<std::uint32_t> badMetadata;
    assert(!source::TryClearRegistered(ignored,badMetadata,{0u},cleared));
    // Deep recursion is rejected, without partially clearing table flags.
    std::vector<collect::HostRecvTable> deep(1025u);
    for(std::uint32_t i=0u;i<1025u;++i) {
        deep[i].initialized=true;
        if(i+1u<deep.size())deep[i].properties={{5u,i+1u}};
    }
    std::vector<std::uint32_t> deepState(deep.size(),0x20u);
    assert(!source::TryClearRegistered(deep,deepState,{0u},cleared));
    for(std::size_t i=0u;i<deep.size();++i)
        assert(deep[i].initialized && deepState[i]==0x20u);
    assert(!source::CanPublishRetailTeardown());
    std::puts("PASS Phase1777 original RecvTable teardown: +0x11/+0x08 clearing, "
              "recursive type-5 cycles/aliasing, repeated no-op, "
              "full collector -> registry -> teardown -> reset -> "
              "reinitialize roundtrip; retail BLOCKED");
}
