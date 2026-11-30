#include "sin_compat/original_client_class_catalog.hpp"
#include "sin_compat/original_client_overlay_aux_context_phase1785.hpp"
#include "sin_compat/original_client_overlay_original_helper_phase1786.hpp"
#include "sin_compat/original_client_overlay_prepare_array_phase1787.hpp"
#include "sin_compat/original_client_overlay_length_transition_phase1788.hpp"
#include "sin_compat/original_client_overlay_shared_allocator_phase1789.hpp"
#include "sin_compat/original_client_native32_recvtable_image.hpp"
#include "sin_compat/original_client_native32_recvtable_manifest.hpp"
#include "sin_compat/original_engine_class_collector_phase1773.hpp"
#include "sin_compat/original_engine_recvtable_allocator_phase1776.hpp"
#include "sin_compat/original_engine_recvtable_teardown_phase1777.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <unordered_map>
#include <vector>

// Phase1784: isolated test-owned composition of the original 621-byte
// 2006 PE32 m_AnimOverlay builder. No executable Source callback pointer,
// 28B auxiliary object, network factory or real RecvTable is published.
namespace client=sin_compat::original_client_class_catalog;
namespace native=sin_compat::original_client_native32_recvtable_image;
namespace schema=sin_compat::original_client_native32_recvtable_manifest;
namespace collect=sin_compat::original_engine_class_collector_phase1773;
namespace alloc=sin_compat::original_engine_recvtable_allocator_phase1776;
namespace teardown=sin_compat::original_engine_recvtable_teardown_phase1777;

static constexpr std::uint32_t kSourceLayerCount=15u;
static constexpr std::uint32_t kSourceOverlayOuterProps=16u;
static constexpr std::uint32_t kSourceLengthProps=1u;
static constexpr std::uint32_t kSourceLayerTableOrdinal=196u;
static constexpr std::uint32_t kSourceOverlayTableOrdinal=197u;
static constexpr std::uint32_t kSourceOverlayParentSlot=0u;
static constexpr std::uint32_t kSourceLayerHostTableIndex=224u;
static constexpr std::uint32_t kSourceOverlayHostTableIndex=225u;
static constexpr std::uint32_t kSourceLengthHostTableIndex=226u;
static constexpr std::uint32_t kProjectedRegisteredTables=227u;
static constexpr std::uint32_t kProjectedRegisteredProps=1818u;
static constexpr std::uint32_t kProjectedNestedTypeFiveProps=223u;
static constexpr std::uint32_t kSourceOverlayItemStride=0x20u;
static constexpr std::uint32_t kSourceOverlayItemBaseOffset=0x7A4u;
static constexpr std::uint32_t kOriginalFirstItemProxyVA=0x24127180u;
static constexpr std::uint32_t kOriginalLaterItemProxyVA=0x24127150u;

