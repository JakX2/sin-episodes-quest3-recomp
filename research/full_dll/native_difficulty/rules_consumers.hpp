#pragma once
#include "adjustment_reference.hpp"
#include <cmath>
#include <cstdint>
#include <limits>

namespace sin_native_difficulty {

// Semantic CSE1Rules consumers, not a native implementation of the
// retail vtable. Parameter names/indices come from adjustment_reference.
using Variables = std::array<Variable,14>;

inline float outgoing_damage(const Variables& v, float damage) {
    return static_cast<float>(static_cast<long double>(v[1].current)*damage);
}
inline float incoming_damage(const Variables& v, float damage, std::uint32_t flags) {
    if ((flags & 0x80024021u) != 0) return damage;
    return static_cast<float>(static_cast<long double>(v[0].current)*damage);
}
inline float ammo_scale(const Variables& v) { return v[2].current; }
inline float firing_delay(const Variables& v,float base) {
    return static_cast<float>(static_cast<long double>(base)+v[11].current);
}

// The original ordered nonzero check rejects both +/-0 and unordered
// values before calling RandomFloat. It compares abs(threshold) >= draw.
template<class Draw>
bool chance(float threshold, Draw& draw) {
    if (threshold==0.f || std::isnan(threshold)) return false;
    return draw(0.f,1.f)<=std::fabs(threshold);
}

// Original forced counter is tested for ordered nonzero, not positive.
// Consume one via original wide-bounds mutation even if it reports no
// significant change. No ordinary probability draw on this path.
template<class Draw>
bool health_kit(Variables& v, Draw& draw) {
    if (v[3].current!=0.f && !std::isnan(v[3].current)) {
        apply_delta(v[3],-1.f,true);
        return true;
    }
    return chance(v[4].current,draw);
}

template<class Draw>
bool secondary_fire(const Variables& v, Draw& draw) { return chance(v[5].current,draw); }
template<class Draw>
bool wears_helmet(const Variables& v, Draw& draw) { return chance(v[8].current,draw); }
template<class Draw>
bool helmet_shot_off(const Variables& v, Draw& draw) { return chance(v[9].current,draw); }
template<class Draw>
bool takes_cover(const Variables& v, Draw& draw) { return chance(v[10].current,draw); }

inline std::int32_t step_spawn(std::int32_t n,bool increase) {
    // x86 ADD/SUB wrap, not signed C++ overflow.
    if(increase) return n==std::numeric_limits<std::int32_t>::max()
        ? std::numeric_limits<std::int32_t>::min() : n+1;
    return n==std::numeric_limits<std::int32_t>::min()
        ? std::numeric_limits<std::int32_t>::max() : n-1;
}
template<class Draw>
std::int32_t spawn_quantity(const Variables& v,std::int32_t n,Draw& draw) {
    const float sampled=v[7].current;
    if(!chance(sampled,draw)) return n;
    // Original re-reads this parameter after the RNG call.
    return step_spawn(n,v[7].current>0.f);
}
template<class Draw>
bool mobility(const Variables& v,float factor,Draw& draw) {
    const float threshold=static_cast<float>(static_cast<long double>(v[13].current)*factor*0.2f);
    return chance(threshold,draw);
}

} // namespace sin_native_difficulty
