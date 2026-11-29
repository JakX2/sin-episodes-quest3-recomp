// Phase1824: original 875-byte server Init exact selected-source order.
//
// This native Win32 x86 regression connects the *actual* existing
// reconstructed Phase658,1813,1818,1812,1820/21,660 C++ modules in
// one fixture. All providers and guest addresses are SYNTHETIC.
// The original retail engine/game binaries are NEVER loaded.
//
// Every test MUST fail-closed at an unimplemented original source
// gate; zero tests may report a working GameDLLInit or playable DLL.
#include "sin_compat/original_server_init_composition_phase1824.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace compose=sin_compat::original_server_init_composition_phase1824;
namespace prefix=sin_compat::original_module_init_phase658;
namespace gamma_model=sin_compat::original_gamma_numeric_host_phase1818;
namespace cpu=sin_compat::original_mathlib_cpu_dispatch_phase1813;
namespace ctx=sin_compat::original_server_init_context_triple_phase1812;
namespace systems=sin_compat::original_server_autogamesystem_phase660;

struct InterfaceHost final:prefix::IHost {
    std::unordered_map<std::uint32_t,std::uint32_t> words{};
    std::size_t queries=0u;
    std::size_t failAt=static_cast<std::size_t>(-1);
    std::uint32_t expectedEngineFactory=0x10010010u;
    std::uint32_t expectedFilesystemFactory=0x20020020u;
    bool emitterSuccess=true;
    bool factoryOrderCorrect=true;
    bool soundCalled=false;
    bool factory_call(prefix::Factory provenance,std::uint32_t token,
                     const char* name,std::uint32_t& result) override {
        const auto manifest=prefix::original_manifest(prefix::Role::Server);
        if(queries>=manifest.count)return false;
        const auto& spec=manifest.queries[queries];
        if(std::strcmp(name,spec.name)!=0 ||
           provenance!=spec.factory ||
           token!=(provenance==prefix::Factory::Engine?
                    expectedEngineFactory:expectedFilesystemFactory))
            factoryOrderCorrect=false;
        result=queries==failAt?0u:static_cast<std::uint32_t>(
            0x30000000u+static_cast<std::uint32_t>(queries)*0x100u);
        ++queries;
        return true;
    }
    bool write_u32(std::uint32_t va,std::uint32_t value) override {
        words[va]=value;
        return true;
    }
    bool sound_emitter_slot_zero(std::uint32_t emitterVA,
        std::uint32_t engineFactory,bool& success) override {
        soundCalled=true;
        assert(emitterVA!=0u && engineFactory==expectedEngineFactory);
        success=emitterSuccess;
        return true;
    }
    bool material_hardware_slot_eight(std::uint32_t,const char*,
        std::uint32_t&) override {
        // Original SERVER must NEVER enter this CLIENT-only callback.
        assert(false);
        return false;
    }
};
struct MathHost final:gamma_model::HostWrite {
    gamma_model::layout::HostImage image{};
    std::size_t writes=0u;
    std::size_t failAt=static_cast<std::size_t>(-1);
    bool Store(std::uint32_t va,std::uint32_t bytes,
               std::uint32_t bits) noexcept override {
        if(writes==failAt)return false;
        if(!image.WriteWord(va,bytes,bits))return false;
        ++writes;
        return true;
    }
};
struct ContextHost final:ctx::HostMemory {
    std::array<std::uint32_t,3u> words{};
    std::size_t writes=0u;
    std::size_t failAt=static_cast<std::size_t>(-1);
    bool StoreOriginalGlobal(std::uint32_t va,
                             std::uint32_t value) noexcept override {
        const auto index=writes;
        if(index>=3u||va!=ctx::kGlobalLocations[index]||
           index==failAt)return false;
        words[index]=value;
        ++writes;
        return true;
    }
    bool ReadOriginalGlobal(std::uint32_t va,
                            std::uint32_t& value) noexcept override {
        for(std::size_t i=0u;i<3u;++i)
            if(va==ctx::kGlobalLocations[i]) {
                value=words[i];
                return true;
            }
        return false;
    }
};
struct AutoHost final:systems::IHost {
    std::unordered_map<std::uint32_t,std::uint32_t> words{
        {systems::kPendingHeadVA,0u},
        {systems::kCountVA,1u},
        {systems::kArrayVA,0x50010000u},
        {systems::kCapacityVA,7u},
        {0x50010000u,0x50020000u}
    };
    std::uint8_t initialized=0u;
    std::size_t virtualCalls=0u;
    std::size_t insertCalls=0u;
    std::size_t failInsertAt=static_cast<std::size_t>(-1);
    bool enableSyntheticInsertion=false;
    bool virtualSuccess=true;
    bool read_u8(std::uint32_t va,std::uint8_t& value) override {
        if(va!=systems::kInitFlagVA)return false;
        value=initialized;return true;
    }
    bool read_u32(std::uint32_t va,std::uint32_t& value) override {
        const auto found=words.find(va);
        if(found==words.end())return false;
        value=found->second;return true;
    }
    bool write_u8(std::uint32_t va,std::uint8_t value) override {
        if(va!=systems::kInitFlagVA)return false;
        initialized=value;return true;
    }
    bool write_u32(std::uint32_t va,std::uint32_t value) override {
        words[va]=value;return true;
    }
    bool grow_original_221f51a0(std::uint32_t,
                                std::uint32_t) override {
        assert(false);return false;
    }
    bool insert_original_221f54f0(std::uint32_t owner,
        std::uint32_t index,std::uint32_t object) override {
        if(!enableSyntheticInsertion)return false;
        assert(owner==systems::kArrayVA);
        const auto call=insertCalls++;
        if(call==failInsertAt)return false;
        assert(index==words[systems::kCountVA] && index<7u);
        const auto base=words[systems::kArrayVA];
        words[base+index*4u]=object;
        words[systems::kCountVA]=index+1u;
        return true;
    }
    bool warn_duplicate_original(std::uint32_t) override {
        assert(false);return false;
    }
    bool virtual_init_slot_zero(std::uint32_t object,
                                bool& al) override {
        assert(object==0x50020000u || enableSyntheticInsertion);
        ++virtualCalls;al=virtualSuccess;
        return true;
    }
};
struct FakeEvents final {
    explicit FakeEvents(std::vector<std::string>& log):messages(&log){}
    virtual void Unsupported() noexcept {}
    virtual bool LoadEvents(const char* path) noexcept {
        messages->emplace_back(std::string("event:")+path);
        return false; // original ignores both immediate BOOL results
    }
    std::vector<std::string>* messages;
};
struct FakeConvarNode final {
    explicit FakeConvarNode(std::vector<std::string>& log)
        :messages(&log){}
    virtual void Unsupported0() noexcept {}
    virtual void Unsupported1() noexcept {}
    virtual void Unsupported2() noexcept {}
    virtual void Unsupported3() noexcept {}
    virtual const char* GetName() noexcept {return name;}
    virtual void Unsupported5() noexcept {}
    virtual void Unsupported6() noexcept {}
    virtual void Unsupported7() noexcept {}
    virtual void Register() noexcept {
        messages->emplace_back(std::string("register:")+name);
    }
    FakeConvarNode* next=nullptr; // exact native C++ x86 byte+4
    const char* name="unknown";
    std::vector<std::string>* messages=nullptr;
};
struct FakeDictionary final {
    explicit FakeDictionary(std::vector<std::uint32_t>& log)
        :calls(&log){}
    virtual void Unsupported0() noexcept {}
    virtual void Unsupported1() noexcept {}
    virtual void Unsupported2() noexcept {}
    virtual void Unsupported3() noexcept {}
    virtual void Unsupported4() noexcept {}
    virtual void Unsupported5() noexcept {}
    virtual void Unsupported6() noexcept {}
    virtual void Unsupported7() noexcept {}
    virtual void Unsupported8() noexcept {}
    virtual void RegisterStaticSourceObject(void* opaque) noexcept {
        assert(opaque!=nullptr);
        calls->push_back(compose::events::PointerToken(opaque));
    }
    std::vector<std::uint32_t>* calls;
};
struct FakeEngineConvar final {
    explicit FakeEngineConvar(std::vector<std::string>& log)
        :messages(&log){}
    virtual void Unsupported0() noexcept {}
    virtual void Unsupported1() noexcept {}
    virtual void Unsupported2() noexcept {}
    virtual void* GetDeveloper(const char* key) noexcept {
        messages->emplace_back(std::string("convar:")+key);
        return exposeDeveloper?static_cast<void*>(&devToken):nullptr;
    }
    std::vector<std::string>* messages;
    std::uint32_t devToken=0x71717171u;
    bool exposeDeveloper=true;
};
static_assert(sizeof(void*)==4u);
static_assert(sizeof(FakeEvents)==8u);
static_assert(sizeof(FakeConvarNode)==16u);
static_assert(sizeof(FakeEngineConvar)==16u);
static_assert(sizeof(FakeDictionary)==8u);

