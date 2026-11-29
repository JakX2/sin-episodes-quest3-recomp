#pragma once
// Phase1818: source-bounded NUMERICAL APPROXIMATION of original 2006
// PE32 server.dll 833-byte gamma/brightness initializer 0x2226CDA0.
// Reconstructs all FIVE original loop formulas and EIGHT table
// destinations, including Phase1817's missing 4096-float array.
// Original CRT x87 pow helper at 0x223A7A60 is REPLACED with std::pow
// on a bounded positive-finite input domain. Native x87 precision,
// control-word rounding and game output bit identity are NOT PROVED.
//
// Original global VAs are inert source labels, never dereferenced.
// NO retail game executable bytes are compiled, linked or executed.
#include "sin_compat/original_math_lut_layout_phase1817.hpp"
#include "sin_compat/original_mathlib_sine_table_phase1814.hpp"
#include "sin_compat/original_math_exponent_table_phase1816.hpp"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>

namespace sin_compat::original_gamma_numeric_host_phase1818 {
namespace layout=original_math_lut_layout_phase1817;
namespace sine=original_mathlib_sine_table_phase1814;
namespace exponent=original_math_exponent_table_phase1816;
inline constexpr std::uint32_t kOriginalGammaFunctionVA=0x2226CDA0u;
inline constexpr std::size_t kOriginalGammaFunctionBytes=833u;
inline constexpr std::uint32_t kOriginalPowEntryVA=0x223A7A60u;
inline constexpr std::size_t kOriginalPowCallsiteCount=7u;
inline constexpr std::uint32_t kOriginalPowCallsites[7u]={
    0x2226CE3Eu,0x2226CEFEu,0x2226CF72u,
    0x2226CF88u,0x2226CF9Eu,0x2226CFDEu,0x2226D06Eu
};
inline constexpr double kSourceNorm1023=0.0009775171065493646;
inline constexpr double kSourceNorm1024=0.0009765625;
inline constexpr double kSourceGammaInverse22=0.45454543828964233;
inline constexpr double kSourceGamma22=2.200000047683716;
inline constexpr double kSourceByteMax=255.0;
inline constexpr double kSourceBrightnessFloor=0.125;
inline constexpr double kSourceBrightnessHigh=0.05;
inline constexpr double kSourceBrightnessSlope=0.075;
inline constexpr double kSourceBrightnessUpperPart=0.875;
inline constexpr bool kBitIdenticalToRetailX87=false;
inline constexpr bool kOriginalFullMathlibInitialized=false;

struct Inputs final {
    float gamma=2.2f;
    float textureGamma=2.2f;
    float brightness=0.0f;
    std::int32_t overbright=2;
};
enum class Stage : std::uint8_t {
    RejectedInput,OriginalSine,ByteGamma256,WordGamma1024,
    ThreeFloatGamma256,WordGammaOneBased1024,OriginalExponent,
    FloatAndByteGamma4096,Completed
};
enum class Status : std::uint8_t {InvalidInput,HostWriteFailed,Complete};
struct Report final {
    Status status=Status::InvalidInput;
    Stage stage=Stage::RejectedInput;
    std::size_t writes=0u;
    std::uint32_t failedSourceVA=0u;
    bool approximatePortablePow=true;
    bool originalX87BitEquivalenceProven=false;
};

class HostWrite {
public:
    virtual ~HostWrite()=default;
    virtual bool Store(std::uint32_t originalSourceVA,
                       std::uint32_t elementBytes,
                       std::uint32_t originalValueBits) noexcept=0;
};
class ImageWriter final:public HostWrite {
public:
    explicit ImageWriter(layout::HostImage& image) noexcept:image_(image){}
    bool Store(std::uint32_t va,std::uint32_t bytes,
               std::uint32_t bits) noexcept override {
        return image_.WriteWord(va,bytes,bits);
    }
private:
    layout::HostImage& image_;
};
struct SineAdapter final:sine::HostTable {
    HostWrite& output;
    explicit SineAdapter(HostWrite& writer) noexcept:output(writer){}
    bool StoreOriginalFloatBits(std::uint32_t va,
                                std::uint32_t bits) noexcept override {
        return output.Store(va,4u,bits);
    }
};
struct ExponentAdapter final:exponent::HostTable {
    HostWrite& output;
    explicit ExponentAdapter(HostWrite& writer) noexcept:output(writer){}
    bool WriteFloatBits(std::uint32_t va,
                        std::uint32_t bits) noexcept override {
        return output.Store(va,4u,bits);
    }
};
inline std::uint32_t FloatBits(float v) noexcept {
    std::uint32_t result=0u;
    static_assert(sizeof(v)==sizeof(result));
    std::memcpy(&result,&v,sizeof(result));
    return result;
}
inline bool Valid(const Inputs& p) noexcept {
    return std::isfinite(p.gamma) && std::isfinite(p.textureGamma) &&
           std::isfinite(p.brightness) && p.gamma>0.0f &&
           p.textureGamma>0.0f && p.brightness>=0.0f &&
           p.gamma<=10.0f && p.textureGamma<=10.0f &&
           p.brightness<=10.0f;
}
inline std::uint32_t ClampTruncatedByte(double v) noexcept {
    if(!(v>0.0))return 0u;
    if(v>=255.0)return 255u;
    return static_cast<std::uint32_t>(v); // x87 RC=11/trunc; host model
}
inline std::uint32_t ClampRoundedByte(double v) noexcept {
    // Source final loop FISTP uses restored FPU control word rather
    // than the explicit truncation mode of the earlier loops.
    // nearbyint() uses host rounding state, so NOT original-bit exact.
    if(!(v>0.0))return 0u;
    if(v>=255.0)return 255u;
    const auto rounded=std::nearbyint(v);
    if(!(rounded>0.0))return 0u;
    if(rounded>=255.0)return 255u;
    return static_cast<std::uint32_t>(rounded);
}
inline Report Build(HostWrite& host,Inputs p,
                    bool includeSineAndExponent=true) noexcept {
    Report report{};
    if(!Valid(p))return report;
    report.status=Status::HostWriteFailed;
    auto write=[&](std::uint32_t va,std::uint32_t bytes,
                   std::uint32_t bits) noexcept -> bool {
        if(!host.Store(va,bytes,bits)) {
            report.failedSourceVA=va;
            return false;
        }
        ++report.writes;
        return true;
    };
    if(includeSineAndExponent) {
        report.stage=Stage::OriginalSine;
        SineAdapter writer(host);
        const auto built=sine::TryBuild(writer);
        report.writes+=built.entriesWritten;
        if(built.status!=sine::Status::Complete) {
            report.failedSourceVA=built.failedSourceVA;
            return report;
        }
    }

    // Source original gamma > 3.0 is capped only for the first
    // gamma calculations. Its last 4096-element loop uses ORIGINAL
    // gamma as a separate stored QWORD, not the capped reciprocal.
    const auto cappedGamma=std::fmin(static_cast<double>(p.gamma),3.0);
    const auto inverseCapped=1.0/cappedGamma;
    const auto firstExponent=static_cast<float>(
        inverseCapped*static_cast<double>(p.textureGamma));
    const auto invGammaFloat=static_cast<float>(inverseCapped);
    const auto scale255=static_cast<double>(255.0f);
    const auto norm255=static_cast<double>(
        exponent::FloatFromBits(exponent::kOriginalScaleFloatBits));
    const auto textureGamma=static_cast<double>(p.textureGamma);

    // Original loop #1 VA 0x2226CE30: 256 bytes gamma map.
    // Original CRT pow receives base=i*rounded-f32(1/255),
    // exponent=rounded-f32(textureGamma/min(gamma,3)).
    report.stage=Stage::ByteGamma256;
    for(std::uint32_t i=0u;i<256u;++i) {
        const auto base=static_cast<double>(i)*norm255;
        const auto powered=std::pow(base,static_cast<double>(firstExponent));
        const auto byte=ClampTruncatedByte(powered*scale255);
        if(!write(0x225884A8u+i,1u,byte))return report;
    }

    // Source brightness cutoff: 0.125 if b<=0, 0.05 if b>1,
    // otherwise 0.125-b*b*0.075; source rounds to float32.
    const auto bright=static_cast<double>(p.brightness);
    const auto cutoff=static_cast<float>(
        bright<=0.0?0.125:(bright>1.0?0.05:
                          0.125-bright*bright*0.075));
    // Original loop #2 VA 0x2226CEA0: 1024 32-bit ints. Source
    // stores a rounded-f32 brightness-corrected fraction before
    // applying pow(fraction, rounded-f32 reciprocal gamma).
    report.stage=Stage::WordGamma1024;
    for(std::uint32_t i=0u;i<1024u;++i) {
        double f=static_cast<double>(i)*kSourceNorm1023;
        if(bright<=1.0)f*=bright;
        if(f<=static_cast<double>(cutoff))
            f=(f/static_cast<double>(cutoff))*kSourceBrightnessFloor;
        else
            f=((f-static_cast<double>(cutoff))/
               (1.0-static_cast<double>(cutoff)))*
               kSourceBrightnessUpperPart+kSourceBrightnessFloor;
        const auto sourceFloat=static_cast<float>(f);
        const auto value=std::pow(
            static_cast<double>(sourceFloat),
            static_cast<double>(invGammaFloat))*scale255;
        if(!write(0x22582CA8u+i*4u,4u,ClampTruncatedByte(value)))
            return report;
    }

    // Original loop #3 VA 0x2226CF60: THREE 256-entry float tables,
    // exact original output store address order A, B, C each iteration.
    report.stage=Stage::ThreeFloatGamma256;
    for(std::uint32_t i=0u;i<256u;++i) {
        const auto base=static_cast<double>(i)*norm255;
        const auto roundedBase=static_cast<float>(base);
        const auto a=static_cast<float>(std::pow(base,textureGamma));
        const auto b=static_cast<float>(std::pow(
            static_cast<double>(roundedBase),kSourceGammaInverse22));
        const auto c=static_cast<float>(std::pow(
            static_cast<double>(roundedBase),kSourceGamma22));
        if(!write(0x225800A8u+i*4u,4u,FloatBits(a)))return report;
        if(!write(0x225814A8u+i*4u,4u,FloatBits(b)))return report;
        if(!write(0x225840A8u+i*4u,4u,FloatBits(c)))return report;
    }

    // Original loop #4 VA 0x2226CFD0: 1024 INT32 outputs indexed
    // 1..1024 at source base 0x22581CA4 + i*4, i=1..1024.
    // Source x87 explicit RC=11 truncation stores only low DWORD.
    report.stage=Stage::WordGammaOneBased1024;
    const auto texInverse=1.0/textureGamma;
    for(std::uint32_t i=0u;i<1024u;++i) {
        const auto base=static_cast<double>(i)*kSourceNorm1023;
        const auto value=std::pow(base,texInverse)*scale255;
        if(!write(0x22581CA8u+i*4u,4u,
                  ClampTruncatedByte(value)))return report;
    }

    // The full original 833B gamma helper calls the separate
    // Phase1816 103B 256-float exponent LUT generator HERE,
    // between fourth and fifth source loops.
    if(includeSineAndExponent) {
        report.stage=Stage::OriginalExponent;
        ExponentAdapter writer(host);
        const auto built=exponent::TryGenerate(writer);
        report.writes+=built.entriesWritten;
        if(built.status!=exponent::Status::Complete) {
            report.failedSourceVA=built.failedVA;
            return report;
        }
    }

    // Original loop #5 VA 0x2226D060:
    // source base=i*DOUBLE(1/1024), not 1/4096,
    // original un-capped gamma reciprocal, overbright factor
    // 1 (other), 0.5 (2), or 0.25 (4). It writes BOTH a
    // 4096-float table and a separate 4096-BYTE table.
    report.stage=Stage::FloatAndByteGamma4096;
    const auto overbrightFactor=p.overbright==2?0.5:(
                                p.overbright==4?0.25:1.0);
    const auto gammaInverse=1.0/static_cast<double>(p.gamma);
    for(std::uint32_t i=0u;i<4096u;++i) {
        const auto base=static_cast<double>(i)*kSourceNorm1024;
        const auto raw=std::pow(base,gammaInverse)*overbrightFactor;
        // Original FST float and subsequent conditional override at
        // source 0x2226D07D / 0x2226D08B; the BYTE calculation
        // continues from UNCLAMPED x87 ST0.
        const auto stored=static_cast<float>(raw>1.0?1.0:raw);
        if(!write(0x225844A8u+i*4u,4u,FloatBits(stored)))return report;
        // Source multiplies the unclamped x87 value by 255, FSTP
        // rounds to float32, then FISTP uses restored default
        // control word before 0..255 clamp.
        const auto quantized=static_cast<float>(raw*scale255);
        const auto packed=ClampRoundedByte(static_cast<double>(quantized));
        if(!write(0x225804A8u+i,1u,packed))return report;
    }
    report.stage=Stage::Completed;
    report.status=Status::Complete;
    report.failedSourceVA=0u;
    return report;
}
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(!kBitIdenticalToRetailX87 &&
              !kOriginalFullMathlibInitialized &&
              !CanPublishRetailModules());
} // namespace
