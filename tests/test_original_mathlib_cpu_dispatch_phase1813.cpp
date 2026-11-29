// Phase1813: original 2006 PE32 391-byte mathlib-style init
// CPU-feature-dependent 8-pointer dispatch prefix, no retail code.
#include "sin_compat/original_mathlib_cpu_dispatch_phase1813.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
namespace math=sin_compat::original_mathlib_cpu_dispatch_phase1813;
static math::AllowOptions Allow(std::uint32_t encoded) noexcept {
    return {(encoded&1u)!=0u,(encoded&2u)!=0u,
            (encoded&4u)!=0u,(encoded&8u)!=0u};
}
static std::uint32_t Bits(std::uint32_t encoded) noexcept {
    return (encoded&1u?math::kFeatureArg5Mask:0u)|
           (encoded&2u?math::kFeatureArg6Mask:0u)|
           (encoded&4u?math::kFeatureArg7Mask:0u)|
           (encoded&8u?math::kFeatureArg8Mask:0u);
}
static void Case(std::uint32_t cpuSubset,std::uint32_t allowSubset) {
    math::DispatchSelection result{};
    assert(math::TrySelect({true,Bits(cpuSubset)},Allow(allowSubset),result));
    const auto active=cpuSubset&allowSubset;
    assert(result.enabledFeatureFlags[0u]==((active&1u)!=0u));
    assert(result.enabledFeatureFlags[1u]==((active&2u)!=0u));
    assert(result.enabledFeatureFlags[2u]==((active&4u)!=0u));
    assert(result.enabledFeatureFlags[3u]==((active&8u)!=0u));
    assert(result.sourceMathlibInitFlagWouldBeSet &&
           result.downstreamMathTableFinalizationUnimplemented);
    const auto& t=result.originalMethodTokens;
    // The x86 source feature08 branch takes priority over
    // feature20 for the FIRST SIX function pointers.
    if(active&2u) {
        const std::array<std::uint32_t,6u> expected{{
            0x22268310u,0x22268330u,0x22268380u,
            0x22268100u,0x22268450u,0x222684E0u
        }};
        for(std::size_t i=0u;i<expected.size();++i)
            assert(t[i]==expected[i]);
    } else if(active&1u) {
        const std::array<std::uint32_t,6u> expected{{
            0x222681E0u,0x22268210u,0x22268210u,
            0x22268230u,0x222682C0u,0x222682D0u
        }};
        for(std::size_t i=0u;i<expected.size();++i)
            assert(t[i]==expected[i]);
    } else {
        for(std::size_t i=0u;i<6u;++i)
            assert(t[i]==math::kOriginalBaseline[i]);
    }
    // Feature10 overrides just the FINAL TWO pointers even if
    // feature08 already supplied its own last-two values.
    if(active&4u) {
        assert(t[6u]==0x22268720u && t[7u]==0x22268840u);
    } else if(active&2u) {
        assert(t[6u]==0x22268520u && t[7u]==0x22268660u);
    } else {
        assert(t[6u]==math::kOriginalBaseline[6u] &&
               t[7u]==math::kOriginalBaseline[7u]);
    }
    // Original feature40 affects only a flag in the audited prefix.
    math::DispatchSelection toggled{};
    assert(math::TrySelect({true,Bits(cpuSubset)^math::kFeatureArg8Mask},
                           Allow(allowSubset),toggled));
    assert(toggled.originalMethodTokens==t);
}
int main() {
    static_assert(math::kOriginalFunctionBytes==391u);
    assert(!math::CanPublishRetailModules());
    for(std::size_t i=0u;i<math::kFunctionPointers;++i)
        assert(math::kFunctionTableGlobalVA[i]==
               math::kOriginalFunctionTableBaseVA+4u*i);
    math::DispatchSelection sentinel{};
    sentinel.originalMethodTokens.fill(0xdeadbeefu);
    sentinel.sourceMathlibInitFlagWouldBeSet=false;
    assert(!math::TrySelect({false,0xffffffffu},
                            {true,true,true,true},sentinel));
    for(auto pointer:sentinel.originalMethodTokens)
        assert(pointer==0xdeadbeefu);
    assert(!sentinel.sourceMathlibInitFlagWouldBeSet);

    // All 16 CPU-feature subset * all 16 source booleans:
    // 256 deterministic exhaustively checked configurations.
    for(std::uint32_t features=0u;features<16u;++features)
        for(std::uint32_t allows=0u;allows<16u;++allows)
            Case(features,allows);
    // Source CPU capability bits outside the four original masks
    // are intentionally ignored by the bounded selection prefix.
    math::DispatchSelection zero{},outside{};
    assert(math::TrySelect({true,0u},{true,true,true,true},zero));
    assert(math::TrySelect({true,0xffffff87u},
                           {true,true,true,true},outside));
    assert(zero.originalMethodTokens==outside.originalMethodTokens);
    // 4096 additional arithmetic-mask trials; no interpreter,
    // native CPU probing or original pointer invocation.
    std::uint32_t seed=0x18131813u;
    for(std::size_t i=0u;i<4096u;++i) {
        seed=seed*1664525u+1013904223u;
        const auto features=seed&15u;
        seed=seed*1664525u+1013904223u;
        const auto options=seed&15u;
        Case(features,options);
    }
    std::puts("PASS Phase1813 original mathlib-like CPU table selection 256 exhaustive configurations + 4096 seeded probes, source mask20/08/10/40 priority; gamma helpers NOT modeled");
}
