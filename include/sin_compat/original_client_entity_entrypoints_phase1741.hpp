#pragma once
// Phase1741: source-backed PE32 CBaseEntityList public entrypoints.
// Real retail 0x24128180 intentionally masks the PACKED HANDLE to its
// 12-bit slot index and tail-jumps 0x24127FC0. Therefore a stale handle
// can remove a different entity later occupying the SAME slot. This
// is not how our stricter Phase1740 host Remove API behaves. Keep
// both contracts explicitly separate to avoid accidental compatibility
// regressions. Source callbacks are HOST OBSERVATIONS, not engine calls.
#include <cstddef>
#include <cstdint>
#include "sin_compat/original_client_entity_registry_phase1740.hpp"

namespace sin_compat::original_client_entity_entrypoints_phase1741 {
namespace reg=sin_compat::original_client_entity_registry_phase1740;
inline constexpr std::uint32_t kNativeAddNetworkableWrapperVA=0x241280A0u;
inline constexpr std::uint32_t kNativeAddNonNetworkableVA=0x241280C0u;
inline constexpr std::uint32_t kNativeRemoveByPackedHandleVA=0x24128180u;
inline constexpr std::uint32_t kNativeAddAtSlotVA=0x24127F50u;
inline constexpr std::uint32_t kNativeRemoveSlotVA=0x24127FC0u;
enum class Event:std::uint8_t { AssignRefEHandle, OnAddEntity, ClearRefEHandle, OnRemoveEntity };
// Original callbacks are void-returning. Host callback records the
// original observable order; it MUST NOT invoke the retail code or
// assume source entity pointers are valid host addresses.
using HostEventRecorder=void(*)(Event,std::uint32_t opaqueEntityToken,
                                std::uint32_t sourceHandleBits,
                                void* user) noexcept;
enum class Status:std::uint8_t {
    AddedNetworkableInert,
    AddedNonNetworkableInert,
    RemovedBySourceIndexRegardlessOfSerial,
    RefusedMissingWitness,
    RefusedUninitialized,
    RefusedInvalidIndex,
    RefusedEmptySlot,
    RefusedUnderlyingRegistry
};
struct Result final {
    Status status;
    std::uint32_t affectedCurrentHandle;
    std::size_t sourceSlotIndex;
};
inline Result AddNetworkableSourceEntry(
    reg::HostOwnedRegistry& list,std::size_t index,
    std::uint32_t opaqueEntityToken,std::int32_t forcedSerial,
    HostEventRecorder witness,void* context=nullptr) noexcept {
    if(witness==nullptr)return {Status::RefusedMissingWitness,reg::kInvalidHandle,index};
    const auto out=reg::AddNetworkable(list,index,opaqueEntityToken,forcedSerial);
    if(out.status!=reg::Status::AddedInertEntity)
        return {Status::RefusedUnderlyingRegistry,reg::kInvalidHandle,index};
    // Source 106B 0x24127F50: link to active list, call entity
    // virtual +4 SetRefEHandle, then manager virtual +0 OnAddEntity.
    witness(Event::AssignRefEHandle,opaqueEntityToken,out.sourceHandleBits,context);
    witness(Event::OnAddEntity,opaqueEntityToken,out.sourceHandleBits,context);
    return {Status::AddedNetworkableInert,out.sourceHandleBits,index};
}
inline Result AddNonNetworkableSourceEntry(
    reg::HostOwnedRegistry& list,std::uint32_t opaqueEntityToken,
    HostEventRecorder witness,void* context=nullptr) noexcept {
    if(witness==nullptr)return {Status::RefusedMissingWitness,reg::kInvalidHandle,0u};
    const auto out=reg::AddNonNetworkable(list,opaqueEntityToken);
    if(out.status!=reg::Status::AddedInertEntity)
        return {Status::RefusedUnderlyingRegistry,reg::kInvalidHandle,0u};
    const auto index=reg::HandleIndex(out.sourceHandleBits);
    witness(Event::AssignRefEHandle,opaqueEntityToken,out.sourceHandleBits,context);
    witness(Event::OnAddEntity,opaqueEntityToken,out.sourceHandleBits,context);
    return {Status::AddedNonNetworkableInert,out.sourceHandleBits,index};
}
inline Result RemoveByPackedHandleOriginalSourceEntry(
    reg::HostOwnedRegistry& list,std::uint32_t requestedHandleBits,
    HostEventRecorder witness,void* context=nullptr) noexcept {
    // Actual 18B source method 0x24128180: mask low 12 bits, E9 to
    // 0x24127FC0. No serial check, not even INVALID_EHANDLE check.
    const auto index=reg::HandleIndex(requestedHandleBits);
    if(!list.initialized)return {Status::RefusedUninitialized,reg::kInvalidHandle,index};
    if(index>=reg::kSlots)return {Status::RefusedInvalidIndex,reg::kInvalidHandle,index};
    const auto& slot=list.slots[index];
    if(slot.entityToken==0u)return {Status::RefusedEmptySlot,reg::kInvalidHandle,index};
    if(witness==nullptr)return {Status::RefusedMissingWitness,reg::kInvalidHandle,index};
    const auto current=reg::MakeHandle(index,slot.serial);
    const auto entity=slot.entityToken;
    // 176B source removes entity's own handle first, calls OnRemove
    // with the CURRENT (index,serial), THEN zeros slot, increments
    // the serial mask, unlinks and recycles non-networkable slot.
    witness(Event::ClearRefEHandle,entity,reg::kInvalidHandle,context);
    witness(Event::OnRemoveEntity,entity,current,context);
    const auto removed=reg::Remove(list,current);
    return {removed.status==reg::Status::RemovedInertEntity ?
            Status::RemovedBySourceIndexRegardlessOfSerial:
            Status::RefusedUnderlyingRegistry,current,index};
}
inline constexpr bool CanDispatchRetailEntityCallbacks() noexcept {return false;}
static_assert(reg::HandleIndex(0x7fff1002u)==2u);
static_assert(!CanDispatchRetailEntityCallbacks());
}
