#pragma once
// Phase1820: original 2006 PE32 server startup 54B named ConVar
// list lookup 0x2225BC00 and two Source game-event resource loads.
// Native Win32 x86 test-only interface ABI. Calls ONLY objects
// constructed by the synthetic test EXE, never retail engine code.
// Source 'sv_cheats' registry lookup is mandatory; returned NULL
// makes original ServerGameDLL003 Init take common failure exit.
//
// Original 54B lookup:
//   ESI = DWORD[0x2257AC28]   (list head)
//   call vtable[0x10] on ESI  (get each item's name)
//   compare lookup key vs item name via 0x223A5574
//   ESI = DWORD[ESI+4]        (next)
//   return ESI on case-insensitive match, NULL at end.
//
// Source comparison goes through old CRT locale case folding;
// this bounded TEST model uses ASCII case folding, suitable for
// the exact source string 'sv_cheats'. Non-ASCII equivalence NOT proven.
#if !defined(_WIN32) || (!defined(_M_IX86) && !defined(__i386__))
#error Phase1820 requires native Win32 x86 for exact 2006 PE32 virtual layouts
#endif
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_compat::original_server_events_svcheats_phase1820 {
inline constexpr std::uint32_t kOriginalServerInitVA=0x221E7640u;
inline constexpr std::uint32_t kOriginalEventManagerGlobalVA=0x225721C4u;
inline constexpr std::uint32_t kOriginalConsoleCommandHeadVA=0x2257AC28u;
inline constexpr std::uint32_t kOriginalLookupFunctionVA=0x2225BC00u;
inline constexpr std::uint32_t kOriginalLookupFunctionBytes=54u;
inline constexpr std::uint32_t kOriginalCaseInsensitiveCompareVA=0x223A5574u;
inline constexpr std::uint32_t kOriginalFirstEventCallVA=0x221E783Fu;
inline constexpr std::uint32_t kOriginalSecondEventCallVA=0x221E7924u;
inline constexpr std::uint32_t kOriginalFindCheatsCallVA=0x221E784Cu;
inline constexpr std::uint32_t kOriginalCheatsResultGlobalVA=0x22575E68u;
inline constexpr std::uint32_t kOriginalInitFailureExitVA=0x221E79A1u;
inline constexpr std::uint32_t kOriginalNodeNextByteOffset=4u;
inline constexpr std::uint32_t kOriginalNodeNameVirtualByteOffset=0x10u;
inline constexpr std::uint32_t kOriginalEventLoadVirtualByteOffset=4u;
inline constexpr char kEngineEventResource[]="resource/gameevents.res";
inline constexpr char kModEventResource[]="resource/ModEvents.res";
inline constexpr char kRequiredCheatName[]="sv_cheats";
inline constexpr std::size_t kMaxHostListNodes=64u;
static_assert(sizeof(void*)==4u);
static_assert(kOriginalNodeNameVirtualByteOffset/4u==4u);
static_assert(kOriginalEventLoadVirtualByteOffset/4u==1u);

using GetNameFn=const char* (__thiscall*)(void*);
using LoadEventsFn=bool (__thiscall*)(void*,const char*);
struct LookupReport final {
    void* selected=nullptr;
    std::uint32_t selectedToken=0u;
    std::size_t entriesVisited=0u;
    std::size_t nameVirtualCalls=0u;
    bool stoppedByCycleGuard=false;
    bool nullHead=false;
};
inline std::uint32_t PointerToken(const void* ptr) noexcept {
    std::uint32_t token=0u;
    static_assert(sizeof(token)==sizeof(ptr));
    std::memcpy(&token,&ptr,sizeof(token));
    return token;
}
template <typename Fn>
inline Fn SyntheticSlot(const void* provider,std::size_t index) noexcept {
    static_assert(sizeof(Fn)==sizeof(void*));
    if(!provider)return nullptr;
    const std::uintptr_t* table=nullptr;
    std::memcpy(&table,provider,sizeof(table));
    if(!table)return nullptr;
    const auto address=table[index];
    Fn result=nullptr;
    std::memcpy(&result,&address,sizeof(result));
    return result;
}
inline unsigned char AsciiFold(unsigned char c) noexcept {
    return c>='A'&&c<='Z'?
        static_cast<unsigned char>(c+('a'-'A')):c;
}
inline bool AsciiNameEquals(const char* x,const char* y) noexcept {
    if(!x||!y)return false;
    for(std::size_t i=0u;i<128u;++i) {
        const auto a=AsciiFold(static_cast<unsigned char>(x[i]));
        const auto b=AsciiFold(static_cast<unsigned char>(y[i]));
        if(a!=b)return false;
        if(a==0u)return true;
    }
    return false; // added host safety: do not chase very long names
}

// Original source node memory layout: [0]=vptr, [4]=next.
// Both pointers point to SYNTHETIC allocation in the test EXE;
// this model never reads original 0x2257AC28 process memory.
inline LookupReport FindSyntheticNamedNode(void* syntheticHead,
                                            const char* requested) noexcept {
    LookupReport result{};
    result.nullHead=syntheticHead==nullptr;
    if(!requested||requested[0]=='\0')return result; // host safeguard
    std::uintptr_t visited[kMaxHostListNodes]{};
    void* cursor=syntheticHead;
    for(std::size_t count=0u;cursor!=nullptr;++count) {
        if(count==kMaxHostListNodes) {
            result.stoppedByCycleGuard=true;
            return result;
        }
        const auto address=reinterpret_cast<std::uintptr_t>(cursor);
        for(std::size_t i=0u;i<count;++i)if(visited[i]==address) {
            result.stoppedByCycleGuard=true;
            return result;
        }
        visited[count]=address;
        ++result.entriesVisited;
        const auto getter=SyntheticSlot<GetNameFn>(cursor,4u);
        if(!getter)return result;
        ++result.nameVirtualCalls;
        const char* originalName=getter(cursor);
        if(AsciiNameEquals(requested,originalName)) {
            result.selected=cursor;
            result.selectedToken=PointerToken(cursor);
            return result;
        }
        // Source reads DWORD[node+4], independent of the returned
        // string pointer. No rollback or mutation of the linked list.
        std::uintptr_t following=0u;
        std::memcpy(&following,
            reinterpret_cast<const unsigned char*>(cursor)+4u,
            sizeof(following));
        std::memcpy(&cursor,&following,sizeof(cursor));
    }
    return result;
}
struct SelectedStartupTrace final {
    std::size_t eventCalls=0u;
    std::size_t totalNamesVisited=0u;
    bool eventProviderValid=false;
    bool cheatsRequiredLookupAttempted=false;
    bool cheatsPresent=false;
    bool originalInitWouldFailAtCheats=false;
    bool fullOriginalInitImplemented=false;
    std::uint32_t sourceCheatsGlobalToken=0u;
};
inline SelectedStartupTrace RunSelectedStartupProof(
        void* syntheticEventManager,void* syntheticConvarHead) noexcept {
    SelectedStartupTrace result{};
    const auto load=SyntheticSlot<LoadEventsFn>(
        syntheticEventManager,kOriginalEventLoadVirtualByteOffset/4u);
    if(!load)return result;
    result.eventProviderValid=true;
    // The full original ServerGameDLL003 Init has many helpers
    // BETWEEN these calls. We exercise only the two source-proven
    // event registration methods, not a fictional continuous Init.
    (void)load(syntheticEventManager,kEngineEventResource);
    ++result.eventCalls;
    const auto found=FindSyntheticNamedNode(syntheticConvarHead,
                                            kRequiredCheatName);
    result.cheatsRequiredLookupAttempted=true;
    result.totalNamesVisited=found.entriesVisited;
    result.cheatsPresent=found.selected!=nullptr;
    result.originalInitWouldFailAtCheats=!result.cheatsPresent;
    result.sourceCheatsGlobalToken=found.selectedToken;
    if(!result.cheatsPresent)return result;
    (void)load(syntheticEventManager,kModEventResource);
    ++result.eventCalls;
    // Even when all selected paths succeed, missing original math,
    // game system registration and 3 later BOOL gates remain.
    result.fullOriginalInitImplemented=false;
    return result;
}
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(!CanPublishRetailModules());
} // namespace
