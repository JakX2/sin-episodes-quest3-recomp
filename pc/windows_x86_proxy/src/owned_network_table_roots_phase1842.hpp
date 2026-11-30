#pragma once
/*
 * Phase1842: independently allocated, original ABI-sized 20B SendTable
 * and RecvTable ROOT HEADERS, names and DECLARED top-level prop counts.
 * This is a deliberately INCOMPLETE network topology sandbox:
 * - props array pointers, runtime aux/precalc and status flags are NULL.
 * - original RecvProps (60B), SendProps (76B), nested graphs, callbacks,
 *   proxy functions, entity creators and wire serialization are ABSENT.
 * - these roots MUST NEVER be assigned to actual ClientClass.recvTable
 *   or ServerClass.sendTable, nor returned to the Source engine.
 *
 * Source basis: original 2006 PE32 Phase1791 (191 client class-table
 * constructor roots, names/counts) and Phase1783 (164 server class
 * SendTable roots, names/counts), independently SHA-authenticated
 * against original DLLs in previous owner-private research.
 *
 * Every 32-bit pointer in these incomplete roots, if nonzero, points
 * to an OWNED name buffer. Linux 64-bit tests use invented bases,
 * Windows x86 production uses static own-image addresses.
 */
#include "class_registry_snapshot_phase1839.hpp"
#include "owned_class_descriptors_phase1841.hpp"
#include "source_network_table_roots_phase1842.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_phase1842 {
namespace cat=sin_phase1842_catalog;

struct RecvTable32 final {
    std::uint32_t props;
    std::int32_t propCount;
    std::uint32_t decoderAux;
    std::uint32_t name;
    std::uint32_t flags;
};
struct SendTable32 final {
    std::uint32_t props;
    std::int32_t propCount;
    std::uint32_t name;
    std::uint32_t precalc;
    std::uint32_t flags;
};
static_assert(sizeof(RecvTable32)==20u && alignof(RecvTable32)==4u);
static_assert(sizeof(SendTable32)==20u && alignof(SendTable32)==4u);
static_assert(offsetof(RecvTable32,props)==0u &&
              offsetof(RecvTable32,propCount)==4u &&
              offsetof(RecvTable32,decoderAux)==8u &&
              offsetof(RecvTable32,name)==12u &&
              offsetof(RecvTable32,flags)==16u);
static_assert(offsetof(SendTable32,props)==0u &&
              offsetof(SendTable32,propCount)==4u &&
              offsetof(SendTable32,name)==8u &&
              offsetof(SendTable32,precalc)==12u &&
              offsetof(SendTable32,flags)==16u);

struct ClientRoots final {
    RecvTable32 roots[cat::kClientRoots];
    char names[cat::kClientRoots][sin_phase1839::kNameBytes];
    std::uint32_t totalDeclared;
    bool ready;
};
struct ServerRoots final {
    SendTable32 roots[cat::kServerRoots];
    char names[cat::kServerRoots][sin_phase1839::kNameBytes];
    std::uint32_t totalDeclared;
    bool ready;
};
enum class Status : std::uint32_t {
    Ok=0u,
    BadSnapshot=1u,
    AddressOverflow=2u,
    CatalogInvalid=3u,
    BadImage=4u
};
struct PairReport final {
    std::uint32_t matches;
    std::uint32_t clientOnly;
    std::uint32_t caseOnly;
    std::uint32_t equalCounts;
    std::uint32_t extraClientProps;
    std::uint32_t incompatible;
    bool matchesPhase1783;
};

inline bool CopyMetadataName(
    const char* source,char (&owned)[sin_phase1839::kNameBytes]) noexcept {
    std::memset(owned,0,sizeof(owned));
    if(source==nullptr)return false;
    bool sawEnd=false;
    for(std::size_t i=0u;i<sizeof(owned);++i) {
        const unsigned char ch=static_cast<unsigned char>(source[i]);
        if(ch==0u){sawEnd=i>0u;break;}
        if(ch<33u || ch>126u)return false;
        owned[i]=static_cast<char>(ch);
    }
    return sawEnd;
}

