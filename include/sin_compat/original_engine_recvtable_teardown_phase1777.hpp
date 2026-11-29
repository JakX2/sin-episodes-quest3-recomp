#pragma once
// Phase1777: original engine.dll 0x20085750 recursive RecvTable teardown
// and source registry 0x200856A0 cleanup order. All table IDs are test-only.
#include "sin_compat/original_engine_class_collector_phase1773.hpp"
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace sin_compat::original_engine_recvtable_teardown_phase1777 {
namespace previous=original_engine_class_collector_phase1773;
inline constexpr std::size_t kMaxHostNestedDepth=1024u; // host safety gate
inline constexpr std::size_t kMaxHostProperties=4096u; // host safety gate

struct ClearResult final {
    std::vector<std::uint32_t> newlyCleared;
};

// Real RecvTable+0x11 is a byte processed flag and +0x08 a DWORD runtime
// metadata value. The original source clears both BEFORE visiting nested
// RecvProps of type 5 and returns immediately if the flag was already zero.
// This fail-closed model validates the whole graph before applying writes;
// the production engine does not promise that transactional behavior.
inline bool TryClearRegistered(
        std::vector<previous::HostRecvTable>& tables,
        std::vector<std::uint32_t>& runtimeMetadata,
        const std::vector<std::uint32_t>& registryTableIndices,
        ClearResult& result) {
    if(runtimeMetadata.size()!=tables.size())return false;
    std::vector<std::uint8_t> marked(tables.size(),0u);
    for(std::size_t i=0u;i<tables.size();++i)
        marked[i]=tables[i].initialized?1u:0u;
    ClearResult candidate;
    struct Frame final {std::uint32_t table;std::size_t next;};
    std::vector<Frame> stack;
    for(const auto root:registryTableIndices) {
        if(root>=tables.size())return false;
        if(!marked[root])continue; // original tests byte +0x11
        if(tables[root].properties.size()>kMaxHostProperties)return false;
        marked[root]=0u; // source clears BEFORE walking type-5 children
        candidate.newlyCleared.push_back(root);
        stack.push_back({root,0u});
        while(!stack.empty()) {
            auto& current=stack.back();
            const auto& props=tables[current.table].properties;
            if(current.next>=props.size()) {
                stack.pop_back();
                continue;
            }
            const auto prop=props[current.next++];
            if(prop.type!=previous::kSourceNestedType)continue;
            if(prop.nested>=tables.size())return false;
            if(!marked[prop.nested])continue;
            if(tables[prop.nested].properties.size()>kMaxHostProperties ||
               stack.size()>=kMaxHostNestedDepth)return false;
            marked[prop.nested]=0u;
            candidate.newlyCleared.push_back(prop.nested);
            stack.push_back({prop.nested,0u});
        }
    }
    for(const auto index:candidate.newlyCleared) {
        tables[index].initialized=false;
        runtimeMetadata[index]=0u;
    }
    result=std::move(candidate);
    return true;
}

inline constexpr bool CanPublishRetailTeardown() noexcept {return false;}
static_assert(!CanPublishRetailTeardown());
}
