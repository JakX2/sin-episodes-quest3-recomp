#include "sin_compat/original_client_class_catalog.hpp"
#include "sin_compat/original_client_native32_recvtable_image.hpp"
#include "sin_compat/original_engine_recvtable_allocator_phase1776.hpp"
#include "sin_compat/original_engine_recvtable_teardown_phase1777.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <unordered_map>
#include <vector>

// Phase1780 integrates two existing, independently source-authenticated
// reconstructions. The original 191-class token image is NOT executable.
// This test MUST NOT publish its tokens to the original 2006 engine.
namespace source=sin_compat::original_client_native32_recvtable_image;
namespace catalog=sin_compat::original_client_class_catalog;
namespace allocator=sin_compat::original_engine_recvtable_allocator_phase1776;
namespace teardown=sin_compat::original_engine_recvtable_teardown_phase1777;
namespace collector=sin_compat::original_engine_class_collector_phase1773;
namespace manifest=sin_compat::original_client_native32_recvtable_manifest;

int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream input(argv[1]);
    assert(input.good());
    catalog::Catalog originalClasses;
    assert(originalClasses.Load(input) && originalClasses.Size()==191u);
    auto image=source::Image::Build(originalClasses);
    assert(!image.CanExposeToRetailEngine());
    assert(!manifest::CanExposeToRetailEngine());

    // Original engine 0x20023BB0 asks VClient011.slot5 for 191 roots,
    // then 0x20085630 visits and adds one record per distinct table.
    // These are actual source table shapes + names + type5 edges,
    // NOT a fabricated 224-root class list.
    const auto first=image.WalkFromClientClassRoots();
    assert(first.registrationNodes.size()==224u);
    assert(first.visitedTables==224u);
    assert(first.visitedProperties==1796u);
    assert(first.traversedNativeType5==207u);
    assert(first.blockedUnimplementedNativeType5==1u);
    assert(!first.CompleteRetailRecursion());

    allocator::HostAllocatorList indexRegistry;
    std::uint16_t out=allocator::kInvalid;
    std::vector<std::uint32_t> sourceOrder;
    sourceOrder.reserve(first.registrationNodes.size());
    std::unordered_map<std::uint32_t,std::uint32_t> tokenToOrdinal;
    for(std::size_t i=0u;i<first.registrationNodes.size();++i) {
        const auto token=first.registrationNodes[i].tableToken;
        assert(token!=0u);
        assert(tokenToOrdinal.emplace(token,static_cast<std::uint32_t>(i)).second);
        sourceOrder.push_back(token);
        assert(indexRegistry.TryAppend(token,out));
        assert(out==i && !indexRegistry.LastAllocationReusedSlot());
    }
    assert(indexRegistry.CheckLinks());
    assert(indexRegistry.HighWater()==224u &&
           indexRegistry.Capacity()==256u);
    assert(indexRegistry.Head()==0u &&
           indexRegistry.Tail()==223u);
    assert(indexRegistry.ActiveValues()==sourceOrder);
    assert(indexRegistry.FreeHead()==allocator::kInvalid);
    assert(indexRegistry.ActiveCount()==224u);

    // Critically, original aux DT_Animationlayer (static ordinal 196)
    // is not an engine class-root-reachable table. Its native token
    // must not be added merely because the whole inventory has 211.
    for(const auto token:sourceOrder)
        assert(token!=image.staticTableTokens[196u]);

    // Reconstruct source-shaped graph for the actual 224 registered
    // table tokens, preserving the ONE missing animation overlay.
    // If even one type5 property has no child, the source-data
    // teardown adapter must fail CLOSED, transactionally.
    std::vector<collector::HostRecvTable> tables(sourceOrder.size());
    std::vector<std::uint32_t> runtimeState(sourceOrder.size(),0xCAFE1780u);
    std::vector<std::uint32_t> roots;
    roots.reserve(sourceOrder.size());
    std::size_t unresolved=0u, properties=0u, nested=0u;
    for(std::size_t i=0u;i<sourceOrder.size();++i) {
        roots.push_back(static_cast<std::uint32_t>(i));
        const auto tableToken=sourceOrder[i];
        assert(image.arena.Read8(tableToken+17u)==1u);
        const auto props=image.arena.Read32(tableToken+0u);
        const auto count=image.arena.Read32(tableToken+4u);
        auto& table=tables[i];
        table.initialized=true;
        table.properties.reserve(count);
        for(std::uint32_t p=0u;p<count;++p) {
            const auto descriptor=props+p*60u;
            const auto type=image.arena.Read32(descriptor+4u);
            assert(type<6u);
            auto child=collector::kNone;
            if(type==5u) {
                ++nested;
                const auto childToken=image.arena.Read32(descriptor+40u);
                if(childToken==0u) {
                    // Deliberately invalid: never invent a callback/table.
                    ++unresolved;
                } else {
                    const auto found=tokenToOrdinal.find(childToken);
                    assert(found!=tokenToOrdinal.end());
                    child=found->second;
                }
            }
            table.properties.push_back({type,child});
            ++properties;
        }
    }
    assert(properties==1796u && nested==207u && unresolved==1u);
    teardown::ClearResult cleared;
    assert(!teardown::TryClearRegistered(tables,runtimeState,roots,cleared));
    assert(cleared.newlyCleared.empty());
    for(std::size_t i=0u;i<tables.size();++i) {
        assert(tables[i].initialized);
        assert(runtimeState[i]==0xCAFE1780u);
    }

    // Distinguish original indexed unlink from actual free-list reuse.
    // The 225th allocation consumes high-water, NOT the unlinked 110th
    // record; only source reset rebuilds the chain.
    const auto detached=static_cast<std::uint16_t>(110u);
    assert(indexRegistry.TryUnlink(detached));
    assert(indexRegistry.TryUnlink(detached));
    assert(indexRegistry.ActiveCount()==223u &&
           indexRegistry.FreeHead()==allocator::kInvalid);
    assert(indexRegistry.TryAppend(sourceOrder[detached],out));
    assert(out==224u && !indexRegistry.LastAllocationReusedSlot());
    assert(indexRegistry.HighWater()==225u &&
           indexRegistry.ActiveCount()==224u);
    assert(indexRegistry.CheckLinks());

    // Registry reset/reuse is a separate host diagnostic, NOT a claim
    // that the missing native RecvTable child has been initialized.
    assert(indexRegistry.TryResetFreeChain());
    assert(indexRegistry.CheckLinks());
    assert(indexRegistry.Head()==allocator::kInvalid &&
           indexRegistry.Tail()==allocator::kInvalid);
    assert(indexRegistry.FreeHead()==0u &&
           indexRegistry.ActiveCount()==0u);
    const auto oldHighWater=indexRegistry.HighWater();
    for(std::size_t i=0u;i<sourceOrder.size();++i) {
        assert(indexRegistry.TryAppend(sourceOrder[i],out));
        assert(out==i && indexRegistry.LastAllocationReusedSlot());
    }
    assert(indexRegistry.CheckLinks());
    assert(indexRegistry.HighWater()==oldHighWater);
    assert(indexRegistry.FreeHead()==224u);
    assert(indexRegistry.ActiveValues()==sourceOrder);

    const auto again=image.WalkFromClientClassRoots();
    assert(again.registrationNodes.size()==sourceOrder.size());
    assert(again.visitedProperties==1796u &&
           again.blockedUnimplementedNativeType5==1u);
    for(std::size_t i=0u;i<sourceOrder.size();++i)
        assert(again.registrationNodes[i].tableToken==sourceOrder[i]);
    assert(!allocator::CanPublishRetailAllocator());
    assert(!teardown::CanPublishRetailTeardown());
    std::puts("PASS Phase1780 original 191 ClientClasses -> 224 reachable "
              "RecvTables / 1796 RecvProps; exact indexed registration, "
              "distinct unlink/reuse/reset, unresolved overlay teardown "
              "refusal, no production engine exposure");
    return 0;
}
