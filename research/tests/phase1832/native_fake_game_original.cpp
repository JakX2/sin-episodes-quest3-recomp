// Phase1832: original-free native PE32 i386 fake original game-DLLs.
// Built as sin_original_client.dll / sin_original_server.dll,
// then dynamically loaded through the ACTUAL independently compiled
// client.dll / server.dll proxy binaries in the same Windows process.
//
// This deliberately invokes Native x86 THISCALL equivalent Init:
// client three Source engine stack args, server FOUR engine args.
// All original 2006 PE32 whole SHA pin checks MUST reject these fakes
// and continue pure forwarding. No original proprietary game code.
#include <cstddef>
#include <cstdint>
#include <cstring>

#if defined(SIN_PHASE1832_BOOT_FAKE_SERVER)==defined(SIN_PHASE1832_BOOT_FAKE_CLIENT)
#error Exactly one original-free synthetic 2006 Source game role is required
#endif
#if !defined(_M_IX86) && !defined(__i386__)
#error Original native Source GameDLL Init fake must compile x86
#endif
#if defined(SIN_PHASE1832_BOOT_FAKE_SERVER)
#define SIN_FAKE_BOOT_EXPECTED_INTERFACE "ServerGameDLL003"
inline constexpr std::size_t kBootSlotCount=31u;
class CGrenadeHomer {public:virtual void Detonate();};
class CGrenadePathfollower {public:virtual void Detonate();};
class CGrenadeSpitMutant {public:virtual void Detonate();};
class CGrenadeSpitPoison {public:virtual void Detonate();};
void CGrenadeHomer::Detonate(){}
void CGrenadePathfollower::Detonate(){}
void CGrenadeSpitMutant::Detonate(){}
void CGrenadeSpitPoison::Detonate(){}
#else
#define SIN_FAKE_BOOT_EXPECTED_INTERFACE "VClient011"
inline constexpr std::size_t kBootSlotCount=48u;
#endif

namespace {
struct FakeGame final {
    void** native_vtable;
    std::uint32_t native_init_calls;
    std::uint32_t native_other_calls;
    std::uint32_t native_argument_matches;
    std::uint32_t requested_return_value;
};
FakeGame g_original_fake{};
void* g_vtable[kBootSlotCount]{};
bool g_constructed=false;
bool g_seen_names=false;
std::uint32_t g_ignored_unsupported_count=0u;

unsigned __fastcall FakeOriginalOtherSlot1(void* self,void* unusedEDX) {
    (void)unusedEDX;
    auto* f=static_cast<FakeGame*>(self);
    ++f->native_other_calls;
    return 42u;
}
#if defined(SIN_PHASE1832_BOOT_FAKE_SERVER)
unsigned char __fastcall FakeOriginalServerInit(
    void* self,void* unusedEDX,void* engine,
    void* second,void* filesystem,void* globals) {
    (void)unusedEDX;
    auto* f=static_cast<FakeGame*>(self);
    ++f->native_init_calls;
    if(engine==reinterpret_cast<void*>(0x11100000u) &&
       second==reinterpret_cast<void*>(0x22200000u) &&
       filesystem==reinterpret_cast<void*>(0x33300000u) &&
       globals==reinterpret_cast<void*>(0x44400000u))
        ++f->native_argument_matches;
    return static_cast<unsigned char>(f->requested_return_value);
}
#else
int __fastcall FakeOriginalClientInit(
    void* self,void* unusedEDX,void* engine,
    void* second,void* globals) {
    (void)unusedEDX;
    auto* f=static_cast<FakeGame*>(self);
    ++f->native_init_calls;
    if(engine==reinterpret_cast<void*>(0x11100000u) &&
       second==reinterpret_cast<void*>(0x22200000u) &&
       globals==reinterpret_cast<void*>(0x44400000u))
        ++f->native_argument_matches;
    return static_cast<int>(f->requested_return_value);
}
#endif
void InitializeFakeOriginalVtable() {
    if(g_constructed)return;
    for(std::size_t i=0u;i<kBootSlotCount;++i) {
        const auto method=&FakeOriginalOtherSlot1;
        static_assert(sizeof(method)==sizeof(void*));
        std::memcpy(&g_vtable[i],&method,sizeof(method));
    }
#if defined(SIN_PHASE1832_BOOT_FAKE_SERVER)
    const auto init=&FakeOriginalServerInit;
#else
    const auto init=&FakeOriginalClientInit;
#endif
    static_assert(sizeof(init)==sizeof(void*));
    std::memcpy(&g_vtable[0],&init,sizeof(init));
    g_original_fake.native_vtable=g_vtable;
    g_original_fake.requested_return_value=1u;
    g_constructed=true;
}
} // namespace

extern "C" void* __cdecl CreateInterface(const char* name,int* status) {
    if(status)*status=1;
    if(!name||std::strcmp(name,SIN_FAKE_BOOT_EXPECTED_INTERFACE)!=0)
        return nullptr;
    InitializeFakeOriginalVtable();
    g_seen_names=true;
    if(status)*status=0;
    return &g_original_fake;
}
extern "C" __declspec(dllexport)
std::uint32_t __cdecl SinPhase1832OriginalInitCallCount() {
    return g_original_fake.native_init_calls;
}
extern "C" __declspec(dllexport)
std::uint32_t __cdecl SinPhase1832OriginalInitArgumentMatches() {
    return g_original_fake.native_argument_matches;
}
extern "C" __declspec(dllexport)
std::uint32_t __cdecl SinPhase1832OriginalOtherSlotCalls() {
    return g_original_fake.native_other_calls;
}
extern "C" __declspec(dllexport)
void __cdecl SinPhase1832OriginalSetInitReturn(std::uint32_t value) {
    g_original_fake.requested_return_value=value;
}
extern "C" __declspec(dllexport)
std::uint32_t __cdecl SinPhase1832OriginalFakeFactoryObserved() {
    return g_seen_names?1u:0u;
}
