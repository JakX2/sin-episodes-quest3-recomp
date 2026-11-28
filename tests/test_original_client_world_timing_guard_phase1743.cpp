#include "sin_compat/original_client_world_timing_guard_phase1743.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
namespace t=sin_compat::original_client_world_timing_guard_phase1743;
namespace v=t::v;
std::uint32_t bits(float f) {std::uint32_t raw=0;std::memcpy(&raw,&f,4);return raw;}
int main() {
    std::array<std::uint8_t,1200u> owner{};
    constexpr std::uint32_t ownerToken=0x10002000u;
    v::Store32LE(owner.data(),t::kExpectedPrimaryWorldVtableVA);
    owner[0x2E8u]=1u; // explicit guarded source branch, NOT actual game state claim
    t::ObservedGlobals globals{1,bits(0.015f),0u};
    const auto snapshot=owner;
    auto call=[&](std::uint32_t mask=2u,const t::EngineWitnesses& obs={}) {
        return t::ComputeSourceGuardedNetworkTime(owner.data(),owner.size(),
                                                  ownerToken,mask,globals,obs);
    };
    assert(t::ComputeSourceGuardedNetworkTime(nullptr,owner.size(),ownerToken,2u,
        globals).status==t::Status::RefusedNull);
    assert(t::ComputeSourceGuardedNetworkTime(owner.data(),owner.size()-1u,ownerToken,2u,
        globals).status==t::Status::RefusedTruncatedOwner);
    assert(t::ComputeSourceGuardedNetworkTime(owner.data(),owner.size(),0x240c88e0u,2u,
        globals).status==t::Status::RefusedUnsafeOwnerToken);
    assert(call().status==t::Status::ComputedSourceTickInterval);
    assert(call().rawFloatBits==bits(0.015f) && call().nativeTickMultiplier==1u);
    globals.originalClientLocalControlWord=1u;
    assert(call().rawFloatBits==bits(0.03f) && call().nativeTickMultiplier==2u);
    globals.maxClients=2;
    assert(call().rawFloatBits==bits(0.015f) && call().nativeTickMultiplier==1u);
    globals.maxClients=1;
    for(const auto scalar:{0.001f,0.5f,1.0f,0.015f}) {
        globals.tickIntervalFloatBits=bits(scalar);
        assert(call().rawFloatBits==bits(scalar*2.0f));
        globals.originalClientLocalControlWord=0u;
        assert(call().rawFloatBits==bits(scalar));
        globals.originalClientLocalControlWord=1u;
    }
    globals.tickIntervalFloatBits=0u;
    assert(call().status==t::Status::RefusedBadGlobalsInterval);
    globals.tickIntervalFloatBits=0x7f800000u;
    assert(call().status==t::Status::RefusedBadGlobalsInterval);
    globals.tickIntervalFloatBits=0x7fc00000u;
    assert(call().status==t::Status::RefusedBadGlobalsInterval);
    globals.tickIntervalFloatBits=bits(0.015f);
    owner[0x2E8u]=0u;
    assert(call().status==t::Status::BlockedWorldVirtual1A0Unobserved);
    t::EngineWitnesses witnesses{t::ObservedBool::True,t::ObservedBool::NotObserved};
    assert(call(2u,witnesses).status==t::Status::ComputedSourceTickInterval);
    witnesses.sourceWorldVirtual1A0=t::ObservedBool::False;
    globals.maxClients=2;
    assert(call(2u,witnesses).status==t::Status::BlockedNativeCacheClockAndHelper);
    globals.maxClients=1;
    assert(call(2u,witnesses).status==t::Status::BlockedClientStateVirtual134Unobserved);
    witnesses.sourceClientStateVirtual134=t::ObservedBool::True;
    assert(call(2u,witnesses).status==t::Status::BlockedNativeCacheClockAndHelper);
    witnesses.sourceClientStateVirtual134=t::ObservedBool::False;
    assert(call(2u,witnesses).status==t::Status::BlockedNativeCacheClockAndHelper);
    owner[0x470u]=1u;
    assert(call(2u,witnesses).status==t::Status::ComputedSourceTickInterval);
    owner[0x470u]=0u;owner[0x471u]=1u;
    assert(call(1u,witnesses).status==t::Status::ComputedSourceTickInterval);
    assert(call(2u,witnesses).status==t::Status::BlockedNativeCacheClockAndHelper);
    owner[0x470u]=1u;
    assert(call(2u,witnesses).status==t::Status::ComputedSourceTickInterval);
    assert(!t::CanPublishRetailInterpolatedTime());
    assert(snapshot[0x2e8u]==1u);
    std::puts("PASS Phase1743 complete source-guarded 362B timing fast branches: "
              "29B helper multiplier, bit-exact 1/2 intervals, 0x2E8 and "
              "source 0x470/0x471 flags, blocked engine x87 slow path");
}
