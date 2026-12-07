#pragma once
#include "rules_consumers.hpp"
#include <array>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>

namespace sin_native_difficulty {

// Pair order matches original 0x222d6e70, offsets +0x14/+0x18
// in the 28-byte record. Keep semantic direction separate from difficulty
// labels: slot 0 for nonpositive parameter, slot 1 for positive.
using VariantPair = std::array<std::string,2>;

// Value-level reconstruction of CSE1Rules slot 99 (0x222d7180).
// Registry and original singleton mode are supplied by the host. A missing
// pair yields the current name. The original has no hard iteration cap;
// callers must provide a terminating chain/draw sequence.
template<class Contains,class Lookup,class Mode,class Draw>
std::string npc_variant(const Variables& v, std::string name,
                        Contains contains, Lookup lookup, Mode mode, Draw draw) {
    if (!contains(name)) return name;
    float threshold=v[6].current;
    if (mode()) threshold=static_cast<float>(
        static_cast<long double>(threshold)/v[6].wide1);
    bool admitted=chance(threshold,draw);
    const double factor=mode()?1.0:0.699999988079071;
    threshold=static_cast<float>(static_cast<long double>(threshold)*factor);
    // Direction is a fresh read AFTER the first probability draw.
    const std::size_t direction=v[6].current>0.f?1u:0u;
    if (!admitted) return name;
    for (;;) {
        auto check=lookup(name);
        if (!check || (*check)[direction]==name) return name;
        // Retail compares and retrieves through distinct registry lookups.
        auto replacement=lookup(name);
        if (replacement) name=(*replacement)[direction];
        if (!mode() || !chance(threshold,draw)) return name;
    }
}

// 0x222d4bd0 uses manager +8, not the accuracy parameter at index 12.
// Meaning of this separate probability is still unresolved.
inline float manager_probability(float measure) {
    const long double raw=static_cast<long double>(0.2f)-
        (static_cast<long double>(measure)-1.f)*0.3f;
    if(raw>0.5f) return 0.5f;
    const float rounded=static_cast<float>(raw);
    return rounded<0.2f?0.2f:rounded;
}
template<class Draw>
bool manager_probability_gate(float measure,Draw& draw) {
    return chance(manager_probability(measure),draw);
}

// 0x222d7ee0: three 32-bit retail name-pointer tokens folded to 16 bits.
// A null entity contributes zero; caller supplies the original empty-name
// token when a present entity's name pointer is null. Native addresses
// must NOT be cast to uint32_t. This models the original key arithmetic
// on abstract tokens rather than reproducing process-dependent addresses.
inline std::uint64_t spread_key(std::uint32_t npc,std::uint32_t weapon,
                                std::uint32_t target) {
    const auto fold=[](std::uint32_t x){return std::uint64_t((x^(x>>16))&0xffffu);};
    return fold(npc)|(fold(weapon)<<16)|(fold(target)<<32);
}

using Spread = std::array<float,3>;

// Cache hit returns stored vector BEFORE rule lookup or accuracy read.
// Actual KeyValues class/weapon/target lookup and invalidation events
// remain host responsibilities.
class SpreadCache {
public:
    template<class Lookup,class Missing>
    Spread get(const Variables& v,std::uint32_t npc,std::uint32_t weapon,
               std::uint32_t target,Lookup lookup,Missing missing) {
        const auto key=spread_key(npc,weapon,target);
        auto it=cache_.find(key);
        if(it!=cache_.end()) return it->second;
        auto rule=lookup();
        if(!rule) missing();
        constexpr float default_spread=0.1305299997329712f;
        const float scalar=static_cast<float>(static_cast<long double>(
            rule.value_or(default_spread))*v[12].current);
        const Spread vector{scalar,scalar,scalar};
        cache_.emplace(key,vector);
        return vector;
    }
    void clear() { cache_.clear(); } // host-directed, not an authenticated trigger
    std::size_t size() const { return cache_.size(); }
private:
    std::unordered_map<std::uint64_t,Spread> cache_;
};
} // namespace sin_native_difficulty
