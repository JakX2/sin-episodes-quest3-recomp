#pragma once
/*
 * Phase1841: independently BUILT original-shape 32-bit class descriptors,
 * but NEVER publish them to the Source engine.
 *
 * The original 2006 PE32 ClientClass is 24 bytes:
 *   creator +0, event creator +4, networkName +8, RecvTable +12,
 *   next +16, signed classId +20.
 * Original ServerClass is 20 bytes:
 *   networkName +0, SendTable +4, next +8, classId +12,
 *   initialized +16.
 *
 * These self-contained, relocatable images use explicit 32-bit fields
 * so both Linux 64-bit regression tests and MSVC Win32 production have
 * the IDENTICAL byte layout. For Win32 owners, "base32" can be the
 * actual address of a static owned image, giving native-size pointer
 * words that point ONLY into the image. For synthetic host tests, it
 * is an invented 32-bit address. No original DLL memory is referenced.
 *
 * All creator callbacks, RecvTables, SendTables remain ZERO, so these
 * descriptors ARE NOT ENGINE-USABLE and must NEVER be handed to
 * CreateInterface/GetAllClasses or network serialization. A host-side
 * candidate client->server ID join is separate from original engine
 * matched ClientClass class IDs and cannot validate Send/Recv tables.
 *
 * Production only consumes the Phase1839 bounded NAME+ID snapshot
 * already copied out of a whole-original SHA/vtable-authenticated DLL.
 */
#include "class_registry_snapshot_phase1839.hpp"
#include "source_server_class_names_phase1841.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_phase1841 {

inline constexpr std::size_t kClients=sin_phase1839::kSourceClientCount;
inline constexpr std::size_t kServers=sin_phase1839::kSourceServerCount;
inline constexpr std::int32_t kUnmatched=-1;

struct ClientClass32 final {
    std::uint32_t creator;
    std::uint32_t eventCreator;
    std::uint32_t networkName;
    std::uint32_t recvTable;
    std::uint32_t next;
    std::int32_t classId;
};
struct ServerClass32 final {
    std::uint32_t networkName;
    std::uint32_t sendTable;
    std::uint32_t next;
    std::int32_t classId;
    std::uint32_t initialized;
};
static_assert(sizeof(ClientClass32)==24u && alignof(ClientClass32)==4u,
              "native client class ABI must be exactly 24B, 4B-aligned");
static_assert(sizeof(ServerClass32)==20u && alignof(ServerClass32)==4u,
              "native server class ABI must be exactly 20B, 4B-aligned");
static_assert(offsetof(ClientClass32,networkName)==8u &&
              offsetof(ClientClass32,recvTable)==12u &&
              offsetof(ClientClass32,next)==16u &&
              offsetof(ClientClass32,classId)==20u,
              "original PE32 ClientClass field positions changed");
static_assert(offsetof(ServerClass32,networkName)==0u &&
              offsetof(ServerClass32,sendTable)==4u &&
              offsetof(ServerClass32,next)==8u &&
              offsetof(ServerClass32,classId)==12u &&
              offsetof(ServerClass32,initialized)==16u,
              "original PE32 ServerClass field positions changed");

struct ClientImage final {
    ClientClass32 nodes[kClients];
    char names[kClients][sin_phase1839::kNameBytes];
    /* The join is ONLY candidate metadata, NOT a Source classId. */
    std::int32_t candidateServerIds[kClients];
    std::uint32_t candidateMatched;
    std::uint64_t sourceNameOrderHash;
    bool ready;
};
struct ServerImage final {
    ServerClass32 nodes[kServers];
    char names[kServers][sin_phase1839::kNameBytes];
    std::uint64_t sourceNameOrderHash;
    bool sourceIdsAlreadySequential;
    bool ready;
};
enum class Status : std::uint32_t {
    Ok=0u,
    BadSourceSnapshot=1u,
    UnsupportedAddress=2u,
    InvalidName=3u,
    AmbiguousName=4u,
    UnmatchedServerCatalog=5u,
    InternalInvariant=6u
};

