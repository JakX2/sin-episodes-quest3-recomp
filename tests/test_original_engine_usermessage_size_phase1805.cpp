// Phase1805: source-authenticated server GetUserMessageInfo +0x70
// and engine MessageEnd byte-length validator. Host-only, no
// original DLL invocation or retail networking.
#include "sin_compat/original_engine_usermessage_size_phase1805.hpp"
#include "sin_compat/original_dddecisionmade_wire_bits_phase1799.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>
namespace size=sin_compat::original_engine_usermessage_size_phase1805;
namespace manifest=sin_compat::original_paired_usermessage_manifest_phase1804;
namespace reg=sin_compat::original_dddecisionmade_paired_registration_phase1803;
namespace svc=sin_compat::original_engine_usermessage_frame_phase1801;
namespace wire=sin_compat::original_dddecisionmade_wire_bits_phase1799;
static wire::Message Ordinary(std::int32_t n) {
    wire::Message m{};m.kind=wire::Kind::Ordinary;
    m.record={1.0f,n,-n,32767,1.25f,2.5f,-3.75f,4.125f};
    return m;
}
static wire::Message Reset(wire::Kind kind) {
    wire::Message m{};m.kind=kind;return m;
}
static void CheckRecord(const reg::NamedRegistry& server,
                        std::uint32_t id,const wire::Message& original) {
    wire::Payload payload{};
    assert(wire::TryEncode(original,payload));
    svc::Frame built{};
    assert(size::TryFinalize(server,id,payload.storage.data(),payload.bits,built));
    assert(built.messageId==id && built.payloadBits==payload.bits);
    assert(built.payload.size()==(payload.bits==208u?26u:4u));
    const auto sizeBytes=(payload.bits==208u?29u:7u);
    std::vector<std::uint8_t> bytes(sizeBytes,0u);
    std::size_t next=0u;
    assert(svc::TryWriteAt(built,bytes,0u,next));
    assert(next==svc::kHeaderBits+payload.bits);
    svc::Frame decoded{};std::size_t read=0u;
    assert(svc::TryReadAt(bytes,0u,next,decoded,read));
    assert(decoded==built && read==next);
    wire::Message roundtrip{};
    assert(wire::TryDecode(decoded.payload.data(),decoded.payload.size(),
                           decoded.payloadBits,roundtrip));
    assert(roundtrip.kind==original.kind);
    if(roundtrip.kind==wire::Kind::Ordinary)
        assert(roundtrip.record.b==original.record.b);
}
int main() {
    reg::NamedRegistry none{};
    size::MessageInfo info{};info.id=999u;info.name="sentinel";
    assert(!size::TryQueryServer(none,35u,info));
    assert(info.id==999u && info.name=="sentinel");
    assert(size::CheckEndBytes(none,35u,208u)==-1);
    reg::NamedRegistry server{},client{};
    assert(manifest::TryInstallHostPair(0u,server,client));
    assert(manifest::HostPairMatches(server,client,0u));
    for(std::size_t i=0u;i<manifest::kCount;++i) {
        const auto* entry=server.FindById(static_cast<std::uint32_t>(i));
        assert(entry!=nullptr);
        assert(size::TryQueryServer(server,static_cast<std::uint32_t>(i),info));
        assert(info.id==i && info.name==manifest::kDeclarations[i].name &&
               info.declaredBytes==manifest::kDeclarations[i].declaredLength);
        const auto expected=info.declaredBytes;
        if(expected>=0) {
            assert(size::CheckEndBytes(server,static_cast<std::uint32_t>(i),
                                       static_cast<std::size_t>(expected)*8u)==expected);
            if(expected>0) {
                // Source compares ceil(bit_length/8), NOT bit_length
                // itself. One unused bit in the leading byte is
                // permitted when the rounded byte length matches.
                assert(size::CheckEndBytes(server,static_cast<std::uint32_t>(i),
                                           static_cast<std::size_t>(expected)*8u-1u)==expected);
            }
            assert(size::CheckEndBytes(server,static_cast<std::uint32_t>(i),
                                       static_cast<std::size_t>(expected+1)*8u)==-1);
        } else {
            assert(expected==-1);
            assert(size::CheckEndBytes(server,static_cast<std::uint32_t>(i),0u)==0);
            assert(size::CheckEndBytes(server,static_cast<std::uint32_t>(i),2040u)==255);
            assert(size::CheckEndBytes(server,static_cast<std::uint32_t>(i),2041u)==-1);
        }
    }
    assert(!size::TryQueryServer(server,255u,info));
    assert(size::CheckEndBytes(server,999u,208u)==-1);
    assert(size::CheckEndBytes(server,35u,std::numeric_limits<std::size_t>::max())==-1);
    assert(size::CheckEndBytes(server,35u,2040u)==255);
    assert(size::CheckEndBytes(server,35u,2041u)==-1);
    assert(size::CheckEndBytes(server,35u,32u)==4);
    assert(size::CheckEndBytes(server,35u,208u)==26);
    assert(size::CheckEndBytes(server,5u,7u)==1); // ResetHUD 1-byte fixed
    assert(size::CheckEndBytes(server,5u,8u)==1);
    assert(size::CheckEndBytes(server,5u,9u)==-1);
    assert(size::CheckEndBytes(server,6u,0u)==0); // GameTitle fixed 0B
    assert(size::CheckEndBytes(server,6u,1u)==-1);
    assert(size::CheckEndBytes(server,15u,48u)==6); // CloseCaption fixed 6B
    assert(size::CheckEndBytes(server,15u,49u)==-1);
    svc::Frame out{};out.messageId=251u;out.payloadBits=5u;
    const auto unchanged=out;
    std::vector<std::uint8_t> oversized(256u,0x33u);
    assert(!size::TryFinalize(server,35u,oversized.data(),2041u,out));
    assert(out==unchanged);
    assert(!size::TryFinalize(server,35u,nullptr,208u,out));
    assert(out==unchanged);
    // Non-byte-aligned payload: the original check validates bytes,
    // while host frame retains only valid low bits.
    std::uint8_t shortValue=0xffu;
    assert(size::TryFinalize(server,5u,&shortValue,7u,out));
    assert(out.payloadBits==7u && out.payload.size()==1u &&
           out.payload[0u]==0x7fu);
    assert(size::TryFinalize(server,6u,nullptr,0u,out));
    assert(out.payload.empty() && out.payloadBits==0u);
    assert(!size::TryFinalize(server,6u,&shortValue,1u,out));
    // 255-byte source max sent as one SVC netmessage.
    assert(size::TryFinalize(server,35u,oversized.data(),2040u,out));
    assert(out.payload.size()==255u);
    for(const std::uint32_t initial:{0u,100u,217u}) {
        reg::NamedRegistry s{},c{};
        assert(manifest::TryInstallHostPair(initial,s,c));
        const auto id=initial+static_cast<std::uint32_t>(manifest::kDDIndex);
        CheckRecord(s,id,Reset(wire::Kind::HardReset));
        CheckRecord(s,id,Reset(wire::Kind::SoftReset));
        for(std::size_t i=0u;i<2500u;++i)
            CheckRecord(s,id,Ordinary(static_cast<std::int32_t>(i)));
    }
    assert(!size::CanPublishRetailNetworking());
    std::puts("PASS Phase1805 ServerGameDLL003+0x70 metadata and engine MessageEnd size checks, 39 declarations, fixed/variable rounding, 7506 SVC frames; retail OFF");
}
