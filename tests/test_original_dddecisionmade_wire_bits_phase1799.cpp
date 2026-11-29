#include "sin_compat/original_dddecisionmade_wire_bits_phase1799.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <vector>
#include <array>
namespace wire=sin_compat::original_dddecisionmade_wire_bits_phase1799;
static bool Same(const wire::Record& x,const wire::Record& y) {
    return wire::FloatBits(x.a)==wire::FloatBits(y.a) &&
           x.b==y.b && x.c==y.c && x.d==y.d &&
           wire::FloatBits(x.e)==wire::FloatBits(y.e) &&
           wire::FloatBits(x.f)==wire::FloatBits(y.f) &&
           wire::FloatBits(x.g)==wire::FloatBits(y.g) &&
           wire::FloatBits(x.h)==wire::FloatBits(y.h);
}
static wire::Record Example() {
    wire::Record r{};
    r.a=1.0f;r.b=-1;r.c=32767;r.d=-32768;
    r.e=2.0f;r.f=-2.0f;r.g=0.0f;r.h=3.25f;
    return r;
}
static void Check(const wire::Message& input) {
    wire::Payload p{};assert(wire::TryEncode(input,p));
    assert(p.bits==wire::BitLength(input));
    wire::Message decoded{};assert(wire::TryDecode(p,decoded));
    assert(input.kind==decoded.kind);
    if(input.kind==wire::Kind::Ordinary)assert(Same(input.record,decoded.record));
    for(std::size_t offset=0u;offset<32u;++offset) {
        std::vector<std::uint8_t> slot((offset+p.bits+11u+7u)/8u,0xA5u);
        auto original=slot;
        assert(wire::TryWriteAt(p,slot,offset));
        for(std::size_t bit=0u;bit<slot.size()*8u;++bit) {
            if(bit>=offset && bit<offset+p.bits)continue;
            assert(wire::LoadLowBits(slot.data(),bit,1u)==
                   wire::LoadLowBits(original.data(),bit,1u));
        }
        wire::Message extracted{};
        assert(wire::TryReadAt(slot,offset,p.bits,extracted));
        assert(input.kind==extracted.kind);
        if(input.kind==wire::Kind::Ordinary)
            assert(Same(input.record,extracted.record));
        auto tooSmall=std::vector<std::uint8_t>((offset+p.bits-1u)/8u,0xCCu);
        const auto unchanged=tooSmall;
        assert(!wire::TryWriteAt(p,tooSmall,offset));
        assert(tooSmall==unchanged);
        wire::Message sentinel{};sentinel.kind=wire::Kind::HardReset;
        assert(!wire::TryReadAt(slot,offset,p.bits-1u,sentinel));
        assert(sentinel.kind==wire::Kind::HardReset);
    }
}
int main() {
    static_assert(sizeof(wire::Record)==32u);
    // Byte-for-byte source scalar output for an ALIGNED 208-bit payload:
    // float32 little-endian, signed16 two's-complement low bits, and
    // raw IEEE binary32 bits. No Source network framing is implied.
    wire::Message example{};example.kind=wire::Kind::Ordinary;
    example.record=Example();
    wire::Payload out{};assert(wire::TryEncode(example,out));
    constexpr std::array<std::uint8_t,wire::kRecordBytes> gold{{
        0x00,0x00,0x80,0x3f, 0xff,0xff,0xff,0x7f,0x00,0x80,
        0x00,0x00,0x00,0x40, 0x00,0x00,0x00,0xc0,
        0x00,0x00,0x00,0x00, 0x00,0x00,0x50,0x40
    }};
    assert(out.storage==gold && out.bits==208u);
    Check(example);
    wire::Message soft{};soft.kind=wire::Kind::SoftReset;
    wire::Message hard{};hard.kind=wire::Kind::HardReset;
    wire::Payload sp{},hp{};
    assert(wire::TryEncode(soft,sp) && wire::TryEncode(hard,hp));
    assert(sp.bits==32u && hp.bits==32u);
    assert(sp.storage[0]==0u && sp.storage[1]==0u &&
           sp.storage[2]==0x80u && sp.storage[3]==0xbfu);
    assert(hp.storage[0]==0u && hp.storage[1]==0u &&
           hp.storage[2]==0u && hp.storage[3]==0xc0u);
    Check(soft);Check(hard);
    // Other negative values map to source comparison thresholds.
    for(float sentinel:{-0.1f,-0.5f,-1.0f,-1.001f,-100.0f,
                        -std::numeric_limits<float>::infinity()}) {
        wire::Payload raw{};raw.bits=32u;
        wire::StoreLowBits(raw.storage.data(),0u,wire::FloatBits(sentinel),32u);
        wire::Message decoded{};
        assert(wire::TryDecode(raw,decoded));
        assert(decoded.kind==(sentinel< -1.0f?
            wire::Kind::HardReset:wire::Kind::SoftReset));
    }
    wire::Message negZero{};negZero.kind=wire::Kind::Ordinary;
    negZero.record=Example();negZero.record.a=-0.0f;
    Check(negZero);
    wire::Message nan{};nan.kind=wire::Kind::Ordinary;
    nan.record=Example();
    nan.record.a=wire::BitsFloat(0x7fc13579u);
    nan.record.h=wire::BitsFloat(0x7fa24680u);
    Check(nan);
    // Host defensive guard refuses integer narrowing or negative
    // 'ordinary' input: the original writer does not perform it.
    for(int v:{32768,-32769,65535,-65536}) {
        wire::Message invalid=example;invalid.record.b=v;
        auto unchanged=out;
        assert(!wire::TryEncode(invalid,out) && out==unchanged);
        invalid=example;invalid.record.c=v;
        assert(!wire::TryEncode(invalid,out) && out==unchanged);
        invalid=example;invalid.record.d=v;
        assert(!wire::TryEncode(invalid,out) && out==unchanged);
    }
    wire::Message invalid=example;invalid.record.a=-0.2f;
    assert(!wire::TryEncode(invalid,out) && out.storage==gold);
    // A forged 208-bit payload beginning with the source -2 control
    // must not clear state while silently ignoring its 176 trailing bits.
    wire::Payload forged=out;
    wire::StoreLowBits(forged.storage.data(),0u,wire::kHardResetBits,32u);
    wire::Message sentinel{};sentinel.kind=wire::Kind::Ordinary;
    assert(!wire::TryDecode(forged,sentinel) && sentinel.kind==wire::Kind::Ordinary);
    wire::Payload shortPositive{};shortPositive.bits=32u;
    wire::StoreLowBits(shortPositive.storage.data(),0u,0x3f800000u,32u);
    assert(!wire::TryDecode(shortPositive,sentinel));
    assert(!wire::TryDecode(static_cast<const std::uint8_t*>(nullptr),0u,32u,sentinel));
    assert(!wire::TryDecode(out.storage.data(),26u,207u,sentinel));
    assert(!wire::TryDecode(out.storage.data(),26u,209u,sentinel));
    assert(!wire::CanPublishRetailNetworking());

    std::uint32_t x=0x17991799u;
    for(std::size_t i=0;i<10000u;++i) {
        const auto advance=[&](){x=x*1664525u+1013904223u;return x;};
        wire::Message msg{};msg.kind=wire::Kind::Ordinary;
        msg.record.a=(advance()&1u)?
            static_cast<float>((advance()>>4u)&0xffu):
            wire::BitsFloat(0x7fc00000u|(advance()&0x003fffffu));
        msg.record.b=static_cast<std::int32_t>(advance()&0xffffu)-32768;
        msg.record.c=static_cast<std::int32_t>(advance()&0xffffu)-32768;
        msg.record.d=static_cast<std::int32_t>(advance()&0xffffu)-32768;
        msg.record.e=wire::BitsFloat(advance());
        msg.record.f=wire::BitsFloat(advance());
        msg.record.g=wire::BitsFloat(advance());
        msg.record.h=wire::BitsFloat(advance());
        wire::Payload payload{};
        assert(wire::TryEncode(msg,payload));
        wire::Message restored{};
        assert(wire::TryDecode(payload,restored));
        assert(Same(restored.record,msg.record));
        if(i%251u==0u)Check(msg);
    }
    std::puts("PASS Phase1799 source-authenticated raw f32/s16 bit order, 208-bit DDDecisionMade ordinary / 32-bit control wire payload, 0..31 bit offsets, golden bytes, 10000 mixed records, host atomic failures; no retail transport");
}
