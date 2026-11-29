#pragma once
// Phase1824: original 2006 PE32 ServerGameDLL003 Init SOURCE ORDER
// composition of EXISTING reconstructed modules, not yet original
// executable-replacement DLL. Run only on a native Win32 x86
// SYNTHETIC provider fixture. Original executable pointer VAs are
// inert integers; this adapter never dereferences retail memory.
//
// Engine interface prefix Phase658 -> CPU math dispatch Phase1813 ->
// sine/gamma/exponent math Phase1818 -> factory context Phase1812 ->
// first game events source virtual+4 -> ConVar register/developer
// Phase1821 -> required sv_cheats Phase1820 -> original unimplemented
// registration block -> second event -> AutoGameSystem Phase660 ->
// two unimplemented native boolean gates. We FAIL CLOSED at each
// unimplemented original code boundary rather than returning success.
#if !defined(_WIN32) || (!defined(_M_IX86) && !defined(__i386__))
#error Phase1824 authentic native original server ABI composition requires Windows i386
#endif
#include "sin_compat/original_module_init_phase658.hpp"
#include "sin_compat/original_mathlib_cpu_dispatch_phase1813.hpp"
#include "sin_compat/original_gamma_numeric_host_phase1818.hpp"
#include "sin_compat/original_server_init_context_triple_phase1812.hpp"
#include "sin_compat/original_server_cvar_register_phase1821.hpp"
#include "sin_compat/original_server_autogamesystem_phase660.hpp"
#include "sin_compat/original_server_array_append_phase1825.hpp"
#include "sin_compat/original_server_static_getters_phase1826.hpp"
#include "sin_compat/original_server_dual_cache_gates_phase1829.hpp"
#include "sin_compat/original_server_init_final_tail_phase1830.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace sin_compat::original_server_init_composition_phase1824 {
namespace interface_prefix=original_module_init_phase658;
namespace cpu=original_mathlib_cpu_dispatch_phase1813;
namespace gamma_model=original_gamma_numeric_host_phase1818;
namespace context=original_server_init_context_triple_phase1812;
namespace convar=original_server_cvar_register_phase1821;
namespace events=original_server_events_svcheats_phase1820;
namespace systems=original_server_autogamesystem_phase660;
namespace append=original_server_array_append_phase1825;
namespace static_getters=original_server_static_getters_phase1826;
namespace cache=original_server_dual_cache_gates_phase1829;
namespace final_tail=original_server_init_final_tail_phase1830;

// COMPLETE original source 875-byte ServerGameDLL003::Init:
//   VA 0x221E7640, returns x86 RET 0x10.
// Selected source location anchors are verified against the full
// original owner private method in research phase1824 auditor.
inline constexpr std::uint32_t kOriginalInitVA=0x221E7640u;
inline constexpr std::size_t kOriginalInitBytes=875u;
inline constexpr std::uint32_t kMathBootstrapCallVA=0x221E7810u;
inline constexpr std::uint32_t kContextStoreCallVA=0x221E782Au;
inline constexpr std::uint32_t kFirstGameEventVirtualCallVA=0x221E783Fu;
inline constexpr std::uint32_t kCvarRegisterWrapperCallVA=0x221E7842u;
inline constexpr std::uint32_t kRequiredCheatsCallVA=0x221E784Cu;
inline constexpr std::uint32_t kFirstUnknownRegistrationVA=0x221E7861u;
inline constexpr std::uint32_t kSecondGameEventVirtualCallVA=0x221E7924u;
inline constexpr std::uint32_t kAutoGameSystemsCallVA=0x221E7927u;
inline constexpr std::uint32_t kUnknownBooleanGate1VA=0x221E7930u;
inline constexpr std::uint32_t kUnknownBooleanGate2VA=0x221E7939u;
inline constexpr std::uint32_t kNativeInitFailureVA=0x221E79A1u;
inline constexpr std::uint32_t kNativeInitSuccessVA=0x221E7978u;

