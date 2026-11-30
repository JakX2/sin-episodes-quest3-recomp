#pragma once
/*
 * Phase1846: PRIVATE own-allocated shallow property descriptor images.
 *
 * Source-authenticated original 2006 PE32 network ROOTS:
 *   191 ClientClass RecvTable roots -> 939 60B RecvProp records
 *   164 ServerClass SendTable roots -> 858 76B SendProp records
 *
 * Each descriptor is copied through an injected *read-only* callback.
 * Only the 32-bit property name at record offset +0 is relocated
 * to a 64B owned UTF-8/ASCII buffer. A 32-bit property enum at +4 is
 * checked against 0..5 for the client and 0..7 for the server.
 * Source SendPropType includes DataTable=6 and Int64=7. ALL 939
 * client root types are additionally matched to Phase1700 source.
 *
 * This is a shallow byte-for-byte descriptor SHADOW, not independent
 * property logic. In particular, callback pointers, auxiliary data
 * table pointers, proxy functions, generated nested arrays, original
 * send/recv source children and string-table data are still BORROWED.
 * NEVER set ClientClass.recvTable or ServerClass.sendTable to these
 * images. NEVER return these descriptors or table roots to Source.
 *
 * The original DLL's class lists, actual network tables, original
 * property arrays and bytes are only READ. No network bytes are logged
 * or written to disk. Fake 32-bit addresses are accepted in tests;
 * production uses one stable static x86 image address for each role.
 */
#include "published_server_classes_phase1844.hpp"
#include "source_client_recvprop_types_phase1846.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_phase1846 {
namespace cat=sin_phase1842_catalog;

inline constexpr std::size_t kClients=sin_phase1841::kClients;
inline constexpr std::size_t kServers=sin_phase1841::kServers;
inline constexpr std::size_t kRecvProps=sin_phase1846_types::kRootClientProps;
inline constexpr std::size_t kSendProps=858u;
inline constexpr std::size_t kRecvSize=sin_phase1846_types::kRecvPropBytes;
inline constexpr std::size_t kSendSize=sin_phase1846_types::kSendPropBytes;
inline constexpr std::size_t kPropNameBytes=64u;
inline constexpr std::uint32_t kMaxRootProps=128u;
static_assert(kRecvProps==939u && kSendProps==858u);
static_assert(kRecvSize==60u && kSendSize==76u);
static_assert(sin_phase1846_types::Valid());

struct ClientPropImage final {
    std::uint8_t data[kRecvProps][kRecvSize];
    char names[kRecvProps][kPropNameBytes];
    std::uint16_t first[kClients+1u];
    std::uint32_t count;
    bool ready;
};
struct ServerPropImage final {
    std::uint8_t data[kSendProps][kSendSize];
    char names[kSendProps][kPropNameBytes];
    std::uint16_t first[kServers+1u];
    std::uint32_t count;
    bool ready;
    /* Failure-only, bounded diagnostic site: no source names/pointers.
     * UINT32_MAX means no root, slot or validated type was read.
     */
    std::uint32_t failedRoot;
    std::uint32_t failedSlot;
    std::uint32_t failedType;
};
enum class Status : std::uint32_t {
    Ok=0u,
    BadSnapshot=1u,
    BadAddress=2u,
    ReadFailed=3u,
    RootMismatch=4u,
    PropMismatch=5u,
    InvalidImage=6u
};

/* Strictly bounded original property var-name: +0 pointer, +4 type.
 * The other 52/68 bytes are retained but are NOT parsed or trusted
 * for independently usable callbacks/data tables.
 */
inline bool ReadPropName(sin_phase1839::ReadFn read,void* context,
                         std::uint32_t ptr,
                         char (&out)[kPropNameBytes]) noexcept {
    std::memset(out,0,sizeof(out));
    if(read==nullptr || ptr<0x10000u)return false;
    for(std::size_t i=0u;i<sizeof(out);++i) {
        std::uint32_t at=0u;
        if(!sin_phase1839::TryAdd(ptr,static_cast<std::uint32_t>(i),at) ||
           !read(context,at,&out[i],1u))
            return false;
        const auto ch=static_cast<unsigned char>(out[i]);
        if(ch==0u)return i>0u;
        if(ch<32u || ch>126u)return false;
    }
    return false;
}
template<std::size_t N>
inline std::uint32_t ReadWord(const std::uint8_t (&record)[N],
                             std::size_t offset) noexcept {
    std::uint32_t value=0u;
    if(offset+sizeof(value)>N)return 0u;
    std::memcpy(&value,record+offset,sizeof(value));
    return value;
}
template<std::size_t N>
inline Status CaptureProp(sin_phase1839::ReadFn read,void* context,
                          std::uint32_t source,
                          std::uint32_t ownedNamePtr,
                          std::uint8_t (&data)[N],
                          char (&name)[kPropNameBytes],
                          std::uint32_t expectedType) noexcept {
    if(source<0x10000u || (source&3u)!=0u ||
       ownedNamePtr<0x10000u || (ownedNamePtr&3u)!=0u)
        return Status::BadAddress;
    if(!read(context,source,data,sizeof(data)))
        return Status::ReadFailed;
    static_assert(N==kRecvSize || N==kSendSize,
                  "Only original PE32 RecvProp60/SendProp76 layouts supported");
    const auto type=ReadWord(data,4u);
    constexpr std::uint32_t maxType=N==kSendSize?7u:5u;
    if(type>maxType || (expectedType<=5u && type!=expectedType) ||
       !ReadPropName(read,context,ReadWord(data,0u),name))
        return Status::PropMismatch;
    std::memcpy(data,&ownedNamePtr,sizeof(ownedNamePtr));
    return Status::Ok;
}
inline bool GoodRootName(sin_phase1839::ReadFn read,void* context,
                         std::uint32_t source,const char* expected) noexcept {
    char name[sin_phase1839::kNameBytes]{};
    return sin_phase1843::ReadName(read,context,source,name) &&
           std::strcmp(name,expected)==0;
}

