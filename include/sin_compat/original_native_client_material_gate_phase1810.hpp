#pragma once
// Phase1810: authentic 2006 PE32 client Init boundary AFTER the
// VSoundEmitter001 gate, through imported CommandLine()->virtual +0x28
// check of "-textmode", optional VMaterialSystemStub001, and required
// VMaterialSystem076 virtual +0x20 hardware config.
//
// TEST-ONLY native Win32 x86. CommandLine() is supplied by a
// separate explicit synthetic-only provider hook, never a retail
// tier0.dll import. Init ALWAYS returns original failure EAX=0.
#if !defined(_WIN32) || (!defined(_M_IX86) && !defined(__i386__))
#error Phase1810 uses native 32-bit Windows synthetic-only DLL tests
#endif
#include "sin_compat/original_native_emitter_gate_phase1809.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_compat::original_native_client_material_gate_phase1810 {
namespace emitter=original_native_emitter_gate_phase1809;
namespace base=original_native_required_factory_prefix_phase1808;
namespace init=original_module_init_phase658;
using Factory=base::Factory;
using NativeBfRead=base::NativeBfRead;
using CommandLineFactory=void* (__cdecl*)();
using CommandLineCheck=void* (__thiscall*)(void*,const char*);
using MaterialGetConfig=void* (__thiscall*)(void*,const char*,std::int32_t*);
inline constexpr char kClientInterface[]="VClient011";
inline constexpr char kTextModeParam[]="-textmode";
inline constexpr char kOptionalStubVersion[]="VMaterialSystemStub001";
inline constexpr char kHardwareVersion[]="MaterialSystemHardwareConfig012";
inline constexpr std::size_t kMaterialSystemRequiredIndex=7u;
inline constexpr std::uint32_t kOriginalCommandLineImportIatVA=0x24276250u;
inline constexpr std::uint32_t kOriginalCommandLineCallVA=0x240FE32Au;
inline constexpr std::uint32_t kOriginalCheckParmCallVA=0x240FE339u;
inline constexpr std::uint32_t kOriginalTextModeFlagVA=0x2433F6FCu;
inline constexpr std::uint32_t kOriginalOptionalStubQueryVA=0x240FE347u;
inline constexpr std::uint32_t kOriginalOptionalStubGlobalVA=0x2433F6A0u;
inline constexpr std::uint32_t kOriginalHardwareCallVA=0x240FE367u;
inline constexpr std::uint32_t kOriginalHardwareGlobalVA=0x2433F6A4u;
inline constexpr std::size_t kCommandLineVirtualSlot=0x28u/4u;
inline constexpr std::size_t kMaterialGetConfigSlot=0x20u/4u;
enum class Stage : std::uint32_t {
    MissingEmitter=0u,
    MissingSyntheticCommandLine=1u,
    MissingHardwareConfig=2u,
    HardwareAcquiredTailDisabled=3u
};
struct Trace final {
    emitter::GateReport before{};
    Stage stage=Stage::MissingEmitter;
    bool called_command_line_factory=false;
    bool called_command_line_virtual=false;
    bool textmode_checked=false;
    bool textmode_enabled=false;
    bool attempted_optional_stub=false;
    base::HostGlobal optional_stub{};
    bool called_hardware_virtual=false;
    base::HostGlobal hardware{};
};
inline CommandLineFactory& SyntheticCommandLineHook() noexcept {
    static CommandLineFactory fn=nullptr;
    return fn;
}
inline Trace& LastTrace() noexcept {
    static Trace latest{};
    return latest;
}
inline void* PointerFromNativeToken(std::uint32_t token) noexcept {
    void* ptr=nullptr;
    static_assert(sizeof(ptr)==sizeof(token));
    std::memcpy(&ptr,&token,sizeof(token));
    return ptr;
}
template <typename Fn>
inline Fn TrustedSyntheticVirtual(void* instance,
                                   std::size_t slot) noexcept {
    static_assert(sizeof(Fn)==sizeof(void*));
    if(!instance)return nullptr;
    const std::uintptr_t* table=nullptr;
    std::memcpy(&table,instance,sizeof(table));
    if(!table)return nullptr;
    const auto address=table[slot];
    Fn fn=nullptr;
    std::memcpy(&fn,&address,sizeof(address));
    return fn;
}
inline Trace RunClient(Factory engine,void* globals) noexcept {
    Trace result{};
    result.before=emitter::RunGate(init::Role::Client,
                                   engine,nullptr,globals);
    if(!result.before.emitter_connected)return result;
    result.stage=Stage::MissingSyntheticCommandLine;

    // Original PE32 uses imported tier0 CommandLine() IAT entry
    // followed by a *one-argument* thiscall vtable +0x28.
    // The test module supplies a synthetic hook; the external
    // production library import is not loaded or executed.
    const auto external=SyntheticCommandLineHook();
    if(!external)return result;
    result.called_command_line_factory=true;
    void* cmd=external();
    const auto check=TrustedSyntheticVirtual<CommandLineCheck>(
        cmd,kCommandLineVirtualSlot);
    if(!check)return result;
    result.called_command_line_virtual=true;
    void* found=check(cmd,kTextModeParam);
    result.textmode_checked=true;
    result.textmode_enabled=found!=nullptr;

    // Optional source engine factory query with NULL returnCode.
    // Original code stores EAX to global 0x2433F6A0 unconditionally;
    // a NULL value DOES NOT abort before hardware config lookup.
    void* stub=engine(kOptionalStubVersion,nullptr);
    result.attempted_optional_stub=true;
    result.optional_stub={
        kOriginalOptionalStubGlobalVA,base::NativeToken(stub)};
    result.stage=Stage::MissingHardwareConfig;

    // Required hardware configuration via previously acquired
    // VMaterialSystem076 interface virtual +0x20, NOT engine factory.
    if(result.before.prefix.stores.size()<=kMaterialSystemRequiredIndex)
        return result;
    void* material=PointerFromNativeToken(
        result.before.prefix.stores[kMaterialSystemRequiredIndex].value_token);
    const auto get=TrustedSyntheticVirtual<MaterialGetConfig>(
        material,kMaterialGetConfigSlot);
    if(!get)return result;
    result.called_hardware_virtual=true;
    void* hardware=get(material,kHardwareVersion,nullptr);
    result.hardware={
        kOriginalHardwareGlobalVA,base::NativeToken(hardware)};
    if(!hardware) {
        result.stage=Stage::MissingHardwareConfig;
        return result;
    }
    result.stage=Stage::HardwareAcquiredTailDisabled;
    return result;
}
class ClientMaterialSmoke final {
public:
    // Source original VClient011 Init vtable slot zero, THISCALL
    // three stack DWORDs. Any completed prefix STILL FAILS Init.
    virtual std::int32_t Init(Factory engine,void* second,void* globals) noexcept {
        (void)second;
        LastTrace()=RunClient(engine,globals);
        return 0;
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
    virtual bool DispatchUserMessage(std::int32_t id,
                                      NativeBfRead* reader) noexcept {
        return id==emitter::kSyntheticDDId && reader!=nullptr;
    }
};
static_assert(sizeof(void*)==4u && sizeof(ClientMaterialSmoke)==4u);
static_assert(kMaterialSystemRequiredIndex==7u);
static_assert(kCommandLineVirtualSlot==10u);
static_assert(kMaterialGetConfigSlot==8u);
static_assert(base::kClientDispatchSlot==33u);
using CreateInterfaceFn=base::CreateInterfaceFn;
using InitFn=base::ClientInitFn;
using DispatchFn=base::ClientDispatchFn;
using ReadTraceFn=bool (__cdecl*)(Trace*);
using ConfigureCommandLineFn=bool (__cdecl*)(CommandLineFactory);
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(!CanPublishRetailModules());
} // namespace
