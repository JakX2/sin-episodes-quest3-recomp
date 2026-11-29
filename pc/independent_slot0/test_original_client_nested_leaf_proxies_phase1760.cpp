// Standalone MSVC x86 CDECL smoke test, isolated from retail client.dll.
#include "native_original_client_nested_leaf_proxies_phase1760.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
namespace src=sin_compat::original_client_nested_leaf_proxies_phase1760;
namespace n=sin_independent::native_original_client_nested_leaf_proxies_phase1760;
namespace rx=sin_independent::native_original_client_world_recvprops_phase1756;
// Keep argument setup, caller cleanup and both observations in one asm
// block: an optimized C++ call may defer its cleanup past a separate ESP
// observation. This also forces a real indirect ABI call (no inlining).
static __declspec(noinline) bool stack_balanced(void* proxy,
                           const rx::NativeProxyData* data,
                           void* object,void* output) {
    unsigned before=0u,after=0u;
    __asm {
        mov before, esp
        push output
        push object
        push data
        mov eax, proxy
        call eax
        add esp, 12
        mov after, esp
        // Restore even after the intentionally wrong-convention control.
        mov esp, before
    }
    return before==after;
}
static __declspec(noinline) void __stdcall callee_cleanup_control(
    const rx::NativeProxyData* data,void* object,void* output) {
    assert(data && object && output);
    *static_cast<std::uint32_t*>(output)=data->value.integer;
}
int main() {
    std::array<std::uint8_t,1200> owner{};
    owner.fill(0x6B);
    rx::NativeProxyData input{};
    input.value.integer=250u;
    n::SetHostClockForTest(109,0.015f);
    std::uint32_t ignored=0xDDAABBCCu;
    std::uint32_t control=0;
    assert(!stack_balanced(reinterpret_cast<void*>(&callee_cleanup_control),
                          &input,owner.data(),&control));
    assert(control==250u);
    assert(stack_balanced(reinterpret_cast<void*>(&n::SourceAnimationTimeToHost),
                           &input,owner.data(),&ignored));
    float expected=0.f,actual=0.f;
    assert(src::TryDecodeAnimationTime(250,109,0.015f,expected));
    std::memcpy(&actual,owner.data()+src::kAnimOwnerOffset,sizeof(actual));
    assert(actual==expected);
    assert(ignored==0xDDAABBCCu && owner[0x63u]==0x6Bu && owner[0x68u]==0x6Bu);
    input.value.integer=0xFACEBEEFu;
    assert(stack_balanced(reinterpret_cast<void*>(&n::SourcePredictableIDToHost),
                          &input,owner.data(),owner.data()+0xA4u));
    std::uint32_t id=0;
    std::memcpy(&id,owner.data()+0xA4u,4u);
    assert(id==0xFACEBEEFu && owner[0xA3u]==0x6Bu && owner[0xA8u]==0x6Bu);
    assert(stack_balanced(reinterpret_cast<void*>(&n::SourcePlayerSimulatedToHost),
                          &input,owner.data(),owner.data()+0x458u));
    assert(owner[0x458u]==0xEFu && owner[0x457u]==0x6Bu && owner[0x459u]==0x6Bu);
    assert(!src::CanPublishRetailNestedLeafProxies());
    std::puts("PASS Phase1760 MSVC x86 CDECL 3 nested source-compatible "
              "receive leaves; output boundaries and ESP balanced; "
              "all game callbacks/ClientClass still blocked");
}
