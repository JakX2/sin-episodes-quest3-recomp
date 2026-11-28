// Real native x86 Windows ABI test. No retail DLL loading or game engine.
#include "sin_compat/original_client_world_native32_spatial_phase1745.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#if !defined(_MSC_VER) || !defined(_M_IX86)
#error Phase1745 native CWorld spatial ABI requires MSVC x86
#endif
namespace sp=sin_compat::original_client_world_native32_spatial_phase1745;
namespace w=sp::world;
static std::uintptr_t NativeStack() noexcept {
    std::uintptr_t esp_copy=0u;
    __asm mov esp_copy,esp
    return esp_copy;
}
int main() {
    w::NativeVtableAnchor world{};
    sp::FixturePartition partition(world.Raw());
    assert(world.SourceShapeVerified());
    // Uninitialized and malformed pointer layouts do not invoke host.
    assert(sp::Bridge::Create(world,partition).status==
           sp::Status::RefusedSubobjectNotBound);
    assert(sp::Bridge::Destroy(world,partition).status==
           sp::Status::RefusedSubobjectNotBound);
    assert(partition.Created()==0u && partition.Destroyed()==0u);
    assert(sp::Bridge::Bind(world).status==sp::Status::BoundInertSubobject);
    assert(sp::Bridge::Bound(world));
    assert(sp::Bridge::Handle(world)==sp::kInvalid);
    void* storedOwner=nullptr;
    std::memcpy(&storedOwner,world.Raw()+sp::kInterpOwnerField,sizeof(storedOwner));
    assert(storedOwner==world.Raw());
    const auto before=NativeStack();
    auto created=sp::Bridge::Create(world,partition);
    assert(NativeStack()==before);
    assert(created.status==sp::Status::CreatedSourceHandle);
    assert(created.sourceHandle==0x0137u);
    assert(sp::Bridge::Handle(world)==0x0137u);
    assert(partition.Created()==1u);
    assert(sp::Bridge::Create(world,partition).status==
           sp::Status::RefusedAlreadyHasValidHandle);
    assert(partition.Created()==1u);
    const auto beforeDestroy=NativeStack();
    const auto destroyed=sp::Bridge::Destroy(world,partition);
    assert(NativeStack()==beforeDestroy);
    assert(destroyed.status==sp::Status::DestroyedSourceHandle);
    assert(destroyed.sourceHandle==0x137u && partition.LastDestroyed()==0x137u);
    assert(sp::Bridge::Handle(world)==sp::kInvalid);
    assert(partition.Destroyed()==1u);
    assert(sp::Bridge::Destroy(world,partition).status==
           sp::Status::SkippedSourceInvalidHandle);
    assert(partition.Destroyed()==1u);
    // Original source create faithfully preserves a returned FFFF and
    // destroy must never invoke engine service for that sentinel.
    partition.SetNext(sp::kInvalid);
    const auto unavailable=sp::Bridge::Create(world,partition);
    assert(unavailable.status==sp::Status::CreatedInvalidSourceHandle);
    assert(unavailable.sourceHandle==sp::kInvalid);
    assert(partition.Created()==2u);
    assert(sp::Bridge::Destroy(world,partition).status==
           sp::Status::SkippedSourceInvalidHandle);
    assert(partition.Destroyed()==1u);
    // Source owner pointer at interpolator+4 must not be changed before
    // executing any native thiscall callbacks.
    void* wrong=world.Raw()+8u;
    std::memcpy(world.Raw()+sp::kInterpOwnerField,&wrong,sizeof(wrong));
    assert(!sp::Bridge::Bound(world));
    assert(sp::Bridge::Create(world,partition).status==
           sp::Status::RefusedSubobjectNotBound);
    std::memcpy(world.Raw()+sp::kInterpOwnerField,&storedOwner,sizeof(storedOwner));
    assert(sp::Bridge::Bound(world));
    // One-byte source leaf is still physically callable after binding
    // the interpolator, at primary vtable byte +0x44.
    using ThisCall=void*(__thiscall*)(void*) noexcept;
    ThisCall leaf=nullptr;
    const auto leafThunk=world.primary[w::kSourceVirtual44Index];
    std::memcpy(&leaf,&leafThunk,sizeof(leaf));
    assert(leaf(world.Raw())==world.Raw()+0x10u);
    assert(world.Raw()[0x24u]==1u);
    // Publishing retail engine interface remains strictly prohibited.
    assert(!sp::CanPublishRetailSpatialPartition001());
    world.Revoke();
    assert(!sp::Bridge::Bound(world));
    assert(sp::Bridge::Create(world,partition).status==
           sp::Status::RefusedOwnerInactive);
    std::puts("PASS Phase1745 native MSVC x86 original spatial ABI: "
              "interpolator this+4 getter, real partition virtual+4/+8 "
              "thiscalls with stack balance, 16-bit handle+0x192 and "
              "FFFF source skip; no retail game interface published");
}