inline bool EqFoldAscii(const char* a,const char* b) noexcept {
    while(*a!='\0' && *b!='\0') {
        unsigned char aa=static_cast<unsigned char>(*a++);
        unsigned char bb=static_cast<unsigned char>(*b++);
        if(aa>='A' && aa<='Z')aa=static_cast<unsigned char>(aa+('a'-'A'));
        if(bb>='A' && bb<='Z')bb=static_cast<unsigned char>(bb+('a'-'A'));
        if(aa!=bb)return false;
    }
    return *a=='\0' && *b=='\0';
}
inline bool Relocated(std::uint32_t base,std::size_t whole,
                      std::size_t off,std::uint32_t& result) noexcept {
    if(base<0x10000u || (base&3u)!=0u || whole==0u ||
       whole>UINT32_MAX || base>UINT32_MAX-whole || off>=whole)
        return false;
    result=base+static_cast<std::uint32_t>(off);
    return true;
}
inline std::uint64_t HashOwnedNames(
    const char (*names)[sin_phase1839::kNameBytes],
    std::size_t count) noexcept {
    auto hash=sin_phase1839::kFNVOffset;
    for(std::size_t i=0u;i<count;++i) {
        const char* name=names[i];
        if(name[0]=='\0')return 0u;
        bool terminated=false;
        for(std::size_t j=0u;j<sin_phase1839::kNameBytes;++j) {
            const unsigned char ch=static_cast<unsigned char>(name[j]);
            if(ch==0u){terminated=true;break;}
            if(ch<33u || ch>126u)return 0u;
            hash=sin_phase1839::Mix(hash,ch);
        }
        if(!terminated)return 0u;
        hash=sin_phase1839::Mix(hash,static_cast<unsigned char>('\n'));
    }
    return hash;
}
inline bool ValidName(const char* name) noexcept {
    for(std::size_t i=0u;i<sin_phase1839::kNameBytes;++i) {
        const auto ch=static_cast<unsigned char>(name[i]);
        if(ch==0u)return i>0u;
        if(ch<33u || ch>126u)return false;
    }
    return false;
}
inline std::uint64_t HashNames(const sin_phase1839::Snapshot& snapshot) noexcept {
    auto hash=sin_phase1839::kFNVOffset;
    for(std::size_t i=0u;i<snapshot.count;++i) {
        const char* name=snapshot.rows[i].name;
        for(std::size_t j=0u;name[j]!='\0';++j)
            hash=sin_phase1839::Mix(hash,static_cast<unsigned char>(name[j]));
        hash=sin_phase1839::Mix(hash,static_cast<unsigned char>('\n'));
    }
    return hash;
}
inline bool SourceSnapshot(const sin_phase1839::Snapshot& s,bool server) noexcept {
    const std::size_t count=server?kServers:kClients;
    const auto expected=server?sin_phase1839::kSourceServerNameHash:
                               sin_phase1839::kSourceClientNameHash;
    if(s.count!=count || !s.sourceManifestMatches ||
       s.orderedNameHash!=expected)
        return false;
    for(std::size_t i=0u;i<count;++i) {
        if(!ValidName(s.rows[i].name))return false;
        for(std::size_t j=0u;j<i;++j)
            if(EqFoldAscii(s.rows[i].name,s.rows[j].name))return false;
    }
    return HashNames(s)==expected;
}
inline std::int32_t CandidateServerClassId(const char* name) noexcept {
    for(std::size_t i=0u;i<kServers;++i)
        if(EqFoldAscii(name,sin_phase1841_source_names::kServerClassNames[i]))
            return static_cast<std::int32_t>(i);
    return kUnmatched;
}

/* Once built, base32 MUST continue to refer to the current address of
 * this exact static image. Moving/reallocating the object invalidates
 * 32-bit offsets. Deliberately do not make a conversion-to-Source API.
 */
