#pragma once
// Phase1821: fully source-authenticated 36-byte original server.dll
// ConVar registration dispatcher 0x2225B350 and 35-byte caller
// 0x221E6450, both invoked by original ServerGameDLL003 Init
// between first event resource and required sv_cheats lookup.
//
// Native Win32 x86 TEST-ONLY objects; original source VAs inert,
// and no original retail engine/function pointer is ever called.
// Source code:
//  DWORD[0x2257AC2C] = original stack arg (0x22510164)
//  for (node=DWORD[0x2257AC28];node;node=saved_next) {
//      saved_next=DWORD[node+4];  // BEFORE vtable call
//      node->virtual[+0x20]();   // registration callback
//  }
//  developer = EngineCvar002->virtual[+0x0C]("developer")
//  DWORD[0x22571C58] = developer; // no immediate null abort
//
// Original 0x221E6450 calls the 36B list dispatcher directly
// and 0x2225B350 has no cycle guard: host safety adds max64.
#if !defined(_WIN32) || (!defined(_M_IX86) && !defined(__i386__))
#error Phase1821 requires native Win32 x86 source interface ABI
#endif
#include "sin_compat/original_server_events_svcheats_phase1820.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_compat::original_server_cvar_register_phase1821 {
namespace prior=original_server_events_svcheats_phase1820;
inline constexpr std::uint32_t kOriginalRegisterAllVA=0x2225B350u;
inline constexpr std::uint32_t kOriginalRegisterAllBytes=36u;
inline constexpr std::uint32_t kOriginalRegisterCallerVA=0x221E6450u;
inline constexpr std::uint32_t kOriginalRegisterCallerBytes=35u;
inline constexpr std::uint32_t kOriginalSourceRegisterListHead=0x2257AC28u;
inline constexpr std::uint32_t kOriginalRegistrationAccessorGlobal=0x2257AC2Cu;
inline constexpr std::uint32_t kOriginalRegistrationAccessorValueVA=0x22510164u;
inline constexpr std::uint32_t kOriginalCvarEngineGlobalVA=0x225721A0u;
inline constexpr std::uint32_t kOriginalDeveloperGlobalVA=0x22571C58u;
inline constexpr std::uint32_t kOriginalDeveloperNameLiteralVA=0x22441F34u;
inline constexpr char kDeveloperConVarName[]="developer";
inline constexpr std::uint32_t kOriginalRegisterVtableByteOffset=0x20u;
inline constexpr std::uint32_t kOriginalCvarGetNamedByteOffset=0x0Cu;
inline constexpr std::uint32_t kOriginalNodeNextByteOffset=4u;
inline constexpr std::size_t kMaxSyntheticNodes=64u;
static_assert(sizeof(void*)==4u);
static_assert(kOriginalRegisterVtableByteOffset/4u==8u &&
              kOriginalCvarGetNamedByteOffset/4u==3u);

