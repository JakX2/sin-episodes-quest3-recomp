#pragma once
// Phase1740: independent host-owned model of the 2006 PE32 CBaseEntityList
// fixed 4096-slot registry used by CWorld network creation. Derived from
// 2006 source authenticated instructions 0x24127E80 (constructor),
// 0x24127F50 (register), 0x24127FC0 (remove) and documented structure in
// Valve 2004 Source SDK entitylist_base.{h,cpp}. No SDK code copied.
// This models slots, serials, encoded handles, and list membership only.
// It NEVER calls original SetRefEHandle, OnAddEntity, OnRemoveEntity, or
// native engine interfaces; it cannot publish game entity/ClientClass.
#include <array>
#include <cstddef>
#include <cstdint>

namespace sin_compat::original_client_entity_registry_phase1740 {
inline constexpr std::size_t kSlots=4096u;
inline constexpr std::size_t kNetworkableSlots=2048u;
inline constexpr std::size_t kNonNetworkableFirst=2049u;
inline constexpr std::uint32_t kEntryMask=0xFFFu;
inline constexpr std::uint32_t kSerialMask=0x7FFFu;
inline constexpr std::uint32_t kInvalidHandle=0xFFFFFFFFu;
inline constexpr std::size_t kNativeSlotBytes=16u;
inline constexpr std::uint32_t kOriginalCtorVA=0x24127E80u;
inline constexpr std::uint32_t kOriginalAddSlotVA=0x24127F50u;
inline constexpr std::uint32_t kOriginalRemoveSlotVA=0x24127FC0u;
inline constexpr std::uint32_t kNativeManagerGlobalVA=0x242FA738u;
struct Slot final {
    std::uint32_t entityToken=0u;
    std::uint32_t serial=0u;
    std::int32_t previous=-1;
    std::int32_t next=-1;
};
static_assert(sizeof(Slot)==kNativeSlotBytes);
using SerialSeed=std::uint32_t(*)(std::size_t slot,void* context) noexcept;
enum class Status:std::uint8_t {
    InitializedInertRegistry,
    AddedInertEntity,
    RemovedInertEntity,
    RefusedNoSerialSource,
    RefusedAlreadyInitialized,
    RefusedUninitialized,
    RefusedInvalidIndex,
    RefusedInvalidEntityToken,
    RefusedOccupiedSlot,
    RefusedUnavailableFreeSlot,
    RefusedInvalidSerial,
    RefusedStaleOrMissingHandle
};
struct Result final { Status status; std::uint32_t sourceHandleBits; };
struct HostOwnedRegistry final {
    std::array<Slot,kSlots> slots{};
    std::int32_t activeHead=-1,activeTail=-1;
    std::int32_t freeHead=-1,freeTail=-1;
    std::uint32_t activeCount=0u;
    std::uint32_t freeCount=0u;
    bool initialized=false;
};
inline constexpr std::uint32_t MakeHandle(std::size_t index,std::uint32_t serial) noexcept {
    return (serial<<12u)|static_cast<std::uint32_t>(index);
}
inline constexpr std::size_t HandleIndex(std::uint32_t handle) noexcept {
    return static_cast<std::size_t>(handle&kEntryMask);
}
inline constexpr std::uint32_t HandleSerial(std::uint32_t handle) noexcept {
    return handle>>12u;
}
inline void LinkEnd(HostOwnedRegistry& reg,std::size_t i,bool freeList) noexcept {
    auto& head=freeList?reg.freeHead:reg.activeHead;
    auto& tail=freeList?reg.freeTail:reg.activeTail;
    auto& slot=reg.slots[i];
    slot.previous=tail;
    slot.next=-1;
    if(tail>=0)reg.slots[static_cast<std::size_t>(tail)].next=static_cast<std::int32_t>(i);
    else head=static_cast<std::int32_t>(i);
    tail=static_cast<std::int32_t>(i);
    if(freeList)++reg.freeCount;
    else ++reg.activeCount;
}
inline void Unlink(HostOwnedRegistry& reg,std::size_t i,bool freeList) noexcept {
    auto& head=freeList?reg.freeHead:reg.activeHead;
    auto& tail=freeList?reg.freeTail:reg.activeTail;
    const auto prev=reg.slots[i].previous;
    const auto next=reg.slots[i].next;
    if(prev>=0)reg.slots[static_cast<std::size_t>(prev)].next=next;
    else head=next;
    if(next>=0)reg.slots[static_cast<std::size_t>(next)].previous=prev;
    else tail=prev;
    reg.slots[i].previous=-1;
    reg.slots[i].next=-1;
    if(freeList)--reg.freeCount;
    else --reg.activeCount;
}
inline Result Init(HostOwnedRegistry& reg,SerialSeed seed,void* user=nullptr) noexcept {
    if(reg.initialized)return {Status::RefusedAlreadyInitialized,kInvalidHandle};
    if(seed==nullptr)return {Status::RefusedNoSerialSource,kInvalidHandle};
    for(std::size_t i=0u;i<kSlots;++i) {
        auto& slot=reg.slots[i];
        slot=Slot{};
        slot.serial=seed(i,user)&kSerialMask;
    }
    reg.activeHead=reg.activeTail=reg.freeHead=reg.freeTail=-1;
    reg.activeCount=reg.freeCount=0u;
    for(std::size_t i=kNonNetworkableFirst;i<kSlots;++i)
        LinkEnd(reg,i,true);
    reg.initialized=true;
    return {Status::InitializedInertRegistry,kInvalidHandle};
}
// Networkable entries must be explicitly indexed by the server, which
// may force the original 15-bit serial number. Source callback effects
// are NOT produced; the returned handle is purely inert registry state.
inline Result AddNetworkable(HostOwnedRegistry& reg,std::size_t index,
                             std::uint32_t opaqueEntityToken,
                             std::int32_t forcedSerial=-1) noexcept {
    if(!reg.initialized)return {Status::RefusedUninitialized,kInvalidHandle};
    if(index>=kNetworkableSlots)return {Status::RefusedInvalidIndex,kInvalidHandle};
    if(opaqueEntityToken==0u)return {Status::RefusedInvalidEntityToken,kInvalidHandle};
    if(forcedSerial< -1 || forcedSerial>static_cast<std::int32_t>(kSerialMask))
        return {Status::RefusedInvalidSerial,kInvalidHandle};
    auto& slot=reg.slots[index];
    if(slot.entityToken!=0u)return {Status::RefusedOccupiedSlot,kInvalidHandle};
    slot.entityToken=opaqueEntityToken;
    if(forcedSerial>=0)slot.serial=static_cast<std::uint32_t>(forcedSerial);
    LinkEnd(reg,index,false);
    return {Status::AddedInertEntity,MakeHandle(index,slot.serial)};
}
inline Result AddNonNetworkable(HostOwnedRegistry& reg,
                                std::uint32_t opaqueEntityToken) noexcept {
    if(!reg.initialized)return {Status::RefusedUninitialized,kInvalidHandle};
    if(opaqueEntityToken==0u)return {Status::RefusedInvalidEntityToken,kInvalidHandle};
    if(reg.freeHead<0)return {Status::RefusedUnavailableFreeSlot,kInvalidHandle};
    const auto index=static_cast<std::size_t>(reg.freeHead);
    Unlink(reg,index,true);
    auto& slot=reg.slots[index];
    slot.entityToken=opaqueEntityToken;
    LinkEnd(reg,index,false);
    return {Status::AddedInertEntity,MakeHandle(index,slot.serial)};
}
inline std::uint32_t Lookup(const HostOwnedRegistry& reg,std::uint32_t handle) noexcept {
    if(!reg.initialized || handle==kInvalidHandle)return 0u;
    const auto index=HandleIndex(handle);
    const auto& slot=reg.slots[index];
    if(slot.serial!=HandleSerial(handle))return 0u;
    return slot.entityToken;
}
inline Result Remove(HostOwnedRegistry& reg,std::uint32_t handle) noexcept {
    if(!reg.initialized)return {Status::RefusedUninitialized,kInvalidHandle};
    if(handle==kInvalidHandle)return {Status::RefusedStaleOrMissingHandle,kInvalidHandle};
    const auto index=HandleIndex(handle);
    auto& slot=reg.slots[index];
    if(slot.entityToken==0u || slot.serial!=HandleSerial(handle))
        return {Status::RefusedStaleOrMissingHandle,kInvalidHandle};
    Unlink(reg,index,false);
    slot.entityToken=0u;
    slot.serial=(slot.serial+1u)&kSerialMask;
    if(index>=kNonNetworkableFirst)LinkEnd(reg,index,true);
    return {Status::RemovedInertEntity,handle};
}
inline constexpr bool CanPublishRetailEntityRegistry() noexcept {return false;}
static_assert(kSlots*kNativeSlotBytes==65536u);
static_assert(kNonNetworkableFirst==kNetworkableSlots+1u);
static_assert(MakeHandle(0xABCu,0x1234u)==0x01234ABCu);
static_assert(!CanPublishRetailEntityRegistry());
}
