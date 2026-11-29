#include "sin_compat/original_client_nested_leaf_proxies_phase1760.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
namespace p=sin_compat::original_client_nested_leaf_proxies_phase1760;
// Independent loop-shaped reference matching the original i386 instruction
// order for host-safe inputs; optimized model must agree bit-for-bit.
static float original_bounded_reference(int encoded,int tick,float interval) {
    int candidate=(tick/100)*100+encoded;
    while(candidate<tick-127)candidate+=256;
    while(candidate>tick+127)candidate-=256;
    return static_cast<float>(static_cast<double>(candidate)*interval);
}
int main() {
    std::size_t tested=0;
    for(int tick: {0,1,99,100,127,128,255,256,999,10000,300000}) {
        for(int packet=-512;packet<=512;packet+=7) {
            float actual=0;
            assert(p::TryDecodeAnimationTime(packet,tick,0.015f,actual));
            const float expected=original_bounded_reference(packet,tick,0.015f);
            assert(std::memcmp(&actual,&expected,sizeof(float))==0);
            ++tested;
        }
    }
    std::array<unsigned char,1200u> memory{};
    memory.fill(0xA5);
    float expected=0.f;
    assert(p::TryDecodeAnimationTime(250,109,0.015f,expected));
    assert(p::TryWriteAnimationTime(250,109,0.015f,memory.data(),memory.size()));
    float actual=0.f;
    std::memcpy(&actual,memory.data()+0x64u,4);
    assert(actual==expected);
    assert(memory[0x63]==0xA5 && memory[0x68]==0xA5);
    const auto old=memory;
    assert(!p::TryWriteAnimationTime(1,1,0.015f,memory.data(),0x67));
    assert(!p::TryWriteAnimationTime(1,1,0.0f,memory.data(),memory.size()));
    assert(!p::TryWriteAnimationTime(1,1,-1.0f,memory.data(),memory.size()));
    assert(!p::TryWriteAnimationTime(1,1,std::numeric_limits<float>::infinity(),memory.data(),memory.size()));
    assert(!p::TryWriteAnimationTime(1,1,std::numeric_limits<float>::quiet_NaN(),memory.data(),memory.size()));
    assert(!p::TryWriteAnimationTime(1,std::numeric_limits<std::int32_t>::max(),0.015f,memory.data(),memory.size()));
    assert(!p::TryWriteAnimationTime(std::numeric_limits<std::int32_t>::max(),1,0.015f,memory.data(),memory.size()));
    assert(memory==old);
    const std::uint32_t token=0xA4C3D2E1u;
    assert(p::TryWritePredictableID(token,memory.data()+0xA4,4));
    std::uint32_t readback=0;
    std::memcpy(&readback,memory.data()+0xA4,4);
    assert(readback==token && memory[0xA3]==0xA5 && memory[0xA8]==0xA5);
    assert(!p::TryWritePredictableID(token,memory.data(),3));
    assert(!p::TryWritePredictableID(token,nullptr,4));
    assert(p::TryWritePlayerSimulated(token,memory.data()+0x458,1));
    assert(memory[0x458]==0xE1u && memory[0x457]==0xA5 && memory[0x459]==0xA5);
    assert(!p::TryWritePlayerSimulated(token,memory.data(),0));
    assert(!p::TryWritePlayerSimulated(token,nullptr,1));
    assert(!p::CanPublishRetailNestedLeafProxies());
    std::printf("PASS Phase1760 %zu source-window animation checks, "
                "owner+0x64 write, PredictableID 32-bit and "
                "PlayerSimulated low-byte copy; retail engine BLOCKED\n",tested);
}
