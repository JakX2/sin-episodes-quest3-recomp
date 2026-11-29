#include "sin_compat/original_engine_recvtable_registry_phase1774.hpp"
#include "sin_compat/original_engine_class_collector_phase1773.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <vector>
namespace source=sin_compat::original_engine_recvtable_registry_phase1774;
namespace collect=sin_compat::original_engine_class_collector_phase1773;
int main() {
    source::HostAppendList list;
    assert(list.CheckLinks() && list.Size()==0u);
    assert(list.Head()==source::kInvalid && list.Tail()==source::kInvalid);
    std::uint16_t output=source::kInvalid;
    assert(!list.TryAppend(0u,output) && output==source::kInvalid);
    // 191 direct Source classes + 20 synthetic auxiliary RecvTables.
    for(std::uint32_t i=0u;i<211u;++i) {
        assert(list.TryAppend(0x60000000u+i*32u,output));
        assert(output==i);
    }
    assert(list.Count()==211u && list.CheckLinks());
    const auto* first=list.At(0u);
    const auto* last=list.At(210u);
    assert(first && last);
    assert(first->prev==source::kInvalid && first->next==1u);
    assert(last->prev==209u && last->next==source::kInvalid);
    auto vals=list.ValuesInSourceInsertionOrder();
    assert(vals.size()==211u);
    for(std::uint32_t i=0u;i<211u;++i)
        assert(vals[i]==0x60000000u+i*32u);
    assert(!list.At(211u) && !list.At(source::kInvalid));
    // In the original recursive table consumer, marking occurs before
    // inserting a table, preventing revisits from duplicating entries.
    std::vector<collect::HostClassNode> classes(191u);
    std::vector<collect::HostRecvTable> tables(211u);
    for(std::uint32_t i=0u;i<191u;++i)
        classes[i]={i,i?i-1u:collect::kNone};
    tables[190].properties={{5u,191u}};
    for(std::uint32_t i=191u;i<210u;++i)
        tables[i].properties={{5u,i+1u}};
    tables[210].properties={{5u,191u}};
    collect::Collection touched;
    assert(collect::TryCollect(classes,190u,tables,touched));
    assert(touched.stagedTables.size()==191u);
    assert(touched.newlyInitialized.size()==211u);
    source::HostAppendList linked;
    for(const auto idx:touched.newlyInitialized)
        assert(linked.TryAppend(0x70000000u+idx*32u,output));
    assert(linked.Count()==211u && linked.CheckLinks());
    assert(linked.ValuesInSourceInsertionOrder()[0]==0x70000000u+190u*32u);
    assert(collect::TryCollect(classes,190u,tables,touched));
    assert(touched.newlyInitialized.empty());
    // 0xFFFF is a sentinel, not a valid new slot index. Refuse appending
    // beyond the 65,535 representable test-owned nodes transactionally.
    source::HostAppendList large;
    for(std::uint32_t i=0u;i<source::kInvalid;++i)
        assert(large.TryAppend(0x72000000u+i,output));
    assert(large.Size()==source::kInvalid &&
           large.Count()==source::kInvalid &&
           large.Tail()==source::kInvalid-1u && large.CheckLinks());
    const auto before=large.ValuesInSourceInsertionOrder();
    assert(before.size()==source::kInvalid);
    assert(!large.TryAppend(0x73000000u,output));
    assert(large.CheckLinks() && large.Size()==before.size());
    assert(!source::CanPublishRetailRecvRegistry());
    std::puts("PASS Phase1774 source-shaped 8-byte engine RecvTable list: "
              "tail insertion, 16-bit predecessor/successor, 191+20, "
              "recursive duplicate suppression, 0xFFFF refusal; retail OFF");
}
