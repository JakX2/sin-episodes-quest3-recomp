#include "sin_compat/original_engine_class_collector_phase1773.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <vector>
namespace source=sin_compat::original_engine_class_collector_phase1773;
static std::vector<source::HostClassNode> MakeChain(std::size_t count) {
    std::vector<source::HostClassNode> nodes(count);
    for(std::size_t i=0;i<count;++i)
        nodes[i]={static_cast<std::uint32_t>(i),
                  i?static_cast<std::uint32_t>(i-1u):source::kNone};
    return nodes;
}
int main() {
    using source::HostRecvTable;
    using source::HostProperty;
    source::Collection result{};
    // Original source 191 class nodes. Two synthetic nested tables not
    // separately registered as classes, plus aliasing and a nested cycle.
    auto nodes=MakeChain(191u);
    std::vector<HostRecvTable> tables(193u);
    tables[190].properties={{5u,191u},{4u,source::kNone}};
    tables[191].properties={{5u,192u}};
    tables[192].properties={{5u,191u}};
    assert(source::TryCollect(nodes,190u,tables,result));
    assert(result.stagedTables.size()==191u);
    assert(result.stagedTables.front()==190u);
    assert(result.stagedTables.back()==0u);
    assert(result.newlyInitialized.size()==193u);
    assert(result.newlyInitialized[0]==190u);
    assert(result.newlyInitialized[1]==191u);
    assert(result.newlyInitialized[2]==192u);
    for(const auto& t:tables)assert(t.initialized);
    // A repeat traversal skips source-style pre-marked tables.
    assert(source::TryCollect(nodes,190u,tables,result));
    assert(result.stagedTables.size()==191u);
    assert(result.newlyInitialized.empty());
    // Pre-initialized root skips its children, matching the original flag.
    std::vector<HostRecvTable> pre(2u);
    pre[0].initialized=true;
    pre[0].properties={{5u,1u}};
    assert(source::TryCollect({{0u,source::kNone}},0u,pre,result));
    assert(!pre[1].initialized && result.newlyInitialized.empty());
    // Source's 1024-entry static staging region: accept the boundary,
    // refuse one extra node before touching a single table flag.
    auto maxNodes=MakeChain(1024u);
    std::vector<HostRecvTable> maxTables(1024u);
    assert(source::TryCollect(maxNodes,1023u,maxTables,result));
    assert(result.stagedTables.size()==1024u);
    auto overflowNodes=MakeChain(1025u);
    std::vector<HostRecvTable> overflowTables(1025u);
    const auto oldSize=result.stagedTables.size();
    assert(!source::TryCollect(overflowNodes,1024u,overflowTables,result));
    assert(result.stagedTables.size()==oldSize);
    for(const auto& t:overflowTables)assert(!t.initialized);
    // Dangling list pointer and cycle are rejected without writes.
    auto damaged=MakeChain(3u);
    std::vector<HostRecvTable> damagedTables(3u);
    damaged[0].next=99u;
    assert(!source::TryCollect(damaged,2u,damagedTables,result));
    for(const auto& t:damagedTables)assert(!t.initialized);
    damaged[0].next=1u;
    assert(!source::TryCollect(damaged,2u,damagedTables,result));
    damaged[0].next=source::kNone;
    damaged[1].recvTable=100u;
    assert(!source::TryCollect(damaged,2u,damagedTables,result));
    for(const auto& t:damagedTables)assert(!t.initialized);
    // An invalid nested pointer is rejected transactionally even after
    // other tables have been considered. Non-type-5 is never traversed.
    std::vector<HostRecvTable> badNested(2u);
    badNested[0].properties={{4u,999u},{5u,1u}};
    badNested[1].properties={{5u,999u}};
    assert(!source::TryCollect({{0u,source::kNone}},0u,badNested,result));
    assert(!badNested[0].initialized && !badNested[1].initialized);
    badNested[1].properties.clear();
    assert(source::TryCollect({{0u,source::kNone}},0u,badNested,result));
    assert(badNested[0].initialized && badNested[1].initialized);
    // Guard recursion depth and per-table property counts with no partial
    // writes. These are additional host bounds, not asserted source logic.
    std::vector<HostRecvTable> deep(1025u);
    for(std::size_t i=0;i+1u<deep.size();++i)
        deep[i].properties={{5u,static_cast<std::uint32_t>(i+1u)}};
    assert(!source::TryCollect({{0u,source::kNone}},0u,deep,result));
    for(const auto& t:deep)assert(!t.initialized);
    std::vector<HostRecvTable> wide(1u);
    wide[0].properties.resize(source::kSafeMaxPropertiesPerTable+1u);
    assert(!source::TryCollect({{0u,source::kNone}},0u,wide,result));
    assert(!wide[0].initialized);
    // Empty diagnostic, not a basis for a retail empty class-list bypass.
    assert(source::TryCollect({},source::kNone,wide,result));
    assert(result.stagedTables.empty() && result.newlyInitialized.empty());
    assert(!source::CanPublishRetailSlot5());
    std::puts("PASS Phase1773 source-bounded host-only class chain and nested "
              "RecvTable walk: 191/1024, cycles, aliases, premarked flags, "
              "transactional malformed-pointer refusal; retail blocked");
}
