// Actual x86-native MSVC __thiscall code/address and ESP witness.
// This does not load or reimplement the real Source engine client.dll.
#include "sin_compat/original_client_world_native32_abi_phase1744.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#if !defined(_MSC_VER) || !defined(_M_IX86)
#error Phase1744 requires native MSVC x86
#endif
namespace n=sin_compat::original_client_world_native32_abi_phase1744;
using ThisCall=void*(__thiscall*)(void*);
static std::uintptr_t NativeStack() noexcept {
    std::uintptr_t esp_copy=0;
    __asm mov esp_copy,esp
    return esp_copy;
}
int main() {
    n::NativeVtableAnchor owner{};
    assert(owner.SourceShapeVerified());
    assert(reinterpret_cast<std::uint8_t*>(&owner.secondary)==owner.Raw()+4u);
    assert(reinterpret_cast<std::uint8_t*>(&owner.tertiary)==owner.Raw()+8u);
    assert(reinterpret_cast<std::uint8_t*>(&owner.quaternary)==owner.Raw()+12u);
    assert(owner.primary[n::kSourceVirtual44Index]!=nullptr);
    assert(owner.primary[n::kSourceNetworkWrapperIndex]!=nullptr);
    assert(owner.primary[n::kSourceVirtual44Index]!=
           owner.primary[n::kSourceNetworkWrapperIndex]);
    assert(owner.secondary[0]!=nullptr);
    const auto before=NativeStack();
    ThisCall secondary=nullptr;
    const auto secondary_thunk=owner.secondary[0u];
    std::memcpy(&secondary,&secondary_thunk,sizeof(secondary));
    void* const adjustedThis=owner.Raw()+4u;
    void* const returned=secondary(adjustedThis);
    const auto after=NativeStack();
    assert(after==before && returned==owner.Raw());
    auto* const member=owner.Raw()+0x28u;
    const std::uint32_t sentinel=0xCAFEBABEu;
    std::memcpy(member,&sentinel,4u);
    ThisCall leaf=nullptr;
    const auto leaf_thunk=owner.primary[n::kSourceVirtual44Index];
    std::memcpy(&leaf,&leaf_thunk,sizeof(leaf));
    const auto beforeLeaf=NativeStack();
    void* const basePointer=leaf(owner.Raw());
    const auto afterLeaf=NativeStack();
    assert(beforeLeaf==afterLeaf);
    assert(basePointer==owner.Raw()+0x10u);
    assert(owner.Raw()[0x24u]==1u);
    std::uint32_t value=0xFFFFFFFFu;
    std::memcpy(&value,member,4u);
    assert(value==0u);
    const std::uint32_t laterSentinel=0x01234567u;
    std::memcpy(member,&laterSentinel,4u);
    const auto beforeSecond=NativeStack();
    assert(leaf(owner.Raw())==owner.Raw()+0x10u);
    assert(NativeStack()==beforeSecond);
    std::memcpy(&value,member,4u);
    assert(value==laterSentinel); // second call never clears +0x28
    assert(owner.SourceShapeVerified());
    assert(!n::CanPublishRetailCWorld());
    owner.Revoke();
    assert(!owner.SourceShapeVerified());
    std::puts("PASS Phase1744 native MSVC x86 CWorld ABI fixture: "
              "1200-byte source-visible owner, 4 vfptr adjustments, "
              "source secondary this-minus-4, +0x44 one-shot leaf, "
              "real __thiscall ESP balance, unknown slots FATAL");
}
