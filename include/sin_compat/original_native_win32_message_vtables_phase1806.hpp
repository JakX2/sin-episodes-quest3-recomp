#pragma once
// Phase1806: NATIVE x86 Windows synthetic LoadLibrary/CreateInterface
// smoke, NOT original SiN Episodes DLLs or drop-in engine modules.
// ONLY virtual slot VClient011+0x84 and ServerGameDLL003+0x70
// have source-authenticated signatures. Every other slot is an
// UNSUPPORTED placeholder and MUST NOT be called by retail engine.
#if !defined(_WIN32) || (!defined(_M_IX86) && !defined(__i386__))
#error Phase1806 requires native Win32 x86 and MSVC-compatible thiscall
#endif
#include <cstddef>
#include <cstdint>
#include <cstring>
namespace sin_compat::original_native_win32_message_vtables_phase1806 {
inline constexpr std::uint32_t kClientDispatchVtableOffset=0x84u;
inline constexpr std::uint32_t kServerGetInfoVtableOffset=0x70u;
inline constexpr std::uint32_t kSourceVClient011Vtable=0x24296C6Cu;
inline constexpr std::uint32_t kSourceVClient011DispatchVA=0x240FDCD0u;
inline constexpr std::uint32_t kSourceServerGameDLL003Vtable=0x22442EFCu;
inline constexpr std::uint32_t kSourceServerGetInfoVA=0x221E7C80u;
inline constexpr std::int32_t kSyntheticDDId=71; // deliberately NOT retail ID
inline constexpr char kDDName[]="DDDecisionMade";
struct NativeBfReadImage final {
    std::uint32_t words[6]{}; // ORIGINAL bf_read x86 is 24 bytes
};
static_assert(sizeof(void*)==4u,"Native x86 pointers only");
static_assert(sizeof(NativeBfReadImage)==24u);

// This class intentionally omits original initialization, prediction,
// networkable/entity registration, rendering and teardown behavior.
// It is NEVER safe to drop into the original game's bin directory.
class ClientOnlySmoke final {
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
                                      NativeBfReadImage* reader) noexcept {
        // Genuine x86 member virtual dispatch is exercised by the
        // Win32 loader test. No unverified original reader pointers
        // or retail callbacks are touched.
        return id==kSyntheticDDId && reader!=nullptr;
    }
};
class ServerOnlySmoke final {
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
    virtual bool GetUserMessageInfo(std::int32_t id,char* dest,
                                    std::int32_t maxNameBytes,
                                    std::int32_t* length) noexcept {
        if(id!=kSyntheticDDId || !dest || !length ||
           maxNameBytes<static_cast<std::int32_t>(sizeof(kDDName)))
            return false;
        // Retail uses its own string-copy implementation. This
        // defensive host test refuses undersized destinations.
        std::memcpy(dest,kDDName,sizeof(kDDName));
        *length=-1;
        return true;
    }
};
static_assert(sizeof(ClientOnlySmoke)==4u);
static_assert(sizeof(ServerOnlySmoke)==4u);
static_assert(kClientDispatchVtableOffset/4u==33u);
static_assert(kServerGetInfoVtableOffset/4u==28u);

using InterfaceFactory=void* (__cdecl*)(const char*,std::int32_t*);
using NativeClientDispatch=bool (__thiscall*)(void*,std::int32_t,
                                                NativeBfReadImage*);
using NativeServerMessageInfo=bool (__thiscall*)(void*,std::int32_t,
                                                  char*,std::int32_t,
                                                  std::int32_t*);
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(!CanPublishRetailModules());
} // namespace
