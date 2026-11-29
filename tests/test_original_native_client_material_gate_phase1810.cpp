// Phase1810 REAL native x86 Windows LoadLibrary test of a SYNTHETIC
// client module. Source gates: 21 required engine factory queries,
// VSoundEmitter001 virtual0, imported CommandLine() check of -textmode
// at +0x28, optional VMaterialSystemStub001, and VMaterialSystem076
// Get hardware config at +0x20. Never execute retail game code.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "sin_compat/original_native_client_material_gate_phase1810.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
namespace abi=sin_compat::original_native_client_material_gate_phase1810;
namespace init=sin_compat::original_module_init_phase658;
namespace {
std::vector<std::string> events;
std::uint32_t token=0x2006u;
bool connectEmitter=true;
bool textModeAvailable=true;
bool optionalStubAvailable=true;
bool hardwareAvailable=true;
bool commandLineProviderAvailable=true;
bool failRequiredMaterial=false;
std::size_t emitterCalls=0u;
std::size_t commandFactoryCalls=0u;
std::size_t checkParmCalls=0u;
std::size_t getHardwareCalls=0u;
abi::Factory lastEmitterFactory=nullptr;
}
class EmitterProvider final {
public:
    virtual bool Connect(abi::Factory engine) noexcept {
        events.emplace_back("emitter.virtual0");
        ++emitterCalls;
        lastEmitterFactory=engine;
        return connectEmitter;
    }
};
class CommandLineProvider final {
public:
    virtual void Unsupported00() noexcept {}
    virtual void Unsupported01() noexcept {}
    virtual void Unsupported02() noexcept {}
    virtual void Unsupported03() noexcept {}
    virtual void Unsupported04() noexcept {}
    virtual void Unsupported05() noexcept {}
    virtual void Unsupported06() noexcept {}
    virtual void Unsupported07() noexcept {}
    virtual void Unsupported08() noexcept {}
    virtual void Unsupported09() noexcept {}
    virtual void* CheckParm(const char* parameter) noexcept {
        events.emplace_back("commandline.virtual+0x28");
        ++checkParmCalls;
        assert(parameter && std::strcmp(parameter,abi::kTextModeParam)==0);
        return textModeAvailable?static_cast<void*>(&token):nullptr;
    }
};
class MaterialSystemProvider final {
public:
    virtual void Unsupported00() noexcept {}
    virtual void Unsupported01() noexcept {}
    virtual void Unsupported02() noexcept {}
    virtual void Unsupported03() noexcept {}
    virtual void Unsupported04() noexcept {}
    virtual void Unsupported05() noexcept {}
    virtual void Unsupported06() noexcept {}
    virtual void Unsupported07() noexcept {}
    virtual void* GetHardwareConfig(const char* version,
                                    std::int32_t* returnCode) noexcept {
        events.emplace_back("material.virtual+0x20");
        ++getHardwareCalls;
        assert(version && std::strcmp(version,abi::kHardwareVersion)==0);
        assert(returnCode==nullptr);
        return hardwareAvailable?static_cast<void*>(&token):nullptr;
    }
};
static_assert(sizeof(EmitterProvider)==4u &&
              sizeof(CommandLineProvider)==4u &&
              sizeof(MaterialSystemProvider)==4u);
static EmitterProvider emitterProvider{};
static CommandLineProvider commandProvider{};
static MaterialSystemProvider materialProvider{};

