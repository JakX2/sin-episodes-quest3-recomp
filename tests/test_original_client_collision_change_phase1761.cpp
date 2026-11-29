#include "sin_compat/original_client_collision_change_phase1761.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <array>
#include <cstdio>
#include <cstdint>
#include <cstring>
namespace c=sin_compat::original_client_collision_change_phase1761;
struct Witness final {
    c::Host host{};
    std::array<std::uint8_t,1200u> entity{};
    std::array<std::uint8_t,c::kCollisionObjectBytes> collision{};
    std::array<c::Event,32u> events{};
    std::size_t count=0u;
    bool dirtySeen=false;
    static void Record(void* self,c::Event event) noexcept {
        auto& w=*static_cast<Witness*>(self);
        assert(w.count < w.events.size());
        const auto flags=c::Load32(w.entity.data()+c::kEntityDirtyFlagsOffset);
        assert((flags&c::kEntityDirtyMask)==c::kEntityDirtyMask);
        w.dirtySeen=true;
        w.events[w.count++]=event;
    }
    Witness() {
        entity.fill(0x5Au);
        collision.fill(0u);
        c::Store32(entity.data()+c::kEntityDirtyFlagsOffset,0xA0000001u);
        host={entity.data(),entity.size(),collision.data(),collision.size(),
              &Record,this};
    }
    void CheckPair(std::size_t previous) const {
        assert(count==previous+2u && dirtySeen);
        assert(events[previous]==c::Event::OriginalInvalidationRequest);
        assert(events[previous+1u]==c::Event::OriginalEnginePartitionRefreshRequest);
        assert((c::Load32(entity.data()+c::kEntityDirtyFlagsOffset)&0x14000u)==0x14000u);
    }
};
static std::uint32_t Bits(float f) {
    std::uint32_t v=0u;std::memcpy(&v,&f,4u);return v;
}
int main() {
    Witness w{};
    assert(c::Valid(w.host));
    assert(c::ApplySurroundType(w.host,0u)==c::Result::Unchanged);
    assert(w.count==0u);
    assert(c::ApplySurroundType(w.host,0xAABBCCDDu)==c::Result::Changed);
    w.CheckPair(0u);
    assert(c::Load32(w.collision.data()+0x28u)==0xAABBCCDDu);
    assert(w.collision[0x27u]==0u && w.collision[0x2cu]==0u);
    assert(c::ApplySurroundType(w.host,0xAABBCCDDu)==c::Result::Unchanged);
    assert(w.count==2u);
    assert(c::ApplyTriggerBloat(w.host,Bits(+0.f))==c::Result::Unchanged);
    assert(c::ApplyTriggerBloat(w.host,Bits(-0.f))==c::Result::Unchanged);
    assert(c::ApplyTriggerBloat(w.host,Bits(3.5f))==c::Result::Changed);
    w.CheckPair(2u);
    assert(c::Load32(w.collision.data()+0x30u)==Bits(3.5f));
    assert(w.collision[0x2fu]==0u);
    assert(c::ApplyTriggerBloat(w.host,Bits(3.5f))==c::Result::Unchanged);
    const std::uint32_t zeros[3]{Bits(-0.f),Bits(+0.f),Bits(-0.f)};
    assert(c::ApplySpecifiedVector(w.host,c::kSpecifiedMinsOffset,zeros)==c::Result::Unchanged);
    const std::uint32_t mins[3]{Bits(1.f),Bits(2.f),Bits(3.f)};
    assert(c::ApplySpecifiedVector(w.host,c::kSpecifiedMinsOffset,mins)==c::Result::Changed);
    w.CheckPair(4u);
    assert(c::ApplySpecifiedVector(w.host,c::kSpecifiedMinsOffset,mins)==c::Result::Unchanged);
    const std::uint32_t maxs[3]{Bits(-1.f),Bits(-2.f),Bits(-3.f)};
    assert(c::ApplySpecifiedVector(w.host,c::kSpecifiedMaxsOffset,maxs)==c::Result::Changed);
    w.CheckPair(6u);
    assert(c::Load32(w.collision.data()+0x34u)==Bits(1.f));
    assert(c::Load32(w.collision.data()+0x3cu)==Bits(3.f));
    assert(c::Load32(w.collision.data()+0x40u)==Bits(-1.f));
    assert(c::Load32(w.collision.data()+0x48u)==Bits(-3.f));
    assert(w.collision[0x4cu]==0u);
    const std::uint32_t nan=0x7FC00010u;
    assert(c::ApplyTriggerBloat(w.host,nan)==c::Result::Changed);
    w.CheckPair(8u);
    assert(c::ApplyTriggerBloat(w.host,nan)==c::Result::Changed);
    w.CheckPair(10u);
    const std::uint32_t nanvec[3]{nan,Bits(2.f),Bits(3.f)};
    assert(c::ApplySpecifiedVector(w.host,c::kSpecifiedMinsOffset,nanvec)==c::Result::Changed);
    w.CheckPair(12u);
    assert(c::ApplySpecifiedVector(w.host,c::kSpecifiedMinsOffset,nanvec)==c::Result::Changed);
    w.CheckPair(14u);
    const auto oldEntity=w.entity;
    const auto oldCollision=w.collision;
    const auto oldCount=w.count;
    c::Host invalid=w.host; invalid.collisionBytes=0x4bu;
    assert(c::ApplySpecifiedVector(invalid,c::kSpecifiedMinsOffset,mins)==c::Result::Refused);
    invalid=w.host; invalid.entityBytes=0x143u;
    assert(c::ApplySurroundType(invalid,5u)==c::Result::Refused);
    invalid=w.host; invalid.observer=nullptr;
    assert(c::ApplyTriggerBloat(invalid,Bits(7.f))==c::Result::Refused);
    assert(c::ApplySpecifiedVector(w.host,0x20u,mins)==c::Result::Refused);
    assert(w.entity==oldEntity && w.collision==oldCollision && w.count==oldCount);
    assert(!c::CanPublishRetailCollisionChangeProxies());
    std::printf("PASS Phase1761: four collision property change predicates, "
                "32-bit surround type write, x87 numeric equality/NaNs, "
                "%zu ordered host invalidation/refresh requests, "
                "strict invalid-host refusal; retail callbacks BLOCKED\n",w.count);
}
