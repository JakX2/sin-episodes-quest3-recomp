// Phase1689: original-guided, production PE32 client.dll entity-list
// EMPTY-state factory, exposing precisely the original interface's
// nine native secondary slots and separate three native parent slots.
//
// This is not a fabricated live entity registry. The original source
// registers entities through CClientEntityList PRIMARY virtual slot0
// (RET8) and unregisters through parent slot1 (RET8), each delegating
// to still-incomplete entity/handle helpers. Both are FATAL guards
// here. No entity is ever inserted; all original-shaped slots are
// empty and all reads observe that truthful empty state.
//
// Original owner: client.dll VA 0x2433FDC8. Factory thunk
// 0x241056B0 returns parent+0x10014 = 0x2434FDDC.
// Parent 3-method vtable 0x242973B8; embedded 9-method
// VClientEntityList003 vtable 0x24297390, whole-method original
// evidence Phases229–231, and RTTI offset Phase1656.
// Parent+4 has 4096 16-byte raw slots; secondary+0x14 has
// 4096 8-byte mirror slots. Signed live count guard is 2048,
// mirror storage still spans all 4096 slots (Phase1657).
//
// Source-authenticated complete 9-slot ABI:
// 0 GetClientNetworkable(int) RET4
// 1 GetClientNetworkableFromHandle(uint32) RET4
// 2 GetClientUnknownFromHandle(uint32) RET4
// 3 GetClientEntity(int) RET4
// 4 GetClientEntityFromHandle(uint32) RET4
// 5 NumberOfEntities(bool) RET4
// 6 GetHighestEntityIndex() RET0
// 7 SetMaxEntities(int) RET4
// 8 GetMaxEntities() RET0
//
// All unimplemented entity OWNERSHIP requests (parent slots0/1,
// unexpected nonempty records), bad engine index limits, and any
// post-revocation calls terminate through the production refusal
// callback. The factory is never enabled in an ordinary run.
//
// No original commercial DLL code, binary data, or asset is copied.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#if defined(SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE)
// Fixture-only host registry. The normal client.dll build NEVER includes
// or publishes this path, and the original source callback graph remains
// unsupported for arbitrary retail entities.
#include "sin_compat/original_client_entity_registry_phase1740.hpp"
#include "sin_compat/original_client_world_native32_abi_phase1744.hpp"
#if defined(SIN_SOURCE_RENDER_LIST_PHASE1751)
#include "sin_compat/original_client_renderable_list_phase1751.hpp"
#if defined(SIN_SOURCE_RENDER_GROWTH_PHASE1752)
#include "sin_compat/original_client_renderable_growth_phase1752.hpp"
#endif
#endif
#endif

#if !defined(_MSC_VER) || !defined(_M_IX86)
#error Phase1689 source PE32 native entitylist ABI requires MSVC x86
#endif

namespace sin_independent::native_original_client_entitylist_factory {
constexpr char kInterfaceName[]="VClientEntityList003";
constexpr unsigned kSecondaryVirtualCount=9u;
constexpr unsigned kParentVirtualCount=3u;
constexpr unsigned kRawCount=4096u;
constexpr unsigned kMirrorCount=4096u;
constexpr unsigned kNetworkedLiveLimit=2048u;
constexpr unsigned kOriginalSecondaryOffset=0x10014u;
constexpr unsigned kOriginalRawOffset=4u;
constexpr unsigned kOriginalRawStride=16u;
constexpr unsigned kOriginalMirrorOffsetFromSecondary=0x14u;
constexpr unsigned kOriginalMirrorStride=8u;
constexpr unsigned kOriginalSecondaryNetworkedCount=0x04u;
constexpr unsigned kOriginalSecondaryMaxEntities=0x08u;
constexpr unsigned kOriginalSecondaryFlaggedCount=0x0Cu;
constexpr unsigned kOriginalSecondaryHighestIndex=0x10u;
constexpr std::uint32_t kInvalidEhandle=0xFFFFFFFFu;
constexpr std::uint32_t kOriginalEhandleIndexMask=0xFFFu;
constexpr unsigned kOriginalEhandleSerialShift=12u;
using RefuseCallback=void (*)(const char*) noexcept;

struct RawRecord {
    void* unknown=nullptr;
    std::uint32_t serial=0u;
    RawRecord* intrusive_next=nullptr; // original constructor [slot+8]
    RawRecord* intrusive_prev=nullptr; // original constructor [slot+12]
};
struct MirrorRecord {
    void* networkable=nullptr;
    std::uint32_t opaque_aux=0u;
};
static_assert(sizeof(void*)==4u && sizeof(RawRecord)==16u &&
              sizeof(MirrorRecord)==8u,
              "PE32 source raw/mirror table strides changed");

class Secondary final {
public:
    explicit Secondary(RawRecord* raw,RefuseCallback refuse) noexcept:
        raw_(raw),refuse_(refuse) {}

