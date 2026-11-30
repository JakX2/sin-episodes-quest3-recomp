#pragma once
/*
 * Phase1849: READ-ONLY, PRIVATE Source property pointer dependency census.
 *
 * The Phase1848 owner-good game successfully captured 939 RecvProps and
 * 858 SendProps in private proxy-owned images with real PE32 layouts.
 *
 * This file classifies ORIGINAL POINTER WORDS *inside those private
 * snapshots*, without dereferencing any of them, rewriting the engine,
 * treating borrowed callbacks as owned, or exposing original addresses.
 *
 * Public Source-era 2004 ABI reference:
 * Source-SDK-Archives/source-sdk-2004 src_mod/public/dt_recv.h,dt_send.h
 *
 * RecvProp60: name0, type4, arrayProp24, valueProxy32, dtProxy36, dt40.
 * SendProp76: vptr0, matchRecv4, type8, arrayProp24, name44,
 *             valueProxy56, dtProxy60, dt64.
 * Source SendProp names/proxies/child objects are still original/borrowed.
 * Native type values are NEVER used to assume a child exists: the
 * raw table pointer is inventoried independently. A later source audit
 * must decide which links are semantically active.
 */
#include "owned_network_properties_phase1846.hpp"
#include <cstddef>
#include <cstdint>

