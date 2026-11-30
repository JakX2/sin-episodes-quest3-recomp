#pragma once
/*
 * Phase1851: PRIVATE, ONE-LEVEL, source-authenticated auxiliary network
 * table property images. NEVER engine-published, never executed.
 *
 * Phase1850 owner-proven one-hop data (original SiN Windows PID 2800):
 * 29 client distinct auxiliary RecvTables, 696 declared child props
 * 28 server distinct auxiliary SendTables, 681 declared child props
 * 11 distinct server external array-property descriptor candidates
 *
 * Source-era ABI: RecvTable/SendTable 20B, RecvProp 60B (name+0),
 * SendProp 76B polymorphic (vptr+0,type+8,name+44).
 * This builder COPIES each child record through a read-only callback,
 * bounds the property name and relocates its copied name pointer.
 * Table names/headers and their copied property-array pointers are
 * owned; all original callbacks, runtime precalc/decoder, nested table
 * and array pointers, matching RecvProp and C++ vptrs are BORROWED.
 * No indirect pointer is dereferenced beyond the first-level table,
 * its direct child property names, and first external array descriptor.
 * No raw original addresses/names/bytes are printed.
 */
#include "auxiliary_network_node_survey_phase1850.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_phase1851 {
namespace old=sin_phase1846;
namespace dep=sin_phase1849;
namespace aux=sin_phase1850;

inline constexpr std::size_t kMaxTables=aux::kMaxUniqueExternal;
inline constexpr std::size_t kMaxChildProps=2048u;
inline constexpr std::size_t kMaxExternalArrays=aux::kMaxUniqueExternal;
static_assert(kMaxTables==256u && kMaxChildProps<65536u);
inline constexpr std::uint32_t kMaxTableProps=256u;

/* Images live in static BSS in production, not in the Win32 1MB stack.
 * The SOURCE pointer keys are deliberately not persisted here.
 */
template<std::size_t Bytes>
struct Image final {
    std::uint8_t headers[kMaxTables][20u];
    char tableNames[kMaxTables][old::kPropNameBytes];
    std::uint8_t children[kMaxChildProps][Bytes];
    char childNames[kMaxChildProps][old::kPropNameBytes];
    std::uint8_t arrays[kMaxExternalArrays][Bytes];
    char arrayNames[kMaxExternalArrays][old::kPropNameBytes];
    std::uint16_t first[kMaxTables+1u];
    std::uint32_t tables;
    std::uint32_t childCount;
    std::uint32_t arrayCount;
    bool ready;
    std::uint32_t failureTable; /* bounded ordinal or 256 unknown */
    std::uint32_t failureSlot;  /* bounded ordinal or 256 unknown */
    /* Phase1852: PRIVATE source-address provenance for structural
     * equality checks against copied child pointers. These are never
     * included in logs, artifacts, return values or engine tables.
     * Each sourceProps is the ORIGINAL array base before relocation.
     */
    std::uint32_t sourceAuxTables[kMaxTables];
    std::uint32_t sourceAuxProps[kMaxTables];
    std::uint32_t sourceAuxArrays[kMaxExternalArrays];
};
using ClientImage=Image<old::kRecvSize>;
using ServerImage=Image<old::kSendSize>;

