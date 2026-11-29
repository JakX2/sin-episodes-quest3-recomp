#include "sin_compat/original_client_class_catalog.hpp"
#include "sin_compat/original_client_native32_recvtable_image.hpp"
#include "sin_compat/original_client_overlay_native32_image_phase1790.hpp"
#include "sin_compat/original_engine_class_collector_phase1773.hpp"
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
#include <unordered_map>
#include <vector>

namespace classes=sin_compat::original_client_class_catalog;
namespace native=sin_compat::original_client_native32_recvtable_image;
namespace overlay=sin_compat::original_client_overlay_native32_image_phase1790;
namespace collect=sin_compat::original_engine_class_collector_phase1773;
namespace alloc=sin_compat::original_engine_recvtable_allocator_phase1776;
namespace clear=sin_compat::original_engine_recvtable_teardown_phase1777;

int main(int argc,char** argv) {
    assert(argc==2);
    std::ifstream input(argv[1]);
    assert(input.good());
    classes::Catalog source;
    assert(source.Load(input) && source.Size()==191u);
    auto image=native::Image::Build(source);
    // Previous Phase1700 image must STILL refuse to resolve the
    // unimplemented original 621B special builder by default.
    const auto incomplete=image.WalkFromClientClassRoots();
    assert(incomplete.visitedTables==224u &&
           incomplete.visitedProperties==1796u &&
           incomplete.traversedNativeType5==207u &&
           incomplete.blockedUnimplementedNativeType5==1u);
    const auto parent=image.unresolvedOverlayDescriptorToken;
    const auto layer=image.staticTableTokens[196u];
    assert(parent==image.staticPropArrayTokens[197u] &&
           image.arena.Read32(parent+40u)==0u);
    overlay::Tokens special{};
    const auto oldArenaBytes=image.arena.Size();
    // Reject malformed source without changing the existing arena.
    auto invalid=image.arena;
    invalid.Write32(parent+4u,0u);
    overlay::Tokens notCommitted{};
    notCommitted.originalParentProp=0xABC12340u;
    assert(!overlay::TryAttach(invalid,parent,layer,notCommitted));
    assert(invalid.Size()==oldArenaBytes &&
           notCommitted.originalParentProp==0xABC12340u &&
           invalid.Read32(parent+40u)==0u);
    assert(overlay::TryAttach(image.arena,parent,layer,special));
    assert(image.arena.Size()>oldArenaBytes);
    assert(overlay::TryAudit(image.arena,special));
    assert(!special.CanPublishRetailNetworking() &&
           !overlay::CanPublishRetailNetworking());
    assert(image.arena.Read32(parent+40u)==special.outerTable);
    assert(image.arena.Read32(parent+44u)==0u);
    assert(image.arena.Read32(special.outerTable+4u)==16u &&
           image.arena.Read32(special.lengthTable+4u)==1u);
    // Phase1790 extended original source formatter proof: the
    // three host-owned strings correspond to three independently
    // allocated native strings from 0x24126FF0 via its wrappers.
    assert(image.arena.ReadString(image.arena.Read32(special.lengthProp+0u))==
           "lengthprop15");
    assert(image.arena.ReadString(image.arena.Read32(special.lengthTable+12u))==
           "_LPT_m_AnimOverlay_15");
    assert(image.arena.ReadString(image.arena.Read32(special.outerTable+12u))==
           "_ST_m_AnimOverlay_15");
    static_assert(sizeof("lengthprop15")==13u &&
                  sizeof("_LPT_m_AnimOverlay_15")==22u &&
                  sizeof("_ST_m_AnimOverlay_15")==21u);
    static_assert(1088u+13u+22u+21u==1144u);

    // Authentic source instructions: 16 outer RecvProps plus one
    // separate length RecvProp reference the SAME 28B helper.
    std::size_t aliases=0u;
    for(std::uint32_t slot=0u;slot<16u;++slot) {
        const auto prop=special.generatedProps+slot*60u;
        assert(image.arena.Read32(prop+20u)==special.sharedAux);
        ++aliases;
    }
    assert(image.arena.Read32(special.lengthProp+20u)==special.sharedAux);
    ++aliases;
    assert(aliases==17u);
    assert(image.arena.Read32(special.sharedAux+16u)==32u &&
           image.arena.Read32(special.sharedAux+20u)==0x7A4u &&
           image.arena.Read32(special.sharedAux+24u)==15u);
    for(std::uint32_t i=0u;i<15u;++i) {
        const auto prop=special.generatedProps+(i+1u)*60u;
        assert(image.arena.ReadString(image.arena.Read32(prop))==
               overlay::NumberName(i));
        assert(image.arena.Read32(prop+40u)==layer &&
               image.arena.Read32(prop+48u)==i);
    }

    std::vector<std::uint32_t> staticTables(
        image.staticTableTokens.begin(),image.staticTableTokens.end());
    std::vector<std::uint32_t> genericTables(
        image.dynamicTableTokens.begin(),image.dynamicTableTokens.end());
    std::vector<std::uint32_t> roots;
    roots.reserve(191u);
    for(std::size_t i=0u;i<191u;++i) {
        const auto classNode=image.classNodeTokens[i];
        assert(image.arena.Read32(classNode+12u)==image.staticTableTokens[i]);
        roots.push_back(image.arena.Read32(classNode+12u));
    }
    overlay::Walk walked{};
    assert(overlay::TryWalk(image.arena,roots,staticTables,genericTables,
                            special,walked));
    assert(walked.tables==227u && walked.properties==1818u &&
           walked.nestedType5==223u &&
           walked.registrationOrder.size()==227u);
    // Duplicate nested references exist (15 layer items share one table);
    // the table is visited ONCE and the 15 source edges still count.
    assert(walked.repeatedEdges>0u);

    // Registration and teardown now consume REAL HOST-NATIVE32 table
    // tokens rather than separate manually authored 227 metadata nodes.
    std::unordered_map<std::uint32_t,std::uint32_t> index;
    for(const auto token:walked.registrationOrder)
        assert(index.emplace(token,static_cast<std::uint32_t>(index.size())).second);
    std::vector<collect::HostRecvTable> tables(index.size());
    for(const auto token:walked.registrationOrder) {
        const auto tableIndex=index.at(token);
        const auto props=image.arena.Read32(token+0u);
        const auto count=image.arena.Read32(token+4u);
        for(std::uint32_t j=0u;j<count;++j) {
            const auto descriptor=props+j*60u;
            const auto type=image.arena.Read32(descriptor+4u);
            const auto nested=type==5u?
                index.at(image.arena.Read32(descriptor+40u)):collect::kNone;
            tables[tableIndex].properties.push_back({type,nested});
        }
    }
    std::vector<collect::HostClassNode> classNodes;
    classNodes.reserve(191u);
    for(std::size_t i=0u;i<roots.size();++i)
        classNodes.push_back({
            index.at(roots[i]),i+1u<roots.size()?
                static_cast<std::uint32_t>(i+1u):collect::kNone
        });
    collect::Collection collected{};
    assert(collect::TryCollect(classNodes,0u,tables,collected));
    assert(collected.stagedTables.size()==191u &&
           collected.newlyInitialized.size()==227u);
    alloc::HostAllocatorList registry;
    std::uint16_t out=alloc::kInvalid;
    for(const auto id:collected.newlyInitialized)
        assert(registry.TryAppend(id+1u,out));
    assert(registry.HighWater()==227u &&
           registry.ActiveCount()==227u &&
           registry.Capacity()==256u && registry.CheckLinks());
    std::vector<std::uint32_t> runtime(tables.size(),0xFEED1790u);
    clear::ClearResult cleared;
    assert(clear::TryClearRegistered(
        tables,runtime,collected.newlyInitialized,cleared));
    assert(cleared.newlyCleared.size()==227u);
    for(std::size_t i=0u;i<tables.size();++i)
        assert(!tables[i].initialized && runtime[i]==0u);
    assert(registry.TryResetFreeChain() && registry.CheckLinks());
    assert(collect::TryCollect(classNodes,0u,tables,collected));
    assert(collected.newlyInitialized.size()==227u);
    for(const auto id:collected.newlyInitialized) {
        assert(registry.TryAppend(id+1u,out));
        assert(registry.LastAllocationReusedSlot());
    }
    assert(registry.HighWater()==227u && registry.CheckLinks());

    // Negative image mutation tests and all-or-nothing walk results.
    overlay::Walk untouched{};
    untouched.tables=999u;
    {
        auto wrong=image.arena;
        wrong.Write32(special.lengthProp+20u,0u);
        assert(!overlay::TryAudit(wrong,special));
        assert(!overlay::TryWalk(wrong,roots,staticTables,genericTables,
                                 special,untouched));
        assert(untouched.tables==999u);
    }
    {
        auto wrong=image.arena;
        wrong.Write32(special.generatedProps+60u+40u,0u);
        assert(!overlay::TryAudit(wrong,special));
        assert(!overlay::TryWalk(wrong,roots,staticTables,genericTables,
                                 special,untouched));
        assert(untouched.tables==999u);
    }
    {
        auto wrong=image.arena;
        wrong.Write32(special.generatedProps+120u+48u,99u);
        assert(!overlay::TryAudit(wrong,special));
    }
    {
        auto wrong=image.arena;
        wrong.Write32(special.sharedAux+0u,0x24126CE0u);
        assert(!overlay::TryAudit(wrong,special)); // source VA not executable
    }
    // Duplicate attachment cannot alias or leak a second helper; source
    // parent is no longer NULL and must be refused transactionally.
    const auto completedBytes=image.arena.Size();
    overlay::Tokens refused{};
    refused.outerTable=0xABC00000u;
    assert(!overlay::TryAttach(image.arena,parent,layer,refused));
    assert(refused.outerTable==0xABC00000u &&
           image.arena.Size()==completedBytes &&
           image.arena.Read32(parent+40u)==special.outerTable);
    assert(!image.CanExposeToRetailEngine() &&
           !collect::CanPublishRetailSlot5() &&
           !alloc::CanPublishRetailAllocator() &&
           !clear::CanPublishRetailTeardown());
    std::puts("PASS Phase1790 real host-owned PE32 arena: 191 roots -> 227 authentic-table tokens / 1818 props / 223 type5; 16 outer + length=17 helper aliases; strict refusal, indexed registry, teardown and reuse; retail OFF");
}