struct FakeCacheProbe final:compose::cache::IHost {
    bool scenePresent=false;
    bool soundsPresent=false;
    std::size_t opens=0u;
    bool ProbeOriginalFileOpen(
        const char* name,const char* mode,const char* pathId,
        bool& present) noexcept override {
        assert(std::strcmp(mode,"rb")==0 &&
               std::strcmp(pathId,"MOD")==0);
        ++opens;
        if(std::strcmp(name,"scene.cache")==0)present=scenePresent;
        else if(std::strcmp(name,"modelsounds.cache")==0)present=soundsPresent;
        else return false;
        return true;
    }
    bool OriginalOptionalVersionCallback(
        std::uint32_t,std::uint32_t& result) noexcept override {
        result=0u;return true;
    }
};
struct FakeOriginalTailHost final:compose::final_tail::IHost {
    InterfaceHost* prefixHost=nullptr;
    std::size_t factoryCalls=0u,allocCalls=0u,ctorCalls=0u,statsCalls=0u;
    bool allocateNull=true;
    bool optionalDebugNull=true;
    bool statsSuccess=true;
    explicit FakeOriginalTailHost(InterfaceHost& host):prefixHost(&host){}
    bool OriginalEngineFactoryQuery(
        std::uint32_t factory,const char* version,
        std::uint32_t& result) noexcept override {
        assert(prefixHost && factory==prefixHost->expectedEngineFactory);
        assert(std::strcmp(version,"VDebugOverlay003")==0);
        ++factoryCalls;
        result=optionalDebugNull?0u:0x70707070u;
        return true;
    }
    bool StoreOriginalGlobal(
        std::uint32_t global,std::uint32_t token) noexcept override {
        assert(global==0x225721CCu || global==0x2254B888u);
        prefixHost->words[global]=token;
        return true;
    }
    bool OriginalAllocate(
        std::uint32_t bytes,std::uint32_t& token) noexcept override {
        assert(bytes==0x510u);
        ++allocCalls;
        token=allocateNull?0u:0x80808080u;
        return true;
    }
    bool OriginalConstruct_220CB5D0(
        std::uint32_t alloc,std::uint32_t& token) noexcept override {
        assert(alloc==0x80808080u);
        ++ctorCalls;
        token=0x81818181u;
        return true;
    }
    bool OriginalGameStatsVirtualSlotOne(
        std::uint32_t statsToken) noexcept override {
        // The EXACT Source Phase658 acquired engine query's
        // ServerUploadGameStats001 pointer was stored EARLIER.
        assert(statsToken==prefixHost->words[0x22572194u]);
        ++statsCalls;
        return statsSuccess;
    }
};
struct Fixture final {
    InterfaceHost engine{};
    MathHost math{};
    ContextHost context{};
    AutoHost autoGame{};
    FakeCacheProbe cacheProbe{};
    FakeOriginalTailHost originalTail{engine};
    std::vector<std::string> log{};
    std::vector<std::uint32_t> dictionaryObjects{};
    FakeDictionary dictionary{dictionaryObjects};
    FakeEvents gameEvents{log};
    FakeConvarNode n1{log};
    FakeConvarNode n2{log};
    FakeConvarNode n3{log};
    FakeEngineConvar cvar{log};
    compose::Composition integration{};

