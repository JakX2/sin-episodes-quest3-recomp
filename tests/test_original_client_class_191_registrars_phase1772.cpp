#include "sin_compat/original_client_class_191_registrars_phase1772.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
namespace source=sin_compat::original_client_class_191_registrars_phase1772;
int main() {
    using source::Family;
    source::HostDirectClassList<source::kAuthenticatedDirectRegistrars> host{};
    assert(host.GetAllClassesHostOnly()==0u);
    for(std::size_t i=0u;i<host.records.size();++i) {
        const auto simple=i<source::kSimplePrependCount;
        auto& s=host.specs[i];
        s.family=simple?Family::StaticSimple21:Family::InlineConstructor61;
        // Synthetically increasing CRT ordinals, not original VAs.
        s.crtOrdinal=static_cast<std::uint16_t>(i*7u+1u);
        s.sourceAddress=0x50000000u+static_cast<std::uint32_t>(24u*i);
        s.creator=(i%3u==0u)?0u:0x24000000u+
            static_cast<std::uint32_t>(i*32u+0x1000u);
        s.eventCreator=s.creator==0u?0x240B0000u+
            static_cast<std::uint32_t>(i*32u):0u;
        s.networkName=0x24276000u+static_cast<std::uint32_t>(i*16u);
        s.recvTable=0x24323000u+static_cast<std::uint32_t>(i*20u);
        host.records[i].classId=static_cast<std::int32_t>(i+99u);
        if(simple){
            host.records[i].creator=s.creator;
            host.records[i].eventCreator=s.eventCreator;
            host.records[i].networkName=s.networkName;
            host.records[i].recvTable=s.recvTable;
        }
        assert(source::Valid(s));
    }
    std::uint32_t prior=0u;
    for(std::size_t i=0u;i<host.records.size();++i) {
        assert(host.TryRegister(i));
        assert(host.records[i].next==prior);
        assert(host.GetAllClassesHostOnly()==host.specs[i].sourceAddress);
        assert(host.records[i].creator==host.specs[i].creator &&
               host.records[i].eventCreator==host.specs[i].eventCreator &&
               host.records[i].networkName==host.specs[i].networkName &&
               host.records[i].recvTable==host.specs[i].recvTable);
        assert(host.records[i].classId==static_cast<std::int32_t>(i+99u));
        prior=host.specs[i].sourceAddress;
    }
    assert(host.registered==191u);
    // The original global getter just returns head. Traverse the
    // synthetic 191 linked nodes and verify no lost/duplicated members.
    std::array<bool,source::kAuthenticatedDirectRegistrars> seen{};
    std::uint32_t address=host.GetAllClassesHostOnly();
    std::size_t seenCount=0u;
    while(address!=0u) {
        assert(address>=host.specs[0].sourceAddress);
        const auto delta=address-host.specs[0].sourceAddress;
        assert(delta%24u==0u);
        const auto index=static_cast<std::size_t>(delta/24u);
        assert(index<seen.size() && !seen[index]);
        seen[index]=true;
        address=host.records[index].next;
        ++seenCount;
    }
    assert(seenCount==191u);
    const auto head=host.GetAllClassesHostOnly();
    assert(!host.TryRegister(0u));
    assert(!host.TryRegister(191u));
    assert(host.GetAllClassesHostOnly()==head);
    // The test host refuses a fabricated, duplicate or out-of-CRT-order
    // record. The original source itself may not validate these.
    source::HostDirectClassList<2u> test{};
    test.specs[0]={Family::InlineConstructor61,40u,0x50002000u,
        0x24010000u,0u,0x24277000u,0x24335000u};
    test.specs[1]={Family::InlineConstructor61,20u,0x50002018u,
        0x24010010u,0u,0x24277010u,0x24335020u};
    assert(test.TryRegister(0u));
    assert(!test.TryRegister(1u));
    assert(test.GetAllClassesHostOnly()==0x50002000u);
    test.specs[1].crtOrdinal=41u;
    test.specs[1].sourceAddress=0x50002000u;
    assert(!test.TryRegister(1u));
    test.specs[1].sourceAddress=0u;
    assert(!test.TryRegister(1u));
    test.specs[1].sourceAddress=0x50002018u;
    test.specs[1].creator=0u;
    assert(!test.TryRegister(1u));
    assert(!source::CanPublishRetail191ClassHead());
    std::puts("PASS Phase1772 191 test-only class registrations: "
       "66 source 21B preinitialized descriptors + 125 source 61B "
       "inline constructors, CRT-ordered prepend chain, classId "
       "preservation and strict duplicate/invalid/order refusal; "
       "retail VClient011.slot5 and game networking BLOCKED");
}