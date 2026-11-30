#pragma once
/*
 * Phase1845: original-free, opt-in 164-class ID compatibility mirror.
 *
 * Source game macros return addresses of STATIC original ServerClass
 * objects from entity GetServerClass(); Source engine may assign
 * ServerClass::m_ClassID to the independently returned Phase1844 list.
 * For authentic original-backed gameplay, those original static objects
 * still need IDs. This is a SPECIFIC hypothesis for the owner's early
 * Phase1844 0xC000041D startup crash, not a proven fault diagnosis.
 *
 * No write occurs during BuildServer or PrepareIdMirror. The caller
 * uses a separate explicit opt-in and preflights all original ID fields
 * as writable before ApplyIdMirror. All 164 source class names, table
 * pointers, linked-list topology and original preassignment IDs must
 * match the SHA-verified first-call snapshot. IDs are copied ONLY after
 * the independently owned list has received all sequential 0..163 IDs.
 * Never writes a SendTable, source list pointer, class name or callbacks.
 *
 * The 20-byte ServerClass field at +16 is Source's
 * m_InstanceBaselineIndex, NOT a bool initialized flag (legacy name in
 * Phase1841 ABI model). This phase deliberately leaves it unchanged.
 */
#include "published_server_classes_phase1844.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sin_phase1845 {

struct MirrorPlan final {
    std::uint32_t classIdFields[sin_phase1841::kServers];
    std::int32_t expected[sin_phase1841::kServers];
    std::int32_t desired[sin_phase1841::kServers];
    std::uint32_t pending;
    bool ready;
};

enum class Status : std::uint32_t {
    Ok=0u,
    BadSnapshot=1u,
    OwnedIdsNotAssigned=2u,
    OriginalNodeMismatch=3u,
    OriginalIdMismatch=4u,
    OriginalUnreadable=5u,
    InvalidAddress=6u,
    WriteRejected=7u
};

using CompareExchangeFn=bool (*)(void*,std::uint32_t,std::int32_t,std::int32_t);

inline Status PrepareIdMirror(
    const sin_phase1839::Snapshot& source,
    const sin_phase1844::ServerPublishedImage& published,
    std::uint32_t ownBase,sin_phase1839::ReadFn read,void* context,
    MirrorPlan& plan) noexcept {
    plan.ready=false;
    plan.pending=0u;
    if(!sin_phase1841::SourceSnapshot(source,true) ||
       !sin_phase1844::ValidateServer(published,ownBase))
        return Status::BadSnapshot;
    if(!sin_phase1844::AssignedSequential(published))
        return Status::OwnedIdsNotAssigned;
    if(read==nullptr)return Status::OriginalUnreadable;
    std::uint32_t current=published.originalHead;
    for(std::size_t i=0u;i<sin_phase1841::kServers;++i) {
        if(current<0x10000u || (current&3u)!=0u)
            return Status::InvalidAddress;
        sin_phase1841::ServerClass32 original{};
        if(!read(context,current,&original,sizeof(original)))
            return Status::OriginalUnreadable;
        char originalName[sin_phase1839::kNameBytes]{};
        if(!sin_phase1843::ReadName(
              read,context,original.networkName,originalName) ||
           std::strcmp(originalName,source.rows[i].name)!=0 ||
           original.sendTable!=published.nodes[i].sendTable ||
           (i+1u<sin_phase1841::kServers && original.next==0u) ||
           (i+1u==sin_phase1841::kServers && original.next!=0u))
            return Status::OriginalNodeMismatch;
        const auto desired=published.nodes[i].classId;
        if(original.classId!=source.rows[i].classId &&
           original.classId!=desired)
            return Status::OriginalIdMismatch;
        std::uint32_t idAddress=0u;
        if(!sin_phase1839::TryAdd(
             current,
             static_cast<std::uint32_t>(
                 offsetof(sin_phase1841::ServerClass32,classId)),
             idAddress) || (idAddress&3u)!=0u)
            return Status::InvalidAddress;
        plan.classIdFields[i]=idAddress;
        plan.expected[i]=original.classId;
        plan.desired[i]=desired;
        if(original.classId!=desired)++plan.pending;
        current=original.next;
    }
    plan.ready=true;
    return Status::Ok;
}

inline Status ApplyIdMirror(const MirrorPlan& plan,
                            CompareExchangeFn write,void* context,
                            std::uint32_t& changed) noexcept {
    changed=0u;
    if(!plan.ready || write==nullptr)
        return Status::BadSnapshot;
    for(std::size_t i=0u;i<sin_phase1841::kServers;++i) {
        if(plan.expected[i]==plan.desired[i])continue;
        if(!write(context,plan.classIdFields[i],
                  plan.expected[i],plan.desired[i]))
            return Status::WriteRejected;
        ++changed;
    }
    return Status::Ok;
}
} // namespace sin_phase1845
