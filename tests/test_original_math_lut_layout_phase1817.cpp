// Phase1817: source-authentic original 2006 PE32 34,048B contiguous
// math global image, EIGHT gamma arrays + sine + exponent.
//
// This tests ALL 11,776 individual element addresses with bounded
// synthetic host writes. The two independent actual reconstructed
// Phase1814/1816 generators are installed in the SAME host image.
// Original executable bytes and process pointers are NEVER used.
#include "sin_compat/original_math_lut_layout_phase1817.hpp"
#include "sin_compat/original_mathlib_sine_table_phase1814.hpp"
#include "sin_compat/original_math_exponent_table_phase1816.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
namespace layout=sin_compat::original_math_lut_layout_phase1817;
namespace sine=sin_compat::original_mathlib_sine_table_phase1814;
namespace exponent=sin_compat::original_math_exponent_table_phase1816;

struct SineHost final:sine::HostTable {
    layout::HostImage& image;
    explicit SineHost(layout::HostImage& host):image(host){}
    bool StoreOriginalFloatBits(std::uint32_t va,
                                std::uint32_t bits) noexcept override {
        return image.WriteWord(va,4u,bits);
    }
};
struct ExponentHost final:exponent::HostTable {
    layout::HostImage& image;
    explicit ExponentHost(layout::HostImage& host):image(host){}
    bool WriteFloatBits(std::uint32_t va,
                        std::uint32_t bits) noexcept override {
        return image.WriteWord(va,4u,bits);
    }
};
int main() {
    static_assert(layout::ValidateOriginalSourceSegments());
    static_assert(layout::kTotalByteCount==34048u);
    static_assert(layout::kExpectedWriteCount==11776u);
    assert(!layout::CanPublishRetailModules());
    layout::HostImage image{};
    std::array<std::uint8_t,layout::kTotalByteCount> touches{};
    std::size_t modeledGammaEntries=0u;
    std::size_t gammaSegments=0u;

    // Fill each of eight gamma arrays with synthetic marker data,
    // respecting each original output element width and source VA.
    // These are NOT GAMMA NUMERICAL VALUES; it is an address/layout
    // consistency test before faithful original arithmetic exists.
    for(std::size_t seg=0u;seg<layout::kSegments.size();++seg) {
        const auto& item=layout::kSegments[seg];
        assert(item.sourceLastExclusiveVA-item.sourceFirstVA==
               item.elementCount*item.elementBytes);
        assert(item.sourceFirstVA>=layout::kFirstOriginalVA);
        assert(item.sourceLastExclusiveVA<=layout::kLastExclusiveOriginalVA);
        if(item.origin!=layout::Origin::Gamma)continue;
        ++gammaSegments;
        for(std::uint32_t i=0u;i<item.elementCount;++i) {
            const auto va=item.sourceFirstVA+item.elementBytes*i;
            const auto value=static_cast<std::uint32_t>(
                0xa57e0000u+(static_cast<std::uint32_t>(seg)<<10u)+i);
            assert(image.WriteWord(va,item.elementBytes,value));
            std::uint32_t read=0u;
            assert(image.ReadWord(va,item.elementBytes,read));
            assert(read==(item.elementBytes==1u?(value&0xffu):value));
            const auto offset=va-layout::kFirstOriginalVA;
            for(std::uint32_t byte=0u;byte<item.elementBytes;++byte) {
                assert(touches[offset+byte]==0u);
                ++touches[offset+byte];
            }
            ++modeledGammaEntries;
        }
    }
    assert(gammaSegments==8u && modeledGammaEntries==11264u);
    // Original Phase1814 49-byte sine helper outputs 256 f32s at
    // source written VAs 0x225818A8..0x22581CA7.
    SineHost sineWriter(image);
    const auto sineResult=sine::TryBuild(sineWriter);
    assert(sineResult.status==sine::Status::Complete &&
           sineResult.entriesWritten==256u);
    const auto& sineSegment=layout::kSegments[3u];
    assert(sineSegment.origin==layout::Origin::Sine);
    for(std::uint32_t i=0u;i<sineSegment.elementCount;++i) {
        const auto off=sineSegment.sourceFirstVA+
                       i*4u-layout::kFirstOriginalVA;
        for(std::size_t byte=0u;byte<4u;++byte) {
            assert(touches[off+byte]==0u);
            ++touches[off+byte];
        }
    }
    // Original Phase1816 103-byte exponent helper outputs 256 f32s
    // at VAs 0x22583CA8..0x225840A7, directly between gamma tables.
    ExponentHost exponentWriter(image);
    const auto exponentResult=exponent::TryGenerate(exponentWriter);
    assert(exponentResult.status==exponent::Status::Complete &&
           exponentResult.entriesWritten==256u);
    const auto& exponentSegment=layout::kSegments[6u];
    assert(exponentSegment.origin==layout::Origin::Exponent);
    for(std::uint32_t i=0u;i<exponentSegment.elementCount;++i) {
        const auto off=exponentSegment.sourceFirstVA+
                       i*4u-layout::kFirstOriginalVA;
        for(std::size_t byte=0u;byte<4u;++byte) {
            assert(touches[off+byte]==0u);
            ++touches[off+byte];
        }
    }
    assert(image.Writes()==layout::kExpectedWriteCount);
    for(const auto hit:touches)assert(hit==1u);
    // Source gamma 4096-float array (Phase1817 correction) is
    // precisely followed by original 256-byte gamma table.
    const auto& missing=layout::kSegments[8u];
    assert(missing.elementCount==4096u && missing.elementBytes==4u);
    assert(missing.sourceFirstVA==0x225844A8u &&
           missing.sourceLastExclusiveVA==0x225884A8u);
    const auto& after=layout::kSegments[9u];
    assert(after.sourceFirstVA==0x225884A8u &&
           after.elementCount==256u && after.elementBytes==1u);

    // Every source array boundary is checked: no writing into a
    // preceding/following segment with a mismatched width.
    for(const auto& item:layout::kSegments) {
        std::uint32_t read=0xdeadbeefu;
        const auto otherWidth=item.elementBytes==4u?1u:4u;
        assert(!image.WriteWord(item.sourceFirstVA,otherWidth,0u));
        assert(!image.ReadWord(item.sourceFirstVA,otherWidth,read));
        assert(read==0xdeadbeefu);
        if(item.elementBytes==4u) {
            assert(!image.WriteWord(item.sourceFirstVA+1u,4u,0u));
            assert(!image.ReadWord(item.sourceFirstVA+1u,4u,read));
        }
    }
    assert(!image.WriteWord(layout::kFirstOriginalVA-1u,1u,0u));
    assert(!image.WriteWord(layout::kLastExclusiveOriginalVA,1u,0u));
    assert(!image.WriteWord(layout::kLastExclusiveOriginalVA-3u,4u,0u));
    assert(!image.WriteWord(0xffffffffu,4u,0u));
    std::uint32_t outside=0xdeadbeefu;
    assert(!image.ReadWord(0u,4u,outside)&&outside==0xdeadbeefu);
    assert(image.Writes()==layout::kExpectedWriteCount);
    std::puts("PASS Phase1817 EIGHT gamma tables plus sine/exponent = 10 original globally contiguous arrays, 34,048 bytes, 11,776 exact bounded element writes, zero holes, native arrays respected");
}
