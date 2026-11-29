#pragma once
// Phase1825: decompile complete original SiN Episodes server 2006 PE32
// 23-byte x86 generic AutoGameSystem array append wrapper 0x221F56E0.
// It is called exactly SIX times from original ServerGameDLL003 Init
// between required sv_cheats and second game-event resource.
//
// Original source 23B:
//   ECX = DWORD[0x22510A64]               current live count
//   EAX = &original_caller_stack_arg       address of one object DWORD
//   push EAX; push ECX
//   ECX = 0x22510A58                     system pointer array owner
//   call 0x221F54F0                       original insertion helper
//   RET                                  plain cdecl, no cleanup
//
// Source caller pushes six original object DWORDs in succession,
// then corrects original ESP with add esp,0x18 ONCE at 0x221E791C.
// This host model represents caller-visible source argument flow,
// NOT a fake original x86 stack execution. Source VAs are inert.
//
// Reuses Phase660's ORIGINAL insert_original_221f54f0 callback,
// not a new unrelated array insertion implementation.
#include "sin_compat/original_server_autogamesystem_phase660.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace sin_compat::original_server_array_append_phase1825 {
namespace systems=original_server_autogamesystem_phase660;
inline constexpr std::uint32_t kOriginalAppendVA=0x221F56E0u;
inline constexpr std::size_t kOriginalAppendBytes=23u;
inline constexpr std::uint32_t kOriginalNativeInsertVA=0x221F54F0u;
inline constexpr std::uint32_t kOriginalCountGlobalVA=0x22510A64u;
inline constexpr std::uint32_t kOriginalArrayOwnerVA=0x22510A58u;
inline constexpr std::uint32_t kOriginalCallerCleanupVA=0x221E791Cu;
inline constexpr std::uint32_t kOriginalCallerCleanupByteCount=24u;
inline constexpr std::size_t kSourceCalls=6u;
inline constexpr std::array<std::uint32_t,kSourceCalls> kSourceAppendCallsites{{
    0x221E78D8u,0x221E78E3u,0x221E78EEu,
    0x221E78F9u,0x221E7904u,0x221E790Fu
}};
inline constexpr std::array<std::uint32_t,kSourceCalls> kSourceObjectFunctionCalls{{
    0x221E78D2u,0x221E78DDu,0x221E78E8u,
    0x221E78F3u,0x221E78FEu,0x221E7909u
}};
inline constexpr std::array<std::uint32_t,kSourceCalls> kSourceObjectFactories{{
    0x221F3DB0u,0x2220D900u,0x222F0FA0u,
    0x222B67D0u,0x2225F8E0u,0x221B4E50u
}};
static_assert(kOriginalNativeInsertVA==systems::kNativeInsertVA);
static_assert(kOriginalCountGlobalVA==systems::kCountVA);
static_assert(kOriginalArrayOwnerVA==systems::kArrayVA);
static_assert(kOriginalCallerCleanupByteCount==kSourceCalls*4u);

enum class Code : std::uint8_t {
    Completed, HostCountReadFailed, OriginalInsertHostRejected
};
struct Result final {
    Code code=Code::HostCountReadFailed;
    std::size_t sourceAppendsCompleted=0u;
    std::uint32_t lastOriginalCallsiteVA=0u;
    std::uint32_t lastOriginalObjectFactoryVA=0u;
    std::uint32_t lastCountRead=0u;
    std::uint32_t failedSourceCallsiteVA=0u;
    std::size_t originalCallerStackDwordsPendingCleanup=0u;
    bool completeOriginalStartup=false;
};
// This reuses the Phase660 callback representing source native
// helper 0x221F54F0, which accepts array owner, append index,
// and the DWORD representing the original caller object pointer.
// NULL object tokens are not silently replaced or made up.
// Host failures intentionally abort the model but the source
// 23B wrapper has NO error branch to return such a status.
inline Result AppendOne(systems::IHost& host,std::uint32_t objectToken,
                        std::uint32_t sourceCallsiteVA) noexcept {
    Result out{};
    out.lastOriginalCallsiteVA=sourceCallsiteVA;
    std::uint32_t count=0u;
    if(!host.read_u32(kOriginalCountGlobalVA,count)) {
        out.failedSourceCallsiteVA=sourceCallsiteVA;
        return out;
    }
    out.lastCountRead=count;
    if(!host.insert_original_221f54f0(kOriginalArrayOwnerVA,
                                       count,objectToken)) {
        out.code=Code::OriginalInsertHostRejected;
        out.failedSourceCallsiteVA=sourceCallsiteVA;
        return out;
    }
    out.code=Code::Completed;
    out.sourceAppendsCompleted=1u;
    out.originalCallerStackDwordsPendingCleanup=1u;
    return out;
}
inline Result AppendSix(
    systems::IHost& host,
    const std::array<std::uint32_t,kSourceCalls>& syntheticOriginalObjectTokens
) noexcept {
    Result out{};
    for(std::size_t i=0u;i<kSourceCalls;++i) {
        const auto one=AppendOne(
            host,syntheticOriginalObjectTokens[i],kSourceAppendCallsites[i]);
        out.lastOriginalCallsiteVA=kSourceAppendCallsites[i];
        out.lastOriginalObjectFactoryVA=kSourceObjectFactories[i];
        out.lastCountRead=one.lastCountRead;
        if(one.code!=Code::Completed) {
            out.code=one.code;
            out.failedSourceCallsiteVA=kSourceAppendCallsites[i];
            // Original caller has pushed THIS pointer before
            // source 23B helper. It hasn't reached common +0x18
            // cleanup yet. This is diagnostic original stack metadata,
            // not actual host call stack state.
            out.originalCallerStackDwordsPendingCleanup=i+1u;
            return out;
        }
        ++out.sourceAppendsCompleted;
        out.originalCallerStackDwordsPendingCleanup=i+1u;
    }
    out.code=Code::Completed;
    // At 0x221E791C source add ESP,0x18 restores all 6 pushed
    // arguments. Record completion, but do not modify native ESP.
    out.originalCallerStackDwordsPendingCleanup=0u;
    return out;
}
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(!CanPublishRetailModules());
} // namespace
