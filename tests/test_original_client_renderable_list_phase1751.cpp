#include "sin_compat/original_client_renderable_list_phase1751.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace r=sin_compat::original_client_renderable_list_phase1751;
int main() {
    r::HostList<4u> list{};
    assert(r::Check(list));
    assert(r::Append(list,0u).status==r::Status::RefusedEmptyToken);
    const auto h0=r::Append(list,0x1000u);
    const auto h1=r::Append(list,0x2000u);
    const auto h2=r::Append(list,0x3000u);
    assert(h0.status==r::Status::Inserted&&h0.index==0u);
    assert(h1.status==r::Status::Inserted&&h1.index==1u);
    assert(h2.status==r::Status::Inserted&&h2.index==2u);
    assert(list.count==3u&&list.highwater==3u);
    assert(list.head==0u&&list.tail==2u);
    assert(list.slots[0].next==1u&&list.slots[1].previous==0u);
    assert(list.slots[1].next==2u&&list.slots[2].previous==1u);
    assert(r::Check(list));
    assert(r::Remove(list,1u,0xABCDu).status==r::Status::RefusedWrongToken);
    assert(r::Remove(list,r::kInvalid,0x2000u).status==r::Status::RefusedUnknownHandle);
    assert(r::Remove(list,1u,0x2000u).status==r::Status::Removed);
    assert(list.count==2u&&list.slots[0].next==2u);
    assert(list.slots[2].previous==0u&&list.freeHead==1u);
    assert(list.slots[1].previous==1u);
    assert(r::Check(list));
    const auto reused=r::Append(list,0x4000u);
    assert(reused.status==r::Status::Inserted&&reused.index==1u);
    assert(list.highwater==3u&&list.freeHead==r::kInvalid);
    assert(list.tail==1u&&list.slots[1].previous==2u);
    assert(r::Check(list));
    assert(r::Remove(list,0u,0x1000u).status==r::Status::Removed);
    assert(r::Remove(list,2u,0x3000u).status==r::Status::Removed);
    assert(r::Remove(list,1u,0x4000u).status==r::Status::Removed);
    assert(list.count==0u&&list.head==r::kInvalid&&list.tail==r::kInvalid);
    assert(r::Check(list));
    const auto x=r::Append(list,5u);
    const auto y=r::Append(list,6u);
    const auto z=r::Append(list,7u);
    const auto w=r::Append(list,8u);
    assert(x.index==1u&&y.index==2u&&z.index==0u&&w.index==3u);
    assert(r::Append(list,9u).status==r::Status::RefusedCapacity);
    assert(list.count==4u&&list.highwater==4u);
    assert(r::Check(list));
    assert(r::Remove(list,3u,8u).status==r::Status::Removed);
    assert(r::Remove(list,3u,8u).status==r::Status::RefusedUnknownHandle);
    assert(!r::CanPublishRetailRenderableList());
    std::puts("PASS Phase1751 original 8B renderable-list HOST model: "
              "16-bit head/tail/free/highwater, source node offsets "
              "+4/+6, middle/edge unlink, free-index recycling, "
              "wrong token and out-of-capacity refusal; retail dynamic "
              "memory allocator remains BLOCKED");
}
