#pragma once
// Phase1833: source-authenticated original 2006 PE32 client.dll
// VClient011::Init AFTER required MatSystemHardwareConfig012.
// This is a SELECTED source-gate reconstruction, NOT the entire
// original 1220-byte Init or a game-executable client.dll.
//
// Five original mandatory DIRECT BOOL functions, plus one
// REQUIRED original MatSystemSurface003 native virtual slot+0x08:
//   0x240FE39B -> 0x24164120     AppSystem connection
//   0x240FE3B9 -> 0x2417F680     material bootstrap (0x800, material)
//   0x240FE3C7 -> 0x241EDFB0     engine-factory connection
//   0x240FE3E6 -> virtual +0x08  "MatSystemSurface003", required EAX
//   0x240FE4B3 -> 0x24156860     late systems BOOL gate
//   0x240FE540 -> 0x24182C60     second Init stack-arg BOOL gate
//
// Original contains multiple UNMODELED extra calls between
// material config, the fifth and sixth gates and final return.
// Normal model FAILS CLOSED at first omitted source code; only an
// EXPLICIT SYNTHETIC-only mode can check later gates and source
// success exit. Never claim a working original-free client.dll.
//
// Last source 3 static getter funcs are COMPLETE 6B MOV EAX,RET,
// their objects passed to vtable+0x24 at 3 original sites.
// Original guest source pointers are INERT uint32_t labels.
#include <array>
#include <cstddef>
#include <cstdint>

