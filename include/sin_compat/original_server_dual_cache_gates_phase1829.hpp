#pragma once
// Phase1829: source-verified ORIGINAL 2006 PE32 SiN server DLL's
// TWO required BOOL GameDLLInit cache/repository initialization gates.
// They use identical 576-byte original function structural logic,
// different static owner addresses and cache names/versions.
//
// Original server Init:
//   0x221E7930 calls 10B gate 0x221AD8A0 ->
//                  576B cache reader 0x221AD3E0
//                  object 0x22503EE0 "scene.cache", version 3.
//   0x221E7939 calls 10B gate 0x22149B60 ->
//                  576B cache reader 0x221498C0
//                  object 0x224F0388 "modelsounds.cache", version 2.
//
// SOURCE FULL METHOD FAST PATH:
//   if object.initialized (+0x3D) return AL=1 (already).
//   set initialized (+0x3D)=1 BEFORE checking filename.
//   if not fileName/empty: print error and return AL=0.
//   callback at +0x40, when nonnull, returns version token at +0x44.
//   filesystem VFileSystem012 +0x08 Open(name,"rb","MOD").
//   IF OPEN RETURNS NULL: set object.needsRebuild(+0x3C)=1,
//      return AL=1 (cache-missing startup is VALID).
//   IF OPEN RETURNS NONNULL: MORE ORIGINAL PARSER CODE runs.
//      We MUST FAIL CLOSED instead of claiming parsed cache success.
//
// The host provider is a BOUNDED NO-OPEN probe for synthetic tests,
// not a replacement retail filesystem or actual Source DLL Open call.
// Original .text/.data VAs remain inert, never dereferenced.
#include <cstddef>
#include <cstdint>

