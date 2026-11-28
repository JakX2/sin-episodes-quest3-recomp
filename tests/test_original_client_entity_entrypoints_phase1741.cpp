#include "sin_compat/original_client_entity_entrypoints_phase1741.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <array>
#include <cstdint>
#include <cstdio>
namespace p=sin_compat::original_client_entity_entrypoints_phase1741;
namespace r=p::reg;
std::uint32_t seed(std::size_t index,void*) noexcept {
    return static_cast<std::uint32_t>(index&0x7FFFu);
}
struct EventContext {
    std::array<p::Event,8> sequence{};
    std::array<std::uint32_t,8> tokens{},handles{};
    unsigned n=0u;
    const r::HostOwnedRegistry* list=nullptr;
    std::size_t expectedIndex=0u;
    bool inspectOccupied=true;
};
void record(p::Event event,std::uint32_t token,std::uint32_t handle,void* user) noexcept {
    auto& c=*static_cast<EventContext*>(user);
    assert(c.n<c.sequence.size());
    if(c.inspectOccupied)assert(c.list->slots[c.expectedIndex].entityToken==token);
    c.sequence[c.n]=event;
    c.tokens[c.n]=token;
    c.handles[c.n]=handle;
    ++c.n;
}
int main() {
    r::HostOwnedRegistry list{};
    EventContext c{};
    c.list=&list;c.expectedIndex=2u;
    assert(p::RemoveByPackedHandleOriginalSourceEntry(list,2u,record,&c).status==
           p::Status::RefusedUninitialized);
    assert(r::Init(list,seed).status==r::Status::InitializedInertRegistry);
    assert(p::AddNetworkableSourceEntry(list,2u,0x10010000u,0x1234,nullptr,&c).status==
           p::Status::RefusedMissingWitness);
    assert(list.activeCount==0u);
    auto add=p::AddNetworkableSourceEntry(list,2u,0x10010000u,0x1234,record,&c);
    assert(add.status==p::Status::AddedNetworkableInert);
    assert(add.affectedCurrentHandle==0x01234002u && add.sourceSlotIndex==2u);
    assert(c.n==2u && c.sequence[0]==p::Event::AssignRefEHandle &&
           c.sequence[1]==p::Event::OnAddEntity);
    assert(c.handles[0]==add.affectedCurrentHandle && c.handles[1]==add.affectedCurrentHandle);
    assert(r::Lookup(list,add.affectedCurrentHandle)==0x10010000u);
    c.n=0u;
    assert(p::RemoveByPackedHandleOriginalSourceEntry(list,0xFFFFFFFFu,record,&c).status==
           p::Status::RefusedEmptySlot);
    assert(p::RemoveByPackedHandleOriginalSourceEntry(list,add.affectedCurrentHandle,nullptr,&c).status==
           p::Status::RefusedMissingWitness);
    const auto removed=p::RemoveByPackedHandleOriginalSourceEntry(list,
        0x7FFF0002u,record,&c); // intentionally WRONG serial; source ignores it
    assert(removed.status==p::Status::RemovedBySourceIndexRegardlessOfSerial);
    assert(removed.affectedCurrentHandle==0x01234002u);
    assert(removed.sourceSlotIndex==2u);
    assert(c.n==2u && c.sequence[0]==p::Event::ClearRefEHandle &&
           c.sequence[1]==p::Event::OnRemoveEntity);
    assert(c.handles[0]==r::kInvalidHandle && c.handles[1]==0x01234002u);
    assert(c.tokens[0]==0x10010000u && c.tokens[1]==0x10010000u);
    assert(list.slots[2].serial==0x1235u && r::Lookup(list,add.affectedCurrentHandle)==0u);
    assert(list.activeCount==0u);
    // A strict host Remove on stale handle must continue refusing it.
    auto newAdd=p::AddNetworkableSourceEntry(list,2u,0x10020000u,-1,record,&c);
    assert(newAdd.status==p::Status::AddedNetworkableInert &&
           newAdd.affectedCurrentHandle==0x01235002u);
    assert(r::Remove(list,add.affectedCurrentHandle).status==r::Status::RefusedStaleOrMissingHandle);
    // The retail RemoveEntity wrapper DOES remove that new occupant if
    // someone passes the old stale handle. Preserve the dangerous native
    // behavior in this explicitly named simulation, nowhere else.
    c.n=0u;
    assert(p::RemoveByPackedHandleOriginalSourceEntry(list,add.affectedCurrentHandle,
        record,&c).status==p::Status::RemovedBySourceIndexRegardlessOfSerial);
    assert(c.handles[1]==newAdd.affectedCurrentHandle);
    assert(list.slots[2].serial==0x1236u);
    // Non-networkable source path takes first free index 2049, calls
    // SetRefEHandle then OnAddEntity and requeues at free-tail on removal.
    c.n=0u;c.expectedIndex=2049u;
    auto client=p::AddNonNetworkableSourceEntry(list,0x10030000u,record,&c);
    assert(client.status==p::Status::AddedNonNetworkableInert);
    assert(client.sourceSlotIndex==2049u && list.freeCount==2046u);
    assert(c.n==2u && c.sequence[0]==p::Event::AssignRefEHandle &&
           c.sequence[1]==p::Event::OnAddEntity);
    c.n=0u;
    assert(p::RemoveByPackedHandleOriginalSourceEntry(list,
        client.affectedCurrentHandle,record,&c).status==
        p::Status::RemovedBySourceIndexRegardlessOfSerial);
    assert(c.n==2u && c.sequence[0]==p::Event::ClearRefEHandle &&
           c.sequence[1]==p::Event::OnRemoveEntity);
    assert(list.freeTail==2049 && list.freeCount==2047u);
    assert(list.slots[2049].serial==(2049u+1u));
    assert(!p::CanDispatchRetailEntityCallbacks());
    std::puts("PASS Phase1741 original 32B/181B/18B public entity entrypoints: "
              "two source event calls per insert/remove, 12-bit index-only "
              "stale-handle removal, networkable/nonnetworkable lifecycles, "
              "strict host Remove preserved and native callbacks BLOCKED");
}
