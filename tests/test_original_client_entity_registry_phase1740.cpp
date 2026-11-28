#include "sin_compat/original_client_entity_registry_phase1740.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
namespace r=sin_compat::original_client_entity_registry_phase1740;
struct SeedContext { std::size_t count=0u; };
std::uint32_t serial(std::size_t index,void* context) noexcept {
    auto& c=*static_cast<SeedContext*>(context);
    assert(index==c.count);
    ++c.count;
    return static_cast<std::uint32_t>(index*7u+0x8001u);
}
void CheckChain(const r::HostOwnedRegistry& reg,bool freeList) {
    const auto count=freeList?reg.freeCount:reg.activeCount;
    std::int32_t index=freeList?reg.freeHead:reg.activeHead;
    std::int32_t previous=-1;
    std::uint32_t observed=0u;
    while(index>=0) {
        assert(static_cast<std::size_t>(index)<r::kSlots);
        assert(observed<count);
        const auto& slot=reg.slots[static_cast<std::size_t>(index)];
        assert(slot.previous==previous);
        if(freeList)assert(slot.entityToken==0u);
        else assert(slot.entityToken!=0u);
        ++observed;
        previous=index;
        index=slot.next;
    }
    assert(observed==count);
    assert(previous==(freeList?reg.freeTail:reg.activeTail));
}
int main() {
    r::HostOwnedRegistry reg{};
    SeedContext seed{};
    assert(r::AddNetworkable(reg,0u,0x10002000u).status==r::Status::RefusedUninitialized);
    assert(r::Init(reg,nullptr,&seed).status==r::Status::RefusedNoSerialSource);
    assert(r::Init(reg,serial,&seed).status==r::Status::InitializedInertRegistry);
    assert(seed.count==r::kSlots);
    assert(reg.activeCount==0u && reg.freeCount==2047u);
    assert(reg.freeHead==2049 && reg.freeTail==4095);
    assert(reg.slots[2048].entityToken==0u && reg.slots[2048].next==-1);
    assert(reg.slots[0].serial==1u);
    assert(reg.slots[4095].serial==((4095u*7u+0x8001u)&r::kSerialMask));
    CheckChain(reg,true);
    assert(r::Init(reg,serial,&seed).status==r::Status::RefusedAlreadyInitialized);
    assert(seed.count==r::kSlots);
    const auto n0=r::AddNetworkable(reg,0u,0x10002000u,0x1234);
    assert(n0.status==r::Status::AddedInertEntity);
    assert(n0.sourceHandleBits==0x01234000u);
    assert(r::Lookup(reg,n0.sourceHandleBits)==0x10002000u);
    assert(r::AddNetworkable(reg,0u,0x10003000u).status==r::Status::RefusedOccupiedSlot);
    assert(r::AddNetworkable(reg,2048u,0x10003000u).status==r::Status::RefusedInvalidIndex);
    assert(r::AddNetworkable(reg,5u,0u).status==r::Status::RefusedInvalidEntityToken);
    assert(r::AddNetworkable(reg,5u,0x10003000u,0x8000).status==r::Status::RefusedInvalidSerial);
    assert(r::AddNetworkable(reg,5u,0x10003000u,-2).status==r::Status::RefusedInvalidSerial);
    const auto n2=r::AddNetworkable(reg,2u,0x10004000u);
    assert(n2.status==r::Status::AddedInertEntity);
    assert(r::HandleIndex(n2.sourceHandleBits)==2u);
    assert(r::HandleSerial(n2.sourceHandleBits)==reg.slots[2].serial);
    assert(reg.activeHead==0 && reg.activeTail==2 && reg.activeCount==2u);
    CheckChain(reg,false);
    const auto c1=r::AddNonNetworkable(reg,0x10005000u);
    const auto c2=r::AddNonNetworkable(reg,0x10006000u);
    assert(c1.status==r::Status::AddedInertEntity);
    assert(c2.status==r::Status::AddedInertEntity);
    assert(r::HandleIndex(c1.sourceHandleBits)==2049u);
    assert(r::HandleIndex(c2.sourceHandleBits)==2050u);
    assert(reg.activeCount==4u && reg.freeCount==2045u);
    CheckChain(reg,true);
    CheckChain(reg,false);
    assert(r::Remove(reg,0xFFFFFFFFu).status==r::Status::RefusedStaleOrMissingHandle);
    assert(r::Remove(reg,n0.sourceHandleBits).status==r::Status::RemovedInertEntity);
    assert(r::Lookup(reg,n0.sourceHandleBits)==0u);
    assert(reg.slots[0].serial==0x1235u);
    assert(r::Remove(reg,n0.sourceHandleBits).status==r::Status::RefusedStaleOrMissingHandle);
    assert(reg.activeHead==2 && reg.activeTail==2050);
    assert(r::Remove(reg,c1.sourceHandleBits).status==r::Status::RemovedInertEntity);
    assert(reg.freeTail==2049 && reg.freeCount==2046u);
    assert(reg.activeCount==2u);
    const auto reused=r::AddNonNetworkable(reg,0x10007000u);
    assert(reused.status==r::Status::AddedInertEntity);
    assert(r::HandleIndex(reused.sourceHandleBits)==2051u);
    assert(r::Lookup(reg,c1.sourceHandleBits)==0u);
    CheckChain(reg,true);
    CheckChain(reg,false);
    const auto last=r::AddNetworkable(reg,2047u,0x10008000u,0x7FFF);
    assert(last.status==r::Status::AddedInertEntity);
    assert(r::Remove(reg,last.sourceHandleBits).status==r::Status::RemovedInertEntity);
    assert(reg.slots[2047].serial==0u);
    assert(!r::CanPublishRetailEntityRegistry());
    std::puts("PASS Phase1740 native CBaseEntityList host registry: 4096x16B slots, "
              "2047 free slots from index2049, packed serial handles, "
              "networkable/nonnetworkable lifecycles, stale-handle rejection, "
              "serial wrap, active/free links; original engine callbacks blocked");
}
