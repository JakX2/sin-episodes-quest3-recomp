// Phase1816: source original 103B x87 exponentiation-by-squaring
// table. Original exponent -128..127, 256 output float slots,
// source rounded 1/255 factor, all source VAs inert metadata.
#include "sin_compat/original_math_exponent_table_phase1816.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
namespace exponent=sin_compat::original_math_exponent_table_phase1816;
struct Memory final:exponent::HostTable {
    static constexpr std::uint32_t kSentinel=0xdeadbeefu;
    std::array<std::uint32_t,256u> bits{};
    std::size_t visits=0u;
    std::size_t failAt=999u;
    bool addressError=false;
    Memory() {bits.fill(kSentinel);}
    bool WriteFloatBits(std::uint32_t address,
                        std::uint32_t value) noexcept override {
        const auto i=visits++;
        const auto expected=exponent::kOriginalTableBaseVA+
                            static_cast<std::uint32_t>(4u*i);
        if(i>=bits.size() || address!=expected) {
            addressError=true;
            return false;
        }
        if(i==failAt)return false;
        bits[i]=value;
        return true;
    }
};
static void Check(const Memory& r) {
    assert(!r.addressError && r.visits==256u);
    const auto sourceFactor=static_cast<double>(
        exponent::FloatFromBits(exponent::kOriginalScaleFloatBits));
    for(std::size_t i=0u;i<r.bits.size();++i) {
        const auto e=static_cast<int>(i)-128;
        const auto expected=std::ldexp(sourceFactor,e);
        const auto value=static_cast<double>(exponent::FloatFromBits(r.bits[i]));
        assert(std::isfinite(value) && value>=0.0);
        // Original uses x87 FPU and FSTP float. These comparisons
        // are numerical only; no claimed x87 byte equivalence.
        if(expected!=0.0)
            assert(std::fabs((value-expected)/expected)<0.00015);
        assert(value<=1e36);
    }
    assert(r.bits[128u]==exponent::kOriginalScaleFloatBits);
    assert(exponent::FloatFromBits(r.bits[0u])>=0.0f);
    assert(exponent::FloatFromBits(r.bits[255u])>1e35f);
}
int main() {
    static_assert(exponent::kOriginalFunctionBytes==103u);
    static_assert(exponent::kOriginalCount==256u);
    assert(!exponent::CanPublishRetailModules());
    assert(!exponent::kFullOriginalGammaFunctionImplemented);
    assert(!exponent::kPortableBitIdenticalToRetailX87);
    assert(exponent::FloatFromBits(exponent::kOriginalOneFloatBits)==1.0f);
    assert(exponent::FloatFromBits(exponent::kOriginalPowerBaseFloatBits)==2.0f);
    assert(exponent::FloatFromBits(exponent::kOriginalScaleFloatBits)>0.0f);

    Memory table{};
    const auto built=exponent::TryGenerate(table);
    assert(built.status==exponent::Status::Complete &&
           built.entriesWritten==256u && built.failedVA==0u);
    Check(table);

    // Reproducible host rounding, not x87 original bit equality.
    for(std::size_t trial=0u;trial<100u;++trial) {
        Memory again{};
        const auto outcome=exponent::TryGenerate(again);
        assert(outcome.status==exponent::Status::Complete &&
               again.bits==table.bits);
    }
    // A host rejection preserves original source sequential write
    // order and prior entries without inventing retail rollback.
    for(const std::size_t at:{0u,1u,64u,128u,255u}) {
        Memory fail{};
        fail.failAt=at;
        const auto outcome=exponent::TryGenerate(fail);
        assert(outcome.status==exponent::Status::HostWriteFailed &&
               outcome.entriesWritten==at &&
               outcome.failedVA==exponent::kOriginalTableBaseVA+4u*at);
        assert(fail.visits==at+1u && !fail.addressError);
        for(std::size_t i=0u;i<256u;++i)
            assert((fail.bits[i]==Memory::kSentinel)==(i>=at));
    }
    std::puts("PASS Phase1816 original 103B exponent table -128..127, 256 exact source slots, 100 replays, 5 host failure injections; x87 float bits not claimed");
}
