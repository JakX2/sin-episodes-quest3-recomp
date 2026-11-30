#pragma once
/*
 * Phase1853: bounded read-only second-hop SOURCE network header survey.
 *
 * The Phase1852 owner Windows game trace (PID 4816) found 4 client
 * and 4 server external raw nested-table pointer occurrences in
 * privately copied 696/681 first-level child properties, and 2
 * server external array descriptor raw pointer occurrences.
 *
 * These are NOT necessarily distinct targets, active serialization
 * paths or functions. Phase1853 reads only the external 20B Source
 * RecvTable/SendTable headers or 60B/76B array descriptor candidates
 * with the same production VirtualQuery-guarded read callback as
 * Phase1850. Names are bounded to 64 bytes; no child property array
 * is traversed, no original callback is invoked, no raw address or
 * source byte/name is returned/logged, and no engine table is altered.
 */
#include "aux_child_pointer_census_phase1852.hpp"
#include <cstddef>
#include <cstdint>

namespace sin_phase1853 {
namespace child=sin_phase1852;
namespace first=sin_phase1851;
namespace prop=sin_phase1846;
namespace survey=sin_phase1850;
inline constexpr std::size_t kMaxUnique=survey::kMaxUniqueExternal;

struct Section final {
    std::uint32_t scanned;
    std::uint32_t tableEdges;
    std::uint32_t tableUnique;
    std::uint32_t tableRepeated;
    std::uint32_t tableValid;
    std::uint32_t tableRejected;
    std::uint32_t tableDeclaredProps;
    std::uint32_t tableMaxProps;
    std::uint32_t arrayEdges;
    std::uint32_t arrayUnique;
    std::uint32_t arrayRepeated;
    std::uint32_t arrayValid;
    std::uint32_t arrayRejected;
    std::uint32_t type5TableEdges;
    std::uint32_t type4ArrayEdges;
};
struct Report final {
    Section children;
    Section candidateDescriptors;
    bool ready;
};

template<bool Server,typename RootImage,typename AuxImage>
inline bool Survey(
    const RootImage& roots,std::uint32_t rootBase,
    const AuxImage& image,std::uint32_t imageBase,
    sin_phase1839::ReadFn read,void* context,
    Report& result) noexcept {
    result=Report{};
    if(read==nullptr)return false;
    if constexpr(Server) {
        if(!prop::ValidateServer(roots,rootBase) ||
           !first::ValidateServer(image,imageBase))return false;
    } else {
        if(!prop::ValidateClient(roots,rootBase) ||
           !first::ValidateClient(image,imageBase))return false;
    }
    /* PRIVATE, bounded dedup address sets. Never emit addresses or
     * store them in the count-only Report.
     */
    std::uint32_t seenChildTables[kMaxUnique]{};
    std::uint32_t seenChildArrays[kMaxUnique]{};
    std::uint32_t seenCandidateTables[kMaxUnique]{};
    std::uint32_t seenCandidateArrays[kMaxUnique]{};
    std::size_t nct=0u,nca=0u,ndt=0u,nda=0u;
    const auto inspect=[&](
       const std::uint8_t* bytes,std::size_t size,Section& output,
       std::uint32_t (&seenTables)[kMaxUnique],
       std::uint32_t (&seenArrays)[kMaxUnique],
       std::size_t& nt,std::size_t& na)->bool {
        const auto readWord=[&](std::size_t offset)->std::uint32_t {
            if(offset+sizeof(std::uint32_t)>size)return 0u;
            std::uint32_t v=0u;
            std::memcpy(&v,bytes+offset,sizeof(v));
            return v;
        };
        const auto type=readWord(Server?
            sin_phase1848_abi::kTypeOffset:
            offsetof(sin_phase1849::RecvProp32,type));
        if(type>(Server?7u:5u))return false;
        const auto table=readWord(Server?
            offsetof(sin_phase1848_abi::SendProp32,dataTable):
            offsetof(sin_phase1849::RecvProp32,dataTable));
        const auto array=readWord(
            offsetof(sin_phase1849::RecvProp32,arrayProp));
        ++output.scanned;
        if(table!=0u &&
           child::ClassifyTable(
              table,roots.sourceRootTable,image)==
                  child::TableTarget::External) {
            ++output.tableEdges;
            if(type==5u)++output.type5TableEdges;
            bool exists=false;
            for(std::size_t j=0u;j<nt;++j)
                if(seenTables[j]==table)exists=true;
            if(exists)++output.tableRepeated;
            else {
                if(nt>=kMaxUnique)return false;
                seenTables[nt++]=table;
                ++output.tableUnique;
                std::uint32_t declared=0u;
                if(survey::ReadAuxTable<Server>(
                   read,context,table,declared)) {
                    ++output.tableValid;
                    output.tableDeclaredProps+=declared;
                    if(declared>output.tableMaxProps)
                        output.tableMaxProps=declared;
                } else ++output.tableRejected;
            }
        }
        if(array!=0u &&
           child::ClassifyArray(
              array,roots.sourceRootProps,roots.first,image)==
                  child::ArrayTarget::External) {
            ++output.arrayEdges;
            if(type==4u)++output.type4ArrayEdges;
            bool exists=false;
            for(std::size_t j=0u;j<na;++j)
                if(seenArrays[j]==array)exists=true;
            if(exists)++output.arrayRepeated;
            else {
                if(na>=kMaxUnique)return false;
                seenArrays[na++]=array;
                ++output.arrayUnique;
                if(survey::ReadAuxArrayProp<Server>(
                   read,context,array))++output.arrayValid;
                else ++output.arrayRejected;
            }
        }
        return true;
    };
    for(std::size_t i=0u;i<image.childCount;++i)
        if(!inspect(image.children[i],sizeof(image.children[i]),
                    result.children,seenChildTables,seenChildArrays,
                    nct,nca))return false;
    for(std::size_t i=0u;i<image.arrayCount;++i)
        if(!inspect(image.arrays[i],sizeof(image.arrays[i]),
                    result.candidateDescriptors,
                    seenCandidateTables,seenCandidateArrays,
                    ndt,nda))return false;
    const auto consistent=[](const Section& s)->bool {
        return s.tableUnique==s.tableValid+s.tableRejected &&
            s.tableEdges==s.tableUnique+s.tableRepeated &&
            s.arrayUnique==s.arrayValid+s.arrayRejected &&
            s.arrayEdges==s.arrayUnique+s.arrayRepeated;
    };
    if(result.children.scanned!=image.childCount ||
       result.candidateDescriptors.scanned!=image.arrayCount ||
       !consistent(result.children) ||
       !consistent(result.candidateDescriptors))
        return false;
    result.ready=true;
    return true;
}
inline bool SurveyClient(
    const prop::ClientPropImage& roots,std::uint32_t rootBase,
    const first::ClientImage& image,std::uint32_t imageBase,
    sin_phase1839::ReadFn read,void* ctx,Report& out) noexcept {
    return Survey<false>(
        roots,rootBase,image,imageBase,read,ctx,out);
}
inline bool SurveyServer(
    const prop::ServerPropImage& roots,std::uint32_t rootBase,
    const first::ServerImage& image,std::uint32_t imageBase,
    sin_phase1839::ReadFn read,void* ctx,Report& out) noexcept {
    return Survey<true>(
        roots,rootBase,image,imageBase,read,ctx,out);
}
} // namespace sin_phase1853
