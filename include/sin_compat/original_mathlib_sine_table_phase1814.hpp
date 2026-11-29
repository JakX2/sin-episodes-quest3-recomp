#pragma once
// Phase1814: EXACT original 2006 PE32 server 49-byte sine table
// initialization LOOP at 0x22268910, called from the 391-byte
// mathlib-style helper at 0x2226DE24 (Phase1813).
//
// The original writes 256 x87 FSIN results to global 0x225818A4+
// (1..256)*4 from sin((0..255)*(2*pi/256)), preserving slot zero.
//
// Portable std::sin(double) is only a NUMERICAL RECONSTRUCTION of
// the original 80-bit x87 FSIN; it is NOT guaranteed bit-identical.
// All original VAs are inert source labels, never host pointers.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_compat::original_mathlib_sine_table_phase1814 {
inline constexpr std::uint32_t kOriginalSineInitializerVA=0x22268910u;
inline constexpr std::size_t kOriginalSineInitializerBytes=49u;
inline constexpr std::uint32_t kOriginalCallerVA=0x2226DE24u;
inline constexpr std::uint32_t kOriginalSineStepConstantVA=0x22454578u;
inline constexpr std::uint32_t kOriginalSineGlobalTableBaseVA=0x225818A4u;
inline constexpr std::size_t kOriginalGeneratedSamples=256u;
inline constexpr std::uint32_t kFirstWrittenElement=1u;
inline constexpr std::uint32_t kLastWrittenElement=256u;
inline constexpr std::uint32_t kFirstUnmodifiedElement=0u;
inline constexpr double kOriginalStep=0.02454369260617026; // exact original double: 2*pi/256
inline constexpr double kMathPiReference=3.14159265358979323846264338327950288;
inline constexpr bool kPortableBitIdenticalToOriginalX87=false;
inline constexpr bool kDownstreamGammaTablesCompleted=false;

// Original loop advances its EAX index BEFORE fstp:
//   integer input 0 -> output slot 1, ..., input 255 -> output slot 256.
// It does not write output slot zero. Reconstruct writes to an
// explicitly HOST-OWNED vector/storage through a callback, not by
// dereferencing source original address 0x225818A4.
class HostTable {
public:
    virtual ~HostTable()=default;
    virtual bool StoreOriginalFloatBits(std::uint32_t sourceVA,
                                        std::uint32_t bitPattern) noexcept=0;
};
enum class Status : std::uint8_t {Complete,HostWriteFailed};
struct Result final {
    Status status=Status::HostWriteFailed;
    std::size_t entriesWritten=0u;
    std::uint32_t failedSourceVA=0u;
};
inline std::uint32_t FloatBits(float f) noexcept {
    static_assert(sizeof(float)==sizeof(std::uint32_t));
    std::uint32_t bits=0u;
    std::memcpy(&bits,&f,sizeof(bits));
    return bits;
}
inline Result TryBuild(HostTable& memory) noexcept {
    for(std::size_t input=0u;input<kOriginalGeneratedSamples;++input) {
        const auto angle=static_cast<double>(input)*kOriginalStep;
        const float rounded=static_cast<float>(std::sin(angle));
        const auto index=static_cast<std::uint32_t>(input)+1u;
        const auto sourceVA=kOriginalSineGlobalTableBaseVA+
                            index*static_cast<std::uint32_t>(sizeof(float));
        if(!memory.StoreOriginalFloatBits(sourceVA,FloatBits(rounded)))
            return {Status::HostWriteFailed,input,sourceVA};
    }
    return {Status::Complete,kOriginalGeneratedSamples,0u};
}
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(kLastWrittenElement-kFirstWrittenElement+1u==kOriginalGeneratedSamples);
static_assert(!kPortableBitIdenticalToOriginalX87);
static_assert(!CanPublishRetailModules());
} // namespace