namespace sin_phase1849 {
struct RecvProp32 final {
    std::uint32_t name;                 // +0
    std::uint32_t type;                 // +4
    std::uint32_t flags;                // +8
    std::uint32_t stringBufferSize;     // +12
    std::uint8_t insideArray;           // +16
    std::uint8_t padding[3];            // +17
    std::uint32_t extraData;            // +20
    std::uint32_t arrayProp;            // +24
    std::uint32_t arrayLengthProxy;     // +28
    std::uint32_t valueProxy;           // +32
    std::uint32_t dataTableProxy;       // +36
    std::uint32_t dataTable;            // +40
    std::int32_t entityOffset;          // +44
    std::int32_t elementStride;         // +48
    std::int32_t numElements;           // +52
    std::uint32_t parentArrayPropName;  // +56
};
static_assert(sizeof(RecvProp32)==60u &&
              alignof(RecvProp32)==4u &&
              offsetof(RecvProp32,name)==0u &&
              offsetof(RecvProp32,type)==4u &&
              offsetof(RecvProp32,arrayProp)==24u &&
              offsetof(RecvProp32,arrayLengthProxy)==28u &&
              offsetof(RecvProp32,valueProxy)==32u &&
              offsetof(RecvProp32,dataTableProxy)==36u &&
              offsetof(RecvProp32,dataTable)==40u &&
              offsetof(RecvProp32,parentArrayPropName)==56u,
              "early Source PE32 RecvProp60 field offsets changed");
static_assert(sizeof(sin_phase1848_abi::SendProp32)==76u &&
              offsetof(sin_phase1848_abi::SendProp32,arrayProp)==24u &&
              offsetof(sin_phase1848_abi::SendProp32,valueProxy)==56u &&
              offsetof(sin_phase1848_abi::SendProp32,dataTableProxy)==60u &&
              offsetof(sin_phase1848_abi::SendProp32,dataTable)==64u);

enum class Target : std::uint8_t {
    Null=0u,
    KnownUniqueRoot=1u,
    UnknownExternal=2u,
    AmbiguousRoots=3u
};
struct Counts final {
    std::uint32_t totalProps;
    std::uint32_t totalRoots;
    std::uint32_t types[8];
    std::uint32_t arrayTargets[4];
    std::uint32_t tableTargets[4];
    std::uint32_t originalCallbackWords;
    std::uint32_t originalArrayLengthCallbackWords;
    std::uint32_t originalVptrWords;
    std::uint32_t originalMatchingRecvWords;
    bool ready;
};
template<std::size_t Roots>
inline Target ClassifyTable(
    std::uint32_t target,
    const std::uint32_t (&rootTables)[Roots]) noexcept {
    if(target==0u)return Target::Null;
    std::size_t matches=0u;
    for(std::size_t i=0u;i<Roots;++i)
        if(rootTables[i]==target)++matches;
    return matches==0u?Target::UnknownExternal:
           matches==1u?Target::KnownUniqueRoot:Target::AmbiguousRoots;
}
template<std::size_t Roots>
inline Target ClassifyProp(
    std::uint32_t target,
    const std::uint32_t (&bases)[Roots],
    const std::uint16_t (&first)[Roots+1u],
    std::uint32_t stride) noexcept {
    if(target==0u)return Target::Null;
    std::size_t matches=0u;
    for(std::size_t i=0u;i<Roots;++i) {
        const auto count=static_cast<std::uint32_t>(
            first[i+1u]-first[i]);
        if(count==0u || bases[i]<0x10000u || target<bases[i])continue;
        /* Subtraction is unsigned 32-bit only after lower-bound check.
         * Never add base+count*stride in PE32 and accidentally wrap.
         */
        const auto delta=target-bases[i];
        if(delta%stride==0u && delta/stride<count)
            ++matches;
    }
    return matches==0u?Target::UnknownExternal:
           matches==1u?Target::KnownUniqueRoot:Target::AmbiguousRoots;
}
template<std::size_t Count,std::size_t Roots,std::size_t Size,typename Image>
inline bool Inventory(const Image& image,std::uint32_t base,
                      Counts& target,bool server) noexcept {
    target=Counts{};
    if(server) {
        if constexpr(Size!=sin_phase1846::kSendSize) return false;
        else if(!sin_phase1846::ValidateServer(image,base))return false;
    } else {
        if constexpr(Size!=sin_phase1846::kRecvSize) return false;
        else if(!sin_phase1846::ValidateClient(image,base))return false;
    }
    for(std::size_t i=0u;i<Count;++i) {
        const auto& record=image.data[i];
        constexpr auto kRecvType=offsetof(RecvProp32,type);
        const auto type=sin_phase1846::ReadWord(
            record,server?sin_phase1848_abi::kTypeOffset:kRecvType);
        if(type>7u)return false;
        ++target.types[type];
        const auto arrayPtr=sin_phase1846::ReadWord(
            record,offsetof(RecvProp32,arrayProp));
        const auto tablePtr=sin_phase1846::ReadWord(
            record,server?
               offsetof(sin_phase1848_abi::SendProp32,dataTable):
               offsetof(RecvProp32,dataTable));
        const auto arrayTarget=ClassifyProp(
            arrayPtr,image.sourceRootProps,image.first,
            static_cast<std::uint32_t>(Size));
        const auto tableTarget=ClassifyTable(
            tablePtr,image.sourceRootTable);
        ++target.arrayTargets[static_cast<std::size_t>(arrayTarget)];
        ++target.tableTargets[static_cast<std::size_t>(tableTarget)];
        const auto valueProxy=sin_phase1846::ReadWord(
            record,server?
               offsetof(sin_phase1848_abi::SendProp32,valueProxy):
               offsetof(RecvProp32,valueProxy));
        const auto dataTableProxy=sin_phase1846::ReadWord(
            record,server?
               offsetof(sin_phase1848_abi::SendProp32,dataTableProxy):
               offsetof(RecvProp32,dataTableProxy));
        if(valueProxy!=0u)++target.originalCallbackWords;
        if(dataTableProxy!=0u)++target.originalCallbackWords;
        const auto arrayProxy=sin_phase1846::ReadWord(
            record,offsetof(RecvProp32,arrayLengthProxy));
        if(arrayProxy!=0u)++target.originalArrayLengthCallbackWords;
        if(server) {
            if(sin_phase1846::ReadWord(
                record,offsetof(sin_phase1848_abi::SendProp32,vptr))!=0u)
                ++target.originalVptrWords;
            if(sin_phase1846::ReadWord(
                record,offsetof(sin_phase1848_abi::SendProp32,
                                matchingRecvProp))!=0u)
                ++target.originalMatchingRecvWords;
        }
    }
    target.totalProps=static_cast<std::uint32_t>(Count);
    target.totalRoots=static_cast<std::uint32_t>(Roots);
    target.ready=true;
    return true;
}
inline bool InventoryClient(
    const sin_phase1846::ClientPropImage& image,
    std::uint32_t base,Counts& out) noexcept {
    return Inventory<sin_phase1846::kRecvProps,sin_phase1846::kClients,
                     sin_phase1846::kRecvSize>(image,base,out,false);
}
inline bool InventoryServer(
    const sin_phase1846::ServerPropImage& image,
    std::uint32_t base,Counts& out) noexcept {
    return Inventory<sin_phase1846::kSendProps,sin_phase1846::kServers,
                     sin_phase1846::kSendSize>(image,base,out,true);
}
} // namespace sin_phase1849