using RegisterNodeFn=void (__thiscall*)(void*);
using GetDeveloperFn=void* (__thiscall*)(void*,const char*);
struct RegistrationTrace final {
    std::uint32_t accessorGlobalOriginalVA=kOriginalRegistrationAccessorGlobal;
    std::uint32_t sourceAccessorToken=kOriginalRegistrationAccessorValueVA;
    std::uint32_t developerGlobalOriginalVA=kOriginalDeveloperGlobalVA;
    std::uint32_t developerPointerToken=0u;
    std::size_t nodesVisited=0u;
    std::size_t registerVtableCallbacks=0u;
    bool savedNextBeforeCallback=true;
    bool developerLookupCalled=false;
    bool developerFound=false;
    bool hostCycleGuardTriggered=false;
    bool fullOriginalInitImplemented=false;
};
inline RegistrationTrace RunRegisterAndDeveloper(
    void* syntheticHead,void* syntheticCvarProvider) noexcept {
    RegistrationTrace result{};
    // Original sets registration accessor even if the linked list
    // head is NULL. It MUST precede the per-node callbacks.
    std::uintptr_t visited[kMaxSyntheticNodes]{};
    void* cursor=syntheticHead;
    for(std::size_t count=0u;cursor!=nullptr;++count) {
        if(count==kMaxSyntheticNodes) {
            result.hostCycleGuardTriggered=true;
            return result;
        }
        const auto address=reinterpret_cast<std::uintptr_t>(cursor);
        for(std::size_t i=0u;i<count;++i) {
            if(visited[i]==address) {
                result.hostCycleGuardTriggered=true;
                return result;
            }
        }
        visited[count]=address;
        ++result.nodesVisited;
        // Exact original 36B helper reads the next pointer BEFORE
        // invoking vtable+0x20, so callback mutation of node+4
        // does not change current traversal order.
        std::uintptr_t savedNext=0u;
        std::memcpy(&savedNext,
            reinterpret_cast<const unsigned char*>(cursor)+4u,
            sizeof(savedNext));
        const auto registerNode=prior::SyntheticSlot<RegisterNodeFn>(
            cursor,kOriginalRegisterVtableByteOffset/4u);
        if(!registerNode)return result;
        ++result.registerVtableCallbacks;
        registerNode(cursor);
        std::memcpy(&cursor,&savedNext,sizeof(cursor));
    }
    // The following wrapper requests optional developer ConVar via
    // engine VEngineCvar002's virtual slot +0x0C, ONE string arg.
    // Original EAX is stored to 0x22571C58, no immediately checked
    // failure. Host safely rejects NULL provider rather than crash.
    const auto get=prior::SyntheticSlot<GetDeveloperFn>(
        syntheticCvarProvider,kOriginalCvarGetNamedByteOffset/4u);
    if(!get)return result;
    result.developerLookupCalled=true;
    void* variable=get(syntheticCvarProvider,kDeveloperConVarName);
    result.developerPointerToken=prior::PointerToken(variable);
    result.developerFound=variable!=nullptr;
    return result;
}
struct SelectedSourceTrace final {
    RegistrationTrace registration{};
    prior::LookupReport requiredCheats{};
    std::size_t originalEventVirtualCalls=0u;
    bool missingCheatsWouldAbortOriginalInit=false;
    bool fullOriginalInitImplemented=false;
};
inline SelectedSourceTrace RunSelectedStartup(
    void* syntheticEventManager,void* convarHead,
    void* syntheticCvarEngine) noexcept {
    SelectedSourceTrace output{};
    const auto eventMethod=prior::SyntheticSlot<prior::LoadEventsFn>(
        syntheticEventManager,prior::kOriginalEventLoadVirtualByteOffset/4u);
    if(!eventMethod)return output;
    // Source first event call is immediately followed by original
    // 0x221E6450 35-byte ConVar wrapper at 0x221E7842.
    (void)eventMethod(syntheticEventManager,prior::kEngineEventResource);
    ++output.originalEventVirtualCalls;
    output.registration=RunRegisterAndDeveloper(
        convarHead,syntheticCvarEngine);
    if(output.registration.hostCycleGuardTriggered ||
       !output.registration.developerLookupCalled)return output;
    // Original requires sv_cheats AFTER the optional developer
    // pointer was stored; developer NULL is not immediate failure.
    output.requiredCheats=prior::FindSyntheticNamedNode(
        convarHead,prior::kRequiredCheatName);
    output.missingCheatsWouldAbortOriginalInit=
        output.requiredCheats.selected==nullptr;
    if(output.missingCheatsWouldAbortOriginalInit)return output;
    // Real Source Init executes many MORE helpers between cheats
    // and second event; this selected-source test does NOT.
    (void)eventMethod(syntheticEventManager,prior::kModEventResource);
    ++output.originalEventVirtualCalls;
    return output;
}
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(!CanPublishRetailModules());
} // namespace
