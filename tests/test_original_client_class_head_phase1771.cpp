#include "sin_compat/original_client_class_head_phase1771.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
namespace src=sin_compat::original_client_class_head_phase1771;

int main() {
    src::ClientClassRecord constructed{};
    std::uint32_t head=0x70001000u;
    constructed.classId=42;
    src::SourceConstructorShape(constructed,0x70002000u,
        0x240FC920u,0u,0x242965F4u,0x2433F3FCu,head);
    assert(head==0x70002000u);
    assert(constructed.creator==0x240FC920u &&
           constructed.eventCreator==0u &&
           constructed.networkName==0x242965F4u &&
           constructed.recvTable==0x2433F3FCu &&
           constructed.next==0x70001000u &&
           constructed.classId==42);
    // 66 independently source-authenticated simple constructor slots.
    // Order here is SYNTHETIC and intentionally not claimed as CRT order.
    src::HostStaticClassHead<src::kAuthenticatedSimpleStaticRegistrars> classes{};
    assert(classes.GetAllClassesSourceShape()==0u);
    for(std::size_t i=0u;i<classes.records.size();++i) {
        const auto address=0x50000000u+
            static_cast<std::uint32_t>(24u*i);
        classes.sourceAddresses[i]=address;
        classes.records[i].creator=0x24000000u+
            static_cast<std::uint32_t>(i*32u);
        classes.records[i].networkName=0x24276000u+
            static_cast<std::uint32_t>(i*32u);
        classes.records[i].recvTable=0x24330000u+
            static_cast<std::uint32_t>(i*32u);
        classes.records[i].classId=0;
    }
    for(std::size_t i=0u;i<classes.records.size();++i) {
        const auto previousHead=classes.GetAllClassesSourceShape();
        const auto oldId=classes.records[i].classId;
        assert(classes.TryPrepend(i));
        assert(classes.GetAllClassesSourceShape()==
               classes.sourceAddresses[i]);
        assert(classes.records[i].next==previousHead);
        assert(classes.records[i].classId==oldId);
    }
    std::uint32_t current=classes.GetAllClassesSourceShape();
    std::size_t count=0u;
    std::array<bool,src::kAuthenticatedSimpleStaticRegistrars> seen{};
    while(current!=0u) {
        const auto first=classes.sourceAddresses[0];
        assert(current>=first);
        const auto delta=current-first;
        assert(delta%24u==0u);
        const auto index=static_cast<std::size_t>(delta/24u);
        assert(index<seen.size() && !seen[index]);
        seen[index]=true;
        assert(classes.records[index].creator!=0u);
        assert(classes.records[index].networkName!=0u);
        assert(classes.records[index].recvTable!=0u);
        current=classes.records[index].next;
        ++count;
    }
    assert(count==src::kAuthenticatedSimpleStaticRegistrars);
    const auto oldHead=classes.GetAllClassesSourceShape();
    assert(!classes.TryPrepend(0u));
    assert(!classes.TryPrepend(classes.records.size()));
    assert(classes.GetAllClassesSourceShape()==oldHead);
    src::HostStaticClassHead<2u> invalid{};
    invalid.sourceAddresses[0u]=0x12340000u;
    invalid.sourceAddresses[1u]=0x12340000u;
    assert(!invalid.TryPrepend(0u));
    invalid.sourceAddresses[1u]=0u;
    assert(invalid.TryPrepend(0u));
    assert(!invalid.TryPrepend(1u));
    assert(invalid.GetAllClassesSourceShape()==0x12340000u);
    assert(!src::CanPublishRetailClassHead());
    std::printf("PASS Phase1771 original VClient011.slot5 and source "
        "24B ClientClass prepend geometry: %zu synthetic static "
        "registration nodes, reverse link order, class ID preservation, "
        "duplicate/NULL refusal; source 66 registrations witnessed, "
        "actual CRT order and game engine BLOCKED\n",count);
}