namespace sin_compat::original_client_post_material_gates_phase1833 {
inline constexpr std::uint32_t kOriginalFullClientInitVA=0x240FE0E0u;
inline constexpr std::size_t kOriginalFullClientInitBytes=1220u;
inline constexpr std::uint32_t kOriginalClientFailExitVA=0x240FE59Eu;
inline constexpr std::uint32_t kOriginalClientTrueExitVA=0x240FE595u;
inline constexpr std::uint32_t kOriginalClientInitReturnBytes=12u;
inline constexpr std::uint32_t kOriginalRequiredMaterialConfigGlobalVA=0x2433F6A4u;
inline constexpr std::uint32_t kOriginalRequiredMaterialGlobalVA=0x2433F69Cu;
inline constexpr std::uint32_t kOriginalSurfaceNameVA=0x24296900u;
inline constexpr char kOriginalSurfaceVersion[]="MatSystemSurface003";
inline constexpr std::uint32_t kOriginalSurfaceStoreVA=0x2433F6D0u;
inline constexpr std::uint32_t kOriginalSurfaceVirtualByteOffset=0x08u;
inline constexpr std::uint32_t kOriginalSurfaceQuerySite=0x240FE3E6u;
inline constexpr std::uint32_t kOriginalSurfaceCheckVA=0x240FE3EBu;
inline constexpr std::uint32_t kOriginalFirstOmittedSideEffectsVA=0x240FE377u;
inline constexpr std::uint32_t kOriginalAfterSurfaceUnmodeledVA=0x240FE3F6u;
inline constexpr std::uint32_t kOriginalRegistrationProviderGlobalVA=0x242FF470u;
inline constexpr std::uint32_t kOriginalRegistrationProviderVtableVA=0x242A6828u;
inline constexpr std::uint32_t kOriginalRegisterVirtualByteOffset=0x24u;
inline constexpr std::uint32_t kOriginalFinalHelperCallVA=0x240FE590u;
inline constexpr std::uint32_t kOriginalFinalHelperVA=0x240FCDD0u;
inline constexpr std::uint32_t kOriginalMaterialSizeArgument=0x800u;
inline constexpr std::size_t kOriginalStaticGetterCount=3u;
struct DirectGate {
    std::uint32_t originalCallsiteVA;
    std::uint32_t originalTargetVA;
    std::uint32_t originalTestVA;
    const char* originalMeaning;
};
inline constexpr std::array<DirectGate,5u> kDirectGates{{
    {0x240FE39Bu,0x24164120u,0x240FE3A0u,"AppSystem Connect"},
    {0x240FE3B9u,0x2417F680u,0x240FE3BEu,"material 0x800 Init"},
    {0x240FE3C7u,0x241EDFB0u,0x240FE3CFu,"engine factory connection"},
    {0x240FE4B3u,0x24156860u,0x240FE4B8u,"client late subsystem Init"},
    {0x240FE540u,0x24182C60u,0x240FE548u,"second Init arg bridge"}
}};
struct Getter {
    std::uint32_t originalCallsiteVA;
    std::uint32_t originalGetterVA;
    std::uint32_t originalReturnStaticObjectVA;
    std::uint32_t originalVirtualCallsiteVA;
};
inline constexpr std::array<Getter,kOriginalStaticGetterCount> kOriginalGetters{{
    {0x240FE554u,0x241ACF50u,0x242FF474u,0x240FE560u},
    {0x240FE56Bu,0x2418D1C0u,0x24374290u,0x240FE577u},
    {0x240FE581u,0x241DAB30u,0x2431CD70u,0x240FE58Du}
}};
enum class Code :std::uint8_t {
    MissingOriginalFactoryContext,
    UnimplementedOriginalSideEffectsBeforeGate,
    OriginalRequiredDirectBoolFailed,
    OriginalSurfaceInterfaceMissing,
    UnimplementedOriginalSideEffectsAfterSurface,
    UnimplementedOriginalLateSideEffects,
    SyntheticHostRefusedRequiredCall,
    SyntheticHostRefusedStaticRegistration,
    SyntheticSourceReachedOriginalClientTrueExit,
};
enum class Stage :std::uint8_t {
    None, BeforeFirstOriginalGate,
    RequiredDirectBool, SurfaceVersion,
    SourceUnmodeledPostSurface,
    SourceUnmodeledLateSystemSetup,
    FinalThreeStaticRegistrationObjects,
    LastNonBoolHelper,
    SelectedOriginalClientTrueExit
};
struct Result {
    Code code=Code::MissingOriginalFactoryContext;
    Stage stage=Stage::None;
    std::uint32_t sourceFailureVA=kOriginalFirstOmittedSideEffectsVA;
    std::uint32_t originalSurfacePointerToken=0u;
    std::size_t sourceDirectBoolCalls=0u;
    std::size_t sourceVirtualRequiredQueries=0u;
    std::size_t sourceStaticGettersUsed=0u;
    std::size_t sourceRegistrationVtableCalls=0u;
    bool sourceSelectedReturnWouldBeTrue=false;
    bool fullOriginalClientInitReconstructed=false;
    bool independentWindowsClientRunnable=false;
};
class IHost {
public:
    virtual ~IHost()=default;
    // The host is REQUIRED to supply a source-correct external
    // BOOL result. It never directly calls original function VAs.
    // 0x2417F680 receives 0x800 + material system pointer token.
    // 0x241EDFB0 receives ORIGINAL engine factory token.
    // 0x24182C60 receives original SECOND Init argument token.
    virtual bool SyntheticOriginalDirectBoolCall(
        std::uint32_t originalSourceCallsiteVA,
        std::uint32_t originalTargetVA,
        std::uint32_t originalArgToken,
        std::uint32_t originalSecondArgToken,
        bool& originalReturnAL) noexcept=0;
    // Original obtains object via 0x24001040 +4, virtual+8.
    // The original version must equal "MatSystemSurface003".
    virtual bool SyntheticSurfaceVirtualSlotTwo(
        const char* exactVersion,std::uint32_t& resultToken) noexcept=0;
    virtual bool StoreOriginalGlobal(
        std::uint32_t originalGlobalVA,
        std::uint32_t sourceToken) noexcept=0;
    // Source getter returns static object pointer token to
    // original provider global 0x242FF470's virtual +0x24.
    virtual bool SyntheticRegisterStaticObject(
        std::uint32_t originalSourceVirtualCallVA,
        std::uint32_t originalStaticObjectVA) noexcept=0;
    // Source 0x240FE590 calls 0x240FCDD0 directly, but DOES NOT
    // check returned AL before original success exit.
    virtual bool SyntheticFinalSideEffect(
        std::uint32_t originalSourceFunctionVA) noexcept=0;
};
inline Result RunSelectedSource(IHost& host,
    std::uint32_t originalEngineFactory,
    std::uint32_t originalSecondInitArgument,
    std::uint32_t originalMaterialSystem,
    bool explicitSyntheticBypassOfUnmodeledOriginalSideEffects=false) noexcept {
    Result r{};
    if(!originalEngineFactory || !originalMaterialSystem) {
        r.code=Code::MissingOriginalFactoryContext;
        return r;
    }
    // Original native function at 0x240FE377 occurs immediately
    // after required MaterialHardwareConfig012. Other Source
    // startup methods 0x240FE382,388,393 run before gate0.
    // Without explicit synthetic bypass we NEVER skip them.
    r.code=Code::UnimplementedOriginalSideEffectsBeforeGate;
    r.stage=Stage::BeforeFirstOriginalGate;
    if(!explicitSyntheticBypassOfUnmodeledOriginalSideEffects)return r;
    for(std::size_t i=0u;i<3u;++i) {
        const auto& g=kDirectGates[i];
        r.stage=Stage::RequiredDirectBool;
        r.sourceFailureVA=g.originalCallsiteVA;
        bool passed=false;
        const std::uint32_t a=i==1u?
            kOriginalMaterialSizeArgument:
            i==2u?originalEngineFactory:0u;
        const std::uint32_t b=i==1u?originalMaterialSystem:0u;
        if(!host.SyntheticOriginalDirectBoolCall(
               g.originalCallsiteVA,g.originalTargetVA,a,b,passed)) {
            r.code=Code::SyntheticHostRefusedRequiredCall;
            return r;
        }
        ++r.sourceDirectBoolCalls;
        if(!passed) {
            r.code=Code::OriginalRequiredDirectBoolFailed;
            return r;
        }
    }
    r.stage=Stage::SurfaceVersion;
    r.sourceFailureVA=kOriginalSurfaceQuerySite;
    std::uint32_t surface=0u;
    if(!host.SyntheticSurfaceVirtualSlotTwo(kOriginalSurfaceVersion,surface)) {
        r.code=Code::SyntheticHostRefusedRequiredCall;
        return r;
    }
    ++r.sourceVirtualRequiredQueries;
    r.originalSurfacePointerToken=surface;
    if(!host.StoreOriginalGlobal(kOriginalSurfaceStoreVA,surface)) {
        r.code=Code::SyntheticHostRefusedRequiredCall;
        return r;
    }
    if(!surface) {
        r.code=Code::OriginalSurfaceInterfaceMissing;
        return r;
    }
    // Even in explicit synthetic mode all middle source calls
    // 0x240FE3F6..0x240FE4B2 remain UNMODELED, not executed.
    r.stage=Stage::SourceUnmodeledPostSurface;
    r.code=Code::UnimplementedOriginalSideEffectsAfterSurface;
    r.sourceFailureVA=kOriginalAfterSurfaceUnmodeledVA;
    if(!explicitSyntheticBypassOfUnmodeledOriginalSideEffects)return r;
    for(std::size_t i=3u;i<5u;++i) {
        const auto& g=kDirectGates[i];
        r.stage=Stage::RequiredDirectBool;
        r.sourceFailureVA=g.originalCallsiteVA;
        bool passed=false;
        const std::uint32_t arg=i==4u?originalSecondInitArgument:0u;
        if(!host.SyntheticOriginalDirectBoolCall(
               g.originalCallsiteVA,g.originalTargetVA,arg,0u,passed)) {
            r.code=Code::SyntheticHostRefusedRequiredCall;
            return r;
        }
        ++r.sourceDirectBoolCalls;
        if(!passed) {
            r.code=Code::OriginalRequiredDirectBoolFailed;
            return r;
        }
    }
    // More original actions occur between the late bool gates
    // and three singleton registrations. Test-only mode treats
    // them as external dependencies, never claims implementation.
    r.stage=Stage::SourceUnmodeledLateSystemSetup;
    r.code=Code::UnimplementedOriginalLateSideEffects;
    r.sourceFailureVA=0x240FE54Cu;
    if(!explicitSyntheticBypassOfUnmodeledOriginalSideEffects)return r;
    r.stage=Stage::FinalThreeStaticRegistrationObjects;
    for(const auto& item:kOriginalGetters) {
        r.sourceFailureVA=item.originalVirtualCallsiteVA;
        ++r.sourceStaticGettersUsed;
        if(!host.SyntheticRegisterStaticObject(
               item.originalVirtualCallsiteVA,item.originalReturnStaticObjectVA)) {
            r.code=Code::SyntheticHostRefusedStaticRegistration;
            return r;
        }
        ++r.sourceRegistrationVtableCalls;
    }
    r.stage=Stage::LastNonBoolHelper;
    r.sourceFailureVA=kOriginalFinalHelperCallVA;
    if(!host.SyntheticFinalSideEffect(kOriginalFinalHelperVA)) {
        r.code=Code::SyntheticHostRefusedRequiredCall;
        return r;
    }
    r.stage=Stage::SelectedOriginalClientTrueExit;
    r.code=Code::SyntheticSourceReachedOriginalClientTrueExit;
    r.sourceFailureVA=0u;
    r.sourceSelectedReturnWouldBeTrue=true;
    return r;
}
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(!CanPublishRetailModules());
} // namespace