enum class Status : std::uint32_t {
    Ok=0u,
    BadSnapshot=1u,
    BadInput=2u,
    BadAddress=3u,
    Unreadable=4u,
    InvalidHeader=5u,
    InvalidProp=6u,
    Capacity=7u,
    InvalidImage=8u
};
template<bool Server,typename RootImage,typename Target>
inline Status Build(const RootImage& roots,std::uint32_t rootBase,
                    std::uint32_t ownBase,sin_phase1839::ReadFn read,
                    void* ctx,Target& out) noexcept {
    out.ready=false;
    out.tables=0u;
    out.childCount=0u;
    out.arrayCount=0u;
    out.failureTable=static_cast<std::uint32_t>(kMaxTables);
    out.failureSlot=kMaxTableProps;
    if(read==nullptr)return Status::BadInput;
    if constexpr(Server) {
        if(!old::ValidateServer(roots,rootBase))return Status::BadSnapshot;
    } else {
        if(!old::ValidateClient(roots,rootBase))return Status::BadSnapshot;
    }
    std::uint32_t last=0u;
    if(ownBase<0x10000u ||
       !sin_phase1841::Relocated(ownBase,sizeof(out),
                                 sizeof(out)-1u,last))
        return Status::BadAddress;
    constexpr auto count=Server?old::kSendProps:old::kRecvProps;
    constexpr auto recSize=Server?old::kSendSize:old::kRecvSize;
    constexpr auto tableNameOffset=Server?
        offsetof(sin_phase1842::SendTable32,name):
        offsetof(sin_phase1842::RecvTable32,name);
    constexpr auto tableSize=20u;

    std::uint32_t seenTables[kMaxTables]{};
    std::uint32_t seenArrays[kMaxExternalArrays]{};
    std::size_t nTables=0u,nArrays=0u;
    std::size_t ordinal=0u;
    for(std::size_t i=0u;i<count;++i) {
        const auto& root=roots.data[i];
        const auto table=old::ReadWord(root,Server?
            offsetof(sin_phase1848_abi::SendProp32,dataTable):
            offsetof(dep::RecvProp32,dataTable));
        const auto candidateArray=old::ReadWord(root,
            offsetof(dep::RecvProp32,arrayProp));
        if(table!=0u && dep::ClassifyTable(
           table,roots.sourceRootTable)==dep::Target::UnknownExternal) {
            bool exists=false;
            for(std::size_t j=0u;j<nTables;++j)
                if(seenTables[j]==table)exists=true;
            if(!exists) {
                if(nTables>=kMaxTables)return Status::Capacity;
                out.failureTable=static_cast<std::uint32_t>(nTables);
                out.failureSlot=kMaxTableProps;
                out.first[nTables]=static_cast<std::uint16_t>(ordinal);
                if(!aux::GoodPointer(table) ||
                   !read(ctx,table,out.headers[nTables],tableSize))
                    return Status::Unreadable;
                const auto props=old::ReadWord(out.headers[nTables],0u);
                const auto propCount=old::ReadWord(out.headers[nTables],4u);
                const auto namePtr=old::ReadWord(
                    out.headers[nTables],tableNameOffset);
                if(propCount>kMaxTableProps ||
                   (propCount!=0u && !aux::GoodPointer(props)) ||
                   ordinal+propCount>kMaxChildProps ||
                   !old::ReadPropName(
                       read,ctx,namePtr,out.tableNames[nTables]))
                    return Status::InvalidHeader;
                std::uint32_t tableNameOwn=0u,propsOwn=0u;
                if(!sin_phase1841::Relocated(
                     ownBase,sizeof(out),
                     offsetof(Target,tableNames)+
                       nTables*old::kPropNameBytes,tableNameOwn))
                    return Status::BadAddress;
                if(propCount!=0u &&
                   !sin_phase1841::Relocated(
                     ownBase,sizeof(out),offsetof(Target,children)+
                       ordinal*recSize,propsOwn))
                    return Status::BadAddress;
                std::memcpy(out.headers[nTables]+tableNameOffset,
                            &tableNameOwn,sizeof(tableNameOwn));
                std::memcpy(out.headers[nTables],
                            &propsOwn,sizeof(propsOwn));
                for(std::uint32_t p=0u;p<propCount;++p) {
                    out.failureSlot=p;
                    std::uint32_t sourceProp=0u,ownedName=0u;
                    if(!sin_phase1839::TryAdd(
                          props,static_cast<std::uint32_t>(p*recSize),
                          sourceProp) ||
                       !sin_phase1841::Relocated(
                          ownBase,sizeof(out),
                          offsetof(Target,childNames)+
                            ordinal*old::kPropNameBytes,ownedName))
                        return Status::BadAddress;
                    const auto status=old::CaptureProp(
                        read,ctx,sourceProp,ownedName,
                        out.children[ordinal],out.childNames[ordinal],0xffu);
                    if(status!=old::Status::Ok) {
                        return status==old::Status::ReadFailed?
                            Status::Unreadable:Status::InvalidProp;
                    }
                    ++ordinal;
                }
                out.sourceAuxTables[nTables]=table;
                out.sourceAuxProps[nTables]=props;
                seenTables[nTables++]=table;
                out.tables=static_cast<std::uint32_t>(nTables);
                out.childCount=static_cast<std::uint32_t>(ordinal);
            }
        }
        if(candidateArray!=0u &&
           dep::ClassifyProp(candidateArray,roots.sourceRootProps,
                            roots.first,static_cast<std::uint32_t>(recSize))
               ==dep::Target::UnknownExternal) {
            bool exists=false;
            for(std::size_t j=0u;j<nArrays;++j)
                if(seenArrays[j]==candidateArray)exists=true;
            if(!exists) {
                if(nArrays>=kMaxExternalArrays)return Status::Capacity;
                std::uint32_t ownedName=0u;
                if(!sin_phase1841::Relocated(
                    ownBase,sizeof(out),offsetof(Target,arrayNames)+
                      nArrays*old::kPropNameBytes,ownedName))
                    return Status::BadAddress;
                const auto status=old::CaptureProp(
                    read,ctx,candidateArray,ownedName,
                    out.arrays[nArrays],out.arrayNames[nArrays],0xffu);
                if(status!=old::Status::Ok)return
                    status==old::Status::ReadFailed?
                    Status::Unreadable:Status::InvalidProp;
                out.sourceAuxArrays[nArrays]=candidateArray;
                seenArrays[nArrays++]=candidateArray;
                out.arrayCount=static_cast<std::uint32_t>(nArrays);
            }
        }
    }
    out.first[nTables]=static_cast<std::uint16_t>(ordinal);
    out.tables=static_cast<std::uint32_t>(nTables);
    out.childCount=static_cast<std::uint32_t>(ordinal);
    out.arrayCount=static_cast<std::uint32_t>(nArrays);
    out.failureTable=static_cast<std::uint32_t>(kMaxTables);
    out.failureSlot=kMaxTableProps;
    out.ready=true;
    return Status::Ok;
}
template<std::size_t Bytes>
inline bool ValidateImage(const Image<Bytes>& image,
                          std::uint32_t ownBase) noexcept {
    if(!image.ready || image.tables>kMaxTables ||
       image.childCount>kMaxChildProps ||
       image.arrayCount>kMaxExternalArrays ||
       image.first[image.tables]!=image.childCount)return false;
    constexpr auto nameOffset=Bytes==old::kSendSize?
        sin_phase1848_abi::kNameOffset:0u;
    constexpr auto typeOffset=Bytes==old::kSendSize?
        sin_phase1848_abi::kTypeOffset:4u;
    constexpr auto tblNameOffset=Bytes==old::kSendSize?
        offsetof(sin_phase1842::SendTable32,name):
        offsetof(sin_phase1842::RecvTable32,name);
    std::size_t prior=0u;
    for(std::size_t i=0u;i<image.tables;++i) {
        if(image.first[i]!=prior ||
           image.first[i+1u]<prior ||
           image.first[i+1u]-prior>kMaxTableProps)return false;
        const auto count=static_cast<std::uint32_t>(
            image.first[i+1u]-image.first[i]);
        if(!aux::GoodPointer(image.sourceAuxTables[i]) ||
           (count>0u && !aux::GoodPointer(image.sourceAuxProps[i])))
            return false;
        if(old::ReadWord(image.headers[i],4u)!=count)return false;
        std::uint32_t expected=0u;
        if(!sin_phase1841::Relocated(
              ownBase,sizeof(image),offsetof(Image<Bytes>,tableNames)+
                 i*old::kPropNameBytes,expected) ||
            old::ReadWord(image.headers[i],tblNameOffset)!=expected)
            return false;
        if(count!=0u) {
            if(!sin_phase1841::Relocated(
                   ownBase,sizeof(image),offsetof(Image<Bytes>,children)+
                     prior*Bytes,expected) ||
               old::ReadWord(image.headers[i],0u)!=expected)
                return false;
        } else if(old::ReadWord(image.headers[i],0u)!=0u)return false;
        prior=image.first[i+1u];
    }
    for(std::size_t i=0u;i<image.childCount;++i) {
        std::uint32_t expected=0u;
        if(!sin_phase1841::Relocated(
              ownBase,sizeof(image),offsetof(Image<Bytes>,childNames)+
                 i*old::kPropNameBytes,expected) ||
           old::ReadWord(image.children[i],nameOffset)!=expected ||
           old::ReadWord(image.children[i],typeOffset)>
             (Bytes==old::kSendSize?7u:5u))return false;
    }
    for(std::size_t i=0u;i<image.arrayCount;++i) {
        if(!aux::GoodPointer(image.sourceAuxArrays[i]))return false;
        std::uint32_t expected=0u;
        if(!sin_phase1841::Relocated(
              ownBase,sizeof(image),offsetof(Image<Bytes>,arrayNames)+
                 i*old::kPropNameBytes,expected) ||
           old::ReadWord(image.arrays[i],nameOffset)!=expected ||
           old::ReadWord(image.arrays[i],typeOffset)>
             (Bytes==old::kSendSize?7u:5u))return false;
    }
    return true;
}
inline Status BuildClient(const old::ClientPropImage& roots,
                          std::uint32_t rootBase,std::uint32_t ownBase,
                          sin_phase1839::ReadFn read,void* context,
                          ClientImage& out) noexcept {
    return Build<false>(roots,rootBase,ownBase,read,context,out);
}
inline Status BuildServer(const old::ServerPropImage& roots,
                          std::uint32_t rootBase,std::uint32_t ownBase,
                          sin_phase1839::ReadFn read,void* context,
                          ServerImage& out) noexcept {
    return Build<true>(roots,rootBase,ownBase,read,context,out);
}
inline bool ValidateClient(const ClientImage& image,
                           std::uint32_t base) noexcept {
    return ValidateImage(image,base);
}
inline bool ValidateServer(const ServerImage& image,
                           std::uint32_t base) noexcept {
    return ValidateImage(image,base);
}
} // namespace sin_phase1851
