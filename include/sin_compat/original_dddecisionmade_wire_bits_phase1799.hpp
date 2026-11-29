#pragma once
// Phase1799: exactly source-authenticated DDDecisionMade scalar payloads.
// This models bf_write::WriteBits/WriteSBitLong and bf_read::ReadBits/
// ReadSBitLong as seen in the original 2006 PE32 client+server DLLs.
// The two packet kinds have NO Source message ID, header, recipient,
// reliability, transport, or engine callback. All buffers are host owned.
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <utility>
#include <vector>

namespace sin_compat::original_dddecisionmade_wire_bits_phase1799 {
inline constexpr std::uint32_t kWriterFloatVA=0x22258F00u;
inline constexpr std::uint32_t kWriterSigned16VA=0x2225A160u;
inline constexpr std::uint32_t kReaderFloatVA=0x240A5630u;
inline constexpr std::uint32_t kReaderSigned16VA=0x240A5600u;
inline constexpr std::uint32_t kWriteLowBitsVA=0x221E74E0u;
inline constexpr std::uint32_t kReadSignedBitsVA=0x240A5080u;
inline constexpr std::size_t kControlBits=32u;
inline constexpr std::size_t kRecordBits=208u;
inline constexpr std::size_t kControlBytes=4u;
inline constexpr std::size_t kRecordBytes=26u;
inline constexpr std::uint32_t kSoftResetBits=0xBF800000u;
inline constexpr std::uint32_t kHardResetBits=0xC0000000u;

// The three integer fields are 4B in the original *native* record,
// but 16 bits each on the original engine wire. Semantic field names
// are intentionally absent; neither gameplay meaning nor bitstream
// framing was established by the original calls.
struct Record final {
    float a=0.0f;
    std::int32_t b=0;
    std::int32_t c=0;
    std::int32_t d=0;
    float e=0.0f;
    float f=0.0f;
    float g=0.0f;
    float h=0.0f;
};
static_assert(sizeof(Record)==32u,"source native decision record has eight DWORDs");
static_assert(sizeof(float)==sizeof(std::uint32_t),"source float must be IEEE-754 binary32");
static_assert(std::numeric_limits<float>::is_iec559,"source float must be IEEE-754");

enum class Kind:std::uint8_t {Ordinary,SoftReset,HardReset};
struct Message final {
    Kind kind=Kind::SoftReset;
    Record record{};
};
struct Payload final {
    std::array<std::uint8_t,kRecordBytes> storage{};
    std::size_t bits=0u;
    bool operator==(const Payload& other) const noexcept {
        return bits==other.bits && storage==other.storage;
    }
};

inline std::uint32_t FloatBits(float v) noexcept {
    std::uint32_t bits=0;
    std::memcpy(&bits,&v,sizeof(bits));
    return bits;
}
inline float BitsFloat(std::uint32_t bits) noexcept {
    float value=0.0f;
    std::memcpy(&value,&bits,sizeof(value));
    return value;
}
inline bool Signed16Fits(std::int32_t v) noexcept {
    return v>=-32768 && v<=32767;
}

// Original 0x221E74E0 inserts the low bit first into bit position
// cursor&31, and 0x240A5080 reads signed bits with high/sign bit last.
// This bounded host counterpart does NOT mimic native partial-write
// overflow behavior; capacity is checked before modifying any byte.
inline bool CanAccess(std::size_t totalBytes,std::size_t bitAt,
                      std::size_t count) noexcept {
    return totalBytes<=std::numeric_limits<std::size_t>::max()/8u &&
           bitAt<=totalBytes*8u && count<=totalBytes*8u-bitAt;
}
inline void StoreLowBits(std::uint8_t* bytes,std::size_t bitAt,
                         std::uint32_t value,unsigned count) noexcept {
    for(unsigned i=0u;i<count;++i) {
        const auto pos=bitAt+i;
        const auto mask=static_cast<std::uint8_t>(1u<<(pos&7u));
        const auto bit=static_cast<std::uint8_t>((value>>i)&1u);
        bytes[pos>>3u]=static_cast<std::uint8_t>(
            (bytes[pos>>3u]&static_cast<std::uint8_t>(~mask))|
            (bit!=0u?mask:0u));
    }
}
inline std::uint32_t LoadLowBits(const std::uint8_t* bytes,
                                std::size_t bitAt,unsigned count) noexcept {
    std::uint32_t out=0u;
    for(unsigned i=0u;i<count;++i) {
        const auto pos=bitAt+i;
        out|=static_cast<std::uint32_t>(
            (bytes[pos>>3u]>>(pos&7u))&1u)<<i;
    }
    return out;
}
inline bool Validate(const Message& m) noexcept {
    if(m.kind==Kind::SoftReset || m.kind==Kind::HardReset)return true;
    if(m.kind!=Kind::Ordinary)return false;
    // The original server writer does not enforce this; without it a
    // negative first value becomes a *control* at the original client.
    return !(m.record.a<0.0f) && Signed16Fits(m.record.b) &&
           Signed16Fits(m.record.c) && Signed16Fits(m.record.d);
}
inline std::size_t BitLength(const Message& m) noexcept {
    return m.kind==Kind::Ordinary?kRecordBits:kControlBits;
}

// Encode an isolated Source user-message PAYLOAD, not its header.
// Original signed16 writes 15 low bits and its sign bit separately;
// that is byte-identical to the low 16 two's-complement bits.
inline bool TryEncode(const Message& m,Payload& output) noexcept {
    if(!Validate(m))return false;
    Payload candidate{};
    candidate.bits=BitLength(m);
    std::size_t offset=0u;
    const auto write=[&](std::uint32_t v,unsigned n) {
        StoreLowBits(candidate.storage.data(),offset,v,n);
        offset+=n;
    };
    if(m.kind==Kind::HardReset || m.kind==Kind::SoftReset)
        write(m.kind==Kind::HardReset?kHardResetBits:kSoftResetBits,32u);
    else {
        const auto& r=m.record;
        write(FloatBits(r.a),32u);
        write(static_cast<std::uint16_t>(r.b),16u);
        write(static_cast<std::uint16_t>(r.c),16u);
        write(static_cast<std::uint16_t>(r.d),16u);
        write(FloatBits(r.e),32u);
        write(FloatBits(r.f),32u);
        write(FloatBits(r.g),32u);
        write(FloatBits(r.h),32u);
    }
    if(offset!=candidate.bits)return false;
    output=candidate;
    return true;
}

// Read one source-typed message only. First float's x87 branch sends
// -1 <= first < 0 to soft clear, first < -1 to hard clear and all
// nonnegative/unordered NaN values to the 208-bit ordinary decoder.
// The payload MUST have exactly 32 or 208 bits, preventing a negative
// first field of a forged 208-bit ordinary message from applying a
// destructive short control while silently ignoring trailing bytes.
inline bool TryDecode(const std::uint8_t* bytes,
                      std::size_t availableBytes,std::size_t bits,
                      Message& output) noexcept {
    if(bytes==nullptr || (bits!=kControlBits && bits!=kRecordBits) ||
       !CanAccess(availableBytes,0u,bits))return false;
    const auto first=LoadLowBits(bytes,0u,32u);
    const float v=BitsFloat(first);
    Message candidate{};
    if(v<0.0f) {
        if(bits!=kControlBits)return false;
        candidate.kind=v< -1.0f?Kind::HardReset:Kind::SoftReset;
    } else {
        if(bits!=kRecordBits)return false;
        candidate.kind=Kind::Ordinary;
        auto& r=candidate.record;
        r.a=v;
        std::size_t offset=32u;
        const auto read=[&](unsigned width)->std::uint32_t {
            const auto part=LoadLowBits(bytes,offset,width);
            offset+=width;
            return part;
        };
        // Explicit sign extension to native 32-bit int, rather than
        // platform-dependent conversion of out-of-range unsigned ints.
        const auto signed16=[&]()->std::int32_t {
            const auto raw=read(16u);
            return raw>=0x8000u?static_cast<std::int32_t>(raw)-65536:
                                static_cast<std::int32_t>(raw);
        };
        r.b=signed16();r.c=signed16();r.d=signed16();
        r.e=BitsFloat(read(32u));r.f=BitsFloat(read(32u));
        r.g=BitsFloat(read(32u));r.h=BitsFloat(read(32u));
        if(offset!=kRecordBits)return false;
    }
    output=candidate;
    return true;
}
inline bool TryDecode(const Payload& source,Message& output) noexcept {
    if(source.bits!=kControlBits && source.bits!=kRecordBits)return false;
    return TryDecode(source.storage.data(),source.storage.size(),
                     source.bits,output);
}

// Host bit-transport probe: embeds an *unframed* typed payload into an
// arbitrary bit offset and retains all prefix/suffix bytes. Neither
// arbitrary offset nor a 0-based message start is assumed for retail.
inline bool TryWriteAt(const Payload& payload,
                       std::vector<std::uint8_t>& destination,
                       std::size_t startBit) {
    if(payload.bits!=kControlBits && payload.bits!=kRecordBits)return false;
    if(!CanAccess(destination.size(),startBit,payload.bits))return false;
    try {
        auto staged=destination;
        for(std::size_t i=0u;i<payload.bits;++i) {
            const auto bit=static_cast<std::uint32_t>(
                (payload.storage[i>>3u]>>(i&7u))&1u);
            StoreLowBits(staged.data(),startBit+i,bit,1u);
        }
        destination=std::move(staged);
        return true;
    } catch(...) {return false;}
}
inline bool TryReadAt(const std::vector<std::uint8_t>& source,
                      std::size_t startBit,std::size_t bits,
                      Message& output) noexcept {
    if((bits!=kControlBits && bits!=kRecordBits) ||
       !CanAccess(source.size(),startBit,bits))return false;
    Payload staged{};
    staged.bits=bits;
    for(std::size_t i=0u;i<bits;++i) {
        const auto bit=LoadLowBits(source.data(),startBit+i,1u);
        StoreLowBits(staged.storage.data(),i,bit,1u);
    }
    return TryDecode(staged,output);
}
inline constexpr bool CanPublishRetailNetworking() noexcept {return false;}
static_assert(kRecordBits==5u*32u+3u*16u);
static_assert(!CanPublishRetailNetworking());
} // namespace
