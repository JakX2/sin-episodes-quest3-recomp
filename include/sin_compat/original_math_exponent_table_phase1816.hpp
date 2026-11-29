#pragma once
// Phase1816: reconstruct complete control-flow of original native
// 103-byte x87 helper at 0x2226CD30, called by the original
// 833-byte gamma table initializer Phase1815.
//
// Original function generates 256 floats at GLOBAL 0x22583CA8:
// for exponent e=-128..127, result = 2^e * ORIGINAL_FLOAT(1/255).
// Original method uses x87 exponentiation-by-squaring and reciprocal
// x87 arithmetic before FSTP float. This host uses std::ldexp(double),
// so values are numerical source reconstructions; x87 bit-identical
// output in every FPU configuration is NOT claimed.
//
// Original VAs are inert labels, never memory pointers or calls.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_compat::original_math_exponent_table_phase1816 {
inline constexpr std::uint32_t kOriginalFunctionVA=0x2226CD30u;
inline constexpr std::size_t kOriginalFunctionBytes=103u;
inline constexpr std::uint32_t kOriginalGammaCallerVA=0x2226D01Fu;
inline constexpr std::uint32_t kOriginalTableBaseVA=0x22583CA8u;
inline constexpr std::uint32_t kOriginalScaleFloatVA=0x223D3A20u;
inline constexpr std::uint32_t kOriginalOneFloatVA=0x223D22F8u;
inline constexpr std::uint32_t kOriginalScaleFloatBits=0x3B808081u;
inline constexpr std::uint32_t kOriginalOneFloatBits=0x3F800000u;
inline constexpr std::uint32_t kOriginalPowerBaseFloatBits=0x40000000u;
inline constexpr std::size_t kOriginalCount=256u;
inline constexpr int kFirstExponent=-128;
inline constexpr int kLastExponent=127;
inline constexpr std::uint32_t kLastWrittenAddress=0x225840A4u;
inline constexpr std::uint32_t kNextOriginalFloatTableVA=0x225840A8u;
inline constexpr bool kPortableBitIdenticalToRetailX87=false;
inline constexpr bool kFullOriginalGammaFunctionImplemented=false;
static_assert(kLastExponent-kFirstExponent+1==static_cast<int>(kOriginalCount));
static_assert(kOriginalTableBaseVA+4u*(kOriginalCount-1u)==kLastWrittenAddress);
static_assert(kLastWrittenAddress+4u==kNextOriginalFloatTableVA);
inline float FloatFromBits(std::uint32_t bits) noexcept {
    float out=0.0f;
    static_assert(sizeof(out)==sizeof(bits));
    std::memcpy(&out,&bits,sizeof(out));
    return out;
}
inline std::uint32_t FloatBits(float v) noexcept {
    std::uint32_t bits=0u;
    std::memcpy(&bits,&v,sizeof(bits));
    return bits;
}
class HostTable {
public:
    virtual ~HostTable()=default;
    virtual bool WriteFloatBits(std::uint32_t originalSourceVA,
                                 std::uint32_t floatingBits) noexcept=0;
};
enum class Status : std::uint8_t {Complete=0u,HostWriteFailed=1u};
struct Result final {
    Status status=Status::HostWriteFailed;
    std::size_t entriesWritten=0u;
    std::uint32_t failedVA=0u;
};
// Original x87 source exponentiation by squaring starts with base 2,
// exponent abs(e), reciprocal if e<0, and multiplies by the ORIGINAL
// rounded float constant. Power-of-two scaling via ldexp(double) is
// the mathematically equivalent PORTABLE numerical computation but
// does not prove exact native x87 bitwise output in every FP mode.
inline Result TryGenerate(HostTable& memory) noexcept {
    const auto sourceRoundedScale=static_cast<double>(
        FloatFromBits(kOriginalScaleFloatBits));
    for(std::size_t i=0u;i<kOriginalCount;++i) {
        const auto exponent=kFirstExponent+static_cast<int>(i);
        const auto scaled=std::ldexp(sourceRoundedScale,exponent);
        const auto value=static_cast<float>(scaled);
        const auto sourceVA=kOriginalTableBaseVA+
            4u*static_cast<std::uint32_t>(i);
        if(!memory.WriteFloatBits(sourceVA,FloatBits(value)))
            return {Status::HostWriteFailed,i,sourceVA};
    }
    return {Status::Complete,kOriginalCount,0u};
}
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(!kPortableBitIdenticalToRetailX87);
static_assert(!CanPublishRetailModules());
} // namespace
