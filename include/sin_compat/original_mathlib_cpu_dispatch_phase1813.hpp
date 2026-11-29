#pragma once
// Phase1813: original 2006 PE32 server bootstrap 0x2226DCC0
// is a 391-byte mathlib-style init, calling imported tier0
// GetCPUInformation, selecting 8 source original function pointers
// by CPU feature-bit flags and user allowances, then invoking
// two further helpers NOT reconstructed here.
//
// This portable host model reconstructs ONLY that CPU-feature
// selection/table-write PREFIX. Original x86 function pointers
// below are INERT 32-bit original source RVA/VA labels. NEVER
// call, execute, dereference or copy commercial function bytes.
#include <array>
#include <cstddef>
#include <cstdint>

namespace sin_compat::original_mathlib_cpu_dispatch_phase1813 {
inline constexpr std::uint32_t kOriginalServerBootstrapVA=0x2226DCC0u;
inline constexpr std::size_t kOriginalFunctionBytes=391u;
inline constexpr std::uint32_t kOriginalInitCallerVA=0x221E7810u;
inline constexpr std::uint32_t kOriginalCpuInfoImportIatVA=0x223D2154u;
inline constexpr std::uint32_t kOriginalFinalizeMathTablesVA=0x22268910u;
inline constexpr std::uint32_t kOriginalGammaTableHelperVA=0x2226CDA0u;
inline constexpr std::uint32_t kOriginalFeatureFlagsBaseVA=0x225885A8u;
inline constexpr std::uint32_t kOriginalFunctionTableBaseVA=0x2251B1C4u;
inline constexpr std::size_t kFunctionPointers=8u;
inline constexpr std::uint32_t kFunctionTableGlobalVA[8u]={
    0x2251B1C4u,0x2251B1C8u,0x2251B1CCu,0x2251B1D0u,
    0x2251B1D4u,0x2251B1D8u,0x2251B1DCu,0x2251B1E0u
};
// The CPU masks and bool ARGUMENT INDICES are directly recovered
// from this exact 2006 x86 function body, without guessing CPU
// feature field symbol names. The source has an 8-argument Init:
// gamma, texGamma, brightness, overbright, and four bool-like
// optimization allowances. The four source allowance booleans
// are 5th, 6th, 7th, 8th stack arguments in that order.
inline constexpr std::uint32_t kFeatureArg5Mask=0x20u;
inline constexpr std::uint32_t kFeatureArg6Mask=0x08u;
inline constexpr std::uint32_t kFeatureArg7Mask=0x10u;
inline constexpr std::uint32_t kFeatureArg8Mask=0x40u;
inline constexpr std::array<std::uint32_t,8u> kOriginalBaseline{{
    0x222680E0u,0x222680F0u,0x222680F0u,0x22268100u,
    0x22268150u,0x222681A0u,0x2202E940u,0x22009160u
}};
struct AllowOptions final {
    bool fifth=false;
    bool sixth=false;
    bool seventh=false;
    bool eighth=false;
};
struct CpuInfoInput final {
    bool provided=false; // original tier0 GetCPUInformation is external
    std::uint32_t originalFeatureBits=0u;
};
struct DispatchSelection final {
    std::array<std::uint32_t,8u> originalMethodTokens{};
    std::array<bool,4u> enabledFeatureFlags{}; // bit20, bit08, bit10, bit40
    bool sourceMathlibInitFlagWouldBeSet=false;
    bool downstreamMathTableFinalizationUnimplemented=true;
};
// Original selection source writes the default pointer array, then
// conditionally applies the feature20 overrides, feature08 overrides
// and feature10 last-two-pointer overrides IN THAT ORDER. Feature40
// changes a flag, not a pointer table element in this function.
//
// Host rejects missing CPU info before changing output, an added
// defensive contract. No original runtime CPU probes are performed.
inline bool TrySelect(CpuInfoInput cpu,AllowOptions allowed,
                      DispatchSelection& output) noexcept {
    if(!cpu.provided)return false;
    DispatchSelection result{};
    result.originalMethodTokens=kOriginalBaseline;
    result.enabledFeatureFlags={{
        allowed.fifth   && (cpu.originalFeatureBits&kFeatureArg5Mask)!=0u,
        allowed.sixth   && (cpu.originalFeatureBits&kFeatureArg6Mask)!=0u,
        allowed.seventh && (cpu.originalFeatureBits&kFeatureArg7Mask)!=0u,
        allowed.eighth  && (cpu.originalFeatureBits&kFeatureArg8Mask)!=0u
    }};
    if(result.enabledFeatureFlags[0u]) {
        result.originalMethodTokens[0u]=0x222681E0u;
        result.originalMethodTokens[1u]=0x22268210u;
        result.originalMethodTokens[2u]=0x22268210u;
        result.originalMethodTokens[3u]=0x22268230u;
        result.originalMethodTokens[4u]=0x222682C0u;
        result.originalMethodTokens[5u]=0x222682D0u;
    }
    if(result.enabledFeatureFlags[1u]) {
        result.originalMethodTokens[0u]=0x22268310u;
        result.originalMethodTokens[1u]=0x22268330u;
        result.originalMethodTokens[2u]=0x22268380u;
        result.originalMethodTokens[3u]=0x22268100u;
        result.originalMethodTokens[4u]=0x22268450u;
        result.originalMethodTokens[5u]=0x222684E0u;
        result.originalMethodTokens[6u]=0x22268520u;
        result.originalMethodTokens[7u]=0x22268660u;
    }
    if(result.enabledFeatureFlags[2u]) {
        result.originalMethodTokens[6u]=0x22268720u;
        result.originalMethodTokens[7u]=0x22268840u;
    }
    // Original sets this source global byte to 1 after the
    // feature-override branches, BEFORE the two downstream
    // math/gamma helpers. This is not a proof of completed Init.
    result.sourceMathlibInitFlagWouldBeSet=true;
    output=result;
    return true;
}
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(kFunctionPointers==8u);
static_assert(kFeatureArg5Mask==0x20u && kFeatureArg8Mask==0x40u);
static_assert(!CanPublishRetailModules());
} // namespace
