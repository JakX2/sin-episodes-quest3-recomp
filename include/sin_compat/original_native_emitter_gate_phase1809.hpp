#pragma once
// Phase1809: Win32 x86 **synthetic-only** native execution of the
// source-authenticated VSoundEmitter001 vtable slot0 gate after
// the 16/21 required Phase658 factory prefix. Both Init return FAILURE.
// No retail DLL code, no real game startup, no unknown virtual calls.
#if !defined(_WIN32) || (!defined(_M_IX86) && !defined(__i386__))
#error Phase1809 only builds native Win32 x86 synthetic test modules
#endif
#include "sin_compat/original_native_required_factory_prefix_phase1808.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_compat::original_native_emitter_gate_phase1809 {
namespace base=original_native_required_factory_prefix_phase1808;
namespace init=original_module_init_phase658;
using Factory=base::Factory;
inline constexpr std::size_t kServerEmitterQueryIndex=13u;
inline constexpr std::size_t kClientEmitterQueryIndex=20u;
inline constexpr std::uint32_t kServerEmitterOriginalCall=0x221E77E6u;
inline constexpr std::uint32_t kClientEmitterOriginalCall=0x240FE320u;
inline constexpr std::uint32_t kServerOriginalGlobalsVA=init::kServerGlobalsVA;
inline constexpr std::uint32_t kClientOriginalGlobalsVA=init::kClientGlobalsVA;
inline constexpr char kClientInterface[]="VClient011";
inline constexpr char kServerInterface[]="ServerGameDLL003";
inline constexpr std::int32_t kSyntheticDDId=base::kSyntheticDDId;
inline constexpr char kDDName[]="DDDecisionMade";
using NativeBfRead=base::NativeBfRead;
using NativeEmitterSlot0=bool (__thiscall*)(void*,Factory);
enum class Stage : std::uint32_t {
    RejectedArguments=0u,
    MissingRequiredInterface=1u,
    EmitterRejected=2u,
    EmitterConnectedTailDisabled=3u
};
struct GateReport final {
    base::PrefixObservation prefix{};
    Stage stage=Stage::RejectedArguments;
    std::uint32_t emitter_object_token=0u;
    std::uint32_t gate_original_call_va=0u;
    bool emitter_was_invoked=false;
    bool emitter_connected=false;
    bool server_globals_written_after_emitter=false;
    base::HostGlobal server_globals{};
};

