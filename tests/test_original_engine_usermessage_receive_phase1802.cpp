#include "sin_compat/original_engine_usermessage_receive_phase1802.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <vector>
namespace rx=sin_compat::original_engine_usermessage_receive_phase1802;
namespace frame=sin_compat::original_engine_usermessage_frame_phase1801;
struct TestContext final {
    std::size_t calls=0u;
    std::size_t firstCursor=99u;
    std::size_t consumed=0u;
    std::uint32_t first=0u,second=0u;
    bool overreadSucceeded=false;
};
static void Callback0(void* v,rx::PayloadReader& reader) noexcept {
    auto& t=*static_cast<TestContext*>(v);
    ++t.calls;t.firstCursor=reader.Cursor();
    assert(reader.ReadUnsigned(32u,t.first));
    std::uint32_t next=0u;
    assert(reader.ReadUnsigned(16u,next));t.second=next;
    t.consumed=reader.Cursor();
}
static void Callback1(void* v,rx::PayloadReader& reader) noexcept {
    auto& t=*static_cast<TestContext*>(v);
    ++t.calls;t.firstCursor=reader.Cursor();
    assert(reader.ReadUnsigned(32u,t.first));
    t.consumed=reader.Cursor();
    std::uint32_t dummy=0u;
    while(reader.Remaining()>=32u)assert(reader.ReadUnsigned(32u,dummy));
    while(reader.Remaining()>=1u)assert(reader.ReadUnsigned(1u,dummy));
    assert(reader.Remaining()==0u);
    t.overreadSucceeded=reader.ReadUnsigned(1u,dummy);
    assert(!t.overreadSucceeded);
}
static frame::Frame Record(std::uint32_t id,std::size_t bits=208u) {
    frame::Frame f{};f.messageId=id;f.payloadBits=bits;
    f.payload.resize((bits+7u)/8u);
    for(std::size_t i=0u;i<f.payload.size();++i)
        f.payload[i]=static_cast<std::uint8_t>((i*29u+13u)&0xffu);
    if(bits%8u && !f.payload.empty())
        f.payload.back()&=static_cast<std::uint8_t>((1u<<(bits%8u))-1u);
    return f;
}
int main() {
    rx::Registry reg{};
    TestContext a{},b{};
    assert(!reg.Bind(256u,"DDDecisionMade"));
    assert(!reg.Bind(71u,""));
    assert(!reg.Bind(71u,nullptr));
    assert(reg.Bind(71u,rx::kSourceDDName));
    assert(!reg.Bind(71u,rx::kSourceDDName));
    assert(!reg.Bind(99u,rx::kSourceDDName));
    assert(!reg.Hook(99u,{&a,Callback0}));
    assert(!reg.Hook(71u,{&a,nullptr}));
    assert(reg.Hook(71u,{&a,Callback0}));
    assert(reg.Hook(71u,{&b,Callback1}));
    assert(reg.Bind(72u,"EmptyRegisteredMessage"));
    assert(reg.Bind(73u,"NoCallbackDescriptor",false));
    assert(!reg.Hook(73u,{&a,Callback0}));
    std::vector<std::uint8_t> bits(128u,0xa5u);
    auto record=Record(71u);
    auto missing=Record(74u,32u);
    auto empty=Record(72u,0u);
    auto noDesc=Record(73u,32u);
    std::size_t w=7u;
    assert(frame::TryWriteAt(record,bits,w,w));
    const auto afterRecord=w;
    assert(frame::TryWriteAt(missing,bits,w,w));
    const auto afterMissing=w;
    assert(frame::TryWriteAt(empty,bits,w,w));
    const auto afterEmpty=w;
    assert(frame::TryWriteAt(noDesc,bits,w,w));
    const auto end=w;
    std::size_t cursor=7u;
    rx::Outcome out{};out.messageId=999u;
    assert(rx::TryProcess(bits,end,cursor,reg,out));
    assert(cursor==afterRecord && out.messageId==71u &&
           out.payloadBits==208u && out.callbacksInvoked==2u);
    assert(a.calls==1u && b.calls==1u &&
           a.firstCursor==0u && b.firstCursor==0u &&
           a.consumed==48u && b.consumed==32u &&
           a.first==b.first && !b.overreadSucceeded);
    assert(!rx::TryProcess(bits,end,cursor,reg,out));
    assert(cursor==afterMissing && out.messageId==71u);
    assert(rx::TryProcess(bits,end,cursor,reg,out));
    assert(cursor==afterEmpty && out.messageId==72u &&
           out.callbacksInvoked==0u && out.payloadBits==0u);
    assert(!rx::TryProcess(bits,end,cursor,reg,out));
    assert(cursor==end && out.messageId==72u);
    assert(!rx::TryProcess(bits,end,cursor,reg,out) && cursor==end);
    cursor=7u;out.messageId=888u;
    assert(!rx::TryProcess(bits,afterRecord-1u,cursor,reg,out));
    assert(cursor==7u && out.messageId==888u);
    rx::PayloadReader unaligned(record.payload.data(),record.payloadBits);
    std::uint32_t first=0u,after=0u;
    assert(unaligned.ReadUnsigned(5u,first));
    assert(unaligned.ReadUnsigned(27u,after));
    assert(first==(record.payload[0u]&31u));
    assert(unaligned.Cursor()==32u);
    std::int16_t signedValue=0;
    assert(unaligned.ReadSigned16(signedValue));
    float floatValue=0.0f;
    assert(unaligned.ReadFloat32(floatValue));
    std::uint32_t seed=0x18021802u;
    std::size_t accepted=0u;
    for(std::size_t i=0u;i<2500u;++i) {
        seed=seed*1664525u+1013904223u;
        const auto msg=Record((seed&1u)?71u:74u,(seed&2u)?208u:32u);
        std::vector<std::uint8_t> packed(34u,0u);
        std::size_t next=0u;
        assert(frame::TryWriteAt(msg,packed,0u,next));
        std::size_t current=0u;
        // Test callbacks require the 208-bit typed payload.
        if(msg.messageId==71u && msg.payloadBits!=208u)continue;
        const auto ok=rx::TryProcess(packed,next,current,reg,out);
        assert(current==next);
        assert(ok==(msg.messageId==71u));
        if(ok)++accepted;
    }
    assert(accepted>100u);
    assert(!rx::CanPublishRetailNetworking());
    std::puts("PASS Phase1802 cloned 24-byte reader ABI, independent multiple callbacks, unknown ID, 2500 mixed frames and bounds; retail OFF");
}
