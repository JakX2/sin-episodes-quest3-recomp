#include "sin_compat/original_client_collision_solidflags_phase1762.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
namespace sf=sin_compat::original_client_collision_solidflags_phase1762;
namespace c=sin_compat::original_client_collision_change_phase1761;
struct Witness final {
    std::array<std::uint8_t,1200u> owner{};
    std::array<std::uint8_t,64u> collision{};
    std::array<sf::Event,128u> events{};
    unsigned n=0u;
    std::uint16_t before=0u;
    sf::Host host{};
    Witness() {
        owner.fill(0x5Au);collision.fill(0xB6u);
        sf::Store16(collision.data()+sf::kFieldOffset,0u);
        c::Store32(owner.data()+c::kEntityDirtyFlagsOffset,0xA0000001u);
        host={owner.data(),owner.size(),collision.data(),collision.size(),Record,this};
    }
    static void Record(void* ptr,sf::Event e) noexcept {
        auto& self=*static_cast<Witness*>(ptr);
        assert(self.n<self.events.size());
        if(e==sf::Event::OriginalVirtualChangeRequest)
            assert(sf::Load16(self.collision.data()+sf::kFieldOffset)==self.before);
        else
            assert(sf::Load16(self.collision.data()+sf::kFieldOffset)!=self.before);
        if(e==sf::Event::OriginalCollisionInvalidationRequest ||
           e==sf::Event::OriginalEnginePartitionRefreshRequest)
            assert((c::Load32(self.owner.data()+c::kEntityDirtyFlagsOffset)&0x14000u)==0x14000u);
        self.events[self.n++]=e;
    }
    void Reset() {
        n=0u; before=sf::Load16(collision.data()+sf::kFieldOffset);
        c::Store32(owner.data()+c::kEntityDirtyFlagsOffset,0xA0000001u);
    }
    void Check(std::uint16_t to,unsigned count,
               bool needsRefresh,bool needsPhysics) {
        assert(sf::ApplySolidFlags(host,to)==sf::Result::Changed);
        assert(n==count);
        assert(events[0u]==sf::Event::OriginalVirtualChangeRequest);
        if(needsRefresh) {
            assert(events[1u]==sf::Event::OriginalCollisionInvalidationRequest);
            assert(events[2u]==sf::Event::OriginalEnginePartitionRefreshRequest);
        }
        if(needsPhysics)assert(events[count-1u]==sf::Event::OriginalDependentNotifyRequest);
        assert(sf::Load16(collision.data()+sf::kFieldOffset)==to);
        assert(collision[0x23u]==0xB6u && collision[0x26u]==0xB6u);
        assert(c::Load32(owner.data()+c::kEntityDirtyFlagsOffset)==
            (0xA0000001u | (needsRefresh?0x14000u:0u)));
        assert(sf::ApplySolidFlags(host,to)==sf::Result::Unchanged);
        assert(n==count);
    }
};
int main() {
    Witness w{};
    assert(sf::Valid(w.host));
    assert(sf::ApplySolidFlags(w.host,0u)==sf::Result::Unchanged && w.n==0u);
    w.Check(0x0001u,1u,false,false);
    w.Reset();w.Check(0x0005u,2u,false,true);
    w.Reset();w.Check(0x00C5u,3u,true,false);
    w.Reset();w.Check(0x00C1u,2u,false,true);
    w.Reset();w.Check(0x0005u,4u,true,true);
    w.Reset();w.Check(0x00C1u,4u,true,true);
    w.Reset();w.Check(0x01C1u,1u,false,false);
    w.Reset();w.Check(0x81C1u,1u,false,false);
    // Source truncates received DWORD to the low word.
    w.Reset();const auto old=w.before;
    assert(sf::ApplySolidFlags(w.host,0xABCD0000u|old)==sf::Result::Unchanged);
    assert(w.n==0u);
    // Exhaustively check 65535 possible single-state XOR masks.
    for(std::uint32_t delta=1;delta<=0xFFFFu;++delta) {
        w.Reset();const auto before=w.before;
        const auto after=static_cast<std::uint16_t>(before^delta);
        assert(sf::ApplySolidFlags(w.host,after)==sf::Result::Changed);
        const bool ref=(delta&sf::kCollisionRefreshBits)!=0u;
        const bool phy=(delta&sf::kPhysicsUpdateBits)!=0u;
        assert(w.n==1u+(ref?2u:0u)+(phy?1u:0u));
        assert(w.events[0u]==sf::Event::OriginalVirtualChangeRequest);
        if(ref) {
            assert(w.events[1u]==sf::Event::OriginalCollisionInvalidationRequest);
            assert(w.events[2u]==sf::Event::OriginalEnginePartitionRefreshRequest);
        }
        if(phy)assert(w.events[w.n-1u]==sf::Event::OriginalDependentNotifyRequest);
        assert(sf::Load16(w.collision.data()+sf::kFieldOffset)==after);
        assert(c::Load32(w.owner.data()+c::kEntityDirtyFlagsOffset)==
            (0xA0000001u | (ref?0x14000u:0u)));
        assert(w.collision[0x23u]==0xB6u && w.collision[0x26u]==0xB6u);
        assert(sf::ApplySolidFlags(w.host,after)==sf::Result::Unchanged);
    }
    w.Reset();
    const auto beforeOwner=w.owner;
    const auto beforeCollision=w.collision;
    sf::Host invalid=w.host;invalid.collisionBytes=0x25u;
    assert(sf::ApplySolidFlags(invalid,42u)==sf::Result::Refused);
    invalid=w.host;invalid.entityBytes=0x143u;
    assert(sf::ApplySolidFlags(invalid,42u)==sf::Result::Refused);
    invalid=w.host;invalid.observer=nullptr;
    assert(sf::ApplySolidFlags(invalid,42u)==sf::Result::Refused);
    assert(w.owner==beforeOwner && w.collision==beforeCollision && w.n==0u);
    assert(!sf::CanPublishRetailSolidFlagsProxy());
    std::printf("PASS Phase1762: 65535 solidflags transition masks, source 16-bit narrowing, "
                "pre-write +0x48 virtual event, independent 0xC0/0x04 branches, "
                "ordered collision/dependent requests, strict owner refusal; "
                "retail callback BLOCKED\n");
}
