#include "sin_compat/original_client_class_catalog.hpp"
#include "sin_compat/original_client_native32_recvtable_image.hpp"
#include "sin_compat/original_client_static_table_names_phase1791.hpp"
#include "sin_compat/original_client_overlay_native32_image_phase1790.hpp"
#include "sin_compat/original_engine_client_class_ids_phase1781.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

namespace classes=sin_compat::original_client_class_catalog;
namespace native=sin_compat::original_client_native32_recvtable_image;
namespace names=sin_compat::original_client_static_table_names_phase1791;
namespace overlay=sin_compat::original_client_overlay_native32_image_phase1790;
namespace classids=sin_compat::original_engine_client_class_ids_phase1781;

static std::uint32_t Hex32(const std::string& value) {
    assert(value.size()==8u);
    std::uint32_t result=0u;
    for(const char c:value) {
        result<<=4u;
        if(c>='0'&&c<='9')result|=static_cast<std::uint32_t>(c-'0');
        else if(c>='a'&&c<='f')result|=static_cast<std::uint32_t>(c-'a'+10);
        else assert(false);
    }
    return result;
}
int main(int argc,char** argv) {
    assert(argc==3);
    std::ifstream manifest(argv[2]);
    assert(manifest.good());
    std::string line;
    assert(std::getline(manifest,line));
    if(!line.empty() && line.back()=='\r')line.pop_back();
    assert(line=="table_ordinal,original_recvtable_va,original_recvtable_name,"
                 "source_property_count,original_props_va");
    std::size_t n=0u,declared=0u;
    while(std::getline(manifest,line)) {
        if(!line.empty() && line.back()=='\r')line.pop_back();
        if(line.empty())continue;
        std::vector<std::string> cols;
        std::size_t start=0u;
        while(true) {
            const auto delim=line.find(',',start);
            cols.push_back(line.substr(start,delim==std::string::npos?
                                       std::string::npos:delim-start));
            if(delim==std::string::npos)break;
            start=delim+1u;
        }
        assert(cols.size()==5u && n<211u && cols[0]==std::to_string(n));
        const auto& original=names::kOriginalTables[n];
        assert(Hex32(cols[1])==original.originalTableVA &&
               cols[2]==original.name &&
               static_cast<std::uint32_t>(std::stoul(cols[3]))==
                   original.propertyCount &&
               Hex32(cols[4])==original.originalPropArrayVA);
        declared+=original.propertyCount;
        ++n;
    }
    assert(n==211u && declared==1110u && names::SourceIdentityValid());
    static_assert(names::NameOrderFingerprint()==0x1c3e4831cbe19d5dull);
    std::unordered_set<std::string> uniqueOriginalNames;
    std::unordered_set<std::uint32_t> uniqueOriginalTables;
    for(const auto& record:names::kOriginalTables) {
        assert(uniqueOriginalNames.insert(std::string(record.name)).second);
        assert(uniqueOriginalTables.insert(record.originalTableVA).second);
    }
    assert(uniqueOriginalNames.size()==211u &&
           uniqueOriginalTables.size()==211u);

    std::ifstream classFile(argv[1]);
    assert(classFile.good());
    classes::Catalog catalog;
    assert(catalog.Load(classFile) && catalog.Size()==191u);
    auto image=native::Image::Build(catalog);
    std::size_t assigned=0u;
    for(const auto* cls=catalog.Head();cls;cls=cls->next,++assigned) {
        assert(assigned<191u &&
               cls->originalRecvTableVA==names::kOriginalTables[assigned].originalTableVA);
    }
    assert(assigned==191u);
    for(std::size_t i=0u;i<211u;++i) {
        const auto token=image.staticTableTokens[i];
        const auto sourceName=image.arena.Read32(token+12u);
        assert(sourceName!=0u);
        assert(image.arena.ReadString(sourceName)==
                   names::kOriginalTables[i].name);
        assert(image.arena.Read32(token+4u)==
                   names::kOriginalTables[i].propertyCount);
    }
    const auto old=image.WalkFromClientClassRoots();
    assert(old.visitedTables==224u && old.visitedProperties==1796u &&
           old.traversedNativeType5==207u &&
           old.blockedUnimplementedNativeType5==1u);
    // Source 2006 class-ID matching reads RecvTable +0x0C; it must
    // now obtain an original genuine network name, not a null token.
    std::string worldName,keypadName;
    std::size_t i=0u;
    for(const auto* cls=catalog.Head();cls;cls=cls->next,++i) {
        const auto name=image.arena.ReadString(
            image.arena.Read32(image.staticTableTokens[i]+12u));
        if(cls->networkName=="CWorld")worldName=name;
        if(cls->networkName=="CKeypad")keypadName=name;
    }
    assert(worldName=="DT_World" && keypadName=="DTKeypad");
    assert(classids::EqualAsciiFolded(worldName,"DT_WORLD"));
    // A forged yet valid arena token pointing to another genuine
    // table's network name MUST NOT pass original source-name auditing.
    {
        auto wrong=image;
        wrong.arena.Write32(wrong.staticTableTokens[0]+12u,
                            wrong.arena.Read32(wrong.staticTableTokens[1]+12u));
        bool rejected=false;
        try {(void)wrong.WalkFromClientClassRoots();}
        catch(const std::logic_error&) {rejected=true;}
        assert(rejected);
    }
    {
        auto wrong=image;
        wrong.arena.Write32(wrong.staticTableTokens[0]+12u,0u);
        bool rejected=false;
        try {(void)wrong.WalkFromClientClassRoots();}
        catch(const std::exception&) {rejected=true;}
        assert(rejected);
    }
    // The original Phase1700 special type5 edge remains default NULL.
    const auto parent=image.unresolvedOverlayDescriptorToken;
    assert(image.arena.Read32(parent+40u)==0u);
    overlay::Tokens special{};
    assert(overlay::TryAttach(image.arena,parent,
                              image.staticTableTokens[196u],special));
    overlay::Walk completed{};
    std::vector<std::uint32_t> staticTokens(
        image.staticTableTokens.begin(),image.staticTableTokens.end());
    std::vector<std::uint32_t> genericTokens(
        image.dynamicTableTokens.begin(),image.dynamicTableTokens.end());
    std::vector<std::uint32_t> classRoots(
        image.staticTableTokens.begin(),image.staticTableTokens.begin()+191u);
    assert(overlay::TryWalk(image.arena,classRoots,staticTokens,genericTokens,
                            special,completed));
    assert(completed.tables==227u && completed.properties==1818u &&
           completed.nestedType5==223u);
    assert(!image.CanExposeToRetailEngine() &&
           !names::CanPublishRetailNetworking() &&
           !overlay::CanPublishRetailNetworking());
    std::puts("PASS Phase1791: 211 original static native32 +0x0C table names, 191 source class root matches, 1110 original props, DTKeypad and DT_World, malformed name refusals, default 224 and opt-in 227 table traversal; retail OFF");
}
