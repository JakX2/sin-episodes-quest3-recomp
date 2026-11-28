#pragma once
// Phase1745: genuine MSVC x86 ABI ONLY, not a game-ready SpatialPartition001.
// Source 32B create 0x24119570: interpolator vptr[0] retrieves owner
// from this+4; spatial interface virtual+4 registers owner and returns
// a 16-bit handle saved at interpolator+0x26 (world+0x192).
// Source 33B destroy 0x24119590: FFFF means no call; otherwise call
// spatial interface virtual+8 with a stack argument, then store FFFF.
// This host fixture additionally refuses repeated live registrations
// to avoid leaking host state; the retail source does NOT preflight.
// This ABI fixture is NOT distributed in production client.dll.
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "sin_compat/original_client_world_native32_abi_phase1744.hpp"
#if !defined(_MSC_VER) || !defined(_M_IX86)
#error Phase1745 source spatial ABI bridge requires MSVC x86
#endif
namespace sin_compat::original_client_world_native32_spatial_phase1745 {
namespace world=sin_compat::original_client_world_native32_abi_phase1744;
inline constexpr std::size_t kInterpOffset=0x16Cu;
inline constexpr std::size_t kInterpOwnerField=0x170u;
inline constexpr std::size_t kSpatialHandleField=0x192u;
inline constexpr std::uint16_t kInvalid=0xFFFFu;
inline constexpr std::uint32_t kSourceGetterVA=0x241194F0u;
inline constexpr std::uint32_t kSourceCreateVA=0x24119570u;
inline constexpr std::uint32_t kSourceDestroyVA=0x24119590u;
inline constexpr std::uint32_t kSourceSpatialGlobalVA=0x2433F6B8u;
using GetterThunk=void*(__fastcall*)(void*,void*) noexcept;
using GetterCall=void*(__thiscall*)(void*) noexcept;
using CreateCall=std::uint16_t(__thiscall*)(void*,void*) noexcept;
using DestroyCall=void(__thiscall*)(void*,std::uint16_t) noexcept;

class FixturePartition final {
public:
    explicit FixturePartition(void* owner) noexcept: expected_(owner) {}
    [[noreturn]] virtual void __thiscall Reserved0() noexcept {std::abort();}
    virtual std::uint16_t __thiscall Register(void* owner) noexcept {
        if(owner!=expected_)std::abort();
        ++created_;
        return next_;
    }
    virtual void __thiscall Unregister(std::uint16_t handle) noexcept {
        if(handle==kInvalid||handle!=lastRegistered_)std::abort();
        ++destroyed_;
        lastDestroyed_=handle;
    }
    void SetNext(std::uint16_t h) noexcept {
        next_=h;lastRegistered_=h;
    }
    // Host fixture receives its trusted owner only after client.dll's
    // real VClient011.Init and CreateInterface requests have completed.
    // This remains non-virtual and never belongs to retail engine ABI.
    void SetExpectedOwner(void* trustedOwner) noexcept {
        expected_=trustedOwner;
    }
    unsigned Created() const noexcept {return created_;}
    unsigned Destroyed() const noexcept {return destroyed_;}
    std::uint16_t LastDestroyed() const noexcept {return lastDestroyed_;}
private:
    void* expected_;
    std::uint16_t next_=0x137u;
    std::uint16_t lastRegistered_=0x137u;
    std::uint16_t lastDestroyed_=0u;
    unsigned created_=0u;
    unsigned destroyed_=0u;
};
enum class Status:std::uint8_t {
    BoundInertSubobject,CreatedSourceHandle,CreatedInvalidSourceHandle,
    DestroyedSourceHandle,SkippedSourceInvalidHandle,
    RefusedOwnerInactive,RefusedSubobjectNotBound,
    RefusedAlreadyHasValidHandle
};
struct Result final {Status status;std::uint16_t sourceHandle;};
class Bridge final {
public:
    static Result Bind(world::NativeVtableAnchor& owner) noexcept {
        if(!owner.SourceShapeVerified())
            return {Status::RefusedOwnerInactive,kInvalid};
        auto* const sub=owner.Raw()+kInterpOffset;
        GetterThunk* vt=Getters().data();
        void* sourceOwner=owner.Raw();
        std::memcpy(sub,&vt,sizeof(vt));
        std::memcpy(sub+4u,&sourceOwner,sizeof(sourceOwner));
        const auto invalid=kInvalid;
        std::memcpy(owner.Raw()+kSpatialHandleField,&invalid,sizeof(invalid));
        return {Status::BoundInertSubobject,kInvalid};
    }
    static bool Bound(const world::NativeVtableAnchor& owner) noexcept {
        if(!owner.SourceShapeVerified())return false;
        const auto* const sub=owner.Raw()+kInterpOffset;
        GetterThunk* actual=nullptr;
        void* actualOwner=nullptr;
        std::memcpy(&actual,sub,sizeof(actual));
        std::memcpy(&actualOwner,sub+4u,sizeof(actualOwner));
        return actual==Getters().data() && actualOwner==owner.Raw();
    }
    static std::uint16_t Handle(const world::NativeVtableAnchor& owner) noexcept {
        std::uint16_t out=kInvalid;
        std::memcpy(&out,owner.Raw()+kSpatialHandleField,sizeof(out));
        return out;
    }
    static Result Create(world::NativeVtableAnchor& owner,
                         FixturePartition& partition) noexcept {
        if(!owner.SourceShapeVerified())return {Status::RefusedOwnerInactive,kInvalid};
        if(!Bound(owner))return {Status::RefusedSubobjectNotBound,kInvalid};
        if(Handle(owner)!=kInvalid)
            return {Status::RefusedAlreadyHasValidHandle,Handle(owner)};
        auto* const sub=owner.Raw()+kInterpOffset;
        GetterThunk* getterTable=nullptr;
        std::memcpy(&getterTable,sub,sizeof(getterTable));
        GetterCall getOwner=nullptr;
        const auto sourceGetter=getterTable[0u];
        std::memcpy(&getOwner,&sourceGetter,sizeof(getOwner));
        void* const sourceOwner=getOwner(sub);
        if(sourceOwner!=owner.Raw())std::abort();
        // MSVC x86 __thiscall: ECX=spatial receiver, owner is a stack arg.
        void** table=nullptr;
        std::memcpy(&table,&partition,sizeof(table));
        CreateCall registerEntity=nullptr;
        void* const target=table[1u];
        std::memcpy(&registerEntity,&target,sizeof(registerEntity));
        const std::uint16_t observed=registerEntity(&partition,sourceOwner);
        std::memcpy(owner.Raw()+kSpatialHandleField,&observed,sizeof(observed));
        return {observed==kInvalid ? Status::CreatedInvalidSourceHandle:
                Status::CreatedSourceHandle,observed};
    }
    static Result Destroy(world::NativeVtableAnchor& owner,
                          FixturePartition& partition) noexcept {
        if(!owner.SourceShapeVerified())return {Status::RefusedOwnerInactive,kInvalid};
        if(!Bound(owner))return {Status::RefusedSubobjectNotBound,kInvalid};
        const auto current=Handle(owner);
        if(current==kInvalid)return {Status::SkippedSourceInvalidHandle,kInvalid};
        void** table=nullptr;
        std::memcpy(&table,&partition,sizeof(table));
        DestroyCall unregisterEntity=nullptr;
        void* const target=table[2u];
        std::memcpy(&unregisterEntity,&target,sizeof(unregisterEntity));
        unregisterEntity(&partition,current);
        const auto invalid=kInvalid;
        std::memcpy(owner.Raw()+kSpatialHandleField,&invalid,sizeof(invalid));
        return {Status::DestroyedSourceHandle,current};
    }
private:
    [[noreturn]] static void* __fastcall Fatal(void*,void*) noexcept {
        std::abort();
    }
    static void* __fastcall OriginalGetter(void* adjustedThis,void*) noexcept {
        if(!adjustedThis)std::abort();
        void* owner=nullptr;
        std::memcpy(&owner,static_cast<std::uint8_t*>(adjustedThis)+4u,
                    sizeof(owner));
        return owner;
    }
    static std::array<GetterThunk,32u>& Getters() noexcept {
        static std::array<GetterThunk,32u> slots=[] {
            std::array<GetterThunk,32u> a{};
            a.fill(&Fatal);a[0u]=&OriginalGetter;return a;
        }();
        return slots;
    }
};
static_assert(sizeof(void*)==4u);
static_assert(kInterpOffset+0x26u==kSpatialHandleField);
inline constexpr bool CanPublishRetailSpatialPartition001() noexcept {return false;}
static_assert(!CanPublishRetailSpatialPartition001());
}
