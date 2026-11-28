#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

// Phase1751: HOST-OWNED portable 8B CUtlLinkedList-style renderable-index
// storage. This is grounded in the 2006 PE32 client full original source:
// 0x24106570 (154B index allocation), 0x24108680 (105B append) and
// 0x24106C20 (137B unlink). OnRemove 0x24108A70 pushes unlinked node to
// owner+0x18028 list +0x10 freeHead via node+6.
// Source node [DWORD renderable, WORD prev, WORD next] is exactly 8B.
// Source list +0x0C head, +0x0E tail, +0x10 free, +0x12 count,
// +0x14 highwater. Source real allocator growth 0x24106010 is still
// unimplemented: this model uses an explicit bounded host array and
// FAILS CLOSED at capacity rather than calling engine/native allocators.
// No retail SpatialPartition001 or game CBaseEntity memory is touched.
namespace sin_compat::original_client_renderable_list_phase1751 {
inline constexpr std::uint16_t kInvalid=0xFFFFu;
inline constexpr std::size_t kNativeNodeBytes=8u;
inline constexpr std::uint32_t kSourceAllocVA=0x24106570u;
inline constexpr std::uint32_t kSourceAppendVA=0x24108680u;
inline constexpr std::uint32_t kSourceUnlinkVA=0x24106C20u;
inline constexpr std::uint32_t kSourceManagerAddVA=0x241089D0u;
inline constexpr std::uint32_t kSourceManagerRemoveVA=0x24108A70u;
struct Node final {
    std::uint32_t renderableToken=0u;
    std::uint16_t previous=kInvalid;
    std::uint16_t next=kInvalid;
};
static_assert(sizeof(Node)==kNativeNodeBytes);
template<std::size_t Capacity> struct HostList final {
    static_assert(Capacity>0u && Capacity<kInvalid);
    std::array<Node,Capacity> slots{};
    std::uint16_t head=kInvalid, tail=kInvalid, freeHead=kInvalid;
    std::uint16_t count=0u, highwater=0u;
};
enum class Status:std::uint8_t {
    Inserted,Removed,RefusedEmptyToken,RefusedCapacity,
    RefusedUnknownHandle,RefusedWrongToken,RefusedCorruptLinks
};
struct Result final {Status status;std::uint16_t index;};
template<std::size_t N>
Result Append(HostList<N>& list,std::uint32_t token) noexcept {
    if(token==0u)return {Status::RefusedEmptyToken,kInvalid};
    std::uint16_t index=kInvalid;
    if(list.freeHead!=kInvalid) {
        index=list.freeHead;
        if(index>=list.highwater || index>=N)
            return {Status::RefusedCorruptLinks,kInvalid};
        const auto& node=list.slots[index];
        if(node.previous!=index || node.renderableToken!=0u)
            return {Status::RefusedCorruptLinks,kInvalid};
        list.freeHead=node.next;
    } else {
        if(list.highwater>=N || list.highwater==kInvalid)
            return {Status::RefusedCapacity,kInvalid};
        index=list.highwater++;
    }
    auto& node=list.slots[index];
    node.renderableToken=token;
    node.previous=list.tail;
    node.next=kInvalid;
    if(list.tail!=kInvalid)list.slots[list.tail].next=index;
    else list.head=index;
    list.tail=index;
    ++list.count;
    return {Status::Inserted,index};
}
template<std::size_t N>
Result Remove(HostList<N>& list,std::uint16_t index,
              std::uint32_t token) noexcept {
    if(index==kInvalid || index>=list.highwater || index>=N)
        return {Status::RefusedUnknownHandle,index};
    auto& node=list.slots[index];
    if(node.previous==index || node.renderableToken==0u ||
       list.count==0u)
        return {Status::RefusedUnknownHandle,index};
    if(node.renderableToken!=token)return {Status::RefusedWrongToken,index};
    const auto previous=node.previous,next=node.next;
    if(previous!=kInvalid &&
       (previous>=N || list.slots[previous].next!=index))
        return {Status::RefusedCorruptLinks,index};
    if(next!=kInvalid &&
       (next>=N || list.slots[next].previous!=index))
        return {Status::RefusedCorruptLinks,index};
    if(previous!=kInvalid)list.slots[previous].next=next;
    else list.head=next;
    if(next!=kInvalid)list.slots[next].previous=previous;
    else list.tail=previous;
    --list.count;
    node.renderableToken=0u;
    node.previous=index;
    node.next=list.freeHead;
    list.freeHead=index;
    return {Status::Removed,index};
}
template<std::size_t N>
bool Check(const HostList<N>& list) noexcept {
    if(list.highwater>N || list.count>list.highwater)return false;
    std::array<bool,N> visited{};
    std::uint16_t last=kInvalid,index=list.head;
    std::size_t observed=0u;
    while(index!=kInvalid) {
        if(index>=list.highwater || index>=N ||
           visited[index] || observed>=list.count)return false;
        visited[index]=true;
        const auto& node=list.slots[index];
        if(node.renderableToken==0u || node.previous!=last ||
           node.previous==index)return false;
        last=index;index=node.next;++observed;
    }
    if(observed!=list.count || last!=list.tail)return false;
    index=list.freeHead;observed=0u;
    while(index!=kInvalid) {
        if(index>=list.highwater || index>=N || visited[index] ||
           observed>=list.highwater)return false;
        visited[index]=true;
        const auto& node=list.slots[index];
        if(node.renderableToken!=0u || node.previous!=index)return false;
        index=node.next;++observed;
    }
    // A source unlink helper may temporarily leave an allocated node
    // detached before the caller pushes it onto the free stack.
    return true;
}
inline constexpr bool CanPublishRetailRenderableList() noexcept {return false;}
static_assert(!CanPublishRetailRenderableList());
}
