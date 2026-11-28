#pragma once
// Phase1752: source-authenticated 116B C++ host-owned analog of the
// 2006 PE32 CUtlLinkedList 8B-node growth 0x24106010.
// The original doubles a nonzero capacity when growSize==0, adds a
// configured increment otherwise, seeds empty capacity to FOUR, and
// delegates native allocations to 0x2416F8F0 / 0x2416F960.
// This reconstruction uses a HOST new(nothrow) allocation and copies
// original-format 8-byte NODE VALUES; it NEVER calls original CRT,
// native engine allocators, memory addresses or retail renderables.
// Source 16-bit list-index 0xFFFF is preserved as an invalid sentinel,
// so allocations beyond 65534 nodes fail closed before index overflow.
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <new>
#include <utility>
#include "sin_compat/original_client_renderable_list_phase1751.hpp"
namespace sin_compat::original_client_renderable_growth_phase1752 {
namespace base=sin_compat::original_client_renderable_list_phase1751;
inline constexpr std::uint32_t kNativeGrowVA=0x24106010u;
inline constexpr std::size_t kNativeGrowBytes=116u;
inline constexpr std::uint32_t kNativeMallocVA=0x2416F8F0u;
inline constexpr std::uint32_t kNativeReallocVA=0x2416F960u;
inline constexpr std::uint16_t kMaxEntries=0xFFFEu;
inline constexpr std::uint16_t kInvalid=base::kInvalid;
enum class Status:std::uint8_t {
    Grown,Unchanged,SkippedFixedStorage,RefusedIndexOverflow,RefusedHostAllocation
};
struct GrowthResult final {Status status;std::uint32_t before,after;};
inline GrowthResult GrowPolicy(std::uint32_t capacity,
                              std::int32_t growSize,
                              std::uint32_t additional=1u) noexcept {
    if(growSize==-1)return {Status::SkippedFixedStorage,capacity,capacity};
    if(growSize< -1)return {Status::RefusedIndexOverflow,capacity,capacity};
    if(capacity>kMaxEntries || additional>kMaxEntries-capacity)
        return {Status::RefusedIndexOverflow,capacity,capacity};
    const auto minimum=capacity+additional;
    if(additional==0u || capacity>=minimum)
        return {Status::Unchanged,capacity,capacity};
    auto proposed=capacity;
    // Original 0x24106010: if capacity zero, seed to 4. Otherwise
    // double when growSize is zero, else increment by growSize,
    // repeating until new capacity >= old capacity + additional.
    while(proposed<minimum) {
        std::uint32_t next=0u;
        if(proposed==0u)next=4u;
        else if(growSize==0)next=2u*proposed;
        else next=proposed+static_cast<std::uint32_t>(growSize);
        if(next<=proposed || next>kMaxEntries)
            return {Status::RefusedIndexOverflow,capacity,capacity};
        proposed=next;
    }
    return {Status::Grown,capacity,proposed};
}
struct Node final {
    std::uint32_t token=0u;
    std::uint16_t prev=base::kInvalid,next=base::kInvalid;
};
static_assert(sizeof(Node)==base::kNativeNodeBytes);
struct DynamicList final {
    std::unique_ptr<Node[]> entries{};
    std::uint32_t capacity=0u;
    std::int32_t growSize=0;
    std::uint16_t head=base::kInvalid,tail=base::kInvalid,free=base::kInvalid;
    std::uint16_t count=0u,highwater=0u;
    explicit DynamicList(std::int32_t amount=0) noexcept:growSize(amount) {}
};
inline GrowthResult GrowStorage(DynamicList& s,std::uint32_t requested=1u) noexcept {
    const auto plan=GrowPolicy(s.capacity,s.growSize,requested);
    if(plan.status!=Status::Grown)return plan;
    auto ptr=std::unique_ptr<Node[]>(new(std::nothrow) Node[plan.after]);
    if(!ptr)return {Status::RefusedHostAllocation,s.capacity,s.capacity};
    for(std::uint32_t i=0u;i<s.highwater;++i)ptr[i]=s.entries[i];
    s.entries=std::move(ptr);
    s.capacity=plan.after;
    return plan;
}
inline base::Result Append(DynamicList& s,std::uint32_t token) noexcept {
    if(token==0u)return {base::Status::RefusedEmptyToken,base::kInvalid};
    std::uint16_t index=base::kInvalid;
    if(s.free!=base::kInvalid) {
        index=s.free;
        if(index>=s.highwater||!s.entries||
           s.entries[index].prev!=index||s.entries[index].token)
            return {base::Status::RefusedCorruptLinks,base::kInvalid};
        s.free=s.entries[index].next;
    } else {
        if(s.highwater==kMaxEntries)
            return {base::Status::RefusedCapacity,base::kInvalid};
        if(s.highwater>=s.capacity) {
            if(GrowStorage(s,1u).status!=Status::Grown)
                return {base::Status::RefusedCapacity,base::kInvalid};
        }
        index=s.highwater++;
    }
    auto& node=s.entries[index];
    node.token=token;
    node.prev=s.tail;
    node.next=base::kInvalid;
    if(s.tail!=base::kInvalid)s.entries[s.tail].next=index;
    else s.head=index;
    s.tail=index;
    ++s.count;
    return {base::Status::Inserted,index};
}
inline base::Result Remove(DynamicList& s,std::uint16_t index,
                            std::uint32_t token) noexcept {
    if(index>=s.highwater||index==base::kInvalid||!s.entries)
        return {base::Status::RefusedUnknownHandle,index};
    auto& n=s.entries[index];
    if(n.token==0u||n.prev==index||s.count==0u)
        return {base::Status::RefusedUnknownHandle,index};
    if(n.token!=token)return {base::Status::RefusedWrongToken,index};
    if(n.prev!=base::kInvalid &&
       (n.prev>=s.highwater||s.entries[n.prev].next!=index))
        return {base::Status::RefusedCorruptLinks,index};
    if(n.next!=base::kInvalid &&
       (n.next>=s.highwater||s.entries[n.next].prev!=index))
        return {base::Status::RefusedCorruptLinks,index};
    if(n.prev!=base::kInvalid)s.entries[n.prev].next=n.next;
    else s.head=n.next;
    if(n.next!=base::kInvalid)s.entries[n.next].prev=n.prev;
    else s.tail=n.prev;
    --s.count;
    n.token=0u;
    n.prev=index;
    n.next=s.free;
    s.free=index;
    return {base::Status::Removed,index};
}
inline bool Check(const DynamicList& s) noexcept {
    if(s.highwater>s.capacity||s.capacity>kMaxEntries||
       s.count>s.highwater)return false;
    if(s.highwater&&!s.entries)return false;
    std::uint16_t prev=base::kInvalid,index=s.head;
    std::size_t count=0u;
    while(index!=base::kInvalid) {
        if(index>=s.highwater||count++>=s.count)return false;
        const auto& n=s.entries[index];
        if(n.prev!=prev||n.token==0u||n.prev==index)return false;
        prev=index;index=n.next;
    }
    if(prev!=s.tail||count!=s.count)return false;
    index=s.free;count=0u;
    while(index!=base::kInvalid) {
        if(index>=s.highwater||count++>s.highwater)return false;
        const auto& n=s.entries[index];
        if(n.prev!=index||n.token!=0u)return false;
        index=n.next;
    }
    return true;
}
inline constexpr bool CanPublishRetailAllocators() noexcept{return false;}
static_assert(!CanPublishRetailAllocators());
}
