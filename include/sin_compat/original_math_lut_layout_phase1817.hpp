#pragma once
// Phase1817: source-authenticated ORIGINAL 2006 PE32 global math
// lookup-table layout, correcting Phase1815's missing eighth gamma
// array. Five original gamma loops produce eight arrays, plus
// Phase1814 sine and Phase1816 exponent arrays, ten in total.
// Source original globals are INERT ADDRESS LABELS. This host image
// is owned by the caller and never accesses retail game memory.
#include <array>
#include <cstddef>
#include <cstdint>

namespace sin_compat::original_math_lut_layout_phase1817 {
inline constexpr std::uint32_t kFirstOriginalVA=0x225800A8u;
inline constexpr std::uint32_t kLastExclusiveOriginalVA=0x225885A8u;
inline constexpr std::size_t kTotalByteCount=0x8500u; // 34,048
inline constexpr std::size_t kExpectedWriteCount=11776u;
inline constexpr std::size_t kGammaTableCount=8u;
inline constexpr std::size_t kMathTableCount=10u;

enum class Origin : std::uint8_t {Gamma, Sine, Exponent};
enum class Content : std::uint8_t {Byte, Float32, Int32};
struct Segment final {
    const char* name;
    std::uint32_t sourceFirstVA;
    std::uint32_t sourceLastExclusiveVA;
    std::uint32_t elementCount;
    std::uint32_t elementBytes;
    Origin origin;
    Content content;
};
// This array is sorted by original source memory VA, not by
// call order. Each array's first VA is ACTUALLY WRITTEN by
// its source original function (including two 1-based tables).
inline constexpr std::array<Segment,kMathTableCount> kSegments{{
    {"gamma_256_f32_a",0x225800A8u,0x225804A8u,256u,4u,Origin::Gamma,Content::Float32},
    {"gamma_4096_u8",0x225804A8u,0x225814A8u,4096u,1u,Origin::Gamma,Content::Byte},
    {"gamma_256_f32_b",0x225814A8u,0x225818A8u,256u,4u,Origin::Gamma,Content::Float32},
    {"sine_256_f32",0x225818A8u,0x22581CA8u,256u,4u,Origin::Sine,Content::Float32},
    {"gamma_1024_i32_one_based",0x22581CA8u,0x22582CA8u,1024u,4u,Origin::Gamma,Content::Int32},
    {"gamma_1024_i32_zero_based",0x22582CA8u,0x22583CA8u,1024u,4u,Origin::Gamma,Content::Int32},
    {"exponent_256_f32",0x22583CA8u,0x225840A8u,256u,4u,Origin::Exponent,Content::Float32},
    {"gamma_256_f32_c",0x225840A8u,0x225844A8u,256u,4u,Origin::Gamma,Content::Float32},
    // THIS 16 KiB array was omitted from Phase1815's initial seven
    // gamma-table list. Original FST float at 0x2226D07D,
    // conditionally overridden by exact float32 1.0 at 0x2226D08B.
    {"gamma_4096_f32",0x225844A8u,0x225884A8u,4096u,4u,Origin::Gamma,Content::Float32},
    {"gamma_256_u8",0x225884A8u,0x225885A8u,256u,1u,Origin::Gamma,Content::Byte}
}};
constexpr bool ValidateOriginalSourceSegments() noexcept {
    if(kSegments[0].sourceFirstVA!=kFirstOriginalVA ||
       kSegments.back().sourceLastExclusiveVA!=kLastExclusiveOriginalVA ||
       kTotalByteCount!=kLastExclusiveOriginalVA-kFirstOriginalVA)
        return false;
    std::size_t gamma=0u,sine=0u,exponent=0u;
    std::size_t entries=0u;
    for(std::size_t i=0u;i<kSegments.size();++i) {
        const auto& s=kSegments[i];
        if(s.elementBytes!=1u && s.elementBytes!=4u)return false;
        if(s.sourceLastExclusiveVA-s.sourceFirstVA!=
           s.elementCount*s.elementBytes)return false;
        if(i>0u&&kSegments[i-1u].sourceLastExclusiveVA!=s.sourceFirstVA)
            return false; // exact contiguous, no holes or overlaps
        entries+=s.elementCount;
        if(s.origin==Origin::Gamma)++gamma;
        if(s.origin==Origin::Sine)++sine;
        if(s.origin==Origin::Exponent)++exponent;
    }
    return gamma==kGammaTableCount && sine==1u && exponent==1u &&
           entries==kExpectedWriteCount;
}
static_assert(ValidateOriginalSourceSegments(),
              "Original math globals must be exactly 10 contiguous arrays");
static_assert(kTotalByteCount==34048u);

// An independent, process-owned 34,048-byte scratch image with bounded
// segment-aware store/read; original x86 pointer VAs are NEVER
// dereferenced. Explicit little-endian writes match 2006 PE32.
class HostImage final {
public:
    bool WriteWord(std::uint32_t originalVA,
                   std::uint32_t elementBytes,
                   std::uint32_t bits) noexcept {
        const auto* segment=Find(originalVA,elementBytes);
        if(!segment)return false;
        const auto offset=originalVA-kFirstOriginalVA;
        for(std::uint32_t i=0u;i<elementBytes;++i)
            bytes_[offset+i]=static_cast<std::uint8_t>(bits>>(8u*i));
        ++writes_;
        return true;
    }
    bool ReadWord(std::uint32_t originalVA,std::uint32_t elementBytes,
                  std::uint32_t& result) const noexcept {
        const auto* segment=Find(originalVA,elementBytes);
        if(!segment)return false;
        std::uint32_t bits=0u;
        const auto offset=originalVA-kFirstOriginalVA;
        for(std::uint32_t i=0u;i<elementBytes;++i)
            bits|=static_cast<std::uint32_t>(bytes_[offset+i])<<(8u*i);
        result=bits;
        return true;
    }
    const std::array<std::uint8_t,kTotalByteCount>& Bytes() const noexcept {
        return bytes_;
    }
    std::size_t Writes() const noexcept {return writes_;}
private:
    static const Segment* Find(std::uint32_t originalVA,
                               std::uint32_t width) noexcept {
        if(width!=1u&&width!=4u)return nullptr;
        if(originalVA<kFirstOriginalVA ||
           originalVA>kLastExclusiveOriginalVA-width)return nullptr;
        for(const auto& item:kSegments) {
            if(item.elementBytes!=width)continue;
            if(originalVA>=item.sourceFirstVA &&
               originalVA+width<=item.sourceLastExclusiveVA &&
               (originalVA-item.sourceFirstVA)%width==0u)
                return &item;
        }
        return nullptr;
    }
    std::array<std::uint8_t,kTotalByteCount> bytes_{};
    std::size_t writes_=0u;
};
inline constexpr bool CanPublishRetailModules() noexcept {return false;}
static_assert(!CanPublishRetailModules());
} // namespace
