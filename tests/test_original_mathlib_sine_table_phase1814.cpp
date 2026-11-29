// Phase1814 original 2006 PE32 49-byte FSIN initialization:
 // original integer inputs 0..255, destination slots 1..256.
 // This host uses std::sin for NUMERICAL comparison only; no
 // claim of original x87 80-bit FSIN bit-identical floating output.
#include "sin_compat/original_mathlib_sine_table_phase1814.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
namespace sine=sin_compat::original_mathlib_sine_table_phase1814;
struct Memory final:sine::HostTable {
    static constexpr std::uint32_t kSentinel=0xdeadbeefu;
    std::array<std::uint32_t,257u> written{};
    std::size_t visits=0u;
    std::size_t failAt=999u;
    bool addressError=false;
    Memory() {written.fill(kSentinel);}
    bool StoreOriginalFloatBits(std::uint32_t sourceVA,
                                std::uint32_t bits) noexcept override {
        const auto i=visits++;
        const auto expected=sine::kOriginalSineGlobalTableBaseVA+
                            static_cast<std::uint32_t>(4u*(i+1u));
        if(i>=256u || sourceVA!=expected) {
            addressError=true;
            return false;
        }
        if(i==failAt)return false;
        written[i+1u]=bits;
        return true;
    }
};
static float FromBits(std::uint32_t bits) noexcept {
    float result=0.0f;
    static_assert(sizeof(bits)==sizeof(result));
    std::memcpy(&result,&bits,sizeof(result));
    return result;
}
static void CheckTable(const Memory& table) {
    assert(!table.addressError && table.visits==256u);
    assert(table.written[0u]==Memory::kSentinel);
    for(std::size_t i=0u;i<256u;++i) {
        const auto sample=FromBits(table.written[i+1u]);
        const auto expected=std::sin(static_cast<double>(i)*sine::kOriginalStep);
        assert(std::isfinite(sample));
        assert(std::fabs(static_cast<double>(sample)-expected)<=2e-7);
        assert(std::fabs(static_cast<double>(sample))<=1.0000002);
    }
    assert(std::fabs(FromBits(table.written[1u]))<1e-8f);  // sin(0)
    assert(std::fabs(FromBits(table.written[65u])-1.0f)<1e-6f); // sin(pi/2)
    assert(std::fabs(FromBits(table.written[129u]))<1e-6f); // sin(pi)
    assert(std::fabs(FromBits(table.written[193u])+1.0f)<1e-6f); // sin(3pi/2)
    assert(std::fabs(FromBits(table.written[256u])+0.02454123f)<1e-5f);
}
int main() {
    static_assert(sine::kOriginalSineInitializerBytes==49u);
    static_assert(sine::kOriginalGeneratedSamples==256u);
    static_assert(sine::kFirstWrittenElement==1u);
    static_assert(sine::kLastWrittenElement==256u);
    assert(!sine::CanPublishRetailModules());
    assert(!sine::kPortableBitIdenticalToOriginalX87);
    assert(!sine::kDownstreamGammaTablesCompleted);
    assert(std::fabs(sine::kOriginalStep*256.0-
                     sine::kMathPiReference*2.0)<1e-14);

    Memory table{};
    auto r=sine::TryBuild(table);
    assert(r.status==sine::Status::Complete &&
           r.entriesWritten==256u && r.failedSourceVA==0u);
    CheckTable(table);

    // Every x87 original output location was produced once.
    // A caller-owned table bit image can be replayed deterministically.
    for(std::size_t trial=0u;trial<100u;++trial) {
        Memory next{};
        const auto status=sine::TryBuild(next);
        assert(status.status==sine::Status::Complete &&
               next.written==table.written);
        assert(next.written[0u]==Memory::kSentinel);
    }

    // Added host failure injection preserves original sequential write
    // order, with NO rollback of earlier successfully written slots.
    for(const std::size_t failing:{0u,1u,64u,128u,255u}) {
        Memory abort{};
        abort.failAt=failing;
        const auto outcome=sine::TryBuild(abort);
        assert(outcome.status==sine::Status::HostWriteFailed &&
               outcome.entriesWritten==failing &&
               outcome.failedSourceVA==
                   sine::kOriginalSineGlobalTableBaseVA+
                   static_cast<std::uint32_t>((failing+1u)*4u));
        assert(abort.visits==failing+1u && !abort.addressError);
        assert(abort.written[0u]==Memory::kSentinel);
        for(std::size_t i=0u;i<256u;++i)
            assert((abort.written[i+1u]==Memory::kSentinel)==(i>=failing));
    }
    std::puts("PASS Phase1814 source exact 256 sine table destination slots 1..256, 100 deterministic replays, 5 host failure injections; float values portable-approximation only");
}