namespace sin_compat::original_server_dual_cache_gates_phase1829 {
inline constexpr std::uint32_t kOriginalServerInitVA=0x221E7640u;
inline constexpr std::uint32_t kOriginalFirstBoolGateCallVA=0x221E7930u;
inline constexpr std::uint32_t kOriginalSecondBoolGateCallVA=0x221E7939u;
inline constexpr std::uint32_t kOriginalFirstGateWrapperVA=0x221AD8A0u;
inline constexpr std::uint32_t kOriginalSecondGateWrapperVA=0x22149B60u;
inline constexpr std::uint32_t kOriginalFirstReaderVA=0x221AD3E0u;
inline constexpr std::uint32_t kOriginalSecondReaderVA=0x221498C0u;
inline constexpr std::uint32_t kOriginalWrapperBytes=10u;
inline constexpr std::uint32_t kOriginalReaderBytes=576u;
inline constexpr std::uint32_t kOriginalFirstObjectVA=0x22503EE0u;
inline constexpr std::uint32_t kOriginalSecondObjectVA=0x224F0388u;
inline constexpr std::uint32_t kOriginalNameOffset=0x34u;
inline constexpr std::uint32_t kOriginalVersionOffset=0x38u;
inline constexpr std::uint32_t kOriginalNeedsRebuildOffset=0x3Cu;
inline constexpr std::uint32_t kOriginalInitializedOffset=0x3Du;
inline constexpr std::uint32_t kOriginalCallbackOffset=0x40u;
inline constexpr std::uint32_t kOriginalCallbackResultOffset=0x44u;
inline constexpr std::uint32_t kOriginalFileSystemGlobalVA=0x225721A4u;
inline constexpr std::uint32_t kOriginalOpenVirtualByteOffset=0x08u;
inline constexpr char kSourceFileMode[]="rb";
inline constexpr char kSourcePathId[]="MOD";
inline constexpr char kSceneCacheName[]="scene.cache";
inline constexpr char kModelSoundsCacheName[]="modelsounds.cache";

struct SourceGate final {
    std::uint32_t sourceWrapperVA;
    std::uint32_t sourceReaderVA;
    std::uint32_t sourceObjectVA;
    std::uint32_t sourceRequiredCallVA;
    const char* sourceName;
    std::uint32_t sourceFileVersion;
};
inline constexpr SourceGate kOriginalGates[2u]={
    {kOriginalFirstGateWrapperVA,kOriginalFirstReaderVA,
     kOriginalFirstObjectVA,kOriginalFirstBoolGateCallVA,
     kSceneCacheName,3u},
    {kOriginalSecondGateWrapperVA,kOriginalSecondReaderVA,
     kOriginalSecondObjectVA,kOriginalSecondBoolGateCallVA,
     kModelSoundsCacheName,2u}
};
struct SourceState final {
    bool initialized=false; // original source object BYTE+0x3D
    bool needsRebuild=false; // original source object BYTE+0x3C
    std::uint32_t callbackResult=0u; // source object DWORD+0x44
};
enum class Status :std::uint8_t {
    MissingFileIsOriginalSuccess,
    PreviouslyInitializedIsOriginalSuccess,
    OriginalInvalidRepositoryName,
    HostFilesystemUnavailable,
    HostOptionalCallbackRejected,
    PresentCacheNeedsUnimplementedParser
};
struct Result final {
    Status status=Status::HostFilesystemUnavailable;
    std::uint32_t sourceOwnerVA=0u;
    std::uint32_t originalCallsiteVA=0u;
    std::size_t sourceCacheIndex=0u;
    std::size_t filesystemOpenAttempts=0u;
    bool sourceFilenameValidated=false;
    bool sourceCallbackAttempted=false;
    bool sourceFileOpenReturnedNull=false;
    bool originalReturnAL=false;
    bool hasNotParsedOriginalCache=true;
    SourceState state{};
};
class IHost {
public:
    virtual ~IHost()=default;
    // The test host must return the PROBE OUTCOME without really
    // opening a resource. Original Source calls vtable+0x08
    // THISCALL with (fileName,"rb","MOD"), returns handle/null.
    // Test success means this host callback succeeded; presence
    // value indicates what the original Open would return.
    virtual bool ProbeOriginalFileOpen(
       const char* sourceName,const char* originalMode,
       const char* originalPathId,bool& present) noexcept=0;
    // Source object's optional function pointer at +0x40
    // returns DWORD stored by original at +0x44.
    virtual bool OriginalOptionalVersionCallback(
       std::uint32_t originalOwnerVA,std::uint32_t& result) noexcept=0;
};
inline bool HasName(const char* name) noexcept {
    return name && name[0]!='\0';
}
inline Result TryOriginalFastPath(
    IHost& host,const SourceGate& source,SourceState state,
    std::size_t originalOrderIndex,
    bool hasOptionalSourceCallback=false,
    const char* overrideName=nullptr) noexcept {
    Result r{};
    r.sourceOwnerVA=source.sourceObjectVA;
    r.originalCallsiteVA=source.sourceRequiredCallVA;
    r.sourceCacheIndex=originalOrderIndex;
    r.state=state;
    if(r.state.initialized) {
        r.status=Status::PreviouslyInitializedIsOriginalSuccess;
        r.originalReturnAL=true;
        return r;
    }
    // Source writes initialized=1 at +0x3D even before it tests
    // whether the filename is NULL or points to empty string.
    r.state.initialized=true;
    const char* name=overrideName?overrideName:source.sourceName;
    if(!HasName(name)) {
        r.status=Status::OriginalInvalidRepositoryName;
        return r; // source returns AL=0 despite +0x3D already set
    }
    r.sourceFilenameValidated=true;
    if(hasOptionalSourceCallback) {
        std::uint32_t token=0u;
        r.sourceCallbackAttempted=true;
        if(!host.OriginalOptionalVersionCallback(source.sourceObjectVA,token)) {
            r.status=Status::HostOptionalCallbackRejected;
            return r;
        }
        r.state.callbackResult=token;
    } else {
        r.state.callbackResult=0u;
    }
    bool filePresent=false;
    r.filesystemOpenAttempts=1u;
    if(!host.ProbeOriginalFileOpen(name,kSourceFileMode,
                                   kSourcePathId,filePresent)) {
        r.status=Status::HostFilesystemUnavailable;
        return r;
    }
    if(!filePresent) {
        // Original reader jumps to its 0x...5F7 or 0x...AD7
        // successful missing-file exit:
        // mov BYTE[this+0x3C],1; mov AL,1; RET.
        r.state.needsRebuild=true;
        r.sourceFileOpenReturnedNull=true;
        r.status=Status::MissingFileIsOriginalSuccess;
        r.originalReturnAL=true;
        return r;
    }
    // Opening an EXISTING file takes a complex format/version
    // parser. Do not equate opening successfully with full
    // original Init success. Native cache data is not parsed.
    r.status=Status::PresentCacheNeedsUnimplementedParser;
    return r;
}
struct DualResult final {
    Result scene{};
    Result modelSounds{};
    std::size_t sourceBooleanGatesReturnedTrue=0u;
    std::uint32_t failedOriginalGameDLLInitCallVA=0u;
    bool passedBothOriginalMissingFileFastPaths=false;
    bool completeOriginalGameDLLInit=false;
};
inline DualResult TryBothOriginalMissingFileFastPaths(
    IHost& host,SourceState sceneState={},SourceState soundsState={}) noexcept {
    DualResult r{};
    r.scene=TryOriginalFastPath(host,kOriginalGates[0],sceneState,0u);
    if(!r.scene.originalReturnAL) {
        r.failedOriginalGameDLLInitCallVA=kOriginalFirstBoolGateCallVA;
        return r;
    }
    ++r.sourceBooleanGatesReturnedTrue;
    r.modelSounds=TryOriginalFastPath(host,kOriginalGates[1],soundsState,1u);
    if(!r.modelSounds.originalReturnAL) {
        r.failedOriginalGameDLLInitCallVA=kOriginalSecondBoolGateCallVA;
        return r;
    }
    ++r.sourceBooleanGatesReturnedTrue;
    r.passedBothOriginalMissingFileFastPaths=true;
    return r;
}
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(!CanPublishRetailModules());
} // namespace