inline Status BuildClient(const sin_phase1839::Snapshot& source,
                          std::uint32_t originalHead,std::uint32_t base,
                          sin_phase1839::ReadFn read,void* context,
                          ClientPropImage& target) noexcept {
    target.ready=false; target.count=0u;
    if(!sin_phase1841::SourceSnapshot(source,false))
        return Status::BadSnapshot;
    std::uint32_t dummy=0u;
    if(originalHead<0x10000u || read==nullptr ||
       !sin_phase1841::Relocated(
           base,sizeof(target),sizeof(target)-1u,dummy))
        return Status::BadAddress;
    std::uint32_t current=originalHead;
    std::size_t ordinal=0u;
    for(std::size_t i=0u;i<kClients;++i) {
        target.first[i]=static_cast<std::uint16_t>(ordinal);
        sin_phase1841::ClientClass32 node{};
        if(current<0x10000u || (current&3u)!=0u)
            return Status::BadAddress;
        if(!read(context,current,&node,sizeof(node)))
            return Status::ReadFailed;
        if(!GoodRootName(read,context,node.networkName,source.rows[i].name) ||
           node.recvTable<0x10000u || (node.recvTable&3u)!=0u ||
           (i+1u<kClients && node.next==0u) ||
           (i+1u==kClients && node.next!=0u))
            return Status::RootMismatch;
        sin_phase1842::RecvTable32 table{};
        if(!read(context,node.recvTable,&table,sizeof(table)))
            return Status::ReadFailed;
        const auto count=cat::kRecvRoots[i].declaredProps;
        if(table.propCount!=count || count>kMaxRootProps ||
           (count>0u && (table.props<0x10000u || (table.props&3u)!=0u)) ||
           !GoodRootName(read,context,table.name,cat::kRecvRoots[i].name) ||
           ordinal+count>kRecvProps)
            return Status::RootMismatch;
        for(std::uint32_t p=0u;p<count;++p) {
            std::uint32_t address=0u,nameAddress=0u;
            if(!sin_phase1839::TryAdd(
                   table.props,static_cast<std::uint32_t>(p*kRecvSize),address) ||
               !sin_phase1841::Relocated(
                   base,sizeof(target),
                   offsetof(ClientPropImage,names)+
                     ordinal*kPropNameBytes,nameAddress))
                return Status::BadAddress;
            const auto code=CaptureProp(
                read,context,address,nameAddress,
                target.data[ordinal],target.names[ordinal],
                sin_phase1846_types::Type(ordinal));
            if(code!=Status::Ok)return code;
            ++ordinal;
        }
        current=node.next;
    }
    if(ordinal!=kRecvProps)return Status::InvalidImage;
    target.first[kClients]=static_cast<std::uint16_t>(ordinal);
    target.count=static_cast<std::uint32_t>(ordinal);
    target.ready=true;
    return Status::Ok;
}
inline Status BuildServer(const sin_phase1839::Snapshot& source,
                          std::uint32_t originalHead,std::uint32_t base,
                          sin_phase1839::ReadFn read,void* context,
                          ServerPropImage& target) noexcept {
    target.ready=false; target.count=0u;
    target.failedRoot=UINT32_MAX;
    target.failedSlot=UINT32_MAX;
    target.failedType=UINT32_MAX;
    if(!sin_phase1841::SourceSnapshot(source,true))
        return Status::BadSnapshot;
    std::uint32_t dummy=0u;
    if(originalHead<0x10000u || read==nullptr ||
       !sin_phase1841::Relocated(
           base,sizeof(target),sizeof(target)-1u,dummy))
        return Status::BadAddress;
    std::uint32_t current=originalHead;
    std::size_t ordinal=0u;
    for(std::size_t i=0u;i<kServers;++i) {
        target.failedRoot=static_cast<std::uint32_t>(i);
        target.failedSlot=UINT32_MAX;
        target.first[i]=static_cast<std::uint16_t>(ordinal);
        sin_phase1841::ServerClass32 node{};
        if(current<0x10000u || (current&3u)!=0u)
            return Status::BadAddress;
        if(!read(context,current,&node,sizeof(node)))
            return Status::ReadFailed;
        if(!GoodRootName(read,context,node.networkName,source.rows[i].name) ||
           node.sendTable<0x10000u || (node.sendTable&3u)!=0u ||
           (i+1u<kServers && node.next==0u) ||
           (i+1u==kServers && node.next!=0u))
            return Status::RootMismatch;
        sin_phase1842::SendTable32 table{};
        if(!read(context,node.sendTable,&table,sizeof(table)))
            return Status::ReadFailed;
        const auto count=cat::kSendRoots[i].declaredProps;
        if(table.propCount!=count || count>kMaxRootProps ||
           (count>0u && (table.props<0x10000u || (table.props&3u)!=0u)) ||
           !GoodRootName(read,context,table.name,cat::kSendRoots[i].name) ||
           ordinal+count>kSendProps)
            return Status::RootMismatch;
        for(std::uint32_t p=0u;p<count;++p) {
            target.failedSlot=p;
            std::uint32_t address=0u,nameAddress=0u;
            if(!sin_phase1839::TryAdd(
                   table.props,static_cast<std::uint32_t>(p*kSendSize),address) ||
               !sin_phase1841::Relocated(
                   base,sizeof(target),
                   offsetof(ServerPropImage,names)+
                     ordinal*kPropNameBytes,nameAddress))
                return Status::BadAddress;
            const auto code=CaptureProp(
                read,context,address,nameAddress,
                target.data[ordinal],target.names[ordinal],0xFFu);
            if(code!=Status::Ok) {
                /* Numeric type bucket only, never raw prop bytes or ptrs. */
                if(code==Status::PropMismatch) {
                    const auto type=ReadWord(target.data[ordinal],4u);
                    target.failedType=type<=7u?type:8u;
                }
                return code;
            }
            ++ordinal;
        }
        current=node.next;
    }
    if(ordinal!=kSendProps)return Status::InvalidImage;
    target.first[kServers]=static_cast<std::uint16_t>(ordinal);
    target.count=static_cast<std::uint32_t>(ordinal);
    target.failedRoot=UINT32_MAX;
    target.failedSlot=UINT32_MAX;
    target.failedType=UINT32_MAX;
    target.ready=true;
    return Status::Ok;
}
template<typename Image,std::size_t Count,std::size_t Roots>
inline bool ValidateImage(const Image& image,std::uint32_t base,
                          const std::uint16_t (&declared)[Roots],
                          bool checkClientTypes) noexcept {
    if(!image.ready || image.count!=Count ||
       image.first[0]!=0u || image.first[Roots]!=Count)
        return false;
    std::size_t prior=0u;
    for(std::size_t i=0u;i<Roots;++i) {
        const auto first=static_cast<std::size_t>(image.first[i]);
        const auto end=static_cast<std::size_t>(image.first[i+1u]);
        if(first!=prior || end<first || end-first!=declared[i])return false;
        prior=end;
    }
    for(std::size_t i=0u;i<Count;++i) {
        std::uint32_t expected=0u;
        if(!sin_phase1841::Relocated(
             base,sizeof(image),
             offsetof(Image,names)+i*kPropNameBytes,expected) ||
           ReadWord(image.data[i],0u)!=expected)
            return false;
        const auto type=ReadWord(image.data[i],4u);
        if(type>(checkClientTypes?5u:7u) ||
           (checkClientTypes && type!=sin_phase1846_types::Type(i)))
            return false;
        bool terminated=false;
        for(std::size_t n=0u;n<kPropNameBytes;++n) {
            const auto ch=static_cast<unsigned char>(image.names[i][n]);
            if(ch==0u){terminated=n>0u;break;}
            if(ch<32u || ch>126u)return false;
        }
        if(!terminated)return false;
    }
    return true;
}
inline bool ValidateClient(const ClientPropImage& image,
                           std::uint32_t base) noexcept {
    std::uint16_t declared[kClients]{};
    for(std::size_t i=0u;i<kClients;++i)
        declared[i]=cat::kRecvRoots[i].declaredProps;
    return ValidateImage<ClientPropImage,kRecvProps,kClients>(
        image,base,declared,true);
}
inline bool ValidateServer(const ServerPropImage& image,
                           std::uint32_t base) noexcept {
    std::uint16_t declared[kServers]{};
    for(std::size_t i=0u;i<kServers;++i)
        declared[i]=cat::kSendRoots[i].declaredProps;
    return ValidateImage<ServerPropImage,kSendProps,kServers>(
        image,base,declared,false);
}
} // namespace sin_phase1846
