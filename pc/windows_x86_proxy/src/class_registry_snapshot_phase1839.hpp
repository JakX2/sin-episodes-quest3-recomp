#pragma once
/*
 * Phase1839: original-engine class-list diagnostic in OWNED native memory.
 *
 * The 2006 PE32 original's ClientClass and ServerClass fields have
 * different layouts. This portable C++17 scanner reads each original
 * object via a deliberately supplied 32-bit read callback. It never
 * modifies or returns an original game pointer and cannot be passed to
 * the Source networking engine as a replacement ClientClass/ServerClass.
 *
 * On success, the output contains only COPIED class name strings and
 * class ID integers. It contains NO original pointers, RecvTables,
 * SendTables, creators, entity objects or executable code.
 *
 * Source-derived manifest *ordered NAME* fingerprints (FNV-1a 64bit,
 * ASCII name followed by '\n' for each row):
 * client: research/manifests/original_client_class_catalog_phase1696.tsv
 * server: research/manifests/original_server_source_class_ids_phase1782.csv
 * These constants are metadata parity witnesses, NOT security hashes.
 * The production bridge separately pins the entire original DLL SHA256.
 *
 * Bounded, fail-closed readers and transactional output are host-side
 * safety measures, NOT inferred behavior of the original engine.
 */
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_phase1839 {

inline constexpr std::size_t kMaxClasses = 1024u;
inline constexpr std::size_t kMaxServerClasses = 512u;
inline constexpr std::size_t kNameBytes = 48u;
inline constexpr std::size_t kSourceClientCount = 191u;
inline constexpr std::size_t kSourceServerCount = 164u;
inline constexpr std::uint64_t kSourceClientNameHash = UINT64_C(0x7dbc1bbbc23b6321);
inline constexpr std::uint64_t kSourceServerNameHash = UINT64_C(0x3149c2365e39f4fe);
inline constexpr std::uint64_t kFNVOffset = UINT64_C(14695981039346656037);
inline constexpr std::uint64_t kFNVPrime = UINT64_C(1099511628211);

enum class Status : std::uint32_t {
    Ok=0u,
    Empty=1u,
    Unreadable=2u,
    InvalidName=3u,
    DuplicateNode=4u,
    DuplicateName=5u,
    LimitExceeded=6u,
    InvalidInput=7u
};

struct Row final {
    char name[kNameBytes];
    std::int32_t classId;
};

struct Snapshot final {
    std::size_t count;
    std::uint64_t orderedNameHash;
    bool sourceManifestMatches;
    bool serverIdsSequential;
    Row rows[kMaxClasses];
};

/* Synthetic hosts can map invented 32-bit addresses to host memory.
 * Production uses VirtualQuery + memcpy against original engine memory.
 * Every memory access goes through this callback, including names.
 */
using ReadFn = bool (*)(void *ctx,std::uint32_t address,
                        void *output,std::size_t bytes);

inline bool TryAdd(std::uint32_t base,std::uint32_t offset,
                   std::uint32_t& result) noexcept {
    if(base>UINT32_MAX-offset)return false;
    result=base+offset;
    return true;
}
inline bool ReadWord(ReadFn reader,void *ctx,std::uint32_t base,
                     std::uint32_t offset,std::uint32_t& value) {
    std::uint32_t address=0;
    return TryAdd(base,offset,address) &&
           reader(ctx,address,&value,sizeof(value));
}
inline std::uint64_t Mix(std::uint64_t hash,unsigned char byte) noexcept {
    return (hash ^ static_cast<std::uint64_t>(byte))*kFNVPrime;
}

/* Source client:
 *  0 creator, +4 event creator, +8 network name, +12 RecvTable,
 * +16 next ClientClass, +20 signed classId, total 24 bytes.
 * Source server:
 *  0 network name, +4 SendTable, +8 next ServerClass,
 * +12 signed classId, +16 initialized flag, total 20 bytes.
 *
 * This scans *only* names, next, IDs. The other fields are deliberately
 * not copied or exposed. A malformed structure never publishes output.
 */
inline Status Capture(std::uint32_t head,bool server,
                      ReadFn reader,void *readerContext,
                      Snapshot& output) {
    /* On failure, count is zero. Partial rows must not be interpreted
     * as a successfully published class registry.
     */
    output.count=0;
    output.orderedNameHash=0;
    output.sourceManifestMatches=false;
    output.serverIdsSequential=false;
    if(reader==nullptr)return Status::InvalidInput;
    if(head==0u)return Status::Empty;

    const std::size_t bound=server?kMaxServerClasses:kMaxClasses;
    const std::uint32_t nameOffset=server?0u:8u;
    const std::uint32_t nextOffset=server?8u:16u;
    const std::uint32_t idOffset=server?12u:20u;
    std::uint32_t visited[kMaxClasses]={0u};
    std::size_t count=0u;
    auto node=head;
    auto hash=kFNVOffset;
    bool idsSequential=true;
    while(node!=0u) {
        if(count==bound)return Status::LimitExceeded;
        if((node&3u)!=0u)return Status::InvalidInput;
        for(std::size_t i=0u;i<count;++i)
            if(visited[i]==node)return Status::DuplicateNode;
        visited[count]=node;
        std::uint32_t namePtr=0u;
        std::uint32_t next=0u;
        std::uint32_t rawId=0u;
        if(!ReadWord(reader,readerContext,node,nameOffset,namePtr) ||
           !ReadWord(reader,readerContext,node,nextOffset,next) ||
           !ReadWord(reader,readerContext,node,idOffset,rawId))
            return Status::Unreadable;
        if(namePtr==0u)return Status::InvalidName;
        Row row{};
        bool terminated=false;
        for(std::size_t ch=0u;ch<kNameBytes;++ch) {
            std::uint32_t address=0u;
            char byte=0;
            if(!TryAdd(namePtr,static_cast<std::uint32_t>(ch),address) ||
               !reader(readerContext,address,&byte,1u))
                return Status::Unreadable;
            if(byte=='\0') {
                if(ch==0u)return Status::InvalidName;
                row.name[ch]='\0';
                terminated=true;
                break;
            }
            if(static_cast<unsigned char>(byte)<33u ||
               static_cast<unsigned char>(byte)>126u)
                return Status::InvalidName;
            row.name[ch]=byte;
            hash=Mix(hash,static_cast<unsigned char>(byte));
        }
        if(!terminated)return Status::InvalidName;
        hash=Mix(hash,static_cast<unsigned char>('\n'));
        for(std::size_t i=0u;i<count;++i)
            if(std::strcmp(output.rows[i].name,row.name)==0)
                return Status::DuplicateName;
        /* Equivalent DWORD bit pattern interpreted as signed classId. */
        static_assert(sizeof(row.classId)==sizeof(rawId));
        std::memcpy(&row.classId,&rawId,sizeof(row.classId));
        if(server && row.classId!=static_cast<std::int32_t>(count))
            idsSequential=false;
        output.rows[count]=row;
        ++count;
        node=next;
    }
    output.count=count;
    output.orderedNameHash=hash;
    output.sourceManifestMatches=
        count==(server?kSourceServerCount:kSourceClientCount) &&
        hash==(server?kSourceServerNameHash:kSourceClientNameHash);
    output.serverIdsSequential=server && idsSequential;
    return Status::Ok;
}
} // namespace sin_phase1839
