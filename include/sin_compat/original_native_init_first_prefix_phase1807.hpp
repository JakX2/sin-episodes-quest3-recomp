#pragma once
// Phase1807: native MSVC x86 ABI smoke for the FIRST required Init
// factory query only. The original methods have LONG unimplemented
// tails (server 875B, client 1220B). Both test Init implementations
// ALWAYS RETURN FAILURE and MUST NOT be used with the original engine.
#if !defined(_WIN32) || (!defined(_M_IX86) && !defined(__i386__))
#error Phase1807 requires native x86 Windows ABI
#endif
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_compat::original_native_init_first_prefix_phase1807 {
using Factory=void* (__cdecl*)(const char*,std::int32_t*);
inline constexpr char kClientFirstQuery[]="VEngineClient012";
inline constexpr char kServerFirstQuery[]="VEngineServer021";
inline constexpr char kClientInterface[]="VClient011";
inline constexpr char kServerInterface[]="ServerGameDLL003";
inline constexpr std::int32_t kSyntheticDDId=71;
inline constexpr char kDDName[]="DDDecisionMade";
struct NativeBfRead final {std::uint32_t fields[6]{};};
static_assert(sizeof(NativeBfRead)==24u && sizeof(void*)==4u);

class ClientStartupSmoke final {
public:
    // Source original 0x240FE0E0, virtual slot zero. THISCALL,
    // three stack DWORD args; original failure exits EAX=0, RET 12.
    virtual std::int32_t Init(Factory engineFactory,void* unusedSecond,
                              void* globals) noexcept {
        (void)unusedSecond;
        if(!engineFactory || !globals)return 0; // host safety only
        (void)engineFactory(kClientFirstQuery,nullptr);
        return 0; // fail closed: NEVER claim original Init completed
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
        return id==kSyntheticDDId && reader!=nullptr;
    }
};
class ServerStartupSmoke final {
public:
    // Source original 0x221E7640, virtual slot zero. THISCALL,
    // four stack DWORD args; original failure exits AL=0, RET 16.
    // The third argument is a separate filesystem factory.
    virtual bool Init(Factory engineFactory,void* unusedSecond,
                      Factory filesystemFactory,void* globals) noexcept {
        (void)unusedSecond;
        if(!engineFactory || !filesystemFactory || !globals)return false;
        (void)engineFactory(kServerFirstQuery,nullptr);
        return false; // fail closed: no original subsystem startup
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
                                     std::int32_t maxNameBytes,
                                     std::int32_t* length) noexcept {
        if(id!=kSyntheticDDId || !name || !length ||
           maxNameBytes<static_cast<std::int32_t>(sizeof(kDDName)))
            return false;
        std::memcpy(name,kDDName,sizeof(kDDName));
        *length=-1;
        return true;
    }
};
static_assert(sizeof(ClientStartupSmoke)==4u);
static_assert(sizeof(ServerStartupSmoke)==4u);
inline constexpr std::uint32_t kClientDispatchSlot=0x84u/4u;
inline constexpr std::uint32_t kServerUserMessageInfoSlot=0x70u/4u;
static_assert(kClientDispatchSlot==33u && kServerUserMessageInfoSlot==28u);

using CreateInterfaceFn=void* (__cdecl*)(const char*,std::int32_t*);
using ClientInitFn=std::int32_t (__thiscall*)(void*,Factory,void*,void*);
using ServerInitFn=bool (__thiscall*)(void*,Factory,void*,Factory,void*);
using ClientDispatchFn=bool (__thiscall*)(void*,std::int32_t,NativeBfRead*);
using ServerGetInfoFn=bool (__thiscall*)(void*,std::int32_t,
                                          char*,std::int32_t,std::int32_t*);
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(!CanPublishRetailModules());
} // namespace
