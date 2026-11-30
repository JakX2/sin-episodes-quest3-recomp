#pragma once
/*
 * Phase1852: PRIVATE, READ-ONLY, NO-DEREFERENCE classification of
 * raw array/DataTable pointer fields inside the Phase1851 auxiliary
 * child property images and server array-descriptor candidates.
 *
 * Owner-verified Phase1851 (SiN Windows pid 18784) privately copied
 * 696 client RecvProps and 681 server SendProps from 29/28 distinct
 * auxiliary Send/RecvTables, plus 11 server array descriptors.
 *
 * Source-era ABI RecvProp60: array+24, varProxy+32,
 * dtProxy+36, nested RecvTable+40, arrayLenProxy+28.
 * SendProp76: vptr+0, matchingRecv+4, type+8, array+24,
 * arrayLenProxy+28, varProxy+56, dtProxy+60, SendTable+64.
 *
 * This code does not dereference any original pointer or invoke
 * any callback. It only compares original addresses against
 * source-root, source-auxiliary and captured candidate addresses
 * retained PRIVATELY in verified snapshots. All output is bounded
 * numerical counts; zero source bytes/addresses/names leave memory.
 * A raw pointer match does NOT establish an active network edge.
 */
#include "owned_aux_network_props_phase1851.hpp"
#include <cstddef>
#include <cstdint>

