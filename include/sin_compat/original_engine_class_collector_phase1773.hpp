#pragma once
// Phase1773: source-shaped, metadata-only model of the original engine's
// VClient011.slot5 class-list consumer and recursive RecvTable traversal.
// This is NOT a native RecvTable or network decoder. All indexes are host-owned.
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

namespace sin_compat::original_engine_class_collector_phase1773 {
inline constexpr std::uint32_t kNone=std::numeric_limits<std::uint32_t>::max();
inline constexpr std::size_t kSourceCollectorLimit=1024u;
inline constexpr std::size_t kSourceRecvPropStride=60u;
inline constexpr std::size_t kSourceNestedType=5u;
inline constexpr std::size_t kSafeMaxPropertiesPerTable=4096u; // host gate
inline constexpr std::size_t kSafeMaxRecursionDepth=1024u; // host gate
struct HostClassNode final {
    std::uint32_t recvTable=kNone; // Source record field +0x0C
    std::uint32_t next=kNone; // Source record field +0x10
};
struct HostProperty final {
    std::uint32_t type=0u; // Source RecvProp type field +0x04
    std::uint32_t nested=kNone; // Source RecvProp nested table field +0x28
};
struct HostRecvTable final {
    std::vector<HostProperty> properties; // Source stride 0x3C
    bool initialized=false; // Source RecvTable flag byte +0x11
};
struct Collection final {
    std::vector<std::uint32_t> stagedTables;
    std::vector<std::uint32_t> newlyInitialized;
};
inline constexpr bool CanPublishRetailSlot5() noexcept { return false; }

// Collect the full class chain, then traverse nested type-5 properties.
// The original engine calls an unidentified metadata helper as well. This
// model deliberately does not emulate its effects. Refuse all malformed
// references transactionally: no flags or result are modified on failure.
inline bool TryCollect(const std::vector<HostClassNode>& classes,
                       std::uint32_t head,
                       std::vector<HostRecvTable>& tables,
                       Collection& output) {
    std::vector<std::uint8_t> classSeen(classes.size(),0u);
    Collection candidate{};
    auto node=head;
    while(node!=kNone) {
        if(node>=classes.size() || classSeen[node] ||
           candidate.stagedTables.size()>=kSourceCollectorLimit)return false;
        classSeen[node]=1u;
        const auto table=classes[node].recvTable;
        if(table>=tables.size())return false;
        candidate.stagedTables.push_back(table);
        node=classes[node].next;
    }
    std::vector<std::uint8_t> marked(tables.size(),0u);
    for(std::size_t i=0;i<tables.size();++i)
        marked[i]=tables[i].initialized?1u:0u;
    struct Frame {std::uint32_t table;std::size_t nextProperty;};
    std::vector<Frame> stack;
    for(const auto root:candidate.stagedTables) {
        if(marked[root])continue;
        if(tables[root].properties.size()>kSafeMaxPropertiesPerTable)return false;
        marked[root]=1u; // original marks before recursive descent
        candidate.newlyInitialized.push_back(root);
        stack.push_back({root,0u});
        while(!stack.empty()) {
            auto& current=stack.back();
            const auto& props=tables[current.table].properties;
            if(current.nextProperty>=props.size()) {
                stack.pop_back();
                continue;
            }
            const auto prop=props[current.nextProperty++];
            if(prop.type!=kSourceNestedType)continue;
            if(prop.nested>=tables.size())return false;
            if(marked[prop.nested])continue;
            if(tables[prop.nested].properties.size()>kSafeMaxPropertiesPerTable ||
               stack.size()>=kSafeMaxRecursionDepth)return false;
            marked[prop.nested]=1u;
            candidate.newlyInitialized.push_back(prop.nested);
            stack.push_back({prop.nested,0u});
        }
    }
    for(const auto index:candidate.newlyInitialized)
        tables[index].initialized=true;
    output=std::move(candidate);
    return true;
}
static_assert(kSourceRecvPropStride==0x3Cu);
static_assert(!CanPublishRetailSlot5());
}