inline Status BuildClient(const sin_phase1839::Snapshot& source,
                          std::uint32_t base32,ClientRoots& target) noexcept {
    target.ready=false;
    target.totalDeclared=0u;
    if(!sin_phase1841::SourceSnapshot(source,false))
        return Status::BadSnapshot;
    std::uint32_t last=0u;
    if(!sin_phase1841::Relocated(
           base32,sizeof(target),sizeof(target)-1u,last))
        return Status::AddressOverflow;
    for(std::size_t i=0u;i<cat::kClientRoots;++i) {
        const auto& meta=cat::kRecvRoots[i];
        if(meta.declaredProps>4096u ||
           !CopyMetadataName(meta.name,target.names[i]))
            return Status::CatalogInvalid;
        auto& root=target.roots[i];
        root=RecvTable32{};
        root.propCount=static_cast<std::int32_t>(meta.declaredProps);
        if(!sin_phase1841::Relocated(
               base32,sizeof(target),
               offsetof(ClientRoots,names)+i*sin_phase1839::kNameBytes,
               root.name))
            return Status::AddressOverflow;
        target.totalDeclared+=meta.declaredProps;
    }
    target.ready=true;
    return Status::Ok;
}
inline Status BuildServer(const sin_phase1839::Snapshot& source,
                          std::uint32_t base32,ServerRoots& target) noexcept {
    target.ready=false;
    target.totalDeclared=0u;
    if(!sin_phase1841::SourceSnapshot(source,true))
        return Status::BadSnapshot;
    std::uint32_t last=0u;
    if(!sin_phase1841::Relocated(
           base32,sizeof(target),sizeof(target)-1u,last))
        return Status::AddressOverflow;
    for(std::size_t i=0u;i<cat::kServerRoots;++i) {
        const auto& meta=cat::kSendRoots[i];
        if(meta.declaredProps>4096u ||
           !CopyMetadataName(meta.name,target.names[i]))
            return Status::CatalogInvalid;
        auto& root=target.roots[i];
        root=SendTable32{};
        root.propCount=static_cast<std::int32_t>(meta.declaredProps);
        if(!sin_phase1841::Relocated(
               base32,sizeof(target),
               offsetof(ServerRoots,names)+i*sin_phase1839::kNameBytes,
               root.name))
            return Status::AddressOverflow;
        target.totalDeclared+=meta.declaredProps;
    }
    target.ready=true;
    return Status::Ok;
}
inline bool ValidateClient(const ClientRoots& image,
                           std::uint32_t base32) noexcept {
    if(!image.ready || image.totalDeclared!=939u)return false;
    std::uint32_t sum=0u;
    for(std::size_t i=0u;i<cat::kClientRoots;++i) {
        const auto& root=image.roots[i];
        std::uint32_t expected=0u;
        if(!sin_phase1841::Relocated(
               base32,sizeof(image),
               offsetof(ClientRoots,names)+i*sin_phase1839::kNameBytes,
               expected))return false;
        if(!sin_phase1841::EqFoldAscii(image.names[i],
                                      cat::kRecvRoots[i].name) ||
           std::strcmp(image.names[i],cat::kRecvRoots[i].name)!=0 ||
           root.name!=expected ||
           root.props!=0u || root.decoderAux!=0u || root.flags!=0u ||
           root.propCount!=cat::kRecvRoots[i].declaredProps)
            return false;
        sum+=static_cast<std::uint32_t>(root.propCount);
    }
    return sum==image.totalDeclared;
}
inline bool ValidateServer(const ServerRoots& image,
                           std::uint32_t base32) noexcept {
    if(!image.ready || image.totalDeclared!=858u)return false;
    std::uint32_t sum=0u;
    for(std::size_t i=0u;i<cat::kServerRoots;++i) {
        const auto& root=image.roots[i];
        std::uint32_t expected=0u;
        if(!sin_phase1841::Relocated(
               base32,sizeof(image),
               offsetof(ServerRoots,names)+i*sin_phase1839::kNameBytes,
               expected))return false;
        if(std::strcmp(image.names[i],cat::kSendRoots[i].name)!=0 ||
           root.name!=expected ||
           root.props!=0u || root.precalc!=0u || root.flags!=0u ||
           root.propCount!=cat::kSendRoots[i].declaredProps)
            return false;
        sum+=static_cast<std::uint32_t>(root.propCount);
    }
    return sum==image.totalDeclared;
}
/*
 * Source-only 164-class SendTable/RecvTable pairing. This knows the
 * source class-name ordinal from Phase1782 and maps it to the client
 * class ordinal from Phase1696. It does NOT prove that nested
 * RecvProps/SendProps, callbacks, wire bits or table flattening match.
 */
inline PairReport PairCatalogs(const sin_phase1839::Snapshot& client,
                               const sin_phase1839::Snapshot& server) noexcept {
    PairReport out{};
    if(!sin_phase1841::SourceSnapshot(client,false) ||
       !sin_phase1841::SourceSnapshot(server,true))return out;
    bool usedClient[cat::kClientRoots]={};
    for(std::size_t i=0u;i<cat::kServerRoots;++i) {
        std::size_t found=cat::kClientRoots;
        bool ambiguous=false;
        for(std::size_t j=0u;j<cat::kClientRoots;++j) {
            if(sin_phase1841::EqFoldAscii(
                server.rows[i].name,client.rows[j].name)) {
                if(found<cat::kClientRoots){ambiguous=true;break;}
                found=j;
            }
        }
        if(found==cat::kClientRoots || ambiguous) {
            ++out.incompatible;
            continue;
        }
        usedClient[found]=true;
        ++out.matches;
        const auto& send=cat::kSendRoots[i];
        const auto& recv=cat::kRecvRoots[found];
        if(!sin_phase1841::EqFoldAscii(send.name,recv.name)) {
            ++out.incompatible;
        } else {
            if(std::strcmp(send.name,recv.name)!=0)++out.caseOnly;
            if(recv.declaredProps==send.declaredProps)
                ++out.equalCounts;
            else if(recv.declaredProps==send.declaredProps+1u)
                ++out.extraClientProps;
            else ++out.incompatible;
        }
    }
    for(const bool used:usedClient)if(!used)++out.clientOnly;
    out.matchesPhase1783=
        out.matches==164u && out.clientOnly==27u && out.caseOnly==1u &&
        out.equalCounts==157u && out.extraClientProps==7u &&
        out.incompatible==0u;
    return out;
}
} // namespace sin_phase1842