    // Original slot0 reads mirror[index].networkable at +0x14
    // WITHOUT source bounds checking; deliberately reject unsafe
    // indices. This empty-only owner has no insertion path.
    virtual void* __thiscall GetClientNetworkable(int index) noexcept {
        MustBeActive();
        if(index<0 || static_cast<unsigned>(index)>=kMirrorCount)
            return nullptr;
        const void* const value=mirrors_[static_cast<unsigned>(index)].networkable;
#if defined(SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE)
        // The entity is an internally owned test sentinel, NOT C_BaseEntity.
        return const_cast<void*>(value);
#else
        if(value)Refuse("VClientEntityList003.nonempty-networkable-unmodeled");
        return nullptr;
#endif
    }
    virtual void* __thiscall GetClientNetworkableFromHandle(
            std::uint32_t handle) noexcept {
#if defined(SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE)
        return GetClientUnknownFromHandle(handle)
            ? GetClientNetworkable(static_cast<int>(handle & kOriginalEhandleIndexMask))
            : nullptr;
#else
        return GetClientUnknownFromHandle(handle)
            ? RefusePointer("VClientEntityList003.unknown-networkable-unmodeled")
            : nullptr;
#endif
    }
    virtual void* __thiscall GetClientUnknownFromHandle(
            std::uint32_t handle) noexcept {
        MustBeActive();
        if(handle==kInvalidEhandle)return nullptr;
        const auto index=handle & kOriginalEhandleIndexMask;
        if(!raw_)Refuse("VClientEntityList003.raw-table-unbound");
        const auto& record=raw_[index];
        if(record.serial!=(handle>>kOriginalEhandleSerialShift))
            return nullptr;
#if defined(SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE)
        return record.unknown;
#else
        if(record.unknown)
            Refuse("VClientEntityList003.nonempty-raw-owner-unmodeled");
        return nullptr;
#endif
    }
    virtual void* __thiscall GetClientEntity(int index) noexcept {
        MustBeActive();
        if(index<0 || static_cast<unsigned>(index)>=kRawCount)
            return nullptr;
#if defined(SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE)
        return raw_[static_cast<unsigned>(index)].unknown;
#else
        if(raw_[static_cast<unsigned>(index)].unknown)
            Refuse("VClientEntityList003.nonempty-raw-owner-unmodeled");
        return nullptr;
#endif
    }
    virtual void* __thiscall GetClientEntityFromHandle(
            std::uint32_t handle) noexcept {
#if defined(SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE)
        return GetClientUnknownFromHandle(handle);
#else
        return GetClientUnknownFromHandle(handle)
            ? RefusePointer("VClientEntityList003.unknown-entity-unmodeled")
            : nullptr;
#endif
    }
    virtual int __thiscall NumberOfEntities(
            bool include_secondary) noexcept {
        MustBeActive();
#if !defined(SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE)
        if(networked_!=0 || flagged_!=0)
            Refuse("VClientEntityList003.nonempty-count-unmodeled");
#endif
        // Source special case for include_secondary==1; both
        // terms remain zero because registration is unimplemented.
        return networked_+(include_secondary?flagged_:0);
    }
    virtual int __thiscall GetHighestEntityIndex() noexcept {
        MustBeActive();
#if !defined(SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE)
        if(highest_!=-1)
            Refuse("VClientEntityList003.nonempty-highwater-unmodeled");
#endif
        return highest_;
    }
    virtual void __thiscall SetMaxEntities(int value) noexcept {
        MustBeActive();
        // Source directly stores DWORD, including values that
        // would exceed the 4096-entry data arrays. Fail closed
        // on those rather than introduce later out-of-bounds.
        if(value<0 || value>static_cast<int>(kRawCount))
            Refuse("VClientEntityList003.unsafe-max-entities");
        max_entities_=value;
    }
    virtual int __thiscall GetMaxEntities() noexcept {
        MustBeActive();
        return max_entities_;
    }
#if defined(SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE)
    // Fixture-only one-source-entity mirror. Source-visible Secondary offsets
    // and its nine virtual signatures are identical in both builds.
    void FixtureInsert(unsigned index,void* token) noexcept {
        MustBeActive();
        if(index>=kNetworkedLiveLimit || !token ||
           mirrors_[index].networkable)Refuse("fixture-insert-invalid");
        mirrors_[index].networkable=token;
        ++networked_;
        if(static_cast<int>(index)>highest_)
            highest_=static_cast<int>(index);
    }
    void FixtureRemove(unsigned index,void* token) noexcept {
        MustBeActive();
        if(index>=kNetworkedLiveLimit || !token ||
           mirrors_[index].networkable!=token || networked_<=0)
            Refuse("fixture-remove-invalid");
        mirrors_[index].networkable=nullptr;
        --networked_;
        // The fixture only owns one in-flight entity, so after removal
        // there can be no remaining high-water slot.
        if(networked_==0)highest_=-1;
    }
#endif
#if defined(SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750)
    // Original manager callbacks operate AFTER the base slot was inserted.
    void SourceManagerAddNetworkable(unsigned index,void* networkable) noexcept {
        MustBeActive();
        if(index>=kNetworkedLiveLimit || !networkable ||
           mirrors_[index].networkable || !raw_ || !raw_[index].unknown)
            Refuse("phase1750-manager-add-invalid");
        ++networked_;
        if(static_cast<int>(index)>highest_)highest_=static_cast<int>(index);
        mirrors_[index].networkable=networkable;
    }
    void SourceManagerAddRenderable(unsigned index,std::uint16_t observedHostHandle) noexcept {
        MustBeActive();
        if(index>=kNetworkedLiveLimit || !mirrors_[index].networkable ||
           observedHostHandle==0xFFFFu)
            Refuse("phase1750-render-list-insert-invalid");
        mirrors_[index].opaque_aux=(mirrors_[index].opaque_aux&0xFFFF0000u)|
                                    observedHostHandle;
    }
    void SourceManagerRemoveNetworkable(unsigned index,void* networkable) noexcept {
        MustBeActive();
        if(index>=kNetworkedLiveLimit || !networkable ||
           mirrors_[index].networkable!=networkable || networked_!=1)
            Refuse("phase1750-manager-remove-invalid");
        mirrors_[index].networkable=nullptr;
        --networked_;
        // Source 0x24108A9B recomputes highwater before base RemoveAtSlot
        // clears its raw pointer, so it can still see this entity.
        if(static_cast<int>(index)>=highest_) {
            highest_=-1;
            for(int i=2047;i>=0;--i) {
                if(raw_[static_cast<unsigned>(i)].unknown) {
                    highest_=i;
                    break;
                }
            }
        }
    }
    void SourceManagerRemoveRenderable(unsigned index,std::uint16_t observedHostHandle) noexcept {
        MustBeActive();
        if(index>=kNetworkedLiveLimit ||
           (mirrors_[index].opaque_aux&0xFFFFu)!=observedHostHandle ||
           observedHostHandle==0xFFFFu)
            Refuse("phase1750-render-list-remove-invalid");
        mirrors_[index].opaque_aux=(mirrors_[index].opaque_aux&0xFFFF0000u)|
                                    0xFFFFu;
    }
#endif
    void BindEmpty() noexcept {
        mirrors_.fill(MirrorRecord{});
        networked_=flagged_=0;
        highest_=-1;
        max_entities_=0;
        active_=true;
    }
    void Revoke() noexcept {active_=false;}
    bool Active() const noexcept {return active_;}

private:
    [[noreturn]] void Refuse(const char* label) noexcept {
        if(refuse_)refuse_(label);
        std::abort();
    }
    void* RefusePointer(const char* label) noexcept {
        Refuse(label);
    }
    void MustBeActive() noexcept {
        if(!active_)Refuse("VClientEntityList003.unbound-or-revoked");
    }
    // Exact original source offsets are enforced by the native
    // LoadLibrary integration test against the actual MSVC vptr.
    std::int32_t networked_=0;
    std::int32_t max_entities_=0;
    std::int32_t flagged_=0;
    std::int32_t highest_=-1;
    std::array<MirrorRecord,kMirrorCount> mirrors_{};
    // Host-only metadata follows the entire source-visible
    // mirror table, never interrupting original data offsets.
    RawRecord* raw_=nullptr;
    RefuseCallback refuse_=nullptr;
    bool active_=false;
};

// Actual owner PRIMARY 3 virtuals, with original ABI signatures.
// Original parent slots0/1 are manager OnAddEntity/OnRemoveEntity callbacks,
// called FROM the separate 106B/176B CBaseEntityList base insertion/removal.
// The standard client.dll retains fatal guards. The Phase1750-only
// fixture models this distinction using separate explicit base stages.
// The primary virtual deleting destructor is also fatal because
// the owner is retained for the whole engine diagnostic session.
class Owner final {
public:
    explicit Owner(RefuseCallback refuse) noexcept:
        secondary_(raw_.data(),refuse),refuse_(refuse) {}