// The original registration gap is 0x221E7861..0x221E7914.
// We have NOT reconstructed its full registration-object behavior.
// The explicit opt-in below is test-only and does NOT remove the gap.
enum class Code : std::uint8_t {
    InvalidSyntheticInput, PrefixFailed, CpuProbeUnavailable,
    GammaApproximationFailed, FactoryContextStoreFailed,
    GameEventProviderMissing, ConvarRegisterProviderFailed,
    MissingRequiredCheats, UnimplementedRegistrationGap,
    SourceSixArrayAppendsFailed, StaticObjectRegistrationFailed,
    AutoGameSystemsFailed,
    UnimplementedBooleanGates,
    CacheGateHostUnavailable, CacheGateRequiresUnimplementedParser,
    UnimplementedPostCacheTail,
    FinalTailHostUnavailable, FinalTailHostCallbackFailed,
    OriginalSelectedTailReconstructedNotRetailBoot
};
enum class Stage : std::uint8_t {
    None, RequiredInterfacesAndSoundEmitter,
    CpuDispatchSelection, MathTablesApproximate,
    ThreeFactoryContextGlobals, FirstGameEvent,
    ConvarRegisterAndDeveloper, RequiredSvCheats,
    RegistrationObjectsUnimplemented, SourceSixArrayAppends,
    StaticObjectRegistrations, SecondGameEvent, AutoGameSystems, TwoMoreRequiredBooleanGates,
    SourceDualCacheGates, PostCacheOriginalTail,
    OriginalSourceFinalTail
};
struct Dependencies final {
    interface_prefix::IHost& engineHost;
    gamma_model::HostWrite& mathHost;
    context::HostMemory& contextHost;
    systems::IHost& autoGameHost;