// This x86 vtable call is to a caller-supplied SYNTHETIC provider object
// produced by the isolated test EXE, never to the commercial engine.
// We use the original 2006 thiscall vtable[0] layout and pass the
// first Init factory argument unchanged to the provider.
inline bool CallTrustedSyntheticEmitter(void* testProvider,
                                        Factory engineFactory) noexcept {
    if(!testProvider || !engineFactory)return false;
    const std::uintptr_t* table=nullptr;
    std::memcpy(&table,testProvider,sizeof(table));
    if(!table || table[0u]==0u)return false;
    NativeEmitterSlot0 method=nullptr;
    const std::uintptr_t token=table[0u];
    static_assert(sizeof(method)==sizeof(token));
    std::memcpy(&method,&token,sizeof(token));
    return method(testProvider,engineFactory);
}
inline GateReport RunGate(init::Role role,Factory engine,
                          Factory filesystem,void* globals) noexcept {
    GateReport report{};
    report.prefix=base::RunRequiredQueries(role,engine,filesystem,globals);
    if(!engine || !globals ||
       (role==init::Role::Server && !filesystem))return report;
    const auto full=init::original_manifest(role).count;
    if(!report.prefix.complete ||
       report.prefix.required_complete!=full) {
        report.stage=Stage::MissingRequiredInterface;
        return report;
    }
    const auto index=role==init::Role::Server?
                     kServerEmitterQueryIndex:kClientEmitterQueryIndex;
    const auto source=init::original_manifest(role);
    if(source.count<=index ||
       std::strcmp(source.queries[index].name,"VSoundEmitter001")!=0)
        return report;
    report.emitter_object_token=report.prefix.stores[index].value_token;
    report.gate_original_call_va=role==init::Role::Server?
        kServerEmitterOriginalCall:kClientEmitterOriginalCall;
    void* provider=nullptr;
    static_assert(sizeof(provider)==sizeof(report.emitter_object_token));
    std::memcpy(&provider,&report.emitter_object_token,sizeof(provider));
    report.emitter_was_invoked=true;
    if(!CallTrustedSyntheticEmitter(provider,engine)) {
        report.stage=Stage::EmitterRejected;
        return report;
    }
    report.emitter_connected=true;
    report.stage=Stage::EmitterConnectedTailDisabled;
    if(role==init::Role::Server) {
        // Original server does NOT store globalvars before the
        // emitter call. Its 0x22572190 store follows a TRUE result.
        report.server_globals={
            kServerOriginalGlobalsVA,base::NativeToken(globals)};
        report.server_globals_written_after_emitter=true;
    }
    return report;
}
inline GateReport& LastClientReport() noexcept {
    static GateReport result{};
    return result;
}
inline GateReport& LastServerReport() noexcept {
    static GateReport result{};
    return result;
}
class ClientEmitterSmoke final {
public:
    virtual std::int32_t Init(Factory engine,void* second,void* globals) noexcept {
        (void)second;
        LastClientReport()=RunGate(init::Role::Client,engine,nullptr,globals);
        return 0; // original remaining tail intentionally disabled
    }
    virtual void Unsupported01() noexcept {}
    virtual void Unsupported02() noexcept {}
    virtual void Unsupported03() noexcept {}
    virtual void Unsupported04() noexcept {}
    virtual void Unsupported05() noexcept {}
    virtual void Unsupported06() noexcept {}
    virtual void Unsupported07() noexcept {}
    virtual void Unsupported08() noexcept {}
    virtual void Unsupported09() noexcept {}
    virtual void Unsupported10() noexcept {}
    virtual void Unsupported11() noexcept {}
    virtual void Unsupported12() noexcept {}
    virtual void Unsupported13() noexcept {}
    virtual void Unsupported14() noexcept {}
    virtual void Unsupported15() noexcept {}
    virtual void Unsupported16() noexcept {}
    virtual void Unsupported17() noexcept {}
    virtual void Unsupported18() noexcept {}
    virtual void Unsupported19() noexcept {}
    virtual void Unsupported20() noexcept {}
    virtual void Unsupported21() noexcept {}
    virtual void Unsupported22() noexcept {}
    virtual void Unsupported23() noexcept {}
    virtual void Unsupported24() noexcept {}
    virtual void Unsupported25() noexcept {}
    virtual void Unsupported26() noexcept {}
    virtual void Unsupported27() noexcept {}
    virtual void Unsupported28() noexcept {}
    virtual void Unsupported29() noexcept {}
    virtual void Unsupported30() noexcept {}
    virtual void Unsupported31() noexcept {}
    virtual void Unsupported32() noexcept {}
    virtual bool DispatchUserMessage(std::int32_t id,NativeBfRead* reader) noexcept {
        return id==kSyntheticDDId && reader!=nullptr;
    }
};
class ServerEmitterSmoke final {
public:
    virtual bool Init(Factory engine,void* second,Factory filesystem,
                      void* globals) noexcept {
        (void)second;
        LastServerReport()=RunGate(init::Role::Server,engine,filesystem,globals);
        return false; // original remaining tail intentionally disabled
    }
    virtual void Unsupported01() noexcept {}
    virtual void Unsupported02() noexcept {}
    virtual void Unsupported03() noexcept {}
    virtual void Unsupported04() noexcept {}
    virtual void Unsupported05() noexcept {}
    virtual void Unsupported06() noexcept {}
    virtual void Unsupported07() noexcept {}
    virtual void Unsupported08() noexcept {}
    virtual void Unsupported09() noexcept {}
    virtual void Unsupported10() noexcept {}
    virtual void Unsupported11() noexcept {}
    virtual void Unsupported12() noexcept {}
    virtual void Unsupported13() noexcept {}
    virtual void Unsupported14() noexcept {}
    virtual void Unsupported15() noexcept {}
    virtual void Unsupported16() noexcept {}
    virtual void Unsupported17() noexcept {}
    virtual void Unsupported18() noexcept {}
    virtual void Unsupported19() noexcept {}
    virtual void Unsupported20() noexcept {}
    virtual void Unsupported21() noexcept {}
    virtual void Unsupported22() noexcept {}
    virtual void Unsupported23() noexcept {}
    virtual void Unsupported24() noexcept {}
    virtual void Unsupported25() noexcept {}
    virtual void Unsupported26() noexcept {}
    virtual void Unsupported27() noexcept {}
    virtual bool GetUserMessageInfo(std::int32_t id,char* name,
                                     std::int32_t capacity,
                                     std::int32_t* length) noexcept {
        if(id!=kSyntheticDDId || !name || !length ||
           capacity<static_cast<std::int32_t>(sizeof(kDDName)))return false;
        std::memcpy(name,kDDName,sizeof(kDDName));
        *length=-1;
        return true;
    }
};
static_assert(sizeof(ClientEmitterSmoke)==4u &&
              sizeof(ServerEmitterSmoke)==4u);
static_assert(base::kClientDispatchSlot==33u &&
              base::kServerMessageInfoSlot==28u);
using CreateInterfaceFn=base::CreateInterfaceFn;
using ClientInitFn=base::ClientInitFn;
using ServerInitFn=base::ServerInitFn;
using ReadTraceFn=bool (__cdecl*)(GateReport*);
using ClientDispatchFn=base::ClientDispatchFn;
using ServerMessageInfoFn=base::ServerMessageInfoFn;
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(!CanPublishRetailModules());
} // namespace
