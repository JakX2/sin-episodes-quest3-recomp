#include "sin_compat/original_client_baseentity_handle_receive_phase1770.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace h=sin_compat::original_client_baseentity_handle_receive_phase1770;
static std::uint32_t Read32(const void* ptr) {
    std::uint32_t value=0u;
    std::memcpy(&value,ptr,4u);
    return value;
}
// Independent reference for the source x86 SAR11/SHL12 32-bit behavior.
// After the SHL12 the top 11 arithmetic-sign extension bits disappear.
static std::uint32_t Reference(std::uint32_t v) {
    if(v==0x001fffffu)return 0xffffffffu;
    const auto index=v & 0x7ffu;
    const auto serialPortion=(v & 0xfffff800u)<<1u;
    return serialPortion|index;
}
int main() {
    std::array<std::uint8_t,h::kSyntheticOwnerBytes> owner{};
    assert(h::kFields.size()==3u);
    for(const auto& item:h::kFields)
        assert(h::BySlot(item.baseSlot)==&item);
    const std::uint32_t boundary[]{
        0u,1u,0x7feu,0x7ffu,0x800u,0x801u,
        0x0ffffeu,0x0fffffu,0x100000u,
        0x1ffffeu,0x1fffffu,0x200000u,
        0x7fffffffu,0x80000000u,0xfffffffeu,0xffffffffu
    };
    for(const auto raw:boundary)
       assert(h::DecodeNetworkHandle(raw)==Reference(raw));
    assert(h::DecodeNetworkHandle(0x1fffffu)==0xffffffffu);
    assert(h::DecodeNetworkHandle(0x800u)==0x1000u);
    assert(h::DecodeNetworkHandle(0xffffffffu)==0xfffff7ffu);
    std::uint64_t cases=0u;
    // Exhaustively validate the 21-bit canonical network handle space,
    // including the source's singular 0x001FFFFF invalid sentinel.
    for(std::uint32_t raw=0;raw<0x200000u;++raw) {
        const auto expected=Reference(raw);
        assert(h::DecodeNetworkHandle(raw)==expected);
        // Probe one source slot per value; check ALL three periodically.
        const auto& item=h::kFields[raw%h::kFields.size()];
        owner.fill(0x6Au);
        const auto prev=owner[item.offset-1u];
        const auto next=owner[item.offset+4u];
        assert(h::TryApply(item.baseSlot,raw,owner.data(),owner.size()));
        assert(Read32(owner.data()+item.offset)==expected);
        assert(owner[item.offset-1u]==prev &&
               owner[item.offset+4u]==next);
        assert(owner[0u]==0x6Au && owner[owner.size()-1u]==0x6Au);
        ++cases;
    }
    for(const auto& item:h::kFields) {
        owner.fill(0x3Fu);
        const auto value=0xE2A3B4C5u;
        assert(h::TryApply(item.baseSlot,value,owner.data(),owner.size()));
        assert(Read32(owner.data()+item.offset)==Reference(value));
        for(std::size_t k=0;k<owner.size();++k)
            if(k<item.offset || k>=item.offset+4u)
                assert(owner[k]==0x3Fu);
        const auto snapshot=owner;
        assert(!h::TryApply(item.baseSlot,value,nullptr,owner.size()));
        assert(!h::TryApply(item.baseSlot,value,owner.data(),
                            item.offset+3u));
        assert(!h::TryApply(item.baseSlot,value,owner.data(),
                            owner.size()+1u));
        assert(owner==snapshot);
    }
    owner.fill(0x6Au);
    for(unsigned slot=0u;slot<24u;++slot)
        if(!h::BySlot(slot))
            assert(!h::TryApply(slot,0xAABBCCDDu,
                                owner.data(),owner.size()));
    assert(h::BySlot(24u)==nullptr);
    assert(!h::CanPublishRetailHandleProxies());
    std::printf("PASS Phase1770 %llu source network-handle cases: 11-bit "
                "index, 12-bit host serial shift, 0x1FFFFF->0xFFFFFFFF "
                "invalid mapping, 3 exact BaseEntity DWORD destinations, "
                "strict owner refusal and adjacent-byte preservation; "
                "retail network BLOCKED\n",
                static_cast<unsigned long long>(cases));
}