static void* __cdecl EngineFactory(const char* version,
                                   std::int32_t* returnCode) {
    assert(version && returnCode==nullptr);
    events.emplace_back(std::string("engine:")+version);
    if(failRequiredMaterial &&
       std::strcmp(version,"VMaterialSystem076")==0)return nullptr;
    if(std::strcmp(version,"VSoundEmitter001")==0)return &emitterProvider;
    if(std::strcmp(version,"VMaterialSystem076")==0)return &materialProvider;
    if(std::strcmp(version,abi::kOptionalStubVersion)==0)
        return optionalStubAvailable?static_cast<void*>(&token):nullptr;
    return &token;
}
static void* __cdecl CommandLineFactory() {
    events.emplace_back("commandline.factory");
    ++commandFactoryCalls;
    return commandLineProviderAvailable?
        static_cast<void*>(&commandProvider):nullptr;
}
template <typename Fn>
static Fn Export(FARPROC original) noexcept {
    static_assert(sizeof(Fn)==sizeof(original));
    Fn fn=nullptr;std::memcpy(&fn,&original,sizeof(fn));
    return fn;
}
template <typename Fn>
static Fn Slot(const void* instance,std::size_t offset) noexcept {
    static_assert(sizeof(Fn)==sizeof(void*));
    const std::uintptr_t* table=nullptr;
    std::memcpy(&table,instance,sizeof(table));
    assert(table);
    const auto address=table[offset];
    Fn fn=nullptr;std::memcpy(&fn,&address,sizeof(fn));
    return fn;
}
static void Reset() {
    events.clear();
    connectEmitter=true;textModeAvailable=true;
    optionalStubAvailable=true;hardwareAvailable=true;
    commandLineProviderAvailable=true;failRequiredMaterial=false;
    emitterCalls=commandFactoryCalls=checkParmCalls=getHardwareCalls=0u;
    lastEmitterFactory=nullptr;
}
static void CheckOriginalPrefix(std::size_t count) {
    const auto man=init::original_manifest(init::Role::Client);
    assert(man.count==21u && count<=man.count && events.size()>=count);
    for(std::size_t i=0u;i<count;++i)
        assert(events[i]==std::string("engine:")+man.queries[i].name);
}
int main(int argc,char** argv) {
    assert(argc==2 && argv[1]);
    HMODULE dll=LoadLibraryA(argv[1]);
    assert(dll);
    const auto factory=Export<abi::CreateInterfaceFn>(
        GetProcAddress(dll,"CreateInterface"));
    const auto trace=Export<abi::ReadTraceFn>(
        GetProcAddress(dll,"SinPhase1810ReadTrace"));
    const auto config=Export<abi::ConfigureCommandLineFn>(
        GetProcAddress(dll,"SinPhase1810ConfigureCommandLine"));
    assert(factory && trace && config);
    std::int32_t code=-1;
    auto* client=factory(abi::kClientInterface,&code);
    assert(client && code==0);
    code=-1;
    assert(factory("WrongClient",&code)==nullptr && code==1);
    assert(config(&CommandLineFactory));
    assert(!trace(nullptr));
    const auto init=Slot<abi::InitFn>(client,0u);
    assert(init!=nullptr);
    abi::Trace observed{};

    // Case A: all source gates pass, but original Init tail disabled.
    Reset();
    assert(init(client,&EngineFactory,&token,&token)==0);
    assert(trace(&observed));
    CheckOriginalPrefix(21u);
    assert(events.size()==26u);
    assert(events[21u]=="emitter.virtual0");
    assert(events[22u]=="commandline.factory");
    assert(events[23u]=="commandline.virtual+0x28");
    assert(events[24u]==std::string("engine:")+abi::kOptionalStubVersion);
    assert(events[25u]=="material.virtual+0x20");
    assert(emitterCalls==1u && lastEmitterFactory==&EngineFactory);
    assert(commandFactoryCalls==1u && checkParmCalls==1u &&
           getHardwareCalls==1u);
    assert(observed.before.emitter_connected &&
           observed.before.prefix.required_complete==21u);
    assert(observed.before.prefix.clientStoredGlobalsEarly);
    assert(observed.called_command_line_factory &&
           observed.called_command_line_virtual &&
           observed.textmode_checked && observed.textmode_enabled);
    assert(observed.attempted_optional_stub &&
           observed.optional_stub.original_va==abi::kOriginalOptionalStubGlobalVA &&
           observed.optional_stub.value_token==abi::base::NativeToken(&token));
    assert(observed.called_hardware_virtual &&
           observed.hardware.original_va==abi::kOriginalHardwareGlobalVA &&
           observed.hardware.value_token==abi::base::NativeToken(&token));
    assert(observed.stage==abi::Stage::HardwareAcquiredTailDisabled);

    // Case B: -textmode absent and optional stub NULL are NONFATAL,
    // but the required hardware interface still must be acquired.
    Reset();textModeAvailable=false;optionalStubAvailable=false;
    assert(init(client,&EngineFactory,&token,&token)==0);
    assert(trace(&observed));
    CheckOriginalPrefix(21u);
    assert(events.size()==26u && observed.textmode_checked &&
           !observed.textmode_enabled && observed.attempted_optional_stub &&
           observed.optional_stub.value_token==0u &&
           observed.called_hardware_virtual &&
           observed.stage==abi::Stage::HardwareAcquiredTailDisabled);

    // Case C: mandatory material hardware virtual returns NULL:
    // source stores null result then aborts before the unknown tail.
    Reset();hardwareAvailable=false;
    assert(init(client,&EngineFactory,&token,&token)==0);
    assert(trace(&observed));
    assert(observed.stage==abi::Stage::MissingHardwareConfig &&
           observed.called_hardware_virtual &&
           observed.hardware.original_va==abi::kOriginalHardwareGlobalVA &&
           observed.hardware.value_token==0u);
    assert(getHardwareCalls==1u);

    // Case D: emitter rejects: no CommandLine or material operations.
    Reset();connectEmitter=false;
    assert(init(client,&EngineFactory,&token,&token)==0);
    assert(trace(&observed));
    CheckOriginalPrefix(21u);
    assert(events.size()==22u &&
           observed.stage==abi::Stage::MissingEmitter &&
           emitterCalls==1u && commandFactoryCalls==0u &&
           getHardwareCalls==0u && !observed.attempted_optional_stub);

    // Case E: missing required MaterialSystem076 aborts at query 8,
    // before ever calling emitter or CommandLine.
    Reset();failRequiredMaterial=true;
    assert(init(client,&EngineFactory,&token,&token)==0);
    assert(trace(&observed));
    CheckOriginalPrefix(8u);
    assert(events.size()==8u && emitterCalls==0u &&
           commandFactoryCalls==0u &&
           observed.stage==abi::Stage::MissingEmitter &&
           observed.before.prefix.required_complete==7u);

    // Case F: explicit synthetic CommandLine provider absent:
    // fail-closed after emitter, before optional and hardware.
    Reset();commandLineProviderAvailable=false;
    assert(init(client,&EngineFactory,&token,&token)==0);
    assert(trace(&observed));
    assert(observed.stage==abi::Stage::MissingSyntheticCommandLine &&
           observed.called_command_line_factory &&
           !observed.called_command_line_virtual &&
           events.size()==23u &&
           checkParmCalls==0u && getHardwareCalls==0u);

    // Case G: missing injection function itself is a HOST-only
    // safe refusal. The original source imports CommandLine() from
    // tier0 and does not have this added injection facility.
    Reset();assert(!config(nullptr));
    assert(init(client,&EngineFactory,&token,&token)==0);
    assert(trace(&observed));
    assert(observed.stage==abi::Stage::MissingSyntheticCommandLine &&
           !observed.called_command_line_factory &&
           events.size()==22u);
    assert(config(&CommandLineFactory));

    // The verified original client DD message virtual+0x84 remains
    // at native x86 slot33 after these Init tests.
    abi::NativeBfRead reader{{1u,2u,3u,4u,5u,6u}};
    const auto dispatch=Slot<abi::DispatchFn>(
        client,abi::base::kClientDispatchSlot);
    assert(dispatch(client,abi::emitter::kSyntheticDDId,&reader));
    assert(!dispatch(client,abi::emitter::kSyntheticDDId+1,&reader));
    assert(FreeLibrary(dll)!=0);
    assert(!abi::CanPublishRetailModules());
    std::puts("PASS Phase1810 Win32 x86 CommandLine -textmode virtual+0x28, optional stub, material hardware virtual+0x20 and fail-closed client Init through 7 scenarios");
}
