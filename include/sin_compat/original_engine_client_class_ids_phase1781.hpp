#pragma once
// Phase1781: source-authenticated engine.dll 0x20007C30 client class-ID
// assignment from server ClassInfo sequence. This is a safe, host-owned
// ASCII-name model; not the native 2006 PE32 engine or networking ABI.
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace sin_compat::original_engine_client_class_ids_phase1781 {

inline constexpr std::uint32_t kSourceAssignVA=0x20007C30u;
inline constexpr std::size_t kSourceAssignBytes=283u;
inline constexpr std::uint32_t kSourceCompareVA=0x20268E83u;
inline constexpr std::uint32_t kSourceAsciiCompareVA=0x20269380u;
inline constexpr std::uint32_t kSourceServerClassInfosOffset=0x41E0u;
inline constexpr std::uint32_t kSourceServerClassCountOffset=0x41E4u;
inline constexpr std::uint32_t kSourceServerInfoStride=0x10u;
inline constexpr std::uint32_t kSourceServerInfoClientPointerOffset=0u;
inline constexpr std::uint32_t kSourceServerInfoClassNameOffset=4u;
inline constexpr std::uint32_t kSourceServerInfoTableNameOffset=8u;
inline constexpr std::uint32_t kSourceClientClassNameOffset=8u;
inline constexpr std::uint32_t kSourceClientRecvTableOffset=0x0Cu;
inline constexpr std::uint32_t kSourceClientClassNextOffset=0x10u;
inline constexpr std::uint32_t kSourceClientClassIdOffset=0x14u;
inline constexpr std::uint32_t kSourceRecvTableNameOffset=0x0Cu;
inline constexpr std::size_t kHostMaxServerClasses=1024u; // safety, not a source bound

struct HostClientClass final {
    std::string networkName;
    std::string recvTableName;
    std::int32_t assignedServerClassId=-1; // host unknown, not retail .data
};
struct HostServerClassInfo final {
    std::string networkName;
    std::string sendTableName;
};
enum class Error:std::uint8_t {
    None, TooManyServerClasses, MissingServerClassName,
    MissingServerTableName, DuplicateServerClassName,
    InvalidClientName, DuplicateClientName, MissingClientTableName,
    DataTableMismatch
};
struct Result final {
    Error error=Error::None;
    std::size_t matched=0u;
    std::size_t missingClientClasses=0u;
    std::size_t asciiCaseFoldedMatches=0u;
    std::vector<std::string> missingServerNames;
    bool ok() const noexcept {return error==Error::None;}
    bool complete() const noexcept {
        return ok() && missingClientClasses==0u;
    }
};
constexpr char FoldAscii(char v) noexcept {
    return v>='A'&&v<='Z'?static_cast<char>(v+('a'-'A')):v;
}
inline bool EqualAsciiFolded(const std::string& a,
                            const std::string& b) noexcept {
    if(a.size()!=b.size())return false;
    for(std::size_t i=0u;i<a.size();++i)
        if(FoldAscii(a[i])!=FoldAscii(b[i]))return false;
    return true;
}
inline bool IsAscii(const std::string& text) noexcept {
    for(const unsigned char c:text)
        if(c==0u || c>0x7Fu)return false;
    return true;
}

// The original 283B engine routine compares using its own locale-aware
// _stricmp-like CRT function and writes classId immediately on a match.
// This host model intentionally restricts to ASCII, refuses ambiguity,
// and stages changes TRANSACTIONALLY so a mismatch cannot partially
// corrupt the externally supplied metadata. These are host safety
// differences. The original source logs and skips unknown server classes.
inline Result TryAssign(
        std::vector<HostClientClass>& clientClasses,
        const std::vector<HostServerClassInfo>& serverClasses) {
    Result out{};
    if(serverClasses.size()>kHostMaxServerClasses) {
        out.error=Error::TooManyServerClasses;return out;
    }
    for(std::size_t i=0u;i<clientClasses.size();++i) {
        const auto& client=clientClasses[i];
        if(client.networkName.empty()||!IsAscii(client.networkName)) {
            out.error=Error::InvalidClientName;return out;
        }
        if(client.recvTableName.empty()||!IsAscii(client.recvTableName)) {
            out.error=Error::MissingClientTableName;return out;
        }
        for(std::size_t j=0u;j<i;++j)
            if(EqualAsciiFolded(clientClasses[j].networkName,
                                client.networkName)) {
                out.error=Error::DuplicateClientName;return out;
            }
    }
    for(std::size_t i=0u;i<serverClasses.size();++i) {
        if(serverClasses[i].networkName.empty() ||
           !IsAscii(serverClasses[i].networkName)) {
            out.error=Error::MissingServerClassName;return out;
        }
        if(serverClasses[i].sendTableName.empty() ||
           !IsAscii(serverClasses[i].sendTableName)) {
            out.error=Error::MissingServerTableName;return out;
        }
        for(std::size_t j=0u;j<i;++j)
            if(EqualAsciiFolded(serverClasses[j].networkName,
                                serverClasses[i].networkName)) {
                out.error=Error::DuplicateServerClassName;return out;
            }
    }
    std::vector<std::int32_t> stagedIds(clientClasses.size(),-1);
    for(std::size_t serverIndex=0u;serverIndex<serverClasses.size();
        ++serverIndex) {
        const auto& server=serverClasses[serverIndex];
        std::size_t matching=clientClasses.size();
        for(std::size_t clientIndex=0u;clientIndex<clientClasses.size();
            ++clientIndex) {
            if(EqualAsciiFolded(server.networkName,
                                clientClasses[clientIndex].networkName)) {
                matching=clientIndex;break;
            }
        }
        if(matching==clientClasses.size()) {
            ++out.missingClientClasses;
            out.missingServerNames.push_back(server.networkName);
            continue; // source warns; it does not abort class-ID matching
        }
        const auto& client=clientClasses[matching];
        if(!EqualAsciiFolded(server.sendTableName,client.recvTableName)) {
            out.error=Error::DataTableMismatch;return out;
        }
        if(server.networkName!=client.networkName ||
           server.sendTableName!=client.recvTableName)
            ++out.asciiCaseFoldedMatches;
        stagedIds[matching]=static_cast<std::int32_t>(serverIndex);
        ++out.matched;
    }
    for(std::size_t i=0u;i<clientClasses.size();++i)
        clientClasses[i].assignedServerClassId=stagedIds[i];
    return out;
}
inline constexpr bool CanEnableRetailClassIDs() noexcept {return false;}
static_assert(kSourceServerInfoStride==16u);
static_assert(!CanEnableRetailClassIDs());

} // namespace
