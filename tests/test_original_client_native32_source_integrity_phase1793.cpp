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
#include <fstream>
#include <utility>
#include <vector>

// Phase1793: the complete opt-in host native32 traversal must validate
// all 211 original static tables + all 14 original generated type5 arrays,
// not merely count/type bounds. No 2006 PE32 engine/network is executed.
namespace classes=sin_compat::original_client_class_catalog;
namespace native=sin_compat::original_client_native32_recvtable_image;
namespace graph=sin_compat::original_client_overlay_native32_image_phase1790;
namespace src=sin_compat::original_client_native32_recvtable_manifest;

int main(int argc,char** argv) {
    assert(argc==3);
    std::ifstream input(argv[1]);
    assert(input.good());
    classes::Catalog source;
    assert(source.Load(input)&&source.Size()==191u);
    auto image=native::Image::Build(source);
    std::ifstream originalProps(argv[2]);
    assert(originalProps.good());
    image.AttachStaticSourceNames(originalProps);
    assert(image.StaticSourceNamesAttached() &&
           image.originalStaticNames.size()==1110u);
    const auto old=image.WalkFromClientClassRoots();
    assert(old.visitedTables==224u&&old.visitedProperties==1796u &&
           old.blockedUnimplementedNativeType5==1u);
    const auto parent=image.unresolvedOverlayDescriptorToken;
    const auto originalLayer=image.staticTableTokens[196u];
    graph::Tokens special{};
    assert(graph::TryAttach(image.arena,parent,originalLayer,special));
    std::vector<std::uint32_t> staticTables(
        image.staticTableTokens.begin(),image.staticTableTokens.end());
    std::vector<std::uint32_t> genericTables(
        image.dynamicTableTokens.begin(),image.dynamicTableTokens.end());
    std::vector<std::uint32_t> roots(
        staticTables.begin(),staticTables.begin()+191u);
    graph::Walk result{};
    assert(graph::TryValidateAllSourceTables(
        image.arena,roots,staticTables,genericTables,special,&image.originalStaticNames));
    assert(graph::TryWalk(image.arena,roots,staticTables,genericTables,
                          special,result,&image.originalStaticNames));
    assert(result.tables==227u && result.properties==1818u &&
           result.nestedType5==223u);
    const auto baseline=result.registrationOrder;
    assert(baseline.size()==227u);

    // Every failed attempt must leave an existing traversal result
    // untouched, including registration order and source shape counts.
    const auto rejects=[&](const native::Arena& modified) {
        graph::Walk sentinel=result;
        assert(!graph::TryValidateAllSourceTables(
            modified,roots,staticTables,genericTables,special,&image.originalStaticNames) ||
            !graph::TryAudit(modified,special));
        assert(!graph::TryWalk(modified,roots,staticTables,genericTables,
                               special,sentinel,&image.originalStaticNames));
        assert(sentinel.tables==227u && sentinel.properties==1818u &&
               sentinel.nestedType5==223u &&
               sentinel.registrationOrder==baseline);
    };
    {
        auto wrong=image.arena;
        const auto first=staticTables[0u];
        const auto other=staticTables[1u];
        // Wrong-but-valid original native table network name.
        wrong.Write32(first+12u,wrong.Read32(other+12u));
        rejects(wrong);
    }
    {
        auto wrong=image.arena;
        const auto originalProp=wrong.Read32(staticTables[0u]+0u);
        const auto otherProps=wrong.Read32(staticTables[9u]+0u);
        const auto otherOwnedName=wrong.Read32(otherProps+60u);
        assert(wrong.ReadString(wrong.Read32(originalProp))=="baseclass" &&
               wrong.ReadString(otherOwnedName)=="m_vecTargetPos");
        // Both pointer tokens are genuine owned original source names,
        // but the first static property must not become m_vecTargetPos.
        wrong.Write32(originalProp,otherOwnedName);
        rejects(wrong);
    }
    {
        auto wrong=image.arena;
        const auto staticType5=wrong.Read32(staticTables[0u]+0u);
        assert(wrong.Read32(staticType5+4u)==5u);
        // Legal native type 0, but not the original 2006 type.
        wrong.Write32(staticType5+4u,0u);
        rejects(wrong);
    }
    {
        auto wrong=image.arena;
        const auto nested=wrong.Read32(staticTables[0u]+0u);
        assert(wrong.Read32(nested+40u)==staticTables[57u]);
        wrong.Write32(nested+40u,staticTables[58u]); // owned but wrong
        rejects(wrong);
    }
    {
        auto wrong=image.arena;
        wrong.Write32(staticTables[0u]+4u,
                      static_cast<std::uint32_t>(src::kCounts[0u]+1u));
        rejects(wrong);
    }
    {
        auto wrong=image.arena;
        const auto first=wrong.Read32(staticTables[0u]+0u);
        // Original member offset +44 must match 1,082 source immediates.
        assert(wrong.Read32(first+44u)==0u);
        wrong.Write32(first+44u,4u);
        rejects(wrong);
    }
    {
        auto wrong=image.arena;
        const auto props=wrong.Read32(staticTables[40u]+0u);
        const auto sourceProp=props+2u*60u;
        assert(wrong.Read32(sourceProp+4u)==3u &&
               wrong.Read32(sourceProp+12u)==32u);
        wrong.Write32(sourceProp+12u,31u);
        rejects(wrong);
    }
    {
        auto wrong=image.arena;
        const auto props=wrong.Read32(staticTables[181u]+0u);
        const auto type4=props+2u*60u;
        assert(wrong.Read32(type4+4u)==4u &&
               wrong.Read32(type4+52u)==3u);
        wrong.Write32(type4+52u,4u);
        rejects(wrong);
    }
    {
        auto wrong=image.arena;
        // Generic source arrays 0 and 1 are BOTH 33 x type0, stride4,
        // with legitimate 000..032 names. Their source allocations
        // must still have distinct owned 60B descriptor arrays.
        const auto sameBacking=wrong.Read32(genericTables[1u]+0u);
        wrong.Write32(genericTables[0u]+0u,sameBacking);
        rejects(wrong);
    }
    {
        auto wrong=image.arena;
        const auto firstGenerated=wrong.Read32(genericTables[0u]+0u);
        assert(wrong.Read32(firstGenerated+4u)==0u);
        wrong.Write32(firstGenerated+4u,1u); // valid type, wrong source
        rejects(wrong);
    }
    {
        auto wrong=image.arena;
        const auto firstGenerated=wrong.Read32(genericTables[0u]+0u);
        wrong.Write32(firstGenerated+44u,4u); // source first index must 0
        rejects(wrong);
    }
    {
        auto wrong=image.arena;
        const auto firstGenerated=wrong.Read32(genericTables[0u]+0u);
        // Both actual original digit strings are valid arena tokens,
        // but the first generated source index MUST be name 000.
        wrong.Write32(firstGenerated+0u,
                      wrong.Read32(firstGenerated+60u));
        rejects(wrong);
    }
    {
        auto wrong=image.arena;
        wrong.Write32(genericTables[0u]+4u,32u);
        rejects(wrong);
    }
    {
        auto wrong=image.arena;
        wrong.Write32(parent+40u,genericTables[0u]);
        rejects(wrong);
    }
    {
        auto changedRoots=roots;
        std::swap(changedRoots[0u],changedRoots[1u]);
        assert(!graph::TryValidateAllSourceTables(
            image.arena,changedRoots,staticTables,genericTables,special,&image.originalStaticNames));
        graph::Walk sentinel=result;
        assert(!graph::TryWalk(image.arena,changedRoots,staticTables,
                               genericTables,special,sentinel,&image.originalStaticNames));
        assert(sentinel.registrationOrder==baseline);
    }
    {
        auto changedGeneric=genericTables;
        std::swap(changedGeneric[0u],changedGeneric[1u]);
        assert(!graph::TryValidateAllSourceTables(
            image.arena,roots,staticTables,changedGeneric,special,&image.originalStaticNames));
        graph::Walk sentinel=result;
        assert(!graph::TryWalk(image.arena,roots,staticTables,
                               changedGeneric,special,sentinel,&image.originalStaticNames));
        assert(sentinel.registrationOrder==baseline);
    }
    {
        auto changedStatic=staticTables;
        changedStatic[0u]=staticTables[1u];
        assert(!graph::TryValidateAllSourceTables(
            image.arena,roots,changedStatic,genericTables,special,&image.originalStaticNames));
        graph::Walk sentinel=result;
        assert(!graph::TryWalk(image.arena,roots,changedStatic,
                               genericTables,special,sentinel,&image.originalStaticNames));
        assert(sentinel.registrationOrder==baseline);
    }
    // Validate the same result still passes after independent
    // corrupted copies. No successful traversal should mutate arena
    // or install callback or live source engine pointer.
    assert(graph::TryWalk(image.arena,roots,staticTables,genericTables,
                          special,result,&image.originalStaticNames));
    assert(result.registrationOrder==baseline);
    assert(!graph::CanPublishRetailNetworking() &&
           !special.CanPublishRetailNetworking() &&
           !image.CanExposeToRetailEngine());
    std::puts("PASS Phase1793 strict original-source 191 roots, all 211 names/types/207 nested destinations, 14 generated array shapes and full 227/1818/223 actual native32 graph; 17 negative cases; retail OFF");
}