inline Status BuildClient(const sin_phase1839::Snapshot& source,
                          std::uint32_t base32,ClientImage& image) noexcept {
    image.ready=false;
    image.candidateMatched=0u;
    if(!SourceSnapshot(source,false))return Status::BadSourceSnapshot;
    std::uint32_t dummy=0u;
    if(!Relocated(base32,sizeof(image),sizeof(image)-1u,dummy))
        return Status::UnsupportedAddress;
    image.sourceNameOrderHash=source.orderedNameHash;
    for(std::size_t i=0u;i<kClients;++i) {
        auto& dst=image.nodes[i];
        dst=ClientClass32{}; // unresolved source callbacks and RecvTable MUST be NULL
        std::memcpy(image.names[i],source.rows[i].name,
                    sin_phase1839::kNameBytes);
        std::uint32_t address=0u;
        if(!Relocated(base32,sizeof(image),
                      offsetof(ClientImage,names)+
                      i*sin_phase1839::kNameBytes,address))
            return Status::UnsupportedAddress;
        dst.networkName=address;
        if(i+1u<kClients) {
            if(!Relocated(base32,sizeof(image),
                          offsetof(ClientImage,nodes)+(i+1u)*sizeof(ClientClass32),
                          address))return Status::UnsupportedAddress;
            dst.next=address;
        }
        dst.classId=source.rows[i].classId;
        image.candidateServerIds[i]=CandidateServerClassId(image.names[i]);
        if(image.candidateServerIds[i]!=kUnmatched)
            ++image.candidateMatched;
    }
    if(image.candidateMatched!=kServers)
        return Status::UnmatchedServerCatalog;
    image.ready=true;
    return Status::Ok;
}
inline Status BuildServer(const sin_phase1839::Snapshot& source,
                          std::uint32_t base32,ServerImage& image) noexcept {
    image.ready=false;
    if(!SourceSnapshot(source,true))return Status::BadSourceSnapshot;
    std::uint32_t dummy=0u;
    if(!Relocated(base32,sizeof(image),sizeof(image)-1u,dummy))
        return Status::UnsupportedAddress;
    image.sourceNameOrderHash=source.orderedNameHash;
    image.sourceIdsAlreadySequential=source.serverIdsSequential;
    for(std::size_t i=0u;i<kServers;++i) {
        if(!EqFoldAscii(source.rows[i].name,
                        sin_phase1841_source_names::kServerClassNames[i]))
            return Status::UnmatchedServerCatalog;
        auto& dst=image.nodes[i];
        dst=ServerClass32{}; // SendTable intentionally NULL
        std::memcpy(image.names[i],source.rows[i].name,
                    sin_phase1839::kNameBytes);
        std::uint32_t address=0u;
        if(!Relocated(base32,sizeof(image),
                      offsetof(ServerImage,names)+
                      i*sin_phase1839::kNameBytes,address))
            return Status::UnsupportedAddress;
        dst.networkName=address;
        if(i+1u<kServers) {
            if(!Relocated(base32,sizeof(image),
                          offsetof(ServerImage,nodes)+(i+1u)*sizeof(ServerClass32),
                          address))return Status::UnsupportedAddress;
            dst.next=address;
        }
        // Independent source-ID model verified postassignment by owner
        // Phase1840. NOT the original source's early unassigned ID.
        dst.classId=static_cast<std::int32_t>(i);
        // Original field +16 can be 0xFFFF preinit; our uninitialized
        // replacement is explicitly ZERO (not a fabricated state).
        dst.initialized=0u;
    }
    image.ready=true;
    return Status::Ok;
}
/* Testable invariant: every numeric pointer field points exclusively
 * into this owned image. Original creator/RecvTable/SendTable remain
 * explicitly absent. Do not dereference these words in 64-bit hosts.
 */
inline bool ValidateClient(const ClientImage& image,
                           std::uint32_t base32) noexcept {
    if(!image.ready || image.sourceNameOrderHash!=
                       sin_phase1839::kSourceClientNameHash ||
       image.candidateMatched!=kServers ||
       HashOwnedNames(image.names,kClients)!=
         sin_phase1839::kSourceClientNameHash)return false;
    std::size_t paired=0u;
    for(std::size_t i=0u;i<kClients;++i) {
        std::uint32_t expectedName=0u,expectedNext=0u;
        if(!Relocated(base32,sizeof(image),
                      offsetof(ClientImage,names)+
                      i*sin_phase1839::kNameBytes,expectedName) ||
           !ValidName(image.names[i]))
            return false;
        if(i+1u<kClients &&
           !Relocated(base32,sizeof(image),
                      offsetof(ClientImage,nodes)+(i+1u)*sizeof(ClientClass32),
                      expectedNext))return false;
        const auto& d=image.nodes[i];
        if(d.creator!=0u || d.eventCreator!=0u || d.recvTable!=0u ||
           d.networkName!=expectedName || d.next!=expectedNext)return false;
        if(CandidateServerClassId(image.names[i])!=image.candidateServerIds[i])
            return false;
        if(image.candidateServerIds[i]!=kUnmatched)++paired;
    }
    return paired==kServers;
}
inline bool ValidateServer(const ServerImage& image,
                           std::uint32_t base32) noexcept {
    if(!image.ready || image.sourceNameOrderHash!=
                       sin_phase1839::kSourceServerNameHash ||
       HashOwnedNames(image.names,kServers)!=
         sin_phase1839::kSourceServerNameHash)return false;
    for(std::size_t i=0u;i<kServers;++i) {
        std::uint32_t expectedName=0u,expectedNext=0u;
        if(!Relocated(base32,sizeof(image),
                      offsetof(ServerImage,names)+
                      i*sin_phase1839::kNameBytes,expectedName) ||
           !ValidName(image.names[i]))return false;
        if(i+1u<kServers &&
           !Relocated(base32,sizeof(image),
                      offsetof(ServerImage,nodes)+(i+1u)*sizeof(ServerClass32),
                      expectedNext))return false;
        const auto& d=image.nodes[i];
        if(d.sendTable!=0u || d.initialized!=0u ||
           d.networkName!=expectedName || d.next!=expectedNext ||
           d.classId!=static_cast<std::int32_t>(i) ||
           !EqFoldAscii(image.names[i],
                        sin_phase1841_source_names::kServerClassNames[i]))
            return false;
    }
    return true;
}
} // namespace sin_phase1841
