#include "sin_compat/original_client_class_catalog.hpp"
#include "sin_compat/original_client_native32_recvtable_image.hpp"
#include "sin_compat/original_client_overlay_native32_image_phase1790.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <fstream>
#include <string>
#include <unordered_set>
#include <vector>

// Phase1795 source original PE32 .data 0x242FB110: exactly 256
// shared static 4-byte names 000..255. 691 generic generated and
// 15 specialized overlay RecvProps reuse those SAME pointer values,
// not 706 independently allocated string buffers.
namespace classes=sin_compat::original_client_class_catalog;
namespace native=sin_compat::original_client_native32_recvtable_image;
namespace graph=sin_compat::original_client_overlay_native32_image_phase1790;
namespace schema=sin_compat::original_client_native32_recvtable_manifest;

static std::string NumberName(std::uint32_t value) {
    return std::string{
        static_cast<char>('0'+value/100u),
        static_cast<char>('0'+(value/10u)%10u),
        static_cast<char>('0'+value%10u)
    };
}
int main(int argc,char** argv) {
    assert(argc==3);
    std::ifstream file(argv[1]);
    assert(file.good());
    classes::Catalog source;
    assert(source.Load(file) && source.Size()==191u);
    auto image=native::Image::Build(source);
    assert(image.numericIndexNamePointerTable>=native::kArenaBaseVA &&
           image.numericIndexNamePointerTable<0x24300000u);
    assert(image.WalkFromClientClassRoots().visitedTables==224u);
    std::ifstream originalProps(argv[2]);
    assert(originalProps.good());
    image.AttachStaticSourceNames(originalProps);
    assert(image.StaticSourceNamesAttached());

    // Original PE32 .data 1024B pointer table; owned-host counterpart
    // stores 256 unique 32-bit tokens to 256 four-byte NUL strings.
    std::unordered_set<std::uint32_t> uniqueNumericNames;
    for(std::uint32_t i=0u;i<256u;++i) {
        const auto token=image.arena.Read32(
            image.numericIndexNamePointerTable+i*4u);
        assert(token==image.numericIndexNameTokens[i] &&
               token>=native::kArenaBaseVA &&
               token<0x24300000u &&
               image.arena.ReadString(token)==NumberName(i));
        assert(uniqueNumericNames.insert(token).second);
    }
    assert(uniqueNumericNames.size()==256u);
    std::array<std::size_t,256u> aliases{};
    std::size_t generic=0u;
    for(std::size_t table=0u;table<image.dynamicTableTokens.size();++table) {
        const auto array=image.arena.Read32(
            image.dynamicTableTokens[table]+0u);
        const auto count=image.arena.Read32(
            image.dynamicTableTokens[table]+4u);
        assert(count>0u&&count<=256u);
        for(std::uint32_t i=0u;i<count;++i) {
            const auto prop=array+i*60u;
            assert(image.arena.Read32(prop+0u)==
                   image.numericIndexNameTokens[i]);
            ++aliases[i];
            ++generic;
        }
    }
    assert(generic==691u && aliases[0u]==14u &&
           aliases[255u]==1u);

    // The original incomplete 224-table Phase1700 walker must refuse
    // a byte-identical privately cloned digit name too. Both spelling
    // and identity within the 256-token static name table matter.
    {
        auto wrong=image;
        const auto fake=wrong.arena.StoreString("000");
        wrong.arena.Write32(wrong.dynamicPropArrayTokens[0u],fake);
        assert(wrong.arena.ReadString(
            wrong.arena.Read32(wrong.dynamicPropArrayTokens[0u]))=="000");
        bool rejected=false;
        try {(void)wrong.WalkFromClientClassRoots();}
        catch(const std::exception&) {rejected=true;}
        assert(rejected);
    }
    // In the original 621B specialized source builder, numeric names
    // start from 000 for descriptor index 1 and continue through 014,
    // reusing the original SAME .data 256-entry pointer table.
    graph::Tokens special{};
    const auto sourceOverlay=image.unresolvedOverlayDescriptorToken;
    const auto sourceLayer=image.staticTableTokens[196u];
    assert(graph::TryAttach(image.arena,sourceOverlay,sourceLayer,
                            special,image.numericIndexNamePointerTable));
    assert(special.numericIndexNamePointerTable==
           image.numericIndexNamePointerTable &&
           graph::TryAudit(image.arena,special));
    for(std::uint32_t i=0u;i<15u;++i) {
        const auto p=special.generatedProps+(i+1u)*60u;
        assert(image.arena.Read32(p+0u)==image.numericIndexNameTokens[i]);
        ++aliases[i];
    }
    std::size_t all=0u;
    for(const auto count:aliases)all+=count;
    assert(all==706u && aliases[0u]==15u &&
           aliases[14u]==14u && aliases[255u]==1u);

    const std::vector<std::uint32_t> staticTables(
        image.staticTableTokens.begin(),image.staticTableTokens.end());
    const std::vector<std::uint32_t> genericTables(
        image.dynamicTableTokens.begin(),image.dynamicTableTokens.end());
    const std::vector<std::uint32_t> roots(
        staticTables.begin(),staticTables.begin()+191u);
    graph::Walk report{};
    assert(graph::TryWalk(image.arena,roots,staticTables,genericTables,special,
                          report,&image.originalStaticNames));
    assert(report.tables==227u && report.properties==1818u &&
           report.nestedType5==223u);
    const auto baseline=report.registrationOrder;

    // Corrupt the shared pool itself with another valid original
    // name token. Every alias would now read the wrong canonical name;
    // both source helper and 227-table recursion MUST fail closed.
    {
        auto wrong=image.arena;
        wrong.Write32(image.numericIndexNamePointerTable+0u,
                      image.numericIndexNameTokens[1u]);
        assert(!graph::TryAudit(wrong,special));
        graph::Walk unchanged=report;
        assert(!graph::TryWalk(wrong,roots,staticTables,genericTables,
                               special,unchanged,&image.originalStaticNames));
        assert(unchanged.registrationOrder==baseline);
    }
    // A fake host duplicate string "000" is NOT source-equivalent:
    // original generic name pointer must alias the shared static pool.
    {
        auto wrong=image.arena;
        const auto fake=wrong.StoreString("000");
        const auto firstArray=wrong.Read32(genericTables[0u]+0u);
        wrong.Write32(firstArray+0u,fake);
        assert(wrong.ReadString(wrong.Read32(firstArray+0u))=="000");
        graph::Walk unchanged=report;
        assert(!graph::TryWalk(wrong,roots,staticTables,genericTables,
                               special,unchanged,&image.originalStaticNames));
        assert(unchanged.registrationOrder==baseline);
    }
    // Same byte-equal but non-aliasing replacement for one overlay
    // numbered property must fail even though its text remains "000".
    {
        auto wrong=image.arena;
        const auto fake=wrong.StoreString("000");
        const auto slot=special.generatedProps+60u;
        wrong.Write32(slot+0u,fake);
        assert(wrong.ReadString(wrong.Read32(slot))=="000");
        assert(!graph::TryAudit(wrong,special));
        graph::Walk unchanged=report;
        assert(!graph::TryWalk(wrong,roots,staticTables,genericTables,
                               special,unchanged,&image.originalStaticNames));
        assert(unchanged.registrationOrder==baseline);
    }
    // Source pool must be complete and valid *before* transactionally
    // attaching the original overlay graph: malformed last source
    // table entry cannot allocate a partial replacement or change out.
    {
        auto wrong=image;
        const auto oldBytes=wrong.arena.Size();
        wrong.arena.Write32(wrong.numericIndexNamePointerTable+255u*4u,
                            wrong.numericIndexNameTokens[254u]);
        graph::Tokens sentinel{};
        sentinel.outerTable=0xABC12340u;
        const auto oldSpecialParent=wrong.arena.Read32(sourceOverlay+40u);
        // Existing image is already attached; use a fresh incomplete
        // image for the transaction gate below instead of failing
        // only the duplicate-attachment condition.
        assert(oldSpecialParent==special.outerTable);
        auto incomplete=native::Image::Build(source);
        incomplete.arena.Write32(
            incomplete.numericIndexNamePointerTable+255u*4u,
            incomplete.numericIndexNameTokens[254u]);
        const auto previousSize=incomplete.arena.Size();
        assert(!graph::TryAttach(incomplete.arena,
               incomplete.unresolvedOverlayDescriptorToken,
               incomplete.staticTableTokens[196u],sentinel,
               incomplete.numericIndexNamePointerTable));
        assert(sentinel.outerTable==0xABC12340u &&
               incomplete.arena.Size()==previousSize &&
               incomplete.arena.Read32(
                   incomplete.unresolvedOverlayDescriptorToken+40u)==0u &&
               wrong.arena.Size()==oldBytes);
    }
    assert(graph::TryWalk(image.arena,roots,staticTables,genericTables,special,
                          report,&image.originalStaticNames));
    assert(report.registrationOrder==baseline &&
           !graph::CanPublishRetailNetworking() &&
           !image.CanExposeToRetailEngine());
    std::puts("PASS Phase1795 original 256 shared numeric name pointers and 706 aliases (691 generic+15 overlay), byte-identical fake name rejection, source 227/1818/223 owned graph; retail OFF");
}
