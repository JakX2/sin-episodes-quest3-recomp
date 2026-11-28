#pragma once
// Phase1744: native MSVC x86 ABI fixture ONLY, never a retail CWorld.
// Real 32-bit pointers, original four vfptr offsets +0/+4/+8/+12,
// source primary virtual+0x44 -> 21B 0x24054E80, and secondary
// virtual+0 -> 4B 0x24054EC0 returning adjusted_this-4.
// All other vtable slots are NONRETURNING fatal guards with UNKNOWN
// calling conventions. No gameplay, engine interface, ClientClass or
// native network-init callbacks are exposed. This is an ABI witness.
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#if !defined(_MSC_VER) || !defined(_M_IX86)
#error Phase1744 native original-world ABI fixture requires MSVC x86
#endif
namespace sin_compat::original_client_world_native32_abi_phase1744 {
inline constexpr std::size_t kWorldBytes=1200u;
inline constexpr std::size_t kNativeVptrOffsets[4]={0u,4u,8u,12u};
inline constexpr std::uint32_t kSourcePrimaryVtableVA=0x2429632Cu;
inline constexpr std::uint32_t kSourceSecondaryVtableVA=0x242962C4u;
inline constexpr std::uint32_t kSourceTertiaryVtableVA=0x2429628Cu;
inline constexpr std::uint32_t kSourceQuaternaryVtableVA=0x24296274u;
inline constexpr std::uint32_t kSourceVirtual44VA=0x24054E80u;
inline constexpr std::uint32_t kSourceSetRefEHandleVA=0x240C46B0u;
inline constexpr std::uint32_t kSourceGetRefEHandleVA=0x240C46C0u;
inline constexpr std::size_t kSourceSetRefVtableIndex=1u;
inline constexpr std::size_t kSourceGetRefVtableIndex=2u;
inline constexpr std::size_t kSourceRefEHandleField=0xB4u;
// Full source method bodies 0x24054EE0..0x24054F3A. These six no-arg
// native MSVC x86 virtuals are used by original client entity-list
// registration to resolve IClientNetworkable and IClientRenderable.
inline constexpr std::uint32_t kSourceGetInterpVA=0x24054EE0u; // +0x0C
inline constexpr std::uint32_t kSourceGetNetworkableVA=0x24054EF0u; // +0x10
inline constexpr std::uint32_t kSourceGetSecondaryVA=0x24054F00u; // +0x14
inline constexpr std::uint32_t kSourceGetUnknownVA=0x24054F10u; // +0x18
inline constexpr std::uint32_t kSourceGetRenderableVA=0x24054F20u; // +0x1C
inline constexpr std::uint32_t kSourceGetFourthVA=0x24054F30u; // +0x20
inline constexpr std::size_t kSourceGetterFirstIndex=3u;
inline constexpr std::size_t kSourceGetterLastIndex=8u;
inline constexpr std::uint32_t kSourceWorldZeroRenderableFlagsVA=0x240C5AF0u;
inline constexpr std::uint32_t kSourceSecondaryNoPVSVA=0x240C49C0u;
inline constexpr std::uint32_t kSourceSecondaryNoNotifierVA=0x240C4890u;
inline constexpr std::size_t kSourceRenderableFlagsIndex=0xC4u/4u;
inline constexpr std::size_t kSourceSecondaryNoPVSIndex=0x14u/4u;
inline constexpr std::size_t kSourceSecondaryNoNotifierIndex=0x48u/4u;
inline constexpr std::uint32_t kSourceThisMinus4VA=0x24054EC0u;
inline constexpr std::uint32_t kSourceNetworkWrapperVA=0x240FCB10u;
inline constexpr std::size_t kSourceVirtual44Index=0x44u/4u;
inline constexpr std::size_t kSourceNetworkWrapperIndex=0x94u/4u;
inline constexpr std::uint32_t kSourceClientClassCreatorVA=0x240FC920u;
inline constexpr std::uint32_t kSourceGetClientClassVA=0x240FC970u;
inline constexpr std::size_t kSourceGetClientClassVirtualIndex=2u;
inline constexpr std::uint32_t kSourceTertiaryClientClassVtableVA=0x2429628Cu;
inline constexpr std::uint32_t kSourceNetworkWrapperLength=44u;
inline constexpr std::uint32_t kSourceClientClassCreatorLength=40u;
inline constexpr std::size_t kBoundedPrimaryEntries=64u;
inline constexpr std::size_t kBoundedSecondaryEntries=32u;
using SourceThunk=void*(__fastcall*)(void*,void*) noexcept;
using RefuseCallback=void (*)(const char*) noexcept;
struct NativeVtableAnchor final {
    // These are genuine 32-bit PE32 function POINTERS in the host module,
    // NOT the original source VAs. No C++ vptr is implicitly generated.
    SourceThunk* primary;
    SourceThunk* secondary;
    SourceThunk* tertiary;
    SourceThunk* quaternary;
    std::array<std::uint8_t,kWorldBytes-16u> fields{};
    // Host-only metadata AFTER all 1200 source-visible bytes.
    RefuseCallback refuse=nullptr;
    bool active=false;
    NativeVtableAnchor() noexcept { Bind(); }
    void Bind() noexcept {
        std::memset(fields.data(),0,fields.size());
#if defined(SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748)
        // Original 573B CWorld ctor at 0x240CCE8B sets EDI=-1
        // then MOV [ESI+0xB4],EDI at 0x240CCE8E. The fixture must
        // begin with this native invalid handle, NOT allocator zero.
        const std::uint32_t originalInvalidHandle=0xFFFFFFFFu;
        std::memcpy(reinterpret_cast<std::uint8_t*>(this)+
                    kSourceRefEHandleField,&originalInvalidHandle,
                    sizeof(originalInvalidHandle));
#endif
        primary=Primary().data();
        secondary=Secondary().data();
#if defined(SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754)
        tertiary=ClientNetworkable().data();
#else
        tertiary=Unsupported().data();
#endif
        quaternary=Unsupported().data();
        active=true;
    }
    void Revoke() noexcept {active=false;}
#if defined(SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753)
    using TestHostNetworkGate=bool(*)(void*,std::uint32_t,std::uint32_t) noexcept;
    // One test-owned CWorld singleton per isolated DLL process.
    // These callbacks are NEVER exposed in ordinary client.dll.
    static void SetTestHostNetworkGate(TestHostNetworkGate gate) noexcept {
        testHostNetworkGate_=gate;
    }
#endif
#if defined(SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754)
    static void SetTestClassDescriptor(const void* ptr) noexcept {
        // Only a test-internal source-layout descriptor is allowed here.
        // No original .data pointer and no retail RecvTable is used.
        testClassDescriptor_=ptr;
    }
#endif
    std::uint8_t* Raw() noexcept {
        return reinterpret_cast<std::uint8_t*>(this);
    }
    const std::uint8_t* Raw() const noexcept {
        return reinterpret_cast<const std::uint8_t*>(this);
    }
    bool SourceShapeVerified() const noexcept {
        return active && primary==Primary().data() &&
               secondary==Secondary().data() &&
#if defined(SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754)
               tertiary==ClientNetworkable().data() &&
#else
               tertiary==Unsupported().data() &&
#endif
               quaternary==Unsupported().data();
    }
private:
    [[noreturn]] static void* __fastcall FatalUnimplemented(void*,void*) noexcept {
        // If a real engine ever enters an unknown method, terminate
        // immediately rather than guessing stack cleanup/return values.
        std::abort();
    }
#if defined(SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748)
    // Original PE32 client.dll at 0x240C46B0 is EXACTLY 15 bytes:
    // MOV EAX,[ESP+4]; MOV EDX,[EAX]; MOV [ECX+0xB4],EDX; RET4.
    // __fastcall(ECX=this,EDX=unused,stack=pointer) is binary-compatible
    // with an original MSVC x86 __thiscall single-pointer argument.
    static void __fastcall OriginalSetRefEHandle(
        void* object,void*,const std::uint32_t* handle) noexcept {
        auto* const owner=static_cast<NativeVtableAnchor*>(object);
        if(!owner || !owner->SourceShapeVerified() || !handle)std::abort();
        std::uint32_t sourceBits=0u;
        std::memcpy(&sourceBits,handle,sizeof(sourceBits));
        std::memcpy(owner->Raw()+kSourceRefEHandleField,
                    &sourceBits,sizeof(sourceBits));
    }
    // Complete original 7-byte getter 0x240C46C0:
    // LEA EAX,[ECX+0xB4]; RET, no stack arguments.
    static void* __fastcall OriginalGetRefEHandle(
        void* object,void*) noexcept {
        auto* const owner=static_cast<NativeVtableAnchor*>(object);
        if(!owner || !owner->SourceShapeVerified())std::abort();
        return owner->Raw()+kSourceRefEHandleField;
    }
#endif
#if defined(SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749)
    // All six source methods have zero stack args and RET0.
    // 0x24054EE0: LEA EAX,[ECX+0x16C], 7 bytes.
    // 0x24054EF0: test ECX and return ECX+8 or null, 11 bytes.
    // 0x24054F00: test ECX and return ECX+4 or null, 11 bytes.
    // 0x24054F10: MOV EAX,ECX, 3 bytes.
    // 0x24054F20: MOV EAX,ECX, 3 bytes.
    // 0x24054F30: test ECX and return ECX+0xC or null, 11 bytes.
    // Because the fixture owns only one trusted world, null/detached
    // calls abort rather than returning an unbound engine pointer.
    template<std::size_t Offset>
    static void* __fastcall SourceGetSubobject(
        void* object,void*) noexcept {
        auto* const owner=static_cast<NativeVtableAnchor*>(object);
        if(!owner || !owner->SourceShapeVerified())std::abort();
        return owner->Raw()+Offset;
    }
#endif
#if defined(SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750)
    static void* __fastcall SourceReturnZero(void* object,void*) noexcept {
        // Original full 3B source leaves XOR EAX,EAX;RET or
        // XOR AL,AL;RET. Test fixture limits calls to its own world.
        // OnAdd/OnRemove flags/pvs tests observe zero.
        if(!object)std::abort();
        return nullptr;
    }
#endif
#if defined(SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753)
    // 0x240FCB10: original 44B CWorld network wrapper, called through
    // primary source virtual byte+0x94 with two stack DWORD arguments.
    // It first clears owner+0x480, invokes two global-zero source leaves,
    // then calls original 75B 0x240C8FE0 initializer.
    //
    // This guarded fixture reproduces its initial write and *ABI*, but
    // deliberately substitutes a caller-controlled HOST status gate for
    // the still-UNPORTED retail 75B engine initializer. Returning TRUE
    // here only acknowledges a synthetic callback, NEVER a game entity.
    // Signature: ECX=world, EDX=unused, stack first/second, callee RET8.
    static std::uint32_t __fastcall GuardedWorldNetworkWrapper(
        void* object,void*,std::uint32_t first,std::uint32_t second) noexcept {
        auto* const owner=static_cast<NativeVtableAnchor*>(object);
        if(!owner || !owner->SourceShapeVerified())std::abort();
        const std::uint32_t zero=0u;
        std::memcpy(owner->Raw()+0x480u,&zero,sizeof(zero));
        return testHostNetworkGate_ &&
               testHostNetworkGate_(owner,first,second)?1u:0u;
    }
    inline static TestHostNetworkGate testHostNetworkGate_=nullptr;
#endif
#if defined(SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754)
    // Original tertiary CWorld networkable+8 vtable slot+8 resolves
    // to the full 6B 0x240FC970: MOV EAX,0x242FA3BC; RET.
    // Instead of returning an invalid old-module VA, this native
    // fixture returns a verified local six-DWORD ClientClass record
    // with an explicitly NULL (unimplemented) RecvTable.
    static void* __fastcall GuardedGetClientClass(
        void* adjustedThis,void*) noexcept {
        if(!adjustedThis)return nullptr;
        auto* const owner=reinterpret_cast<NativeVtableAnchor*>(
            static_cast<std::uint8_t*>(adjustedThis)-8u);
        if(!owner->SourceShapeVerified())std::abort();
        return const_cast<void*>(testClassDescriptor_);
    }
    inline static const void* testClassDescriptor_=nullptr;
#endif
    static void* __fastcall OriginalLeaf44(void* object,void*) noexcept {
        auto* const owner=static_cast<NativeVtableAnchor*>(object);
        if(!owner || !owner->SourceShapeVerified())std::abort();
        auto* const bytes=owner->Raw();
        if(bytes[0x24u]==0u) {
            bytes[0x24u]=1u;
            const std::uint32_t zero=0u;
            std::memcpy(bytes+0x28u,&zero,sizeof(zero));
        }
        return bytes+0x10u;
    }
    static void* __fastcall OriginalSecondaryThisMinus4(void* adjustedThis,void*) noexcept {
        if(!adjustedThis)std::abort();
        auto* const owner=reinterpret_cast<NativeVtableAnchor*>(
            static_cast<std::uint8_t*>(adjustedThis)-4u);
        if(!owner->SourceShapeVerified())std::abort();
        return owner;
    }
    static std::array<SourceThunk,kBoundedPrimaryEntries>& Primary() noexcept {
        static std::array<SourceThunk,kBoundedPrimaryEntries> table=[] {
            std::array<SourceThunk,kBoundedPrimaryEntries> out{};
            out.fill(&FatalUnimplemented);
#if defined(SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748)
            // The original SetRefEHandle has ONE pushed argument and
            // RET4, unlike a no-arg generic SourceThunk. Store only
            // the 32-bit function-pointer bits, NEVER call it through
            // the generic table type; callers dispatch __thiscall RET4.
            using SetRefThunk=void (__fastcall*)(
                void*,void*,const std::uint32_t*) noexcept;
            static_assert(sizeof(SetRefThunk)==sizeof(SourceThunk));
            SetRefThunk setter=&OriginalSetRefEHandle;
            std::memcpy(&out[kSourceSetRefVtableIndex],
                        &setter,sizeof(setter));
            out[kSourceGetRefVtableIndex]=&OriginalGetRefEHandle;
#endif
#if defined(SIN_SOURCE_WORLD_ENTITY_GETTERS_PHASE1749)
            // Six complete original source MSVC x86 RET0 getter ABIs.
            // These may RETURN interior native pointers, but MUST NOT
            // dispatch unknown renderable/networkable methods on them.
            out[3u]=&SourceGetSubobject<0x16Cu>;
            out[4u]=&SourceGetSubobject<8u>;
            out[5u]=&SourceGetSubobject<4u>;
            out[6u]=&SourceGetSubobject<0u>;
            out[7u]=&SourceGetSubobject<0u>;
            out[8u]=&SourceGetSubobject<12u>;
#endif
#if defined(SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750)
            out[kSourceRenderableFlagsIndex]=&SourceReturnZero;
#endif
            out[kSourceVirtual44Index]=&OriginalLeaf44;
#if defined(SIN_SOURCE_CLIENT_CLASS_CREATOR_PHASE1753)
            // Install the exact original *call-site ABI* for virtual
            // +0x94 with two stack DWORD arguments. The real source
            // engine-calling initializer stays blocked behind an
            // explicit host-only gate. Do not call via SourceThunk.
            using NetworkThunk=std::uint32_t(__fastcall*)(
                void*,void*,std::uint32_t,std::uint32_t) noexcept;
            static_assert(sizeof(NetworkThunk)==sizeof(SourceThunk));
            NetworkThunk network=&GuardedWorldNetworkWrapper;
            std::memcpy(&out[kSourceNetworkWrapperIndex],
                        &network,sizeof(network));
#else
            // Source virtual+0x94 invokes the real engine initializer.
            // Production and older fixture variants keep it FATAL.
#endif
            return out;
        }();
        return table;
    }
    static std::array<SourceThunk,kBoundedSecondaryEntries>& Secondary() noexcept {
        static std::array<SourceThunk,kBoundedSecondaryEntries> table=[] {
            std::array<SourceThunk,kBoundedSecondaryEntries> out{};
            out.fill(&FatalUnimplemented);
            out[0u]=&OriginalSecondaryThisMinus4;
#if defined(SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750)
            out[kSourceSecondaryNoPVSIndex]=&SourceReturnZero;
            out[kSourceSecondaryNoNotifierIndex]=&SourceReturnZero;
#endif
            return out;
        }();
        return table;
    }
#if defined(SIN_SOURCE_CLIENT_CLASS_DESCRIPTOR_PHASE1754)
    static std::array<SourceThunk,kBoundedSecondaryEntries>& ClientNetworkable() noexcept {
        static std::array<SourceThunk,kBoundedSecondaryEntries> table=[] {
            std::array<SourceThunk,kBoundedSecondaryEntries> out{};
            out.fill(&FatalUnimplemented);
            out[kSourceGetClientClassVirtualIndex]=&GuardedGetClientClass;
            return out;
        }();
        return table;
    }
#endif
    static std::array<SourceThunk,kBoundedSecondaryEntries>& Unsupported() noexcept {
        static std::array<SourceThunk,kBoundedSecondaryEntries> table=[] {
            std::array<SourceThunk,kBoundedSecondaryEntries> out{};
            out.fill(&FatalUnimplemented);
            return out;
        }();
        return table;
    }
};
static_assert(sizeof(void*)==4u);
static_assert(offsetof(NativeVtableAnchor,primary)==0u);
static_assert(offsetof(NativeVtableAnchor,secondary)==4u);
static_assert(offsetof(NativeVtableAnchor,tertiary)==8u);
static_assert(offsetof(NativeVtableAnchor,quaternary)==12u);
static_assert(offsetof(NativeVtableAnchor,fields)==16u);
static_assert(offsetof(NativeVtableAnchor,refuse)==kWorldBytes);
static_assert(kSourceGetterFirstIndex==3u && kSourceGetterLastIndex==8u);
static_assert(kSourceVirtual44Index==17u);
static_assert(kSourceNetworkWrapperIndex==37u);
inline constexpr bool CanPublishRetailCWorld() noexcept {return false;}
static_assert(!CanPublishRetailCWorld());
}