    void* syntheticEventProvider=nullptr;
    void* syntheticConvarHead=nullptr;
    void* syntheticEngineConvarProvider=nullptr;
    std::uint32_t engineFactoryToken=0u;
    std::uint32_t secondInitArgumentToken=0u;
    std::uint32_t filesystemFactoryToken=0u;
    std::uint32_t globalsToken=0u;
    cpu::CpuInfoInput syntheticCpuInformation{};
    cpu::AllowOptions sourceCpuAllowFlags{true,true,true,true};
    gamma_model::Inputs mathInputs{2.2f,2.2f,0.0f,2};
    // EXPLICIT SYNTHETIC TEST-ONLY BYPASS of the original
    // unimplemented 0x221E7861..0x221E7914 register-helper block.
    // False by default. Even if true, the result STILL refuses
    // full original Init success at the two unimplemented BOOL gates.
    bool exerciseLaterSyntheticStageDespiteMissingRegistrations=false;
    // Phase1825: ONLY in a separately opted-in synthetic bypass,
    // model the six ORIGINAL shared 23B array append calls. Their
    // original object-producing factories remain unimplemented,
    // so the supplied tokens MUST come from a synthetic fixture.
    bool exerciseSixSourceArrayAppendsSyntheticOnly=false;
    std::array<std::uint32_t,append::kSourceCalls> syntheticSixFactoryReturns{};
    // Phase1826: source getter return values are now known EXACTLY,
    // not invented synthetic tokens. Calls use a native x86 mock
    // vtable+0x24 dictionary provider and six existing Phase1825
    // appends, ONLY with explicit synthetic-constructor assertion.
    bool exerciseStaticGetterRegistrationSyntheticOnly=false;
    bool syntheticStaticObjectsConstructed=false;
    void* syntheticDictionaryProvider=nullptr;
    bool exerciseOriginalNoCacheFastPathsSyntheticOnly=false;
    cache::IHost* syntheticCacheFileProbe=nullptr;
    bool exerciseOriginalFinalTailSyntheticOnly=false;
    final_tail::IHost* syntheticFinalTailHost=nullptr;
    std::uint32_t sourceGameStatsInterfaceToken=0u;
};
struct Result final {
    Code code=Code::InvalidSyntheticInput;
    Stage stage=Stage::None;
    interface_prefix::Result prefix{};
    cpu::DispatchSelection cpuSelection{};
    gamma_model::Report gamma{};
    context::Result contextStore{};
    convar::RegistrationTrace convarRegistration{};
    events::LookupReport cheatsLookup{};
    systems::Result autoSystems{};
    append::Result sixSourceArrayAppends{};
    static_getters::Result staticObjectRegistrations{};
    cache::DualResult sourceCacheInitialization{};
    final_tail::Result sourceFinalTail{};
    bool syntheticSourceSelectivelyReachedOriginalTrueExit=false;
    std::uint32_t originalBlockedSiteVA=0u;
    std::size_t gameEventCalls=0u;
    bool gameEventFirstReturned=false;
    bool gameEventSecondReturned=false;
    bool virtualAutoSystemInitialized=false;
    bool gapsBypassedOnlyInSyntheticTest=false;
    bool originalInitReturnedSuccess=false;
    bool originalModuleRunnable=false;
};
class Composition final {
public:
    Result Run(const Dependencies& d) noexcept {
        Result r{};
        if(busy_ || d.engineFactoryToken==0u ||
           d.filesystemFactoryToken==0u || d.globalsToken==0u)
            return r;
        BusyGuard guard(busy_);
        r.stage=Stage::RequiredInterfacesAndSoundEmitter;
        interface_prefix::AcquirePrefix prefix(d.engineHost);
        r.prefix=prefix.run(
            interface_prefix::Role::Server,d.engineFactoryToken,
            d.filesystemFactoryToken,d.globalsToken);
        if(r.prefix.code!=interface_prefix::Code::PrefixAcquired) {
            r.code=Code::PrefixFailed;
            r.originalBlockedSiteVA=r.prefix.failed_site_va;
            return r;
        }
        // CPU dispatch pointer labels are host numbers only.
        r.stage=Stage::CpuDispatchSelection;
        if(!cpu::TrySelect(d.syntheticCpuInformation,
                           d.sourceCpuAllowFlags,r.cpuSelection)) {
            r.code=Code::CpuProbeUnavailable;
            r.originalBlockedSiteVA=kMathBootstrapCallVA;
            return r;
        }
        r.stage=Stage::MathTablesApproximate;
        r.gamma=gamma_model::Build(d.mathHost,d.mathInputs,true);
        if(r.gamma.status!=gamma_model::Status::Complete) {
            r.code=Code::GammaApproximationFailed;
            r.originalBlockedSiteVA=0x2226CDA0u;
            return r;
        }
        // This reconstructed table output DOES NOT prove the
        // original x87 full MathLib_Init succeeded or bitmatches.
        r.stage=Stage::ThreeFactoryContextGlobals;
        const context::InitContext contextWords{
            d.engineFactoryToken,d.secondInitArgumentToken,
            d.filesystemFactoryToken};
        r.contextStore=context::TryStore(d.contextHost,&contextWords);
        if(r.contextStore.status!=context::Status::Complete) {
            r.code=Code::FactoryContextStoreFailed;
            r.originalBlockedSiteVA=kContextStoreCallVA;
            return r;
        }
        const auto load=events::SyntheticSlot<events::LoadEventsFn>(
            d.syntheticEventProvider,events::kOriginalEventLoadVirtualByteOffset/4u);
        if(!load) {
            r.code=Code::GameEventProviderMissing;
            r.stage=Stage::FirstGameEvent;
            r.originalBlockedSiteVA=kFirstGameEventVirtualCallVA;
            return r;
        }
        // The original does not test the two game-event load
        // BOOL results immediately, so neither is a hard gate.
        r.stage=Stage::FirstGameEvent;
        r.gameEventFirstReturned=load(
            d.syntheticEventProvider,events::kEngineEventResource);
        ++r.gameEventCalls;
        r.stage=Stage::ConvarRegisterAndDeveloper;
        r.convarRegistration=convar::RunRegisterAndDeveloper(
            d.syntheticConvarHead,d.syntheticEngineConvarProvider);
        if(!r.convarRegistration.developerLookupCalled ||
           r.convarRegistration.hostCycleGuardTriggered) {
            r.code=Code::ConvarRegisterProviderFailed;
            r.originalBlockedSiteVA=kCvarRegisterWrapperCallVA;
            return r;
        }
        r.stage=Stage::RequiredSvCheats;
        r.cheatsLookup=events::FindSyntheticNamedNode(
            d.syntheticConvarHead,events::kRequiredCheatName);
        if(!r.cheatsLookup.selected) {
            r.code=Code::MissingRequiredCheats;
            r.originalBlockedSiteVA=kRequiredCheatsCallVA;
            return r;
        }
        // Exactly here the original begins many unmodeled system
        // helper/registry calls. In production we STOP before
        // the second event. Not claiming the handlers ran.
        r.stage=Stage::RegistrationObjectsUnimplemented;
        r.code=Code::UnimplementedRegistrationGap;
        r.originalBlockedSiteVA=kFirstUnknownRegistrationVA;
        if(!d.exerciseLaterSyntheticStageDespiteMissingRegistrations)
            return r;
        r.gapsBypassedOnlyInSyntheticTest=true;
        if(d.exerciseStaticGetterRegistrationSyntheticOnly) {
            r.stage=Stage::StaticObjectRegistrations;
            r.staticObjectRegistrations=
                static_getters::RegisterOriginalStaticObjects(
                    d.syntheticDictionaryProvider,d.autoGameHost,
                    d.syntheticStaticObjectsConstructed);
            if(r.staticObjectRegistrations.code!=
                static_getters::Code::SelectedSourceRegistered) {
                r.code=Code::StaticObjectRegistrationFailed;
                r.originalBlockedSiteVA=
                    r.staticObjectRegistrations.failedSourceVA;
                return r;
            }
        } else if(d.exerciseSixSourceArrayAppendsSyntheticOnly) {
            r.stage=Stage::SourceSixArrayAppends;
            r.sixSourceArrayAppends=append::AppendSix(
                d.autoGameHost,d.syntheticSixFactoryReturns);
            if(r.sixSourceArrayAppends.code!=append::Code::Completed) {
                r.code=Code::SourceSixArrayAppendsFailed;
                r.originalBlockedSiteVA=
                    r.sixSourceArrayAppends.failedSourceCallsiteVA;
                return r;
            }
        }
        r.stage=Stage::SecondGameEvent;
        r.gameEventSecondReturned=load(
            d.syntheticEventProvider,events::kModEventResource);
        ++r.gameEventCalls;
        r.stage=Stage::AutoGameSystems;
        systems::AutoGameSystems all(d.autoGameHost);
        r.autoSystems=all.initialize_all();
        if(r.autoSystems.code!=systems::Code::Completed) {
            r.code=Code::AutoGameSystemsFailed;
            r.originalBlockedSiteVA=kAutoGameSystemsCallVA;
            return r;
        }
        r.virtualAutoSystemInitialized=true;
        // Phase1829 original-missing-file branch: original 576B
        // scene.cache and modelsounds.cache Init source returns AL=1
        // if filesystem Open(name,rb,MOD) returns NULL. Real
        // present-file parser remains unknown and refuses success.
        if(d.exerciseOriginalNoCacheFastPathsSyntheticOnly) {
            r.stage=Stage::SourceDualCacheGates;
            if(!d.syntheticCacheFileProbe) {
                r.code=Code::CacheGateHostUnavailable;
                r.originalBlockedSiteVA=kUnknownBooleanGate1VA;
                return r;
            }
            r.sourceCacheInitialization=
                cache::TryBothOriginalMissingFileFastPaths(
                    *d.syntheticCacheFileProbe);
            if(!r.sourceCacheInitialization.passedBothOriginalMissingFileFastPaths) {
                r.code=Code::CacheGateRequiresUnimplementedParser;
                r.originalBlockedSiteVA=
                    r.sourceCacheInitialization.failedOriginalGameDLLInitCallVA;
                return r;
            }
            // Phase1830 source: optional VDebugOverlay003, native
            // 0x510-byte alloc, constructor on nonnull, then stats
            // virtual+0x04 and original return AL=1 in BOTH branches.
            r.stage=Stage::PostCacheOriginalTail;
            r.code=Code::UnimplementedPostCacheTail;
            r.originalBlockedSiteVA=0x221E7942u;
            if(!d.exerciseOriginalFinalTailSyntheticOnly)return r;
            if(!d.syntheticFinalTailHost || !d.sourceGameStatsInterfaceToken) {
                r.code=Code::FinalTailHostUnavailable;
                return r;
            }
            r.stage=Stage::OriginalSourceFinalTail;
            r.sourceFinalTail=final_tail::Run(*d.syntheticFinalTailHost,
                d.engineFactoryToken,d.sourceGameStatsInterfaceToken);
            if(r.sourceFinalTail.code!=final_tail::Code::SourceSuccessfulTrue) {
                r.code=Code::FinalTailHostCallbackFailed;
                r.originalBlockedSiteVA=r.sourceFinalTail.sourceErrorVA;
                return r;
            }
            r.code=Code::OriginalSelectedTailReconstructedNotRetailBoot;
            r.originalBlockedSiteVA=0u;
            r.syntheticSourceSelectivelyReachedOriginalTrueExit=true;
            // originalInitReturnedSuccess MUST remain false. The
            // true AL exit here is SOURCE TEST CONTROL FLOW only.
            return r;
        }
        r.stage=Stage::TwoMoreRequiredBooleanGates;
        r.code=Code::UnimplementedBooleanGates;
        r.originalBlockedSiteVA=kUnknownBooleanGate1VA;
        return r;
    }
private:
    struct BusyGuard final {
        bool& active;
        explicit BusyGuard(bool& b) noexcept:active(b){active=true;}
        ~BusyGuard() noexcept {active=false;}
    };
    bool busy_=false;
};
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(!CanPublishRetailModules());
static_assert(kFirstGameEventVirtualCallVA<kCvarRegisterWrapperCallVA &&
              kCvarRegisterWrapperCallVA<kRequiredCheatsCallVA &&
              kRequiredCheatsCallVA<kFirstUnknownRegistrationVA &&
              kFirstUnknownRegistrationVA<kSecondGameEventVirtualCallVA &&
              kSecondGameEventVirtualCallVA<kAutoGameSystemsCallVA &&
              kAutoGameSystemsCallVA<kUnknownBooleanGate1VA &&
              kUnknownBooleanGate1VA<kUnknownBooleanGate2VA);
} // namespace
