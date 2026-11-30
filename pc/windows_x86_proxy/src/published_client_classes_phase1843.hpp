#pragma once
/*
 * Phase1843: opt-in, ENGINE-RETURNED 191-node CLIENT class list.
 * Unlike the private Phase1841 descriptors, these clone the verified
 * original client creator/event creator and RecvTable pointers.
 * The 191 native ClientClass records, names and next links are OWNED.
 * RecvTable and callback implementations are still BORROWED from the
 * authenticated original DLL. This does not rebuild networking.
 *
 * The original 191 nodes are ONLY READ, never modified. The engine
 * may write classId in these new nodes, so production keeps this image
 * static for the full proxy lifetime. No server class publication.
 */
#include "owned_class_descriptors_phase1841.hpp"
#include "owned_network_table_roots_phase1842.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_phase1843 {
namespace cat=sin_phase1842_catalog;

struct ClientPublishedImage final {
    sin_phase1841::ClientClass32 nodes[sin_phase1841::kClients];
    char names[sin_phase1841::kClients][sin_phase1839::kNameBytes];
    std::uint32_t originalHead;
    std::uint32_t borrowedRecvTables;
    bool ready;
};
enum class Status : std::uint32_t {
    Ok=0u,
    BadSnapshot=1u,
    BadAddress=2u,
    SourceUnreadable=3u,
    ClassMismatch=4u,
    RecvTableMismatch=5u,
    InvalidImage=6u
};

inline bool ReadName(sin_phase1839::ReadFn read,void* context,
                     std::uint32_t ptr,
                     char (&out)[sin_phase1839::kNameBytes]) noexcept {
    std::memset(out,0,sizeof(out));
    if(!read || ptr<0x10000u)return false;
    for(std::size_t n=0u;n<sizeof(out);++n) {
        std::uint32_t address=0u;
        if(!sin_phase1839::TryAdd(ptr,static_cast<std::uint32_t>(n),address) ||
           !read(context,address,&out[n],1u))return false;
        const unsigned char c=static_cast<unsigned char>(out[n]);
        if(c==0u)return n>0u;
        if(c<33u || c>126u)return false;
    }
    return false;
}
inline Status BuildClient(const sin_phase1839::Snapshot& source,
                          std::uint32_t originalHead,std::uint32_t ownBase,
                          sin_phase1839::ReadFn read,void* context,
                          ClientPublishedImage& out) noexcept {
    out.ready=false;
    out.originalHead=0u;
    out.borrowedRecvTables=0u;
    if(originalHead<0x10000u || read==nullptr)
        return Status::BadAddress;
    if(!sin_phase1841::SourceSnapshot(source,false))
        return Status::BadSnapshot;
    std::uint32_t last=0u;
    if(!sin_phase1841::Relocated(
           ownBase,sizeof(out),sizeof(out)-1u,last))
        return Status::BadAddress;
    std::uint32_t current=originalHead;
    for(std::size_t i=0u;i<sin_phase1841::kClients;++i) {
        if(current<0x10000u || (current&3u)!=0u)
            return Status::BadAddress;
        sin_phase1841::ClientClass32 old{};
        if(!read(context,current,&old,sizeof(old)))
            return Status::SourceUnreadable;
        char originalName[sin_phase1839::kNameBytes]{};
        if(!ReadName(read,context,old.networkName,originalName) ||
           std::strcmp(originalName,source.rows[i].name)!=0)
            return Status::ClassMismatch;
        // Source classes may legitimately have no creator callback:
        // preserve the authentic original callback words unchanged.
        if(old.recvTable<0x10000u || (old.recvTable&3u)!=0u)
            return Status::ClassMismatch;
        sin_phase1842::RecvTable32 nativeRoot{};
        if(!read(context,old.recvTable,&nativeRoot,sizeof(nativeRoot)))
            return Status::SourceUnreadable;
        char nativeRootName[sin_phase1839::kNameBytes]{};
        if(nativeRoot.propCount!=cat::kRecvRoots[i].declaredProps ||
           (nativeRoot.propCount>0 && nativeRoot.props==0u) ||
           !ReadName(read,context,nativeRoot.name,nativeRootName) ||
           std::strcmp(nativeRootName,cat::kRecvRoots[i].name)!=0)
            return Status::RecvTableMismatch;
        auto& dst=out.nodes[i];
        dst=sin_phase1841::ClientClass32{};
        dst.creator=old.creator;
        dst.eventCreator=old.eventCreator;
        dst.recvTable=old.recvTable; // BORROWED authentic original table
        dst.classId=old.classId;     // Engine may assign clone's live ID
        std::memcpy(out.names[i],source.rows[i].name,
                    sin_phase1839::kNameBytes);
        if(!sin_phase1841::Relocated(
            ownBase,sizeof(out),
            offsetof(ClientPublishedImage,names)+
              i*sin_phase1839::kNameBytes,dst.networkName))
            return Status::BadAddress;
        if(i+1u<sin_phase1841::kClients &&
           !sin_phase1841::Relocated(
              ownBase,sizeof(out),
              offsetof(ClientPublishedImage,nodes)+
                (i+1u)*sizeof(sin_phase1841::ClientClass32),dst.next))
            return Status::BadAddress;
        if((i+1u<sin_phase1841::kClients && old.next==0u) ||
           (i+1u==sin_phase1841::kClients && old.next!=0u))
            return Status::ClassMismatch;
        ++out.borrowedRecvTables;
        current=old.next;
    }
    if(out.borrowedRecvTables!=sin_phase1841::kClients)
        return Status::InvalidImage;
    out.originalHead=originalHead;
    out.ready=true;
    return Status::Ok;
}
inline bool ValidateClient(const ClientPublishedImage& image,
                           std::uint32_t ownBase) noexcept {
    if(!image.ready || image.originalHead<0x10000u ||
       image.borrowedRecvTables!=sin_phase1841::kClients ||
       sin_phase1841::HashOwnedNames(image.names,sin_phase1841::kClients)!=
         sin_phase1839::kSourceClientNameHash)return false;
    for(std::size_t i=0u;i<sin_phase1841::kClients;++i) {
        const auto& d=image.nodes[i];
        std::uint32_t expectedName=0u,expectedNext=0u;
        if(!sin_phase1841::Relocated(
             ownBase,sizeof(image),
             offsetof(ClientPublishedImage,names)+
               i*sin_phase1839::kNameBytes,expectedName) ||
           (i+1u<sin_phase1841::kClients &&
            !sin_phase1841::Relocated(
              ownBase,sizeof(image),
              offsetof(ClientPublishedImage,nodes)+
                (i+1u)*sizeof(sin_phase1841::ClientClass32),expectedNext)))
            return false;
        if(d.recvTable<0x10000u ||
           (d.recvTable&3u)!=0u ||
           d.networkName!=expectedName || d.next!=expectedNext)
            return false;
    }
    return true;
}
} // namespace sin_phase1843