namespace sin_phase1852 {
namespace root=sin_phase1846;
namespace aux=sin_phase1851;
namespace dep=sin_phase1849;

enum class TableTarget : std::uint8_t {
    Null=0u,
    KnownRoot=1u,
    KnownAuxiliary=2u,
    External=3u,
    Ambiguous=4u,
};
enum class ArrayTarget : std::uint8_t {
    Null=0u,
    KnownRootProp=1u,
    KnownAuxiliaryProp=2u,
    KnownArrayDescriptor=3u,
    External=4u,
    Ambiguous=5u,
};
struct Section final {
    std::uint32_t scanned;
    std::uint32_t types[8];
    std::uint32_t tableTargets[5];
    std::uint32_t arrayTargets[6];
    std::uint32_t rawType5TableWords;
    std::uint32_t rawType4ArrayWords;
    std::uint32_t borrowedProxyWords;
    std::uint32_t borrowedArrayLengthWords;
    std::uint32_t borrowedVptrWords;
    std::uint32_t borrowedMatchingRecvWords;
};
struct Census final {
    Section children;
    Section arrayCandidates;
    bool ready;
};

template<std::size_t Roots,std::size_t Bytes>
inline TableTarget ClassifyTable(
    std::uint32_t ptr,
    const std::uint32_t (&rootTables)[Roots],
    const aux::Image<Bytes>& image) noexcept {
    if(ptr==0u)return TableTarget::Null;
    std::size_t matchingRoots=0u,matchingAux=0u;
    for(std::size_t i=0u;i<Roots;++i)
        if(ptr==rootTables[i])++matchingRoots;
    for(std::size_t i=0u;i<image.tables;++i)
        if(ptr==image.sourceAuxTables[i])++matchingAux;
    const auto total=matchingRoots+matchingAux;
    if(total>1u)return TableTarget::Ambiguous;
    if(matchingRoots==1u)return TableTarget::KnownRoot;
    if(matchingAux==1u)return TableTarget::KnownAuxiliary;
    return TableTarget::External;
}
template<std::size_t Roots,std::size_t Bytes>
inline ArrayTarget ClassifyArray(
    std::uint32_t ptr,
    const std::uint32_t (&rootBases)[Roots],
    const std::uint16_t (&rootFirst)[Roots+1u],
    const aux::Image<Bytes>& image) noexcept {
    if(ptr==0u)return ArrayTarget::Null;
    constexpr auto stride=static_cast<std::uint32_t>(Bytes);
    std::size_t rootMatches=0u,auxMatches=0u,candidateMatches=0u;
    for(std::size_t i=0u;i<Roots;++i) {
        const auto count=static_cast<std::uint32_t>(
            rootFirst[i+1u]-rootFirst[i]);
        if(count==0u || !sin_phase1850::GoodPointer(rootBases[i]) ||
           ptr<rootBases[i])continue;
        const auto delta=ptr-rootBases[i];
        if(delta%stride==0u && delta/stride<count)++rootMatches;
    }
    for(std::size_t i=0u;i<image.tables;++i) {
        const auto count=static_cast<std::uint32_t>(
            image.first[i+1u]-image.first[i]);
        const auto base=image.sourceAuxProps[i];
        if(count==0u || !sin_phase1850::GoodPointer(base) ||
           ptr<base)continue;
        const auto delta=ptr-base;
        if(delta%stride==0u && delta/stride<count)++auxMatches;
    }
    for(std::size_t i=0u;i<image.arrayCount;++i)
        if(ptr==image.sourceAuxArrays[i])++candidateMatches;
    const auto matches=rootMatches+auxMatches+candidateMatches;
    if(matches>1u)return ArrayTarget::Ambiguous;
    if(rootMatches==1u)return ArrayTarget::KnownRootProp;
    if(auxMatches==1u)return ArrayTarget::KnownAuxiliaryProp;
    if(candidateMatches==1u)return ArrayTarget::KnownArrayDescriptor;
    return ArrayTarget::External;
}
template<bool IsServer,std::size_t N,std::size_t Roots>
inline bool Observe(
    const std::uint8_t (&rec)[N],
    const std::uint32_t (&rootTables)[Roots],
    const std::uint32_t (&rootProps)[Roots],
    const std::uint16_t (&rootFirst)[Roots+1u],
    const aux::Image<N>& image,Section& target) noexcept {
    const auto type=root::ReadWord(
        rec,IsServer?sin_phase1848_abi::kTypeOffset:
                     offsetof(dep::RecvProp32,type));
    if(type>(IsServer?7u:5u))return false;
    ++target.scanned;
    ++target.types[type];
    const auto nestedTable=root::ReadWord(
        rec,IsServer?
         offsetof(sin_phase1848_abi::SendProp32,dataTable):
         offsetof(dep::RecvProp32,dataTable));
    const auto arrayProp=root::ReadWord(
        rec,offsetof(dep::RecvProp32,arrayProp));
    const auto tableClass=ClassifyTable(
        nestedTable,rootTables,image);
    const auto arrayClass=ClassifyArray(
        arrayProp,rootProps,rootFirst,image);
    ++target.tableTargets[static_cast<std::size_t>(tableClass)];
    ++target.arrayTargets[static_cast<std::size_t>(arrayClass)];
    if(type==5u && nestedTable!=0u)++target.rawType5TableWords;
    if(type==4u && arrayProp!=0u)++target.rawType4ArrayWords;
    const auto valueProxy=root::ReadWord(
        rec,IsServer?
         offsetof(sin_phase1848_abi::SendProp32,valueProxy):
         offsetof(dep::RecvProp32,valueProxy));
    const auto dtProxy=root::ReadWord(
        rec,IsServer?
         offsetof(sin_phase1848_abi::SendProp32,dataTableProxy):
         offsetof(dep::RecvProp32,dataTableProxy));
    if(valueProxy!=0u)++target.borrowedProxyWords;
    if(dtProxy!=0u)++target.borrowedProxyWords;
    const auto arrayProxy=root::ReadWord(
        rec,offsetof(dep::RecvProp32,arrayLengthProxy));
    if(arrayProxy!=0u)++target.borrowedArrayLengthWords;
    if constexpr(IsServer) {
        if(root::ReadWord(
             rec,offsetof(sin_phase1848_abi::SendProp32,vptr))!=0u)
            ++target.borrowedVptrWords;
        if(root::ReadWord(
             rec,offsetof(sin_phase1848_abi::SendProp32,
                          matchingRecvProp))!=0u)
            ++target.borrowedMatchingRecvWords;
    }
    return true;
}
template<bool IsServer,std::size_t Roots,std::size_t Bytes>
inline bool Scan(
    const std::uint32_t (&rootTables)[Roots],
    const std::uint32_t (&rootProps)[Roots],
    const std::uint16_t (&rootFirst)[Roots+1u],
    const aux::Image<Bytes>& image,
    std::uint32_t base,Census& result) noexcept {
    result=Census{};
    if constexpr(IsServer) {
        if(Bytes!=root::kSendSize || !aux::ValidateServer(image,base))
            return false;
    } else {
        if(Bytes!=root::kRecvSize || !aux::ValidateClient(image,base))
            return false;
    }
    for(std::size_t i=0u;i<image.childCount;++i)
        if(!Observe<IsServer>(
          image.children[i],rootTables,rootProps,rootFirst,
          image,result.children))return false;
    for(std::size_t i=0u;i<image.arrayCount;++i)
        if(!Observe<IsServer>(
          image.arrays[i],rootTables,rootProps,rootFirst,
          image,result.arrayCandidates))return false;
    if(result.children.scanned!=image.childCount ||
       result.arrayCandidates.scanned!=image.arrayCount)
        return false;
    result.ready=true;
    return true;
}
inline bool ScanClient(
    const root::ClientPropImage& roots,
    const aux::ClientImage& image,
    std::uint32_t base,Census& result) noexcept {
    if(!roots.ready)return false;
    return Scan<false>(roots.sourceRootTable,roots.sourceRootProps,
                       roots.first,image,base,result);
}
inline bool ScanServer(
    const root::ServerPropImage& roots,
    const aux::ServerImage& image,
    std::uint32_t base,Census& result) noexcept {
    if(!roots.ready)return false;
    return Scan<true>(roots.sourceRootTable,roots.sourceRootProps,
                      roots.first,image,base,result);
}
} // namespace sin_phase1852
