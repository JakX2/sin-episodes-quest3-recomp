#include "sin_compat/original_client_world_spatial_handle_phase1738.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
namespace h=sin_compat::original_client_world_spatial_handle_phase1738;
namespace v=h::v;
struct Context {
    unsigned createCount=0u,destroyCount=0u;
    std::uint32_t owner=0u;
    std::uint16_t nextHandle=0u,lastDestroyed=0u;
    bool allowed=true;
};
bool makeHandle(std::uint32_t owner,std::uint16_t* out,void* user) noexcept {
    auto& c=*static_cast<Context*>(user);
    assert(owner==c.owner);
    assert(out!=nullptr && *out==h::kInvalidHandle);
    ++c.createCount;
    if(!c.allowed)return false;
    *out=c.nextHandle;
    return true;
}
bool destroyHandle(std::uint16_t handle,void* user) noexcept {
    auto& c=*static_cast<Context*>(user);
    ++c.destroyCount;
    c.lastDestroyed=handle;
    return c.allowed;
}
int main() {
    constexpr std::uint32_t token=0x10002000u;
    std::array<std::uint8_t,h::kOwnerBytes> owner{};
    v::Store32LE(owner.data()+h::kInterpolatorOffset,h::kInterpolatorNativeVtableVA);
    v::Store32LE(owner.data()+h::kInterpolatorOffset+4u,token);
    auto* field=owner.data()+h::kInterpolatorOffset+h::kInterpolatorSpatialHandleOffset;
    h::Store16LE(field,h::kInvalidHandle);
    Context context{};
    context.owner=token;
    context.nextHandle=0xBEEFu;
    h::HostOwnedLifecycle lifecycle{};
    auto unchanged=owner;
    assert(h::RecordSourceCreateHandle(nullptr,owner.size(),token,lifecycle,
        makeHandle,&context).status==h::Status::RefusedNull);
    assert(h::RecordSourceCreateHandle(owner.data(),owner.size()-1,token,lifecycle,
        makeHandle,&context).status==h::Status::RefusedShort);
    assert(h::RecordSourceCreateHandle(owner.data(),owner.size(),0x24119570u,
        lifecycle,makeHandle,&context).status==h::Status::RefusedUnsafeOwnerToken);
    assert(h::RecordSourceCreateHandle(owner.data(),owner.size(),token+0x1000u,
        lifecycle,makeHandle,&context).status==h::Status::RefusedWrongOwnerToken);
    assert(h::RecordSourceCreateHandle(owner.data(),owner.size(),token,
        lifecycle,nullptr,&context).status==h::Status::RefusedHostCallbackUnavailable);
    context.allowed=false;
    assert(h::RecordSourceCreateHandle(owner.data(),owner.size(),token,
        lifecycle,makeHandle,&context).status==h::Status::RefusedHostCallbackFailed);
    assert(owner==unchanged && lifecycle.phase==h::Phase::NeverRequested);
    assert(context.createCount==1u);
    context.allowed=true;
    auto created=h::RecordSourceCreateHandle(owner.data(),owner.size(),token,
        lifecycle,makeHandle,&context);
    assert(created.status==h::Status::CreatedInertHandle);
    assert(created.observedSourceHandle==0xBEEFu);
    assert(h::Load16LE(field)==0xBEEFu);
    assert(lifecycle.phase==h::Phase::ValidHandleRecorded);
    assert(h::RecordSourceCreateHandle(owner.data(),owner.size(),token,lifecycle,
        makeHandle,&context).status==h::Status::RefusedAlreadyRequested);
    for(std::size_t i=0u;i<owner.size();++i)
        if(i<0x192u || i>=0x194u)assert(owner[i]==unchanged[i]);
    assert(h::RecordSourceDestroyHandle(owner.data(),owner.size(),token,
        lifecycle,nullptr,&context).status==h::Status::RefusedHostCallbackUnavailable);
    context.allowed=false;
    assert(h::RecordSourceDestroyHandle(owner.data(),owner.size(),token,
        lifecycle,destroyHandle,&context).status==h::Status::RefusedHostCallbackFailed);
    assert(h::Load16LE(field)==0xBEEFu);
    context.allowed=true;
    auto destroyed=h::RecordSourceDestroyHandle(owner.data(),owner.size(),token,
        lifecycle,destroyHandle,&context);
    assert(destroyed.status==h::Status::DestroyedInertHandle);
    assert(destroyed.observedSourceHandle==0xBEEFu);
    assert(context.lastDestroyed==0xBEEFu);
    assert(lifecycle.phase==h::Phase::DestroyRecorded);
    assert(h::Load16LE(field)==h::kInvalidHandle);
    assert(h::RecordSourceDestroyHandle(owner.data(),owner.size(),token,
        lifecycle,destroyHandle,&context).status==h::Status::SourceInvalidHandleSkippedDestroy);
    assert(context.destroyCount==2u);
    // Original CreateHandle can return FFFF; store it and make Destroy
    // a source fast-path without calling the host engine witness.
    std::array<std::uint8_t,h::kOwnerBytes> other=unchanged;
    h::HostOwnedLifecycle invalid{};
    context.nextHandle=h::kInvalidHandle;
    const auto invalidResult=h::RecordSourceCreateHandle(other.data(),other.size(),token,
        invalid,makeHandle,&context);
    assert(invalidResult.status==h::Status::RecordedInvalidHandle);
    assert(invalid.phase==h::Phase::InvalidHandleRecorded);
    assert(h::RecordSourceDestroyHandle(other.data(),other.size(),token,
        invalid,destroyHandle,&context).status==h::Status::SourceInvalidHandleSkippedDestroy);
    assert(context.destroyCount==2u);
    // Existing untracked handle cannot silently be freed.
    h::HostOwnedLifecycle fresh{};
    h::Store16LE(other.data()+0x192u,0x1234u);
    assert(h::RecordSourceDestroyHandle(other.data(),other.size(),token,
        fresh,destroyHandle,&context).status==h::Status::RefusedUntrackedHandle);
    assert(h::RecordSourceCreateHandle(other.data(),other.size(),token,
        fresh,makeHandle,&context).status==h::Status::RefusedUntrackedHandle);
    // Modified original interpolation vtable is not allowed.
    v::Store32LE(other.data()+h::kInterpolatorOffset,0u);
    assert(h::RecordSourceCreateHandle(other.data(),other.size(),token,
        fresh,makeHandle,&context).status==h::Status::RefusedWrongSubobjectIdentity);
    assert(!h::CanPublishRetailSpatialPartitionHandle());
    std::puts("PASS Phase1738 original 32B/33B CWorld spatial handle lifecycle: "
              "16-bit handle, source getter, +0x4 create/+0x8 destroy, "
              "FFFF sentinel, denied callbacks, original writes only; no native engine");
}
