#include "sin_compat/original_engine_usermessage_frame_phase1801.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <vector>
namespace msg=sin_compat::original_engine_usermessage_frame_phase1801;
static msg::Frame Make(std::uint32_t id,std::size_t bits) {
    msg::Frame result{};
    result.messageId=id;result.payloadBits=bits;
    result.payload.resize((bits+7u)/8u);
    for(std::size_t i=0u;i<result.payload.size();++i)
        result.payload[i]=static_cast<std::uint8_t>(i*31u+9u);
    if(bits%8u!=0u && !result.payload.empty())
        result.payload.back()&=static_cast<std::uint8_t>((1u<<(bits%8u))-1u);
    return result;
}
static void RoundTrip(const msg::Frame& f,std::size_t shift) {
    const auto at=shift;
    const auto end=at+msg::kHeaderBits+f.payloadBits;
    std::vector<std::uint8_t> bytes((end+31u)/8u+4u,0xa5u);
    const auto before=bytes;
    std::size_t cursor=123456u;
    assert(msg::TryWriteAt(f,bytes,at,cursor) && cursor==end);
    for(std::size_t p=0u;p<bytes.size()*8u;++p) {
        if(p>=at && p<end)continue;
        assert(msg::Get(bytes.data(),p,1u)==msg::Get(before.data(),p,1u));
    }
    msg::Frame recovered{};recovered.messageId=900u;
    std::size_t readCursor=8000u;
    assert(msg::TryReadAt(bytes,at,end,recovered,readCursor));
    assert(recovered==f && readCursor==end);
    assert(!msg::TryReadAt(bytes,at,end-1u,recovered,readCursor));
    assert(recovered==f && readCursor==end);
    const auto body=bytes;
    assert(!msg::TryWriteAt(f,bytes,bytes.size()*8u,readCursor));
    assert(bytes==body && readCursor==end);
}
int main() {
    const auto control=Make(71u,32u);
    const auto record=Make(71u,208u);
    for(std::size_t shift=0u;shift<32u;++shift) {
        RoundTrip(control,shift);
        RoundTrip(record,shift);
        RoundTrip(Make(255u,2040u),shift);
        RoundTrip(Make(0u,0u),shift);
        RoundTrip(Make(1u,1u),shift);
    }
    std::vector<std::uint8_t> golden(29u);
    std::size_t cursor=999u;
    assert(msg::TryWriteAt(record,golden,0u,cursor) && cursor==232u);
    assert(golden[0u]==0xf7u && golden[1u]==0x08u && golden[2u]==0x1au);
    assert(golden[3u]==record.payload[0u] && golden[28u]==record.payload[25u]);
    // Two distinct Source user messages are two independent frames.
    std::vector<std::uint8_t> joined(36u,0xaau);
    std::size_t at=0u;
    assert(msg::TryWriteAt(record,joined,at,at) && at==232u);
    assert(msg::TryWriteAt(control,joined,at,at) && at==288u);
    msg::Frame parsed{};std::size_t pos=0u;
    assert(msg::TryReadAt(joined,0u,at,parsed,pos) && parsed==record);
    assert(msg::TryReadAt(joined,pos,at,parsed,pos) && parsed==control && pos==at);
    auto broken=record;broken.messageId=256u;
    auto saved=golden;cursor=777u;
    assert(!msg::TryWriteAt(broken,golden,0u,cursor) && golden==saved && cursor==777u);
    broken=record;broken.payloadBits=2041u;
    assert(!msg::TryWriteAt(broken,golden,0u,cursor));
    broken=record;broken.payload.pop_back();
    assert(!msg::TryWriteAt(broken,golden,0u,cursor));
    // Header's type and 11-bit count are checked before reading payload.
    auto forged=golden;forged[0u]&=static_cast<std::uint8_t>(~1u);
    parsed.messageId=999u;pos=987u;
    assert(!msg::TryReadAt(forged,0u,forged.size()*8u,parsed,pos));
    assert(parsed.messageId==999u && pos==987u);
    forged=golden;msg::Put(forged.data(),13u,2047u,11u);
    assert(!msg::TryReadAt(forged,0u,forged.size()*8u,parsed,pos));
    assert(parsed.messageId==999u && pos==987u);
    assert(!msg::TryReadAt(golden,0u,23u,parsed,pos));
    assert(!msg::TryReadAt(golden,0u,std::numeric_limits<std::size_t>::max(),parsed,pos));
    assert(!msg::TryWriteAt(record,golden,std::numeric_limits<std::size_t>::max(),cursor));
    // Deterministic varied bit lengths, message IDs and unaligned starts.
    std::uint32_t seed=0x18011801u;
    for(std::size_t i=0u;i<10000u;++i) {
        seed=seed*1664525u+1013904223u;
        const auto bits=static_cast<std::size_t>(seed%2041u);
        seed=seed*1664525u+1013904223u;
        RoundTrip(Make(seed&0xffu,bits),i%32u);
    }
    assert(!msg::CanPublishRetailNetworking());
    std::puts("PASS Phase1801 original engine SVC_UserMessage 5+8+11 bit framing, type 23, 255-byte cap, 10000 mixed and unaligned roundtrips; no retail transport");
}
