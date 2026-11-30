#pragma once
/*
 * Phase1844: opt-in, ENGINE-RETURNED 164-node SERVER class list.
 * Owns all ServerClass 20-byte nodes, class-name buffers and next links.
 * Borrows only SHA-authenticated original SendTable pointers and its
 * original class-ID / initialized values. Does NOT reconstruct SendProps
 * or alter original static ServerClass nodes. The Source engine may
 * assign class IDs to the OWNED list; no original ID sync is claimed.
 * The first engine call normally precedes AssignClassIds, and -1 or
 * nonsequential source IDs are legitimate at that boundary.
 */
#include "published_client_classes_phase1843.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_phase1844 {
namespace cat=sin_phase1842_catalog;

struct ServerPublishedImage final {
    sin_phase1841::ServerClass32 nodes[sin_phase1841::kServers];
    char names[sin_phase1841::kServers][sin_phase1839::kNameBytes];
    std::uint32_t originalHead;
    std::uint32_t borrowedSendTables;
    bool ready;
};
enum class Status : std::uint32_t {
    Ok=0u,
    BadSnapshot=1u,
    BadAddress=2u,
    SourceUnreadable=3u,
    ClassMismatch=4u,
    SendTableMismatch=5u,
    InvalidImage=6u
};

inline Status BuildServer(const sin_phase1839::Snapshot& source,
                          std::uint32_t originalHead,std::uint32_t ownBase,
                          sin_phase1839::ReadFn read,void* context,
                          ServerPublishedImage& out) noexcept {
    out.ready=false;
    out.originalHead=0u;
    out.borrowedSendTables=0u;
    if(originalHead<0x10000u || read==nullptr)
        return Status::BadAddress;
    if(!sin_phase1841::SourceSnapshot(source,true))
        return Status::BadSnapshot;
    std::uint32_t last=0u;
    if(!sin_phase1841::Relocated(
           ownBase,sizeof(out),sizeof(out)-1u,last))
        return Status::BadAddress;
    std::uint32_t current=originalHead;
    for(std::size_t i=0u;i<sin_phase1841::kServers;++i) {
        if(current<0x10000u || (current&3u)!=0u)
            return Status::BadAddress;
        sin_phase1841::ServerClass32 old{};
        if(!read(context,current,&old,sizeof(old)))
            return Status::SourceUnreadable;
        char originalName[sin_phase1839::kNameBytes]{};
        if(!sin_phase1843::ReadName(
              read,context,old.networkName,originalName) ||
           std::strcmp(originalName,source.rows[i].name)!=0)
            return Status::ClassMismatch;
        if(old.sendTable<0x10000u || (old.sendTable&3u)!=0u)
            return Status::ClassMismatch;
        sin_phase1842::SendTable32 nativeRoot{};
        if(!read(context,old.sendTable,&nativeRoot,sizeof(nativeRoot)))
            return Status::SourceUnreadable;
        char nativeRootName[sin_phase1839::kNameBytes]{};
        if(nativeRoot.propCount!=cat::kSendRoots[i].declaredProps ||
           (nativeRoot.propCount>0 && nativeRoot.props==0u) ||
           !sin_phase1843::ReadName(
               read,context,nativeRoot.name,nativeRootName) ||
           std::strcmp(nativeRootName,cat::kSendRoots[i].name)!=0)
            return Status::SendTableMismatch;
        auto& dst=out.nodes[i];
        dst=sin_phase1841::ServerClass32{};
        dst.sendTable=old.sendTable;      // authentic original SendTable
        dst.classId=old.classId;          // may be pre-assignment -1
        dst.initialized=old.initialized;  // preserve original flag word
        std::memcpy(out.names[i],source.rows[i].name,
                    sin_phase1839::kNameBytes);
        if(!sin_phase1841::Relocated(
             ownBase,sizeof(out),
             offsetof(ServerPublishedImage,names)+
               i*sin_phase1839::kNameBytes,dst.networkName))
            return Status::BadAddress;
        if(i+1u<sin_phase1841::kServers &&
           !sin_phase1841::Relocated(
             ownBase,sizeof(out),
             offsetof(ServerPublishedImage,nodes)+
               (i+1u)*sizeof(sin_phase1841::ServerClass32),dst.next))
            return Status::BadAddress;
        if((i+1u<sin_phase1841::kServers && old.next==0u) ||
           (i+1u==sin_phase1841::kServers && old.next!=0u))
            return Status::ClassMismatch;
        ++out.borrowedSendTables;
        current=old.next;
    }
    out.originalHead=originalHead;
    out.ready=true;
    return Status::Ok;
}

inline bool ValidateServer(const ServerPublishedImage& image,
                           std::uint32_t ownBase) noexcept {
    if(!image.ready || image.originalHead<0x10000u ||
       image.borrowedSendTables!=sin_phase1841::kServers ||
       sin_phase1841::HashOwnedNames(image.names,sin_phase1841::kServers)!=
         sin_phase1839::kSourceServerNameHash)
        return false;
    for(std::size_t i=0u;i<sin_phase1841::kServers;++i) {
        const auto& d=image.nodes[i];
        std::uint32_t expectedName=0u,expectedNext=0u;
        if(!sin_phase1841::Relocated(
              ownBase,sizeof(image),
              offsetof(ServerPublishedImage,names)+
                i*sin_phase1839::kNameBytes,expectedName) ||
           (i+1u<sin_phase1841::kServers &&
            !sin_phase1841::Relocated(
              ownBase,sizeof(image),
              offsetof(ServerPublishedImage,nodes)+
                (i+1u)*sizeof(sin_phase1841::ServerClass32),expectedNext)))
            return false;
        if(d.sendTable<0x10000u || (d.sendTable&3u)!=0u ||
           d.networkName!=expectedName || d.next!=expectedNext)
            return false;
    }
    return true;
}
inline bool AssignedSequential(const ServerPublishedImage& image) noexcept {
    if(!image.ready)return false;
    for(std::size_t i=0u;i<sin_phase1841::kServers;++i)
        if(image.nodes[i].classId!=static_cast<std::int32_t>(i))
            return false;
    return true;
}
} // namespace sin_phase1844
