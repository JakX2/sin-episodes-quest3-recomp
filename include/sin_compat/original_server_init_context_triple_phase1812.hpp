#pragma once
// Phase1812: complete source-authenticated 2006 PE32 server Init
// context-triple writer 0x22263C30 and reader 0x22263C50.
// These are 30B / 31B original native x86 functions, decompiled
// as three 32-bit pointer-token loads/stores. Original pointer
// values are INERT labels here: NEVER call/interpret as pointers.
#include <cstddef>
#include <cstdint>

namespace sin_compat::original_server_init_context_triple_phase1812 {
inline constexpr std::uint32_t kWriterVA=0x22263C30u;
inline constexpr std::uint32_t kWriterBytes=30u;
inline constexpr std::uint32_t kReaderVA=0x22263C50u;
inline constexpr std::uint32_t kReaderBytes=31u;
inline constexpr std::uint32_t kOriginalServerInitCallsite=0x221E782Au;
inline constexpr std::uint32_t kOriginalCallerTriplePrepareVA=0x221E7815u;
inline constexpr std::uint32_t kOriginalServerInitVA=0x221E7640u;
inline constexpr std::uint32_t kEngineFactoryGlobal=0x2257F18Cu;
inline constexpr std::uint32_t kSecondInitArgGlobal=0x2257F190u;
inline constexpr std::uint32_t kFilesystemFactoryGlobal=0x2257F194u;
inline constexpr std::uint32_t kGlobalLocations[3u]={
    kEngineFactoryGlobal,kSecondInitArgGlobal,kFilesystemFactoryGlobal
};

// Original x86 caller writes these three words on its stack before
// passing one pointer to the 30B source writer. Source third stack
// argument to ServerGameDLL003 Init is a SEPARATE filesystem factory.
struct InitContext final {
    std::uint32_t engineFactoryToken=0u;
    std::uint32_t secondInitArgumentToken=0u;
    std::uint32_t filesystemFactoryToken=0u;
};
static_assert(sizeof(InitContext)==12u);
static_assert(offsetof(InitContext,engineFactoryToken)==0u);
static_assert(offsetof(InitContext,secondInitArgumentToken)==4u);
static_assert(offsetof(InitContext,filesystemFactoryToken)==8u);
static_assert(kSecondInitArgGlobal-kEngineFactoryGlobal==4u);
static_assert(kFilesystemFactoryGlobal-kEngineFactoryGlobal==8u);

class HostMemory {
public:
    virtual ~HostMemory()=default;
    virtual bool StoreOriginalGlobal(std::uint32_t sourceVA,
                                     std::uint32_t token) noexcept=0;
    virtual bool ReadOriginalGlobal(std::uint32_t sourceVA,
                                    std::uint32_t& token) noexcept=0;
};
enum class Status : std::uint8_t {
    Complete=0u,HostWriteFailed=1u,HostReadFailed=2u,InvalidHostInput=3u
};
struct Result final {
    Status status=Status::InvalidHostInput;
    std::size_t visited=0u;
    std::uint32_t failedGlobalVA=0u;
};

// Original 30-byte writer's semantic order is: read source words
// +0,+4,+8; write each to original fixed globals in that order.
// A host callback failure has no source analogue, so this safe
// model stops immediately and deliberately preserves earlier
// committed writes, rather than inventing rollback.
inline Result TryStore(HostMemory& memory,const InitContext* context) noexcept {
    if(!context)return {Status::InvalidHostInput,0u,0u};
    const std::uint32_t source[3u]={
        context->engineFactoryToken,
        context->secondInitArgumentToken,
        context->filesystemFactoryToken
    };
    for(std::size_t i=0u;i<3u;++i) {
        if(!memory.StoreOriginalGlobal(kGlobalLocations[i],source[i]))
            return {Status::HostWriteFailed,i,kGlobalLocations[i]};
    }
    return {Status::Complete,3u,0u};
}
// Original 31-byte reader recovers those three original global
// DWORDs into caller-provided +0,+4,+8. We protect the host from
// partial outputs if a simulated memory read fails: this is an
// ADDED host guarantee, not an original retail x86 invariant.
inline Result TryLoad(HostMemory& memory,InitContext* output) noexcept {
    if(!output)return {Status::InvalidHostInput,0u,0u};
    InitContext candidate{};
    std::uint32_t words[3u]{};
    for(std::size_t i=0u;i<3u;++i) {
        if(!memory.ReadOriginalGlobal(kGlobalLocations[i],words[i]))
            return {Status::HostReadFailed,i,kGlobalLocations[i]};
    }
    candidate={words[0u],words[1u],words[2u]};
    *output=candidate;
    return {Status::Complete,3u,0u};
}
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(!CanPublishRetailModules());
} // namespace
