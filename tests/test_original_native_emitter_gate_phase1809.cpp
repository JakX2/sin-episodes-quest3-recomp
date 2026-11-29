// Phase1809: real native MSVC x86 LoadLibrary executes BOTH source-
// authenticated VSoundEmitter001 virtual slot0 callbacks against a
// deliberately synthetic provider object. No original DLL is run.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "sin_compat/original_native_emitter_gate_phase1809.hpp"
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
namespace abi=sin_compat::original_native_emitter_gate_phase1809;
namespace init=sin_compat::original_module_init_phase658;
struct Call final {
    std::string name;
    init::Factory provider;
    bool nullReturnCode=false;
};
namespace {
std::vector<Call> calls;
std::size_t failQuery=static_cast<std::size_t>(-1);
bool emitterShouldConnect=true;
std::size_t emitterCalls=0u;
abi::Factory lastEmitterFactory=nullptr;
std::uint32_t token=0x2006u;
}
class EmitterProvider final {
public:
    // The test objects, not commercial engine.dll or any real Source
    // implementation, supply the native x86 THISCALL virtual[0].
    virtual bool Connect(abi::Factory engineFactory) noexcept {
        ++emitterCalls;
        lastEmitterFactory=engineFactory;
        assert(engineFactory!=nullptr);
        return emitterShouldConnect;
    }
};
static_assert(sizeof(EmitterProvider)==4u);
static EmitterProvider emitterProvider{};
static void* ReturnInterface(const char* name,std::int32_t* code,
                             init::Factory origin) {
    assert(name && name[0]);
    const auto index=calls.size();
    calls.push_back({name,origin,code==nullptr});
    if(code)*code=0;
    if(index==failQuery)return nullptr;
    return std::strcmp(name,"VSoundEmitter001")==0?
        static_cast<void*>(&emitterProvider):
        static_cast<void*>(&token);
}
static void* __cdecl Engine(const char* name,std::int32_t* code) {
    return ReturnInterface(name,code,init::Factory::Engine);
}
static void* __cdecl Filesystem(const char* name,std::int32_t* code) {
    return ReturnInterface(name,code,init::Factory::FileSystem);
}
template <typename Fn>
static Fn Export(FARPROC original) noexcept {
    static_assert(sizeof(Fn)==sizeof(original));
    Fn f=nullptr;
    std::memcpy(&f,&original,sizeof(f));
    return f;
}
template <typename Fn>
static Fn Slot(const void* instance,std::size_t index) noexcept {
    static_assert(sizeof(Fn)==sizeof(void*));
    const std::uintptr_t* table=nullptr;
    std::memcpy(&table,instance,sizeof(table));
    assert(table);
    const auto value=table[index];
    Fn f=nullptr;
    std::memcpy(&f,&value,sizeof(f));
    return f;
}
struct Module final {
    HMODULE handle=nullptr;
    void* instance=nullptr;
    abi::ReadTraceFn readTrace=nullptr;
};
static Module Load(const char* path,const char* version) {
    Module module{};
    module.handle=LoadLibraryA(path);
    assert(module.handle);
    const auto factory=Export<abi::CreateInterfaceFn>(
        GetProcAddress(module.handle,"CreateInterface"));
    module.readTrace=Export<abi::ReadTraceFn>(
        GetProcAddress(module.handle,"SinPhase1809ReadTrace"));
    assert(factory && module.readTrace);
    std::int32_t code=-5;
    module.instance=factory(version,&code);
    assert(module.instance && code==0);
    code=-5;
    assert(factory("NoSuchInterface",&code)==nullptr && code==1);
    abi::GateReport empty{};
    assert(module.readTrace(&empty));
    assert(!module.readTrace(nullptr));
    return module;
}
static void VerifyTrace(init::Role role,const Module& mod,
                        bool connected,std::size_t failing) {
    abi::GateReport report{};
    assert(mod.readTrace(&report));
    const auto entries=init::original_manifest(role);
    const auto expectedCalls=failing<entries.count?failing+1u:entries.count;
    assert(calls.size()==expectedCalls);
    assert(report.prefix.attempted==expectedCalls);
    assert(report.prefix.required_complete==
           (failing<entries.count?failing:entries.count));
    assert(report.prefix.complete==(failing>=entries.count));
    assert(report.prefix.clientStoredGlobalsEarly==(role==init::Role::Client));
    if(role==init::Role::Client) {
        assert(report.prefix.clientGlobalsBeforeQueries.original_va==
               init::kClientGlobalsVA);
        assert(report.prefix.clientGlobalsBeforeQueries.value_token==
               abi::base::NativeToken(&token));
    } else {
        assert(report.prefix.clientGlobalsBeforeQueries.original_va==0u);
    }
    for(std::size_t i=0u;i<expectedCalls;++i) {
        assert(calls[i].name==entries.queries[i].name);
        assert(calls[i].provider==entries.queries[i].factory);
        assert(calls[i].nullReturnCode);
        assert(report.prefix.stores[i].original_va==
               entries.queries[i].target_global_va);
        const auto expectedToken=i==failing?0u:
            (std::strcmp(calls[i].name.c_str(),"VSoundEmitter001")==0?
                abi::base::NativeToken(&emitterProvider):
                abi::base::NativeToken(&token));
        assert(report.prefix.stores[i].value_token==expectedToken);
    }
    if(failing<entries.count) {
        assert(report.stage==abi::Stage::MissingRequiredInterface);
        assert(!report.emitter_was_invoked && !report.emitter_connected);
        assert(!report.server_globals_written_after_emitter);
        assert(report.gate_original_call_va==0u);
        return;
    }
    assert(report.gate_original_call_va==
           (role==init::Role::Server?
            abi::kServerEmitterOriginalCall:abi::kClientEmitterOriginalCall));
    assert(report.emitter_object_token==
           abi::base::NativeToken(&emitterProvider));
    assert(report.emitter_was_invoked);
    assert(report.emitter_connected==connected);
    assert(report.stage==(connected?
           abi::Stage::EmitterConnectedTailDisabled:abi::Stage::EmitterRejected));
    assert(report.server_globals_written_after_emitter==
           (connected&&role==init::Role::Server));
    if(connected&&role==init::Role::Server) {
        assert(report.server_globals.original_va==init::kServerGlobalsVA);
        assert(report.server_globals.value_token==
               abi::base::NativeToken(&token));
    } else {
        assert(report.server_globals.original_va==0u);
        assert(report.server_globals.value_token==0u);
    }
}
int main(int argc,char** argv) {
    assert(argc==3 && argv[1] && argv[2]);
    const Module client=Load(argv[1],abi::kClientInterface);
    const Module server=Load(argv[2],abi::kServerInterface);
    const auto cinit=Slot<abi::base::ClientInitFn>(client.instance,0u);
    const auto sinit=Slot<abi::base::ServerInitFn>(server.instance,0u);
    assert(cinit && sinit);
    for(const auto role:{init::Role::Client,init::Role::Server}) {
        const auto& mod=role==init::Role::Client?client:server;
        const auto invoke=[&]() {
            if(role==init::Role::Client)
                assert(cinit(client.instance,&Engine,&token,&token)==0);
            else
                assert(!sinit(server.instance,&Engine,&token,&Filesystem,&token));
        };
        // Full required prefix, emitter callback TRUE, but both Init
        // ALWAYS fail closed. Only source-authenticated stage progressed.
        calls.clear();failQuery=static_cast<std::size_t>(-1);
        emitterShouldConnect=true;emitterCalls=0u;lastEmitterFactory=nullptr;
        invoke();
        VerifyTrace(role,mod,true,failQuery);
        assert(emitterCalls==1u && lastEmitterFactory==&Engine);

        // A FALSE emitter return aborts before server globalvars,
        // matching original CALL virtual[0] + TEST AL + JE failure.
        calls.clear();emitterShouldConnect=false;
        emitterCalls=0u;lastEmitterFactory=nullptr;
        invoke();
        VerifyTrace(role,mod,false,failQuery);
        assert(emitterCalls==1u && lastEmitterFactory==&Engine);

        // Source-required missing first, middle or emitter itself
        // refuses BEFORE any sound-emitter vtable call.
        for(const auto failed:{0u,10u,
               role==init::Role::Client?20u:13u}) {
            calls.clear();failQuery=failed;
            emitterShouldConnect=true;emitterCalls=0u;
            lastEmitterFactory=nullptr;
            invoke();
            VerifyTrace(role,mod,false,failQuery);
            assert(emitterCalls==0u && lastEmitterFactory==nullptr);
        }
    }
    // Exercise native null-argument host guards, not retail claims.
    calls.clear();failQuery=static_cast<std::size_t>(-1);
    assert(cinit(client.instance,nullptr,&token,&token)==0);
    assert(!sinit(server.instance,&Engine,&token,nullptr,&token));
    assert(calls.empty());
    // Ensure Phase1806 message vtables survived the new real Init code.
    abi::NativeBfRead reader{{1u,2u,3u,4u,5u,6u}};
    const auto dispatch=Slot<abi::ClientDispatchFn>(
        client.instance,abi::base::kClientDispatchSlot);
    const auto getInfo=Slot<abi::ServerMessageInfoFn>(
        server.instance,abi::base::kServerMessageInfoSlot);
    assert(dispatch(client.instance,abi::kSyntheticDDId,&reader));
    char name[256]{};std::int32_t declared=0;
    assert(getInfo(server.instance,abi::kSyntheticDDId,name,256,&declared));
    assert(std::strcmp(name,abi::kDDName)==0 && declared==-1);
    assert(FreeLibrary(server.handle)!=0 && FreeLibrary(client.handle)!=0);
    assert(!abi::CanPublishRetailModules());
    std::puts("PASS Phase1809 real x86 synthetic VSoundEmitter001 virtual[0] call on both native Init interfaces, TRUE/FALSE/missing, server globals timing and retained message methods; retail OFF");
}