int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream input(argv[1]);
    assert(input.good());
    client::Catalog sourceClasses;
    assert(sourceClasses.Load(input) && sourceClasses.Size()==191u);
    auto image=native::Image::Build(sourceClasses);
    const auto sourceStartup=image.WalkFromClientClassRoots();
    assert(sourceStartup.visitedTables==224u &&
           sourceStartup.visitedProperties==1796u &&
           sourceStartup.traversedNativeType5==207u &&
           sourceStartup.blockedUnimplementedNativeType5==1u);
    assert(schema::kCounts[kSourceLayerTableOrdinal]==5u);
    assert(schema::kCounts[kSourceOverlayTableOrdinal]==1u);
    // The source-proven parent is slot zero of the overlay table, not
    // merely any descriptor with the expected type and null child.
    assert(kSourceOverlayParentSlot<schema::kCounts[kSourceOverlayTableOrdinal]);
    assert(image.unresolvedOverlayDescriptorToken==
           image.staticPropArrayTokens[kSourceOverlayTableOrdinal]+kSourceOverlayParentSlot*60u);
    assert(image.arena.Read32(image.unresolvedOverlayDescriptorToken+4u)==5u &&
           image.arena.Read32(image.unresolvedOverlayDescriptorToken+40u)==0u);

    // From the original source-root traversal, retain EXACT source
    // order and native type tags for all existing 224 table tokens.
    std::vector<std::uint32_t> tokens;
    tokens.reserve(kProjectedRegisteredTables);
    std::unordered_map<std::uint32_t,std::uint32_t> index;
    for(const auto& item:sourceStartup.registrationNodes) {
        const auto token=item.tableToken;
        assert(token!=0u);
        assert(index.emplace(token,static_cast<std::uint32_t>(tokens.size())).second);
        tokens.push_back(token);
    }
    assert(tokens.size()==224u);
    // Source 621B special builder supplies 15 additional layer entries
    // whose type5 child is the otherwise-unvisited DT_Animationlayer,
    // a *real original static* table with five declared properties.
    const auto layerToken=image.staticTableTokens[kSourceLayerTableOrdinal];
    assert(index.count(layerToken)==0u);
    assert(index.emplace(layerToken,kSourceLayerHostTableIndex).second);
    tokens.push_back(layerToken);
    assert(tokens.size()==225u);

    std::vector<collect::HostRecvTable> tables(kProjectedRegisteredTables);
    std::size_t missingSpecialChild=0u;
    std::size_t sourcePrimitive=0u;
    for(std::size_t table=0u;table<tokens.size();++table) {
        const auto token=tokens[table];
        const auto props=image.arena.Read32(token+0u);
        const auto count=image.arena.Read32(token+4u);
        for(std::uint32_t p=0u;p<count;++p) {
            const auto descriptor=props+p*60u;
            const auto type=image.arena.Read32(descriptor+4u);
            assert(type<6u);
            auto nested=collect::kNone;
            if(type==5u) {
                const auto childToken=image.arena.Read32(descriptor+40u);
                if(childToken==0u) {
                    // Exactly one owner-authenticated dynamic native
                    // builder path was unmodeled in Phase1700.
                    assert(descriptor==image.unresolvedOverlayDescriptorToken &&
                           table<224u);
                    nested=kSourceOverlayHostTableIndex;
                    ++missingSpecialChild;
                } else {
                    const auto found=index.find(childToken);
                    assert(found!=index.end());
                    nested=found->second;
                }
            } else {
                ++sourcePrimitive;
            }
            tables[table].properties.push_back({type,nested});
        }
    }
    assert(missingSpecialChild==1u);
    assert(tables[kSourceLayerHostTableIndex].properties.size()==5u);
    for(const auto& prop:tables[kSourceLayerHostTableIndex].properties)
        assert(prop.type!=5u);
    assert(sourcePrimitive>0u);

    // Source 0x240C36BB PUSH 0x0F supplies 15 layers, +0x20 stride.
    // The complete 0x241271B0 builder allocates (15+1)*60 bytes:
    // slot0 is a type5 lengthproxy into one 1-prop length table; slots
    // 1..15 are type5 clones of the original DT_Animationlayer child.
    auto& special=tables[kSourceOverlayHostTableIndex];
    special.properties.push_back({5u,kSourceLengthHostTableIndex});
    for(std::uint32_t i=0u;i<kSourceLayerCount;++i)
        special.properties.push_back({5u,kSourceLayerHostTableIndex});
    assert(special.properties.size()==kSourceOverlayOuterProps);
    auto& length=tables[kSourceLengthHostTableIndex];
    length.properties.push_back({0u,collect::kNone});
    assert(length.properties.size()==kSourceLengthProps);

    // Phase1785: connect the 15 actual graph edges to the two already
    // source-authenticated proxy arithmetic paths. A 28B TEST-owned helper
    // contains no executable addresses. Native +0/+4 callbacks stay OFF.
    namespace aux=sin_compat::original_client_overlay_aux_context_phase1785;
    namespace proxy=sin_compat::original_client_overlay_proxy_offset;
    aux::OwnedHostContext hostProxy;
    std::vector<std::uint8_t> hostParent(aux::kSourceParentMemberOffset+4u,0u);
    constexpr std::uint32_t hostBase=96u;
    for(unsigned b=0u;b<4u;++b)
        hostParent[aux::kSourceParentMemberOffset+b]=
            static_cast<std::uint8_t>(hostBase>>(8u*b));
    std::vector<aux::HostPlan> sourceProxyPlans;
    assert(hostProxy.TryPlanAll(
        hostParent,hostBase+aux::kSourceLayerCount*aux::kSourceLayerStride,
        sourceProxyPlans));
    assert(sourceProxyPlans.size()==kSourceLayerCount);
    for(std::uint32_t i=0u;i<kSourceLayerCount;++i) {
        assert(special.properties[i+1u].type==5u &&
               special.properties[i+1u].nested==kSourceLayerHostTableIndex);
        assert(sourceProxyPlans[i].index==i &&
               sourceProxyPlans[i].destinationOffset==hostBase+i*32u);
        assert(sourceProxyPlans[i].callback==
               (i==0u?proxy::CallbackSlot::HelperPlus0:
                       proxy::CallbackSlot::HelperPlus4));
        assert(!sourceProxyPlans[i].CanInvokeRetailCallback());
    }

    // Phase1786: compare the 2006 PE32 helper's exact WRITE MAP with
    // Phase1785's deliberately zero-callback host owner. The original
    // type-5 ctor writes +0 but leaves +4 UNWRITTEN; no later source
    // var-proxy callback is presumed safe to invoke.
    namespace source=sin_compat::original_client_overlay_original_helper_phase1786;
    const auto originalHelper=source::OriginalType5HelperWrites();
    assert(originalHelper.IsType5SourceConstruction() &&
           !originalHelper.words[1u].written);
    source::ThreeWords originalLength{};
    assert(source::TryPlanLengthChanged(originalHelper,0xF111u,15u,originalLength));
    assert(originalLength.targetSourceVA==source::kSourceLengthChangedHandlerVA &&
           !originalLength.CanInvokeRetail());
    source::ArrayPreparePlan originalPrep{};
    assert(source::TryPlanArrayPrepare(originalHelper,0xC222u,originalPrep));
    assert(originalPrep.call.targetSourceVA==source::kSourceArrayPrepareHandlerVA &&
           originalPrep.call.third==15u && !originalPrep.call.CanInvokeRetail());
    // Phase1787: execute a bounded HOST implementation of the original
    // 65B helper+12 array-prep callback. Preparing 15 source layers
    // reserves/zeroes 15*32 bytes but DOES NOT change logical item count.
    namespace prepare=sin_compat::original_client_overlay_prepare_array_phase1787;
    prepare::HostOverlayArray hostArray{};
    prepare::PrepareResult hostArrayPrepared{};
    assert(originalPrep.call.targetSourceVA==prepare::kSourceGrowZeroVA);
    assert(prepare::TryPrepare(hostArray,originalPrep.call.third,
                               hostArrayPrepared));
    assert(hostArray.capacity==kSourceLayerCount && hostArray.liveCount==0u &&
           hostArray.data.size()==kSourceLayerCount*32u &&
           hostArrayPrepared.zeroedBytes==kSourceLayerCount*32u);
    for(const auto byte:hostArray.data)assert(byte==0u);

    for(std::uint32_t i=0u;i<kSourceLayerCount;++i) {
        source::LayerProxyPlan originalLayer{};
        assert(source::TryPlanLayer(
            originalHelper,i,hostParent,
            hostBase+aux::kSourceLayerCount*aux::kSourceLayerStride,
            0xAAA1u,0xBBB2u,0xCCC4u,originalLayer));
        assert(originalLayer.computedOffset==
               sourceProxyPlans[i].destinationOffset);
        assert(originalLayer.callWordCount==(i==0u?4u:3u));
        assert(originalLayer.wrapperSourceVA==
               (i==0u?source::kSourceFirstTableProxyDispatcherVA:
                       source::kSourceLaterVarProxyDispatcherVA));
        assert(originalLayer.callbackFieldWritten==(i==0u));
        assert(!originalLayer.CanInvokeRetail());
    }

    // Phase1788: the 353B original length-change handler is NOT the
    // 65B array-preparation callback. Plan its separately authenticated
    // detach -> 32B/68B vector update -> rebuild sequence on host tokens.
    namespace transition=sin_compat::original_client_overlay_length_transition_phase1788;
    transition::TransitionPlan sourceChange{};
    assert(transition::TryPlan(0u,3u,1u,sourceChange));
    assert(sourceChange.changed && sourceChange.orderedCalls.size()==5u &&
           sourceChange.orderedCalls[0u].kind==
               transition::StepKind::InsertOverlayItems &&
           sourceChange.orderedCalls[1u].kind==
               transition::StepKind::InsertCompanionItems &&
           sourceChange.orderedCalls[1u].indexOrStart==1u &&
           !sourceChange.CanExecuteRetailCallbacks());
    assert(transition::TryPlan(3u,0u,4u,sourceChange));
    assert(sourceChange.changed && sourceChange.orderedCalls.size()==5u &&
           sourceChange.orderedCalls[3u].kind==
               transition::StepKind::RemoveOverlayItems &&
           sourceChange.orderedCalls[4u].kind==
               transition::StepKind::RemoveCompanionItems &&
           !sourceChange.CanExecuteRetailCallbacks());

    // Phase1789: original 621B builder makes five direct allocations,
    // but every one of its 16 generated outer descriptors stores the
    // SAME native +0x14 28-byte context pointer. These are synthetic
    // tokens only; neither original free nor in-engine allocation is
    // implemented by this host graph.
    namespace own=sin_compat::original_client_overlay_shared_allocator_phase1789;
    constexpr std::array<std::uint32_t,own::kDirectAllocCount> privateHostTokens{{
        0x10011000u,0x10012000u,0x10013000u,0x10014000u,0x10015000u
    }};
    own::HostOwnershipGraph ownerGraph{};
    assert(own::TryBuildHostGraph(privateHostTokens,ownerGraph) &&
           ownerGraph.graphValid);
    assert(ownerGraph.helperAliasTokens.size()==special.properties.size() &&
           !ownerGraph.HasOriginalDestructionProof());
    for(const auto ref:ownerGraph.helperAliasTokens)
        assert(ref==privateHostTokens[own::kSourceHelperAllocationIndex]);
    assert(!ownerGraph.CanInstallEnginePointers() &&
           !ownerGraph.CanFreeRetailAllocations());

    // Source-proven numeric names are original 000..014. First element
    // uses source callback +0x24 -> 0x24127180; remaining 14 have
    // +0x20 callback -> 0x24127150. Those method bodies are NOT run.
    static_assert(kOriginalFirstItemProxyVA!=kOriginalLaterItemProxyVA);
    static_assert(kSourceOverlayItemBaseOffset==0x7A4u);
    static_assert(kSourceOverlayItemStride==32u);

    // Real class-list order: 191 source ClientClasses, with native
    // fields +0x0C table and +0x10 next, never invented class roots.
    std::vector<collect::HostClassNode> classes;
    auto node=image.classHeadToken;
    for(std::uint32_t i=0u;i<191u;++i) {
        assert(node==image.classNodeTokens[i]);
        const auto tableToken=image.arena.Read32(node+12u);
        const auto it=index.find(tableToken);
        assert(it!=index.end());
        classes.push_back({it->second,i+1u<191u?i+1u:collect::kNone});
        node=image.arena.Read32(node+16u);
    }
    assert(node==0u && classes.size()==191u);
    collect::Collection complete{};
    assert(collect::TryCollect(classes,0u,tables,complete));
    assert(complete.stagedTables.size()==191u &&
           complete.newlyInitialized.size()==kProjectedRegisteredTables);
    std::size_t totalProps=0u,nestedProps=0u;
    for(const auto& table:tables) {
        assert(table.initialized);
        totalProps+=table.properties.size();
        for(const auto& prop:table.properties)
            if(prop.type==5u)++nestedProps;
    }
    assert(totalProps==kProjectedRegisteredProps);
    assert(nestedProps==kProjectedNestedTypeFiveProps);

    // Indexed-engine registry and source-shaped recursive teardown now
    // complete in this CLOSED, test-owned graph. This does not claim
    // successful retail network initialization or callback ownership.
    alloc::HostAllocatorList registry;
    std::uint16_t out=alloc::kInvalid;
    for(const auto key:complete.newlyInitialized)
        assert(registry.TryAppend(key+1u,out));
    assert(registry.HighWater()==kProjectedRegisteredTables &&
           registry.ActiveCount()==kProjectedRegisteredTables &&
           registry.Capacity()==256u && registry.CheckLinks());
    std::vector<std::uint32_t> runtime(tables.size(),0xFEED1784u);
    teardown::ClearResult cleared;
    assert(teardown::TryClearRegistered(
        tables,runtime,complete.newlyInitialized,cleared));
    assert(cleared.newlyCleared.size()==kProjectedRegisteredTables);
    for(std::size_t i=0u;i<tables.size();++i)
        assert(!tables[i].initialized && runtime[i]==0u);
    hostArray={};
    assert(prepare::Valid(hostArray) && hostArray.data.empty());
    hostProxy.Reset();
    aux::HostPlan stalePlan{};
    assert(!hostProxy.TryPlan(0u,hostParent,1024u,stalePlan));
    assert(registry.TryResetFreeChain() && registry.CheckLinks());
    assert(registry.FreeHead()==0u &&
           registry.ActiveCount()==0u);
    assert(collect::TryCollect(classes,0u,tables,complete));
    assert(complete.newlyInitialized.size()==kProjectedRegisteredTables);
    for(const auto key:complete.newlyInitialized) {
        assert(registry.TryAppend(key+1u,out));
        assert(registry.LastAllocationReusedSlot());
    }
    assert(prepare::TryPrepare(hostArray,originalPrep.call.third,
                               hostArrayPrepared));
    assert(hostArray.capacity==kSourceLayerCount && hostArray.liveCount==0u &&
           hostArrayPrepared.zeroedBytes==kSourceLayerCount*32u);
    aux::OwnedHostContext freshProxy;
    std::vector<aux::HostPlan> rebuiltProxyPlans;
    assert(freshProxy.TryPlanAll(
        hostParent,hostBase+aux::kSourceLayerCount*aux::kSourceLayerStride,
        rebuiltProxyPlans));
    assert(rebuiltProxyPlans.size()==sourceProxyPlans.size());
    for(std::size_t i=0u;i<sourceProxyPlans.size();++i)
        assert(rebuiltProxyPlans[i].destinationOffset==
               sourceProxyPlans[i].destinationOffset);
    assert(registry.HighWater()==kProjectedRegisteredTables &&
           registry.CheckLinks());
    assert(!image.CanExposeToRetailEngine() &&
           !collect::CanPublishRetailSlot5() &&
           !alloc::CanPublishRetailAllocator() &&
           !teardown::CanPublishRetailTeardown());
    std::puts("PASS Phase1784 source-shaped 15-element AnimOverlay: "
              "1 lengthproxy + 15 genuine DT_Animationlayer links, "
              "227 host-reachable RecvTables / 1818 properties, "
              "indexed registration, teardown and free-index reuse; "
              "retail network/proxy ABI OFF");
}