    // Retail primary vtable slots 0/1 are OnAddEntity/OnRemoveEntity
    // callbacks, NOT entrypoints for base slot insertion/removal.
    virtual void __thiscall RegisterEntity(
        void* entity,std::uint32_t packedHandle) noexcept {
#if defined(SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750)
        FixtureSourceOnAdd(entity,packedHandle);
#elif defined(SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE)
        namespace registry=sin_compat::original_client_entity_registry_phase1740;
        const auto index=static_cast<unsigned>(packedHandle&kOriginalEhandleIndexMask);
        const auto serial=packedHandle>>kOriginalEhandleSerialShift;
        if(!secondary_.Active() || entity!=static_cast<void*>(&fixtureWorld_) ||
           fixtureEntity_.handle!=kInvalidEhandle ||
           packedHandle==kInvalidEhandle || index>=kNetworkedLiveLimit ||
           serial>registry::kSerialMask || raw_[index].unknown)
            Refuse("fixture-register-untrusted-or-occupied");
        const auto outcome=registry::AddNetworkable(
            fixtureRegistry_,index,static_cast<std::uint32_t>(
                reinterpret_cast<std::uintptr_t>(entity)),
            static_cast<std::int32_t>(serial));
        if(outcome.status!=registry::Status::AddedInertEntity ||
           outcome.sourceHandleBits!=packedHandle)
            Refuse("fixture-register-host-registry-rejected");
        raw_[index].unknown=entity;
        raw_[index].serial=serial;
#if defined(SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748)
        // Source CBaseEntityList insert calls entity virtual+4 with a
        // pointer to its new packed CBaseHandle after writing the raw slot.
        FixtureApplySourcePackedHandle(packedHandle);
#endif
        secondary_.FixtureInsert(index,entity);
        fixtureEntity_.handle=packedHandle;
        ++fixtureEntity_.insertions;
#else
        (void)entity;(void)packedHandle;
        Refuse("CClientEntityList.primary-register-unsupported");
#endif
    }
    virtual void __thiscall UnregisterEntity(
        void* entity,std::uint32_t packedHandle) noexcept {
#if defined(SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750)
        FixtureSourceOnRemove(entity,packedHandle);
#elif defined(SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE)
        namespace registry=sin_compat::original_client_entity_registry_phase1740;
        const auto index=static_cast<unsigned>(packedHandle&kOriginalEhandleIndexMask);
        if(!secondary_.Active() || entity!=static_cast<void*>(&fixtureWorld_) ||
           index>=kNetworkedLiveLimit ||
           fixtureEntity_.handle!=packedHandle ||
           raw_[index].unknown!=entity ||
           registry::Lookup(fixtureRegistry_,packedHandle)!=
                static_cast<std::uint32_t>(
                    reinterpret_cast<std::uintptr_t>(entity)))
            Refuse("fixture-unregister-not-current-owned-entity");
#if defined(SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748)
        // Original 176B source removes the entity handle with FFFFFFFF
        // BEFORE OnRemoveEntity and serial increment/unlink.
        FixtureApplySourcePackedHandle(kInvalidEhandle);
#endif
        const auto removed=registry::Remove(fixtureRegistry_,packedHandle);
        if(removed.status!=registry::Status::RemovedInertEntity)
            Refuse("fixture-unregister-host-registry-rejected");
        secondary_.FixtureRemove(index,entity);
        raw_[index].unknown=nullptr;
        raw_[index].serial=fixtureRegistry_.slots[index].serial;
        fixtureEntity_.handle=kInvalidEhandle;
        ++fixtureEntity_.removals;
#else
        (void)entity;(void)packedHandle;
        Refuse("CClientEntityList.primary-unregister-unsupported");
#endif
    }
    virtual ~Owner() noexcept {
        Refuse("CClientEntityList.primary-destructor-unsupported");
    }