    Fixture(){
        n1.name="sv_gravity";n1.next=&n2;
        n2.name="Sv_Cheats";n2.next=&n3;
        n3.name="cl_predict";n3.next=nullptr;
    }
    compose::Dependencies Dependencies(
           bool laterSynthetic=false) noexcept {
        return compose::Dependencies{
            engine,math,context,autoGame,
            &gameEvents,&n1,&cvar,
            engine.expectedEngineFactory,
            0x40404040u,
            engine.expectedFilesystemFactory,
            0x60606060u,
            cpu::CpuInfoInput{true,0x78u},
            cpu::AllowOptions{true,true,true,true},
            gamma_model::Inputs{2.2f,2.2f,0.0f,2},
            laterSynthetic
        };
    }
};
static void AssertNoRetailSuccess(const compose::Result& r) {
    assert(!r.originalInitReturnedSuccess);
    assert(!r.originalModuleRunnable);
}
int main() {
    assert(!compose::CanPublishRetailModules());
    static_assert(compose::kOriginalInitBytes==875u);
    static_assert(compose::kAutoGameSystemsCallVA==0x221E7927u);
    // NORMAL default path MUST stop at the very first unresolved
    // original game subsystem registration, before second event
    // and before speculative AutoGameSystem initialization.
    {
        Fixture f{};
        const auto r=f.integration.Run(f.Dependencies());
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::UnimplementedRegistrationGap &&
               r.stage==compose::Stage::RegistrationObjectsUnimplemented &&
               r.originalBlockedSiteVA==0x221E7861u);
        assert(r.prefix.code==prefix::Code::PrefixAcquired &&
               r.prefix.required_queries_completed==16u &&
               f.engine.queries==16u && f.engine.factoryOrderCorrect &&
               f.engine.soundCalled);
        assert(f.engine.words[prefix::kServerGlobalsVA]==0x60606060u);
        assert(r.cpuSelection.enabledFeatureFlags[0u] &&
               r.cpuSelection.enabledFeatureFlags[1u]);
        assert(r.gamma.status==gamma_model::Status::Complete &&
               r.gamma.writes==11776u && f.math.writes==11776u);
        assert(r.contextStore.status==ctx::Status::Complete &&
               f.context.writes==3u);
        assert(f.context.words[0u]==f.engine.expectedEngineFactory &&
               f.context.words[1u]==0x40404040u &&
               f.context.words[2u]==f.engine.expectedFilesystemFactory);
        assert(r.convarRegistration.registerVtableCallbacks==3u &&
               r.convarRegistration.developerLookupCalled &&
               r.cheatsLookup.selected==&f.n2);
        assert(r.gameEventCalls==1u &&
               !r.gameEventFirstReturned && !r.gameEventSecondReturned);
        assert(f.log.size()==5u &&
               f.log[0u]=="event:resource/gameevents.res" &&
               f.log[1u]=="register:sv_gravity" &&
               f.log[2u]=="register:Sv_Cheats" &&
               f.log[3u]=="register:cl_predict" &&
               f.log[4u]=="convar:developer");
        assert(f.autoGame.virtualCalls==0u && f.autoGame.initialized==0u);
        assert(!r.gapsBypassedOnlyInSyntheticTest);
    }
    // Only with EXPLICIT synthetic test opt-in can we exercise
    // later second-event and original Phase660 AutoGameSystem
    // paths. Even then two later source BOOL gates BLOCK success.
    {
        Fixture f{};
        const auto r=f.integration.Run(f.Dependencies(true));
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::UnimplementedBooleanGates &&
               r.stage==compose::Stage::TwoMoreRequiredBooleanGates &&
               r.originalBlockedSiteVA==0x221E7930u &&
               r.gapsBypassedOnlyInSyntheticTest);
        assert(r.gameEventCalls==2u &&
               f.log[5u]=="event:resource/ModEvents.res");
        assert(r.autoSystems.code==systems::Code::Completed &&
               r.autoSystems.virtual_init_calls==1u &&
               f.autoGame.virtualCalls==1u &&
               f.autoGame.initialized==1u &&
               r.virtualAutoSystemInitialized);
    }
    // Phase1825: reconstruct the SIX original shared 23-byte
    // array-append wrapper calls from the 17-call original gap.
    // All six object-producing functions remain synthetic-token
    // inputs, and the five earlier dictionary registrations are
    // STILL omitted. The model STILL refuses full native Init.
    {
        Fixture f{};
        f.autoGame.enableSyntheticInsertion=true;
        auto d=f.Dependencies(true);
        d.exerciseSixSourceArrayAppendsSyntheticOnly=true;
        d.syntheticSixFactoryReturns={{
            0x70000000u,0x70000100u,0x70000200u,
            0x70000300u,0x70000400u,0x70000500u
        }};
        const auto r=f.integration.Run(d);
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::UnimplementedBooleanGates &&
               r.stage==compose::Stage::TwoMoreRequiredBooleanGates &&
               r.gapsBypassedOnlyInSyntheticTest &&
               r.sixSourceArrayAppends.code==
                    compose::append::Code::Completed &&
               r.sixSourceArrayAppends.sourceAppendsCompleted==6u &&
               r.sixSourceArrayAppends.originalCallerStackDwordsPendingCleanup==0u);
        assert(f.autoGame.insertCalls==6u &&
               f.autoGame.words[systems::kCountVA]==7u &&
               f.autoGame.virtualCalls==7u &&
               r.autoSystems.virtual_init_calls==7u &&
               f.autoGame.initialized==1u);
        for(std::uint32_t i=0u;i<6u;++i)
            assert(f.autoGame.words[0x50010000u+4u*(i+1u)]==
                   d.syntheticSixFactoryReturns[i]);
        assert(r.gameEventCalls==2u &&
               f.log[5u]=="event:resource/ModEvents.res");
    }
    // Host-only rejection of original 23B wrapper insertion #4
    // blocks second event and AutoGameSystem, with precise source
    // original callsite and three already committed appends.
    {
        Fixture f{};
        f.autoGame.enableSyntheticInsertion=true;
        f.autoGame.failInsertAt=3u;
        auto d=f.Dependencies(true);
        d.exerciseSixSourceArrayAppendsSyntheticOnly=true;
        d.syntheticSixFactoryReturns={{
            0x71000000u,0x71000100u,0x71000200u,
            0x71000300u,0x71000400u,0x71000500u
        }};
        const auto r=f.integration.Run(d);
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::SourceSixArrayAppendsFailed &&
               r.stage==compose::Stage::SourceSixArrayAppends &&
               r.sixSourceArrayAppends.sourceAppendsCompleted==3u &&
               r.originalBlockedSiteVA==
                   compose::append::kSourceAppendCallsites[3u] &&
               f.autoGame.insertCalls==4u &&
               f.autoGame.words[systems::kCountVA]==4u &&
               r.gameEventCalls==1u &&
               f.autoGame.virtualCalls==0u);
    }
    // Phase1826: all FIVE original dictionary getters are 6-byte
    // MOV EAX,static-address;RET routines, and six original static
    // game-system objects are now exact known source tokens.
    // Only the native fixture asserts static constructors completed.
    {
        Fixture f{};
        f.autoGame.enableSyntheticInsertion=true;
        auto d=f.Dependencies(true);
        d.exerciseStaticGetterRegistrationSyntheticOnly=true;
        d.syntheticStaticObjectsConstructed=true;
        d.syntheticDictionaryProvider=&f.dictionary;
        const auto r=f.integration.Run(d);
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::UnimplementedBooleanGates &&
               r.stage==compose::Stage::TwoMoreRequiredBooleanGates &&
               r.gapsBypassedOnlyInSyntheticTest &&
               r.staticObjectRegistrations.code==
                    compose::static_getters::Code::SelectedSourceRegistered &&
               r.staticObjectRegistrations.originalGetterCallsModeled==11u &&
               r.staticObjectRegistrations.dictionaryVirtualCalls==5u &&
               r.staticObjectRegistrations.sourceArrayAppends==6u &&
               !r.staticObjectRegistrations.originalStaticConstructorsProven);
        assert(f.dictionaryObjects.size()==5u);
        for(std::size_t i=0u;i<5u;++i)
            assert(f.dictionaryObjects[i]==
                compose::static_getters::kOriginalGetters[i].sourceReturnedObjectVA);
        assert(f.autoGame.insertCalls==6u &&
               f.autoGame.words[systems::kCountVA]==7u &&
               f.autoGame.virtualCalls==7u &&
               r.autoSystems.virtual_init_calls==7u &&
               r.gameEventCalls==2u);
        for(std::uint32_t i=0u;i<6u;++i)
            assert(f.autoGame.words[0x50010000u+4u*(i+1u)]==
                compose::static_getters::kOriginalGetters[i+5u].sourceReturnedObjectVA);
    }
    // Without proof that original static objects have been
    // initialized, source getter addresses alone MUST NOT be
    // accepted as a completed original startup registration.
    {
        Fixture f{};
        f.autoGame.enableSyntheticInsertion=true;
        auto d=f.Dependencies(true);
        d.exerciseStaticGetterRegistrationSyntheticOnly=true;
        d.syntheticStaticObjectsConstructed=false;
        d.syntheticDictionaryProvider=&f.dictionary;
        const auto r=f.integration.Run(d);
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::StaticObjectRegistrationFailed &&
               r.staticObjectRegistrations.code==
                    compose::static_getters::Code::MissingConstructedObjects &&
               r.gameEventCalls==1u &&
               f.dictionaryObjects.empty() &&
               f.autoGame.insertCalls==0u);
    }
    // Phase1829: both REAL original cache BOOL functions return AL1
    // on their source missing-file branch. This is purely
    // synthetic test-only after the still-unmodeled earlier gap.
    // The full GameDLL Init must then stop at original later
    // VDebugOverlay/factory/allocator tail, NOT return true.
    {
        Fixture f{};
        auto d=f.Dependencies(true);
        d.exerciseOriginalNoCacheFastPathsSyntheticOnly=true;
        d.syntheticCacheFileProbe=&f.cacheProbe;
        const auto r=f.integration.Run(d);
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::UnimplementedPostCacheTail &&
               r.stage==compose::Stage::PostCacheOriginalTail &&
               r.originalBlockedSiteVA==0x221E7942u &&
               r.sourceCacheInitialization.passedBothOriginalMissingFileFastPaths &&
               r.sourceCacheInitialization.sourceBooleanGatesReturnedTrue==2u &&
               r.sourceCacheInitialization.scene.state.needsRebuild &&
               r.sourceCacheInitialization.modelSounds.state.needsRebuild &&
               f.cacheProbe.opens==2u &&
               r.autoSystems.code==systems::Code::Completed);
    }
    // An EXISTING real cache would require the original 576B
    // reader's header/record parser. This model never fakes
    // parsed-cache success or allows the late Init tail.
    {
        Fixture f{};f.cacheProbe.scenePresent=true;
        auto d=f.Dependencies(true);
        d.exerciseOriginalNoCacheFastPathsSyntheticOnly=true;
        d.syntheticCacheFileProbe=&f.cacheProbe;
        const auto r=f.integration.Run(d);
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::CacheGateRequiresUnimplementedParser &&
               r.originalBlockedSiteVA==0x221E7930u &&
               r.sourceCacheInitialization.sourceBooleanGatesReturnedTrue==0u &&
               f.cacheProbe.opens==1u);
    }
    {
        Fixture f{};f.cacheProbe.soundsPresent=true;
        auto d=f.Dependencies(true);
        d.exerciseOriginalNoCacheFastPathsSyntheticOnly=true;
        d.syntheticCacheFileProbe=&f.cacheProbe;
        const auto r=f.integration.Run(d);
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::CacheGateRequiresUnimplementedParser &&
               r.originalBlockedSiteVA==0x221E7939u &&
               r.sourceCacheInitialization.sourceBooleanGatesReturnedTrue==1u &&
               f.cacheProbe.opens==2u);
    }
    // Missing synthetic filesystem provider is an explicit host
    // dependency rejection, not an original Init success.
    {
        Fixture f{};
        auto d=f.Dependencies(true);
        d.exerciseOriginalNoCacheFastPathsSyntheticOnly=true;
        d.syntheticCacheFileProbe=nullptr;
        const auto r=f.integration.Run(d);
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::CacheGateHostUnavailable &&
               r.originalBlockedSiteVA==0x221E7930u);
    }
    // Phase1830: source-selected complete original server Init
    // contains optional VDebugOverlay request, allocator 0x510,
    // constructor only when nonnull, and REQUIRED game stats vslot1.
    // It reaches BOTH authentic original AL1 return sites depending
    // on allocation, but never claims executable replacement boot.
    for(const bool allocateNull:{true,false}) {
        Fixture f{};
        f.originalTail.allocateNull=allocateNull;
        auto d=f.Dependencies(true);
        d.exerciseOriginalNoCacheFastPathsSyntheticOnly=true;
        d.syntheticCacheFileProbe=&f.cacheProbe;
        d.exerciseOriginalFinalTailSyntheticOnly=true;
        d.syntheticFinalTailHost=&f.originalTail;
        // Phase658's source manifest slot14 was the REQUIRED
        // previously acquired ServerUploadGameStats001 interface.
        d.sourceGameStatsInterfaceToken=0x30000E00u;
        const auto r=f.integration.Run(d);
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::OriginalSelectedTailReconstructedNotRetailBoot &&
               r.stage==compose::Stage::OriginalSourceFinalTail &&
               r.originalBlockedSiteVA==0u &&
               r.syntheticSourceSelectivelyReachedOriginalTrueExit &&
               r.sourceCacheInitialization.passedBothOriginalMissingFileFastPaths &&
               r.sourceFinalTail.code==compose::final_tail::Code::SourceSuccessfulTrue &&
               r.sourceFinalTail.originalSourceReturnedAL &&
               r.sourceFinalTail.selectedOriginalReturnVA==
                   (allocateNull?0x221E7997u:0x221E7978u) &&
               r.sourceFinalTail.sourceGlobalWrites==2u &&
               r.sourceFinalTail.sourceGameStatsVirtualCalls==1u &&
               f.originalTail.factoryCalls==1u &&
               f.originalTail.allocCalls==1u &&
               f.originalTail.ctorCalls==(allocateNull?0u:1u) &&
               f.originalTail.statsCalls==1u &&
               f.engine.words[0x225721CCu]==0u &&
               f.engine.words[0x2254B888u]==
                   (allocateNull?0u:0x81818181u));
    }
    {
        Fixture f{};
        auto d=f.Dependencies(true);
        d.exerciseOriginalNoCacheFastPathsSyntheticOnly=true;
        d.syntheticCacheFileProbe=&f.cacheProbe;
        d.exerciseOriginalFinalTailSyntheticOnly=true;
        d.sourceGameStatsInterfaceToken=0x30000E00u;
        const auto r=f.integration.Run(d);
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::FinalTailHostUnavailable &&
               r.originalBlockedSiteVA==0x221E7942u);
    }
    {
        Fixture f{};
        f.originalTail.statsSuccess=false;
        auto d=f.Dependencies(true);
        d.exerciseOriginalNoCacheFastPathsSyntheticOnly=true;
        d.syntheticCacheFileProbe=&f.cacheProbe;
        d.exerciseOriginalFinalTailSyntheticOnly=true;
        d.syntheticFinalTailHost=&f.originalTail;
        d.sourceGameStatsInterfaceToken=0x30000E00u;
        const auto r=f.integration.Run(d);
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::FinalTailHostCallbackFailed &&
               r.originalBlockedSiteVA==0x221E7994u &&
               r.sourceFinalTail.code==compose::final_tail::Code::GameStatsVirtualHostFailure &&
               !r.syntheticSourceSelectivelyReachedOriginalTrueExit);
    }
    // Original required interface version missing means no CPU
    // dispatch, math output, ConVar calls or game-event loads.
    {
        Fixture f{};f.engine.failAt=5u;
        const auto r=f.integration.Run(f.Dependencies());
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::PrefixFailed &&
               r.prefix.code==prefix::Code::MissingRequiredInterface &&
               f.engine.queries==6u && f.math.writes==0u &&
               f.context.writes==0u && f.log.empty());
    }
    {
        Fixture f{};f.engine.emitterSuccess=false;
        const auto r=f.integration.Run(f.Dependencies());
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::PrefixFailed &&
               r.prefix.code==prefix::Code::MissingSoundEmitter &&
               f.engine.queries==16u && f.math.writes==0u &&
               f.context.writes==0u && f.log.empty());
    }
    // Missing tier0 CPU provider is NOT a successful MathLib_Init.
    {
        Fixture f{};auto d=f.Dependencies();
        d.syntheticCpuInformation.provided=false;
        const auto r=f.integration.Run(d);
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::CpuProbeUnavailable &&
               r.originalBlockedSiteVA==0x221E7810u &&
               f.engine.queries==16u && f.math.writes==0u &&
               f.context.writes==0u && f.log.empty());
    }
    // Inject a host-owned LUT write failure. No later original
    // startup call is allowed after incomplete 34,048B image.
    {
        Fixture f{};f.math.failAt=800u;
        const auto r=f.integration.Run(f.Dependencies());
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::GammaApproximationFailed &&
               r.gamma.writes==800u &&
               f.math.writes==800u &&
               f.context.writes==0u && f.log.empty());
    }
    {
        Fixture f{};f.context.failAt=1u;
        const auto r=f.integration.Run(f.Dependencies());
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::FactoryContextStoreFailed &&
               r.contextStore.visited==1u &&
               f.context.writes==1u && f.log.empty());
    }
    {
        Fixture f{};auto d=f.Dependencies();
        d.syntheticEventProvider=nullptr;
        const auto r=f.integration.Run(d);
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::GameEventProviderMissing &&
               r.gameEventCalls==0u &&
               f.context.writes==3u && f.log.empty());
    }
    {
        Fixture f{};auto d=f.Dependencies();
        d.syntheticEngineConvarProvider=nullptr;
        const auto r=f.integration.Run(d);
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::ConvarRegisterProviderFailed &&
               r.gameEventCalls==1u &&
               r.convarRegistration.registerVtableCallbacks==3u &&
               f.log.size()==4u);
    }
    // Missing sv_cheats after optional developer lookup is a
    // genuine original mandatory abort, before second event.
    {
        Fixture f{};f.n2.name="sv_friction";
        const auto r=f.integration.Run(f.Dependencies(true));
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::MissingRequiredCheats &&
               r.originalBlockedSiteVA==0x221E784Cu &&
               r.gameEventCalls==1u &&
               r.cheatsLookup.selected==nullptr &&
               f.autoGame.virtualCalls==0u);
    }
    // Original developer null is NONFATAL at this source site;
    // normal path still stops only at the unimplemented block.
    {
        Fixture f{};f.cvar.exposeDeveloper=false;
        const auto r=f.integration.Run(f.Dependencies());
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::UnimplementedRegistrationGap &&
               r.convarRegistration.developerLookupCalled &&
               !r.convarRegistration.developerFound &&
               r.cheatsLookup.selected==&f.n2);
    }
    // The true original AutoGameSystem BOOL failure also prevents
    // subsequent gates even when we explicitly synthesize gap.
    {
        Fixture f{};f.autoGame.virtualSuccess=false;
        const auto r=f.integration.Run(f.Dependencies(true));
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::AutoGameSystemsFailed &&
               r.autoSystems.code==systems::Code::VirtualInitFailed &&
               r.gameEventCalls==2u && f.autoGame.virtualCalls==1u);
    }
    // Invalid source factory/context tokens refuse without any
    // source callbacks and cannot be mistaken for original Init.
    {
        Fixture f{};auto d=f.Dependencies();
        d.engineFactoryToken=0u;
        const auto r=f.integration.Run(d);
        AssertNoRetailSuccess(r);
        assert(r.code==compose::Code::InvalidSyntheticInput &&
               f.engine.queries==0u && f.math.writes==0u);
    }
    std::puts("PASS Phase1824 integrated source order: actual 16-interface/CPU+11776 math LUT/context3/ConVar virtuals/event1/GAP/event2/AutoGameSystem, 12 hard failure/stop cases, no playable DLL claim");
}
