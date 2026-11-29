// Phase1818: five recovered original gamma loop formulas, complete
// EIGHT gamma outputs and Phase1814/1816 sine/exponent integration.
// Uses synthetic host values only, no original engine modules.
#include "sin_compat/original_gamma_numeric_host_phase1818.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <limits>
namespace gamma_model=sin_compat::original_gamma_numeric_host_phase1818;
namespace layout=sin_compat::original_math_lut_layout_phase1817;
struct Writer final:gamma_model::HostWrite {
    layout::HostImage image{};
    std::array<std::uint8_t,layout::kTotalByteCount> touched{};
    std::size_t count=0u;
    std::size_t failAt=static_cast<std::size_t>(-1);
    std::uint32_t blockedVA=0u;
    bool duplicate=false;
    bool Store(std::uint32_t va,std::uint32_t bytes,
               std::uint32_t bits) noexcept override {
        const auto i=count;
        if(i==failAt) {
            blockedVA=va;
            return false;
        }
        if(!image.WriteWord(va,bytes,bits))return false;
        const auto offset=va-layout::kFirstOriginalVA;
        for(std::uint32_t j=0u;j<bytes;++j) {
            if(touched[offset+j]!=0u)duplicate=true;
            touched[offset+j]=1u;
        }
        ++count;
        return true;
    }
    std::uint32_t Get(std::uint32_t va,std::uint32_t width) const {
        std::uint32_t result=0xffffffffu;
        assert(image.ReadWord(va,width,result));
        return result;
    }
};
static float AsFloat(std::uint32_t bits) {
    return gamma_model::exponent::FloatFromBits(bits);
}
static void TestComplete(const gamma_model::Inputs parameters) {
    Writer host{};
    const auto report=gamma_model::Build(host,parameters,true);
    assert(report.status==gamma_model::Status::Complete &&
           report.stage==gamma_model::Stage::Completed &&
           report.writes==layout::kExpectedWriteCount &&
           report.failedSourceVA==0u);
    assert(host.count==layout::kExpectedWriteCount &&
           host.image.Writes()==layout::kExpectedWriteCount &&
           !host.duplicate);
    for(const auto hit:host.touched)assert(hit==1u);
    assert(report.approximatePortablePow &&
           !report.originalX87BitEquivalenceProven &&
           !gamma_model::kOriginalFullMathlibInitialized);

    // Every one of eight gamma arrays, plus sine/exponent, is
    // populated inside the exact source 34,048B global image.
    for(const auto& segment:layout::kSegments) {
        const auto first=segment.sourceFirstVA;
        const auto last=segment.sourceLastExclusiveVA-segment.elementBytes;
        assert(host.Get(first,segment.elementBytes)!=0xffffffffu ||
               segment.elementBytes==4u);
        assert(host.Get(last,segment.elementBytes)!=0xffffffffu ||
               segment.elementBytes==4u);
    }
    assert(host.Get(0x225884A8u,1u)==0u); // gamma byte256 index0
    assert(host.Get(0x225800A8u,4u)==0u); // gamma f32 A index0
    assert(host.Get(0x225814A8u,4u)==0u); // gamma f32 B index0
    assert(host.Get(0x225840A8u,4u)==0u); // gamma f32 C index0
    assert(host.Get(0x225844A8u,4u)==0u); // gamma f32 4096 index0
    assert(host.Get(0x225804A8u,1u)==0u); // gamma byte4096 index0
    assert(host.Get(0x225818A8u,4u)==0u); // sine index0
    assert(host.Get(0x22583CA8u+128u*4u,4u)==
           gamma_model::exponent::kOriginalScaleFloatBits); // 2^0/255

    // Source 1024-one-based DWORD table is clamped/truncated
    // to [0,255] over a positive gamma input domain.
    assert(host.Get(0x22581CA8u,4u)==0u);
    assert(host.Get(0x22582CA8u,4u)==0u);
    assert(host.Get(0x22581CA8u+1023u*4u,4u)==255u);

    // Original gamma outputs are monotone under nonnegative
    // gamma/texture gamma with selected source brightness limits.
    for(std::uint32_t i=1u;i<256u;++i) {
        assert(host.Get(0x225884A8u+i,1u)>=
               host.Get(0x225884A8u+i-1u,1u));
    }
    for(std::uint32_t i=1u;i<4096u;++i) {
        assert(AsFloat(host.Get(0x225844A8u+i*4u,4u))>=
               AsFloat(host.Get(0x225844A8u+(i-1u)*4u,4u)));
        assert(host.Get(0x225804A8u+i,1u)>=
               host.Get(0x225804A8u+i-1u,1u));
    }

    // Selected final-loop raw values when overbright=2 are
    // below source float 1.0 at index4095. For overbright=1
    // the 4,096-float table clamps to 1.0 beyond the threshold.
    const auto f4095=AsFloat(host.Get(0x225844A8u+4095u*4u,4u));
    assert(f4095>0.0f && f4095<=1.0f);
    assert(host.Get(0x225804A8u+4095u,1u)<=255u);
}
int main() {
    assert(!gamma_model::CanPublishRetailModules());
    static_assert(gamma_model::kOriginalPowCallsiteCount==7u);
    static_assert(layout::kGammaTableCount==8u &&
                  layout::kMathTableCount==10u);
    TestComplete({2.2f,2.2f,0.0f,2});
    TestComplete({2.2f,2.2f,0.5f,1});
    TestComplete({1.8f,2.2f,1.0f,4});
    TestComplete({3.0f,1.8f,1.3f,2});
    TestComplete({4.0f,2.2f,0.2f,4});
    TestComplete({2.2f,2.2f,0.0f,7}); // unknown source overbright =>1

    // Source gamma cap is 3.0 for the early byte LUT, but
    // fifth-loop exponent comes from ORIGINAL (uncapped) gamma.
    Writer cap3{},cap4{};
    auto r3=gamma_model::Build(cap3,{3.0f,2.2f,0.5f,2},false);
    auto r4=gamma_model::Build(cap4,{4.0f,2.2f,0.5f,2},false);
    assert(r3.status==gamma_model::Status::Complete &&
           r4.status==gamma_model::Status::Complete &&
           r3.writes==11264u && r4.writes==11264u);
    for(std::uint32_t i=0u;i<256u;++i)
        assert(cap3.Get(0x225884A8u+i,1u)==
               cap4.Get(0x225884A8u+i,1u));
    assert(cap3.Get(0x225844A8u+1000u*4u,4u)!=
           cap4.Get(0x225844A8u+1000u*4u,4u));
    // Brightness only changes the second 1024-DWORD table;
    // it does not change the first 256-byte gamma curve.
    Writer dark{},lighter{};
    auto rd=gamma_model::Build(dark,{2.2f,2.2f,0.0f,2},false);
    auto rl=gamma_model::Build(lighter,{2.2f,2.2f,0.5f,2},false);
    assert(rd.status==gamma_model::Status::Complete &&
           rl.status==gamma_model::Status::Complete);
    assert(dark.Get(0x225884A8u+120u,1u)==
           lighter.Get(0x225884A8u+120u,1u));
    assert(dark.Get(0x22582CA8u+768u*4u,4u)!=
           lighter.Get(0x22582CA8u+768u*4u,4u));

    // Invalid host inputs do not write anything, including sine LUT.
    const std::array<gamma_model::Inputs,7u> invalidCases{{
        gamma_model::Inputs{0.0f,2.2f,0.0f,2},
        gamma_model::Inputs{-1.0f,2.2f,0.0f,2},
        gamma_model::Inputs{2.2f,0.0f,0.0f,2},
        gamma_model::Inputs{2.2f,2.2f,-1.0f,2},
        gamma_model::Inputs{std::numeric_limits<float>::quiet_NaN(),2.2f,0.0f,2},
        gamma_model::Inputs{2.2f,std::numeric_limits<float>::infinity(),0.0f,2},
        gamma_model::Inputs{11.0f,2.2f,0.0f,2}
    }};
    for(const auto& bad:invalidCases) {
        Writer invalid{};
        const auto result=gamma_model::Build(invalid,bad,true);
        assert(result.status==gamma_model::Status::InvalidInput &&
               result.stage==gamma_model::Stage::RejectedInput &&
               result.writes==0u && invalid.count==0u);
    }

    // Host-only early abort cases preserve earlier writes without
    // rollback. These are not original x87 error-return contracts.
    for(const std::size_t failIndex:{0u,255u,256u,1500u,4096u,8000u,11775u}) {
        Writer fail{};
        fail.failAt=failIndex;
        const auto result=gamma_model::Build(fail,{2.2f,2.2f,0.0f,2},true);
        assert(result.status==gamma_model::Status::HostWriteFailed &&
               result.writes==failIndex &&
               fail.count==failIndex &&
               result.failedSourceVA==fail.blockedVA);
    }
    std::puts("PASS Phase1818 portable NUMERICAL gamma model 5 original loops/8 gamma tables + sine/exponent, 11,776 writes, 6 parameter sets, 7 invalid inputs, 7 failure injections; not retail x87 bit exact");
}