    Secondary* BindEmpty() noexcept {
        // Original base ctor at 0x24127E80 loops all 4096
        // raw entries, writing each record's own address into
        // its +0x08/+0x0C intrusive links before publishing
        // the owner. Its serial generation calls original
        // vstdlib RandomInt then masks 0x7FFF. We intentionally
        // use deterministic zero serials and do NOT claim the
        // original linked free-list heads, random state, or
        // gameplay entity allocation are reconstructed.
        for(auto& slot:raw_) {
            slot.unknown=nullptr;
            slot.serial=0u; // host-only deterministic value
            slot.intrusive_next=&slot;
            slot.intrusive_prev=&slot;
        }
        secondary_.BindEmpty();
#if defined(SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE)
        namespace registry=sin_compat::original_client_entity_registry_phase1740;
        fixtureRegistry_=registry::HostOwnedRegistry{};
        const auto zeroSeed=[](std::size_t,void*) noexcept -> std::uint32_t {
            return 0u; // explicit host-only seed, never original RNG
        };
        if(registry::Init(fixtureRegistry_,zeroSeed).status!=
           registry::Status::InitializedInertRegistry)
            Refuse("fixture-init-host-registry-rejected");
        fixtureEntity_=FixtureEntity{};
        fixtureWorld_.Bind();
#if defined(SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750)
        sourceStage_=SourceManagerStage::Empty;
#if defined(SIN_SOURCE_RENDER_LIST_PHASE1751)
#if defined(SIN_SOURCE_RENDER_GROWTH_PHASE1752)
        sourceRenderList_=
          sin_compat::original_client_renderable_growth_phase1752::DynamicList{};
#else
        sourceRenderList_={};
#endif
        sourceRenderHandle_=sin_compat::original_client_renderable_list_phase1751::kInvalid;
#endif
#endif
#endif
        return &secondary_;
    }
    void Revoke() noexcept {secondary_.Revoke();}
    Secondary* Interface() noexcept {return &secondary_;}
    bool Active() const noexcept {return secondary_.Active();}
    void* RawAddress() noexcept {return raw_.data();}
#if defined(SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE)
    void* FixtureEntityAddress() noexcept {
        return secondary_.Active() && fixtureWorld_.SourceShapeVerified()
            ? static_cast<void*>(&fixtureWorld_):nullptr;
    }
    sin_compat::original_client_world_native32_abi_phase1744::NativeVtableAnchor*
    FixtureWorldAddress() noexcept {
        return secondary_.Active() && fixtureWorld_.SourceShapeVerified()
            ? &fixtureWorld_ : nullptr;
    }
#if defined(SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750)
    enum class SourceManagerStage : std::uint8_t {
        Empty, BaseInserted, ManagerAdded, BaseRemovePrepared, ManagerRemoved
    };
    bool FixtureSourceBaseInsert(std::uint32_t handle) noexcept {
        namespace registry=sin_compat::original_client_entity_registry_phase1740;
        const auto i=static_cast<unsigned>(handle&kOriginalEhandleIndexMask);
        const auto serial=handle>>kOriginalEhandleSerialShift;
        if(!Active() || !fixtureWorld_.SourceShapeVerified() ||
           sourceStage_!=SourceManagerStage::Empty || handle==0u ||
           handle==kInvalidEhandle || i>=kNetworkedLiveLimit ||
           serial>registry::kSerialMask || raw_[i].unknown)
            return false;
        const auto added=registry::AddNetworkable(
            fixtureRegistry_,i,static_cast<std::uint32_t>(
                 reinterpret_cast<std::uintptr_t>(&fixtureWorld_)),
            static_cast<std::int32_t>(serial));
        if(added.status!=registry::Status::AddedInertEntity ||
           added.sourceHandleBits!=handle)return false;
        raw_[i].unknown=&fixtureWorld_;
        raw_[i].serial=serial;
        FixtureApplySourcePackedHandle(handle);
        fixtureEntity_.handle=handle;
        ++fixtureEntity_.insertions;
        sourceStage_=SourceManagerStage::BaseInserted;
        return true;
    }
    bool FixtureSourcePrepareRemove(std::uint32_t handle) noexcept {
        if(!Active() || sourceStage_!=SourceManagerStage::ManagerAdded ||
           fixtureEntity_.handle!=handle)return false;
        // Exact original 176B source BaseEntityList removal order:
        // entity SetRefEHandle(INVALID), THEN manager OnRemove callback.
        FixtureApplySourcePackedHandle(kInvalidEhandle);
        sourceStage_=SourceManagerStage::BaseRemovePrepared;
        return true;
    }
    bool FixtureSourceFinalizeRemove(std::uint32_t handle) noexcept {
        namespace registry=sin_compat::original_client_entity_registry_phase1740;
        const auto i=static_cast<unsigned>(handle&kOriginalEhandleIndexMask);
        if(!Active() || sourceStage_!=SourceManagerStage::ManagerRemoved ||
           fixtureEntity_.handle!=handle || i>=kNetworkedLiveLimit ||
           raw_[i].unknown!=&fixtureWorld_ ||
           fixtureRegistry_.slots[i].entityToken!=static_cast<std::uint32_t>(
                   reinterpret_cast<std::uintptr_t>(&fixtureWorld_)))
            return false;
        const auto removed=registry::Remove(fixtureRegistry_,handle);
        if(removed.status!=registry::Status::RemovedInertEntity)return false;
        raw_[i].unknown=nullptr;
        raw_[i].serial=fixtureRegistry_.slots[i].serial;
        fixtureEntity_.handle=kInvalidEhandle;
        ++fixtureEntity_.removals;
        sourceStage_=SourceManagerStage::Empty;
        return true;
    }
#endif
#if defined(SIN_SOURCE_RENDER_LIST_PHASE1751)
    // Test-only introspection of source 16-bit linked-list geometry.
    // These are HOST state values, not real commercial engine pointers.
#if defined(SIN_SOURCE_RENDER_GROWTH_PHASE1752)
    bool FixtureSourceGrowthProbe() noexcept {
        namespace g=sin_compat::original_client_renderable_growth_phase1752;
        if(!Active() || sourceStage_!=SourceManagerStage::Empty ||
           sourceRenderHandle_!=g::kInvalid ||
           sourceRenderList_.capacity!=4u ||
           sourceRenderList_.count!=0u ||
           sourceRenderList_.highwater!=1u ||
           sourceRenderList_.free!=0u ||
           !g::Check(sourceRenderList_))return false;
        // Real source 116B growth: first 0->4 already occurred during
        // manager OnAdd. Reusing the original free slot0 does not grow.
        // Allocate eight host-only renderable tokens to force 4->8
        // through genuine host new(nothrow) & preserve 8B node contents.
        std::uint16_t ids[8]{};
        for(std::uint32_t i=0u;i<8u;++i) {
            const auto v=g::Append(sourceRenderList_,0x0F001000u+i);
            if(v.status!=g::base::Status::Inserted)return false;
            ids[i]=v.index;
            if(!g::Check(sourceRenderList_))return false;
        }
        if(sourceRenderList_.capacity!=8u ||
           sourceRenderList_.count!=8u ||
           sourceRenderList_.highwater!=8u)return false;
        for(std::uint32_t i=0u;i<8u;++i) {
            if(g::Remove(sourceRenderList_,ids[i],0x0F001000u+i).status!=
               g::base::Status::Removed ||
               !g::Check(sourceRenderList_))return false;
        }
        return sourceRenderList_.capacity==8u &&
               sourceRenderList_.count==0u &&
               sourceRenderList_.highwater==8u &&
               sourceRenderList_.head==g::kInvalid &&
               sourceRenderList_.tail==g::kInvalid &&
               sourceRenderList_.free==ids[7u] &&
               g::Check(sourceRenderList_);
    }
#endif
    std::uint32_t FixtureRenderListField(std::uint32_t index) const noexcept {
        switch(index) {
            case 0u:return sourceRenderList_.head;
            case 1u:return sourceRenderList_.tail;
#if defined(SIN_SOURCE_RENDER_GROWTH_PHASE1752)
            case 2u:return sourceRenderList_.free;
            case 7u:return sourceRenderList_.capacity;
            case 8u:return static_cast<std::uint32_t>(sourceRenderList_.growSize);
#else
            case 2u:return sourceRenderList_.freeHead;
#endif
            case 3u:return sourceRenderList_.count;
            case 4u:return sourceRenderList_.highwater;
            case 5u:return sourceRenderHandle_;
#if defined(SIN_SOURCE_RENDER_GROWTH_PHASE1752)
            case 6u:return sin_compat::original_client_renderable_growth_phase1752::
                           Check(sourceRenderList_)?1u:0u;
#else
            case 6u:return sin_compat::original_client_renderable_list_phase1751::
                           Check(sourceRenderList_)?1u:0u;
#endif
            default:return 0xFFFFFFFFu;
        }
    }
#endif
    std::uint32_t FixtureHandle() const noexcept {return fixtureEntity_.handle;}
    unsigned FixtureInsertions() const noexcept {return fixtureEntity_.insertions;}
    unsigned FixtureRemovals() const noexcept {return fixtureEntity_.removals;}
#endif

private:
#if defined(SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750)
    using SourceNoarg=void*(__thiscall *)(void*) noexcept;
    void* FixtureCallWorldVirtual(std::size_t slot) noexcept {
        if(slot>=sin_compat::original_client_world_native32_abi_phase1744::
                    kBoundedPrimaryEntries ||
           !fixtureWorld_.SourceShapeVerified())
            Refuse("phase1750-world-native-virtual-outside-guard");
        SourceNoarg fn=nullptr;
        const auto raw=fixtureWorld_.primary[slot];
        std::memcpy(&fn,&raw,sizeof(fn));
        if(!fn)Refuse("phase1750-world-native-virtual-missing");
        return fn(&fixtureWorld_);
    }
    void* FixtureCallSecondaryVirtual(std::size_t slot) noexcept {
        if(slot>=sin_compat::original_client_world_native32_abi_phase1744::
                    kBoundedSecondaryEntries ||
           !fixtureWorld_.SourceShapeVerified())
            Refuse("phase1750-secondary-native-virtual-outside-guard");
        SourceNoarg fn=nullptr;
        const auto raw=fixtureWorld_.secondary[slot];
        std::memcpy(&fn,&raw,sizeof(fn));
        if(!fn)Refuse("phase1750-secondary-native-virtual-missing");
        return fn(fixtureWorld_.Raw()+4u);
    }
    void FixtureSourceOnAdd(void* entity,std::uint32_t handle) noexcept {
        const auto i=static_cast<unsigned>(handle&kOriginalEhandleIndexMask);
        if(!Active() || sourceStage_!=SourceManagerStage::BaseInserted ||
           entity!=&fixtureWorld_ || handle!=fixtureEntity_.handle ||
           i>=kNetworkedLiveLimit || raw_[i].unknown!=entity ||
           fixtureRegistry_.slots[i].serial!=(handle>>12u))
            Refuse("phase1750-OnAdd-before-base-insert-or-untrusted");
        // Source OnAdd first updates server count/highwater, caching
        // IClientNetworkable from original CWorld virtual+0x10.
        void* const networkable=FixtureCallWorldVirtual(4u);
        if(networkable!=fixtureWorld_.Raw()+8u)
            Refuse("phase1750-networkable-source-offset");
        secondary_.SourceManagerAddNetworkable(i,networkable);
        // Original 0x24108880 checks owner virtual+0x14 (owner+4),
        // then secondary+0x14 returns false, so PVS side path skips.
        if(FixtureCallWorldVirtual(5u)!=fixtureWorld_.Raw()+4u ||
           FixtureCallSecondaryVirtual(5u)!=nullptr)
            Refuse("phase1750-PVS-helper-nonzero");
        void* const renderable=FixtureCallWorldVirtual(7u);
        if(renderable!=&fixtureWorld_)
            Refuse("phase1750-renderable-source-offset");
#if defined(SIN_SOURCE_RENDER_LIST_PHASE1751)
#if defined(SIN_SOURCE_RENDER_GROWTH_PHASE1752)
        namespace linked=sin_compat::original_client_renderable_growth_phase1752;
#else
        namespace linked=sin_compat::original_client_renderable_list_phase1751;
#endif
        if(!linked::Check(sourceRenderList_))
            Refuse("phase1751-render-list-corrupt-before-add");
        const auto token=static_cast<std::uint32_t>(
            reinterpret_cast<std::uintptr_t>(renderable));
        const auto inserted=linked::Append(sourceRenderList_,token);
        if(inserted.status!=
#if defined(SIN_SOURCE_RENDER_GROWTH_PHASE1752)
           linked::base::Status::Inserted ||
#else
           linked::Status::Inserted ||
#endif
           inserted.index==linked::kInvalid ||
           !linked::Check(sourceRenderList_))
            Refuse("phase1751-render-list-insert-refused");
        sourceRenderHandle_=inserted.index;
        secondary_.SourceManagerAddRenderable(i,sourceRenderHandle_);
#else
        // Phase1750 used a host-supplied fixed index, because its
        // actual 8-byte node allocator was not yet reconstructed.
        secondary_.SourceManagerAddRenderable(i,kHostOnlyRenderableHandle);
#endif
        // Original CWorld renderable virtual+0xC4, full 3B XOR EAX,EAX.
        if(FixtureCallWorldVirtual(0xC4u/4u)!=nullptr)
            Refuse("phase1750-CWorld-renderable-flags-not-zero");
        sourceStage_=SourceManagerStage::ManagerAdded;
    }
    void FixtureSourceOnRemove(void* entity,std::uint32_t handle) noexcept {
        const auto i=static_cast<unsigned>(handle&kOriginalEhandleIndexMask);
        if(!Active() || sourceStage_!=SourceManagerStage::BaseRemovePrepared ||
           entity!=&fixtureWorld_ || handle!=fixtureEntity_.handle ||
           i>=kNetworkedLiveLimit || raw_[i].unknown!=entity)
            Refuse("phase1750-OnRemove-before-source-handle-clear");
        // Manager callback BEFORE base slot removal. Its highwater
        // scan still observes this soon-to-be-removed raw entity.
        secondary_.SourceManagerRemoveNetworkable(i,fixtureWorld_.Raw()+8u);
        if(FixtureCallWorldVirtual(5u)!=fixtureWorld_.Raw()+4u ||
           FixtureCallSecondaryVirtual(5u)!=nullptr)
            Refuse("phase1750-PVS-remove-helper-nonzero");
        if(FixtureCallWorldVirtual(7u)!=&fixtureWorld_ ||
           FixtureCallWorldVirtual(0xC4u/4u)!=nullptr)
            Refuse("phase1750-renderable-remove-flags");
#if defined(SIN_SOURCE_RENDER_LIST_PHASE1751)
#if defined(SIN_SOURCE_RENDER_GROWTH_PHASE1752)
        namespace linked=sin_compat::original_client_renderable_growth_phase1752;
#else
        namespace linked=sin_compat::original_client_renderable_list_phase1751;
#endif
        const auto token=static_cast<std::uint32_t>(
            reinterpret_cast<std::uintptr_t>(&fixtureWorld_));
        const auto removed=linked::Remove(
            sourceRenderList_,sourceRenderHandle_,token);
        if(removed.status!=
#if defined(SIN_SOURCE_RENDER_GROWTH_PHASE1752)
           linked::base::Status::Removed ||
#else
           linked::Status::Removed ||
#endif
           !linked::Check(sourceRenderList_))
            Refuse("phase1751-render-list-unlink-refused");
        secondary_.SourceManagerRemoveRenderable(i,sourceRenderHandle_);
        sourceRenderHandle_=linked::kInvalid;
#else
        secondary_.SourceManagerRemoveRenderable(i,kHostOnlyRenderableHandle);
#endif
        sourceStage_=SourceManagerStage::ManagerRemoved;
    }
    static constexpr std::uint16_t kHostOnlyRenderableHandle=0x0052u;
#endif
#if defined(SIN_SOURCE_WORLD_HANDLE_VIRTUALS_PHASE1748)
    void FixtureApplySourcePackedHandle(std::uint32_t handle) noexcept {
        // Original CWorld primary vtable+4 and+8: true native MSVC
        // thiscalls on an internally owned world, never user entity code.
        using Setter=void (__thiscall *)(void*,const std::uint32_t*) noexcept;
        using Getter=const std::uint32_t* (__thiscall *)(void*) noexcept;
        static_assert(sizeof(Setter)==4u && sizeof(Getter)==4u);
        if(!fixtureWorld_.SourceShapeVerified())
            Refuse("fixture-source-world-shape-changed");
        Setter set=nullptr;
        Getter get=nullptr;
        const auto setterSlot=fixtureWorld_.primary[1u];
        const auto getterSlot=fixtureWorld_.primary[2u];
        std::memcpy(&set,&setterSlot,sizeof(set));
        std::memcpy(&get,&getterSlot,sizeof(get));
        if(!set || !get)Refuse("fixture-source-handle-virtual-missing");
        set(&fixtureWorld_,&handle);
        const auto* const observed=get(&fixtureWorld_);
        if(observed!=reinterpret_cast<const std::uint32_t*>(
                    fixtureWorld_.Raw()+0xB4u) ||
           *observed!=handle)
            Refuse("fixture-source-handle-field-write-mismatch");
    }
#endif
    [[noreturn]] void Refuse(const char* label) noexcept {
        if(refuse_)refuse_(label);
        std::abort();
    }
    // MSVC native primary vfptr at owner+0, 4096x16-byte
    // base record entries start at owner+4.
    std::array<RawRecord,kRawCount> raw_{};
    // Exactly 16 source-owned bytes between end of raw slots
    // (owner+0x10004) and embedded secondary vfptr at +0x10014.
    std::array<std::uint32_t,4> original_gap_{};
    Secondary secondary_;
    RefuseCallback refuse_=nullptr;
#if defined(SIN_SYNTHETIC_CLIENT_ENTITYLIST_LIVE)
    struct FixtureEntity final {
        std::uint32_t handle=kInvalidEhandle;
        unsigned insertions=0u;
        unsigned removals=0u;
    } fixtureEntity_{};
    // The test entity is a REAL native 1200B CWorld ABI object, rather
    // than a made-up bare pointer. Its engine-backed vtables remain fatal.
    sin_compat::original_client_world_native32_abi_phase1744::NativeVtableAnchor
        fixtureWorld_{};
    // Host-only metadata AFTER all retail source-visible parent and
    // secondary fields. No live engine pointers enter this registry.
    sin_compat::original_client_entity_registry_phase1740::HostOwnedRegistry
        fixtureRegistry_{};
#if defined(SIN_SOURCE_MANAGER_CALLBACKS_PHASE1750)
    SourceManagerStage sourceStage_=SourceManagerStage::Empty;
#if defined(SIN_SOURCE_RENDER_LIST_PHASE1751)
#if defined(SIN_SOURCE_RENDER_GROWTH_PHASE1752)
    sin_compat::original_client_renderable_growth_phase1752::DynamicList
        sourceRenderList_{};
#else
    sin_compat::original_client_renderable_list_phase1751::HostList<64u>
        sourceRenderList_{};
#endif
    std::uint16_t sourceRenderHandle_=
        sin_compat::original_client_renderable_list_phase1751::kInvalid;
#endif
#endif
#endif
};
} // namespace sin_independent::native_original_client_entitylist_factory
