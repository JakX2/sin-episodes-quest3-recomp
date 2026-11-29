#pragma once
// Phase1808: actual synthetic native MSVC x86 Init calls to ALL
// original Phase658 required interface factories (16 server /
// 21 client). Stops BEFORE original VSoundEmitter001 and hardware
// config gates. Init ALWAYS returns failure; not retail modules.
// Never use original DLL pointers or call unverified engine slots.
#if !defined(_WIN32) || (!defined(_M_IX86) && !defined(__i386__))
#error Phase1808 requires native 32-bit Windows
#endif
#include "sin_compat/original_module_init_phase658.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_compat::original_native_required_factory_prefix_phase1808 {
namespace init=original_module_init_phase658;
using Factory=void* (__cdecl*)(const char*,std::int32_t*);
inline constexpr char kClientInterface[]="VClient011";
inline constexpr char kServerInterface[]="ServerGameDLL003";
inline constexpr char kDDName[]="DDDecisionMade";
inline constexpr std::int32_t kSyntheticDDId=71;
inline constexpr std::size_t kServerRequired=16u;
inline constexpr std::size_t kClientRequired=21u;
inline constexpr std::size_t kMaxRequired=21u;
struct NativeBfRead final {std::uint32_t words[6]{};};
struct HostGlobal final {
    std::uint32_t original_va=0u; // source label, NOT a valid pointer
    std::uint32_t value_token=0u; // host-owned opaque x86 pointer token
};
struct PrefixObservation final {
    std::array<HostGlobal,kMaxRequired> stores{};
    std::size_t attempted=0u;
    std::size_t required_complete=0u;
    bool complete=false; // only REQUIRED query prefix, never Init
    HostGlobal clientGlobalsBeforeQueries{}; // Phase658 source store-before-query
    bool clientStoredGlobalsEarly=false;
};
static_assert(sizeof(void*)==4u && sizeof(NativeBfRead)==24u);
inline std::uint32_t NativeToken(const void* p) noexcept {
    std::uint32_t token=0u;
    static_assert(sizeof(token)==sizeof(p));
    std::memcpy(&token,&p,sizeof(token));
    return token;
}
// The manifest is Phase658 original-source-verified and linked from
// src/original_module_init_phase658.cpp, so we NEVER copy or invent
// these 37 original required version queries in test DLLs.
inline PrefixObservation RunRequiredQueries(init::Role role,
                                            Factory engineFactory,
                                            Factory filesystemFactory,
                                            void* globals) noexcept {
    PrefixObservation observed{};
    if(!engineFactory || !globals ||
       (role==init::Role::Server && !filesystemFactory))return observed;
    const auto source=init::original_manifest(role);
    if(source.count>observed.stores.size())return observed;
    if(role==init::Role::Client) {
        observed.clientGlobalsBeforeQueries={
            init::kClientGlobalsVA,NativeToken(globals)};
        observed.clientStoredGlobalsEarly=true;
    }
    for(std::size_t i=0u;i<source.count;++i) {
        const auto& query=source.queries[i];
        const Factory provider=query.factory==init::Factory::FileSystem?
                                filesystemFactory:engineFactory;
        // Exact original query name + NULL optional result code.
        void* result=provider(query.name,nullptr);
        observed.stores[i]={query.target_global_va,NativeToken(result)};
        ++observed.attempted;
        // Original Init writes EAX to the appropriate global
        // BEFORE aborting on null. We record this in host-owned
        // observation state, NOT at the commercial source VA.
        if(!result)return observed;
        ++observed.required_complete;
    }
    observed.complete=observed.required_complete==source.count;
    return observed;
}
class ClientPrefixSmoke final {
public:
    // Original VClient011 Init thiscall, three stack DWORD args.
    virtual std::int32_t Init(Factory engine,void* second,void* globals) noexcept {
        (void)second;
        const auto prefix=RunRequiredQueries(init::Role::Client,engine,nullptr,globals);
        (void)prefix;
        // IMPORTANT: Original 1220B Init contains more work after
        // these 21 calls. Even perfect queries DO NOT finish Init.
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
    virtual bool DispatchUserMessage(std::int32_t id,NativeBfRead* reader) noexcept {
        return id==kSyntheticDDId && reader!=nullptr;
    }
};
class ServerPrefixSmoke final {
public:
    // Original ServerGameDLL003 Init thiscall, FOUR stack DWORDs.
    // The third source argument is an independent filesystem factory.
    virtual bool Init(Factory engine,void* second,Factory filesystem,
                      void* globals) noexcept {
        (void)second;
        const auto prefix=RunRequiredQueries(init::Role::Server,engine,filesystem,globals);
        (void)prefix;
        // Original 875B Init still requires emitter + gameplay tail.
        return false;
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
static_assert(sizeof(ClientPrefixSmoke)==4u && sizeof(ServerPrefixSmoke)==4u);
inline constexpr std::size_t kClientDispatchSlot=0x84u/4u;
inline constexpr std::size_t kServerMessageInfoSlot=0x70u/4u;
static_assert(kClientDispatchSlot==33u && kServerMessageInfoSlot==28u);

using CreateInterfaceFn=void* (__cdecl*)(const char*,std::int32_t*);
using ClientInitFn=std::int32_t (__thiscall*)(void*,Factory,void*,void*);
using ServerInitFn=bool (__thiscall*)(void*,Factory,void*,Factory,void*);
using ClientDispatchFn=bool (__thiscall*)(void*,std::int32_t,NativeBfRead*);
using ServerMessageInfoFn=bool (__thiscall*)(void*,std::int32_t,char*,
                                             std::int32_t,std::int32_t*);
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(!CanPublishRetailModules());
} // namespace
