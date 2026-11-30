#include "sin_compat/original_client_class_catalog.hpp"
#include "sin_compat/original_client_native32_recvtable_image.hpp"
#include "sin_compat/original_client_overlay_native32_image_phase1790.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

// Phase1794 original 351B generic builder 0x24126E90 stores the
// caller's outer property NAME at native child RecvTable +0x0C;
// a separate "%s" formatter allocation supplies the OUTER RecvProp
// name. Test all fourteen source-backed caller names/parents and
// that the strict actual 227-table native32 walk refuses name drift.
namespace classes=sin_compat::original_client_class_catalog;
namespace native=sin_compat::original_client_native32_recvtable_image;
namespace graph=sin_compat::original_client_overlay_native32_image_phase1790;
namespace schema=sin_compat::original_client_native32_recvtable_manifest;
namespace classArrays=sin_compat::original_client_nested_array_table;
namespace auxArrays=sin_compat::original_client_aux_dynamic_receivers;

int main(int argc,char** argv) {
    assert(argc==3);
    std::ifstream input(argv[1]);
    assert(input.good());
    classes::Catalog source;
    assert(source.Load(input)&&source.Size()==191u);
    auto image=native::Image::Build(source);
    // Before traversal, the native32 arena constructor zero-initializes
    // both the auxiliary DWORD and the two state bytes on each generated
    // RecvTable. WalkRoots intentionally marks +17 once a table is visited.
    for(const auto table:image.dynamicTableTokens) {
        assert(image.arena.Read32(table+8u)==0u &&
               image.arena.Read8(table+16u)==0u &&
               image.arena.Read8(table+17u)==0u);
    }
    // Original Phase1700 defaults to one blocked overlay child.
    const auto old=image.WalkFromClientClassRoots();
    assert(old.visitedTables==224u&&old.visitedProperties==1796u &&
           old.blockedUnimplementedNativeType5==1u);
    std::ifstream originalProps(argv[2]);
    assert(originalProps.good());
    image.AttachStaticSourceNames(originalProps);
    assert(image.StaticSourceNamesAttached() &&
           image.originalStaticNames.size()==1110u);

    std::size_t count=0u;
    std::size_t ownedNames=0u;
    std::uint32_t totalIndexedProps=0u;
    for(std::size_t i=0u;i<schema::kGeneratedGenericSubtables;++i) {
        const auto& route=schema::kGeneratedOuters[i];
        assert(route.sourceShapeIndex==i);
        const auto originalName=i<classArrays::kOriginalShapes.size()?
            classArrays::kOriginalShapes[i].networkProperty:
            auxArrays::kSourceShapes[
                i-classArrays::kOriginalShapes.size()].networkProperty;
        const auto table=image.dynamicTableTokens[i];
        const auto nativeName=image.arena.Read32(table+12u);
        assert(nativeName>=native::kArenaBaseVA &&
               nativeName<0x24300000u && // host token, not original DLL VA
               image.arena.ReadString(nativeName)==originalName);
        // WalkFromClientClassRoots() marks every reached table visited.
        // This is a POST-walk assertion; +17 must be 1, not ctor-zero.
        assert(image.arena.Read32(table+8u)==0u &&
               image.arena.Read8(table+16u)==0u &&
               image.arena.Read8(table+17u)==1u);
        const auto parent=image.staticPropArrayTokens[route.parentTableOrdinal]+
            static_cast<std::uint32_t>(route.parentSlot*60u);
        assert(image.arena.Read32(parent+4u)==5u &&
               image.arena.Read32(parent+40u)==table);
        // All fourteen are the EXACT original parent property names,
        // not artificial _ST_ names from the specialized overlay.
        assert(image.arena.ReadString(image.arena.Read32(parent+0u))==
               originalName);
        const auto sourceSlot=schema::kTypePrefixes[route.parentTableOrdinal]+
            route.parentSlot;
        assert(image.originalStaticNames[sourceSlot]==originalName);
        const auto propertyCount=image.arena.Read32(table+4u);
        assert(propertyCount>0u && propertyCount<=256u);
        totalIndexedProps+=propertyCount;
        ++count;++ownedNames;
    }
    assert(count==14u&&ownedNames==14u&&totalIndexedProps==691u);
    // Actual typed examples, including class and three auxiliary arrays.
    assert(image.arena.ReadString(image.arena.Read32(
               image.dynamicTableTokens[0u]+12u))=="m_iPing");
    assert(image.arena.ReadString(image.arena.Read32(
               image.dynamicTableTokens[7u]+12u))=="m_RawPanelBitVec");
    assert(image.arena.ReadString(image.arena.Read32(
               image.dynamicTableTokens[10u]+12u))=="m_flEncodedController");
    assert(image.arena.ReadString(image.arena.Read32(
               image.dynamicTableTokens[11u]+12u))=="m_hMyWeapons");
    assert(image.arena.ReadString(image.arena.Read32(
               image.dynamicTableTokens[12u]+12u))=="m_chAreaBits");
    assert(image.arena.ReadString(image.arena.Read32(
               image.dynamicTableTokens[13u]+12u))=="m_iAmmo");

    // The original incomplete 224-table Phase1700 walker also MUST
    // validate all fourteen native +12 names. It cannot silently
    // depend on the opt-in Phase1793 completed graph to notice drift.
    for(std::size_t i=0u;i<schema::kGeneratedGenericSubtables;++i) {
        auto wrong=image;
        const auto owned=wrong.dynamicTableTokens[i];
        const auto other=wrong.dynamicTableTokens[
            (i+1u)%schema::kGeneratedGenericSubtables];
        wrong.arena.Write32(owned+12u,wrong.arena.Read32(other+12u));
        bool rejected=false;
        try {(void)wrong.WalkFromClientClassRoots();}
        catch(const std::exception&) {rejected=true;}
        assert(rejected);
    }
    // Phase1790 specializes two OTHER dynamic RecvTables, and the
    // names are formatted _LPT_ and _ST_ rather than generic ones.
    graph::Tokens special{};
    assert(graph::TryAttach(image.arena,
               image.unresolvedOverlayDescriptorToken,
               image.staticTableTokens[196u],special));
    assert(image.arena.ReadString(image.arena.Read32(special.lengthTable+12u))
           =="_LPT_m_AnimOverlay_15");
    assert(image.arena.ReadString(image.arena.Read32(special.outerTable+12u))
           =="_ST_m_AnimOverlay_15");

    const std::vector<std::uint32_t> staticTables(
        image.staticTableTokens.begin(),image.staticTableTokens.end());
    const std::vector<std::uint32_t> genericTables(
        image.dynamicTableTokens.begin(),image.dynamicTableTokens.end());
    const std::vector<std::uint32_t> roots(
        staticTables.begin(),staticTables.begin()+191u);
    graph::Walk report{};
    assert(graph::TryWalk(image.arena,roots,staticTables,genericTables,special,
                          report,&image.originalStaticNames));
    assert(report.tables==227u&&report.properties==1818u&&
           report.nestedType5==223u);
    const auto baseline=report.registrationOrder;

    // All fourteen *valid but wrong* alternate names must fail closed;
    // a generic name cannot be replaced with another valid owned name.
    for(std::size_t i=0u;i<genericTables.size();++i) {
        auto wrong=image.arena;
        const auto other=genericTables[(i+1u)%genericTables.size()];
        wrong.Write32(genericTables[i]+12u,wrong.Read32(other+12u));
        graph::Walk untouched=report;
        assert(!graph::TryWalk(wrong,roots,staticTables,genericTables,
                               special,untouched,&image.originalStaticNames));
        assert(untouched.registrationOrder==baseline &&
               untouched.tables==227u && untouched.properties==1818u);
        wrong=image.arena;
        wrong.Write32(genericTables[i]+12u,0u);
        assert(!graph::TryWalk(wrong,roots,staticTables,genericTables,
                               special,untouched,&image.originalStaticNames));
        assert(untouched.registrationOrder==baseline);
    }
    // A type-5 parent's separately allocated original property name
    // cannot be silently replaced while the child table name remains
    // correct. The Phase1704 name gate must catch it.
    {
        auto wrong=image.arena;
        const auto route=schema::kGeneratedOuters[0u];
        const auto parent=image.staticPropArrayTokens[route.parentTableOrdinal]+
            static_cast<std::uint32_t>(route.parentSlot*60u);
        wrong.Write32(parent+0u,wrong.Read32(
            image.staticPropArrayTokens[route.parentTableOrdinal]+60u));
        graph::Walk untouched=report;
        assert(!graph::TryWalk(wrong,roots,staticTables,genericTables,
                               special,untouched,&image.originalStaticNames));
        assert(untouched.registrationOrder==baseline);
    }
    assert(graph::TryWalk(image.arena,roots,staticTables,genericTables,
                          special,report,&image.originalStaticNames));
    assert(report.registrationOrder==baseline &&
           !graph::CanPublishRetailNetworking() &&
           !image.CanExposeToRetailEngine());
    std::puts("PASS Phase1794: original 351B generic builder table +0x0C names match all 14 original outer properties, 691 array descriptors, 211+14+2=227 table names with strict 1110-name walk, 43 corruptions refused; retail OFF");
}
