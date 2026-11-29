#pragma once
// Phase1830: source-exact ORIGINAL 2006 PE32 SiN server GameDLL Init
// FINAL tail after all THREE required BOOL gates return true.
//
// The verified original 875-byte ServerGameDLL003 Init from
// 0x221E7640 always RETURNS AL=1 at two tail exits:
// 0x221E7978 (original 0x510-byte alloc nonnull) and
// 0x221E7997 (original alloc null). Unconditional original
// ServerUploadGameStats001 virtual slot +0x04 runs on BOTH.
//
// The original code also performs ONE OPTIONAL engine factory
// request for VDebugOverlay003; null is NOT an abort.
// Optional 0x510-byte allocation, construct with native 0x220CB5D0,
// cached singleton global 0x2254B888, then stats vslot1.
//
// This reconstructs the explicit source steps with host-provided
// real interface/allocator callbacks, but NEVER pretends to implement
// the constructor/allocator internals or invoke original game code.
// Original 2006 x86 pointers/labels are inert 32-bit uints.
#include "sin_compat/original_module_init_phase658.hpp"
#include <cstddef>
#include <cstdint>

namespace sin_compat::original_server_init_final_tail_phase1830 {
namespace prefix=original_module_init_phase658;

inline constexpr std::uint32_t kOriginalFullServerInitVA=0x221E7640u;
inline constexpr std::size_t kOriginalFullServerInitBytes=875u;
inline constexpr std::uint32_t kOriginalLastMandatoryGateBranchVA=0x221E7940u;
inline constexpr std::uint32_t kOriginalDebugFactoryCallVA=0x221E7949u;
inline constexpr std::uint32_t kOriginalDebugFactoryNameVA=0x224428B8u;
inline constexpr char kOptionalDebugInterface[]="VDebugOverlay003";
inline constexpr std::uint32_t kOriginalDebugInterfaceGlobalVA=0x225721CCu;
inline constexpr std::uint32_t kOriginalAllocationCallVA=0x221E7955u;
inline constexpr std::uint32_t kOriginalAllocationBytes=0x510u;
inline constexpr std::uint32_t kOriginalConstructorCallVA=0x221E7963u;
inline constexpr std::uint32_t kOriginalConstructorFunctionVA=0x220CB5D0u;
inline constexpr std::uint32_t kOriginalAllocatedObjectGlobalVA=0x2254B888u;
inline constexpr std::uint32_t kOriginalGameStatsInterfaceGlobalVA=0x22572194u;
inline constexpr std::uint32_t kOriginalGameStatsVirtualByteOffset=0x04u;
inline constexpr std::uint32_t kOriginalGameStatsSuccessBranchCallVA=0x221E7975u;
inline constexpr std::uint32_t kOriginalGameStatsNoAllocBranchCallVA=0x221E7994u;
inline constexpr std::uint32_t kOriginalAllocSuccessExitVA=0x221E7978u;
inline constexpr std::uint32_t kOriginalAllocFailedExitVA=0x221E7997u;
inline constexpr std::uint32_t kOriginalCommonFalseExitVA=0x221E79A1u;
inline constexpr std::uint32_t kOriginalStackCleanupBytes=0x10u;

enum class Code :std::uint8_t {
    InvalidEngineContext,
    DebugInterfaceFactoryHostFailure,
    DebugInterfaceGlobalStoreHostFailure,
    AllocationHostFailure,
    ConstructorHostFailure,
    ObjectGlobalStoreHostFailure,
    GameStatsProviderUnavailable,
    GameStatsVirtualHostFailure,
    SourceSuccessfulTrue
};
enum class Stage :std::uint8_t {
    None, OptionalDebugOverlayFactory,
    StoreOptionalDebugOverlay, AllocateObject,
    ConstructObject, StoreAllocatedObject,
    GameStatsSlotOne, OriginalNativeReturnTrue
};
struct Result final {
    Code code=Code::InvalidEngineContext;
    Stage stage=Stage::None;
    std::uint32_t sourceErrorVA=kOriginalDebugFactoryCallVA;
    std::uint32_t originalDebugOverlayToken=0u;
    std::uint32_t sourceAllocationToken=0u;
    std::uint32_t reconstructedObjectToken=0u;
    std::size_t sourceGlobalWrites=0u;
    std::size_t sourceGameStatsVirtualCalls=0u;
    bool optionalDebugOverlayWasNull=false;
    bool originalNativeAllocationWasNull=false;
    bool originalSourceReturnedAL=false;
    bool sourceReachedNativeTrueExit=false;
    std::uint32_t selectedOriginalReturnVA=0u;
    bool completeOriginalGameDllReconstruction=false;
    bool originalEngineBootProven=false;
};
class IHost {
public:
    virtual ~IHost()=default;
    // Test/owner host handles actual original required factory
    // external dependency. FileSystem original count already
    // verified in the Phase658 prefix and not queried here.
    virtual bool OriginalEngineFactoryQuery(
        std::uint32_t engineFactoryToken,const char* version,
        std::uint32_t& resultToken) noexcept=0;
    virtual bool StoreOriginalGlobal(
        std::uint32_t globalVA,std::uint32_t token) noexcept=0;
    virtual bool OriginalAllocate(
        std::uint32_t bytes,std::uint32_t& allocationToken) noexcept=0;
    virtual bool OriginalConstruct_220CB5D0(
        std::uint32_t allocationToken,
        std::uint32_t& objectToken) noexcept=0;
    // This original source interface was acquired as a REQUIRED
    // engine factory query in Phase658. Method at byte offset +4
    // is called even if our object allocation returns null.
    virtual bool OriginalGameStatsVirtualSlotOne(
        std::uint32_t uploadInterfaceToken) noexcept=0;
};
inline Result Run(IHost& host,std::uint32_t engineFactory,
                  std::uint32_t sourceGameStatsInterfaceToken) noexcept {
    Result r{};
    if(!engineFactory || !sourceGameStatsInterfaceToken)return r;
    r.stage=Stage::OptionalDebugOverlayFactory;
    std::uint32_t debugOverlay=0u;
    if(!host.OriginalEngineFactoryQuery(
            engineFactory,kOptionalDebugInterface,debugOverlay)) {
        r.code=Code::DebugInterfaceFactoryHostFailure;
        return r;
    }
    r.originalDebugOverlayToken=debugOverlay;
    r.optionalDebugOverlayWasNull=debugOverlay==0u;
    r.stage=Stage::StoreOptionalDebugOverlay;
    r.sourceErrorVA=kOriginalDebugFactoryCallVA;
    if(!host.StoreOriginalGlobal(kOriginalDebugInterfaceGlobalVA,debugOverlay)) {
        r.code=Code::DebugInterfaceGlobalStoreHostFailure;
        return r;
    }
    ++r.sourceGlobalWrites;
    r.stage=Stage::AllocateObject;
    r.sourceErrorVA=kOriginalAllocationCallVA;
    std::uint32_t allocation=0u;
    if(!host.OriginalAllocate(kOriginalAllocationBytes,allocation)) {
        r.code=Code::AllocationHostFailure;
        return r;
    }
    r.sourceAllocationToken=allocation;
    r.originalNativeAllocationWasNull=allocation==0u;
    std::uint32_t constructed=0u;
    if(allocation) {
        r.stage=Stage::ConstructObject;
        r.sourceErrorVA=kOriginalConstructorCallVA;
        if(!host.OriginalConstruct_220CB5D0(allocation,constructed)) {
            r.code=Code::ConstructorHostFailure;
            return r;
        }
    }
    r.reconstructedObjectToken=constructed;
    r.stage=Stage::StoreAllocatedObject;
    r.sourceErrorVA=allocation?
        kOriginalConstructorCallVA:kOriginalAllocatedObjectGlobalVA;
    if(!host.StoreOriginalGlobal(kOriginalAllocatedObjectGlobalVA,constructed)) {
        r.code=Code::ObjectGlobalStoreHostFailure;
        return r;
    }
    ++r.sourceGlobalWrites;
    r.stage=Stage::GameStatsSlotOne;
    r.sourceErrorVA=allocation?
        kOriginalGameStatsSuccessBranchCallVA:
        kOriginalGameStatsNoAllocBranchCallVA;
    if(!host.OriginalGameStatsVirtualSlotOne(sourceGameStatsInterfaceToken)) {
        r.code=Code::GameStatsVirtualHostFailure;
        return r;
    }
    ++r.sourceGameStatsVirtualCalls;
    r.stage=Stage::OriginalNativeReturnTrue;
    r.code=Code::SourceSuccessfulTrue;
    r.originalSourceReturnedAL=true;
    r.sourceReachedNativeTrueExit=true;
    r.selectedOriginalReturnVA=allocation?
        kOriginalAllocSuccessExitVA:kOriginalAllocFailedExitVA;
    // This only reconstructs selected original source control flow.
    // The full engine-facing GameDLL still has unimplemented statics,
    // error handling, original x87 bytes, client game lifecycle, etc.
    return r;
}
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(!CanPublishRetailModules());
} // namespace
