#pragma once
// Phase1801: original 2006 engine.dll SVC_UserMessage bit framing.
// Evidence: SVC_UserMessage RTTI/vtable at 0x2029BEFC, GetType
// 0x20005240 returns 23, WriteToBuffer 0x200FB970 serializes
// 5-bit type, 8-bit message ID, 11-bit payload BIT count, then
// raw payload bits. engine MessageEnd enforces ceil(bits/8) <=255.
// This models ONE Source netmessage in a host-owned bit buffer; it
// does not create a UDP packet, netchan, recipient routing or ACK.
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

namespace sin_compat::original_engine_usermessage_frame_phase1801 {
inline constexpr std::uint32_t kSVCUserMessageVtableVA=0x2029BEFCu;
inline constexpr std::uint32_t kGetTypeVA=0x20005240u;
inline constexpr std::uint32_t kWriteToBufferVA=0x200FB970u;
inline constexpr std::uint32_t kReadFromBufferVA=0x200FB9B0u;
inline constexpr std::uint32_t kEngineUserMessageBeginVA=0x2016A830u;
inline constexpr std::uint32_t kEngineUserMessageEndVA=0x2016A9D0u;
inline constexpr std::uint32_t kEngineVtableVA=0x202C5184u;
inline constexpr unsigned kTypeBits=5u;
inline constexpr unsigned kIdBits=8u;
inline constexpr unsigned kLengthBits=11u;
inline constexpr std::size_t kHeaderBits=kTypeBits+kIdBits+kLengthBits;
inline constexpr std::uint32_t kType=23u;
inline constexpr std::size_t kMaxPayloadBytes=255u;
inline constexpr std::size_t kMaxPayloadBits=kMaxPayloadBytes*8u;

// 'messageId' is the engine-registered value, NOT a hardcoded
// DDDecisionMade ID. 'payload' has ceil(payloadBits/8) bytes.
struct Frame final {
    std::uint32_t messageId=0u;
    std::size_t payloadBits=0u;
    std::vector<std::uint8_t> payload;
    bool operator==(const Frame& other) const {
        return messageId==other.messageId && payloadBits==other.payloadBits &&
               payload==other.payload;
    }
};
inline bool Fits(std::size_t bytes,std::size_t start,
                 std::size_t count) noexcept {
    return bytes<=std::numeric_limits<std::size_t>::max()/8u &&
           start<=bytes*8u && count<=bytes*8u-start;
}
inline bool Valid(const Frame& f) noexcept {
    return f.messageId<=0xffu && f.payloadBits<=kMaxPayloadBits &&
           f.payload.size()==(f.payloadBits+7u)/8u;
}
inline void Put(std::uint8_t* dst,std::size_t at,
                std::uint32_t value,unsigned n) noexcept {
    for(unsigned i=0u;i<n;++i) {
        const auto pos=at+i;
        const auto mask=static_cast<std::uint8_t>(1u<<(pos&7u));
        dst[pos>>3u]=static_cast<std::uint8_t>(
            (dst[pos>>3u]&static_cast<std::uint8_t>(~mask))|
            (((value>>i)&1u)?mask:0u));
    }
}
inline std::uint32_t Get(const std::uint8_t* src,std::size_t at,
                         unsigned n) noexcept {
    std::uint32_t v=0u;
    for(unsigned i=0u;i<n;++i)
        v|=static_cast<std::uint32_t>(
            (src[(at+i)>>3u]>>((at+i)&7u))&1u)<<i;
    return v;
}

// Both the destination and cursor are transactional. The original
// 2006 bf_write is NOT guaranteed to be transactional on overflow.
inline bool TryWriteAt(const Frame& f,std::vector<std::uint8_t>& dst,
                       std::size_t start,std::size_t& next) {
    if(!Valid(f) || !Fits(dst.size(),start,kHeaderBits) ||
       !Fits(dst.size(),start+kHeaderBits,f.payloadBits))return false;
    try {
        auto staged=dst;
        Put(staged.data(),start,kType,kTypeBits);
        Put(staged.data(),start+kTypeBits,f.messageId,kIdBits);
        Put(staged.data(),start+kTypeBits+kIdBits,
            static_cast<std::uint32_t>(f.payloadBits),kLengthBits);
        for(std::size_t i=0u;i<f.payloadBits;++i)
            Put(staged.data(),start+kHeaderBits+i,
                (f.payload[i>>3u]>>(i&7u))&1u,1u);
        dst=std::move(staged);
        next=start+kHeaderBits+f.payloadBits;
        return true;
    } catch(...) {return false;}
}

// 'availableBits' is the actual enclosing reader limit, not merely
// backing byte capacity. Unknown type, malformed length and truncated
// input leave BOTH the output frame and cursor untouched.
inline bool TryReadAt(const std::vector<std::uint8_t>& src,
                      std::size_t start,std::size_t availableBits,
                      Frame& output,std::size_t& next) {
    if(!Fits(src.size(),0u,availableBits) ||
       start>availableBits || kHeaderBits>availableBits-start)return false;
    if(Get(src.data(),start,kTypeBits)!=kType)return false;
    Frame staged{};
    staged.messageId=Get(src.data(),start+kTypeBits,kIdBits);
    staged.payloadBits=Get(src.data(),start+kTypeBits+kIdBits,kLengthBits);
    if(staged.payloadBits>kMaxPayloadBits ||
       staged.payloadBits>availableBits-start-kHeaderBits)return false;
    try {
        staged.payload.resize((staged.payloadBits+7u)/8u);
        for(std::size_t i=0u;i<staged.payloadBits;++i)
            Put(staged.payload.data(),i,
                Get(src.data(),start+kHeaderBits+i,1u),1u);
        output=std::move(staged);
        next=start+kHeaderBits+output.payloadBits;
        return true;
    } catch(...) {return false;}
}
inline constexpr bool CanPublishRetailNetworking() noexcept {return false;}
static_assert(kHeaderBits==24u && kType==0x17u);
static_assert(kMaxPayloadBits==2040u && !CanPublishRetailNetworking());
} // namespace
