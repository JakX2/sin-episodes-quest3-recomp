#pragma once
#include <cstdint>
#include <limits>

namespace sin_native_difficulty {

// Semantic state, NOT the original CDynamicDifficulty memory layout.
struct Timing {
    float next_decision = 0.f;
    float seconds_between = 120.f;
    float seconds_in_combat = 10.f;
    float next_combat = 0.f;
    std::int32_t sped_up = 0;
    bool can_make_decision = false;
};

// Only the timing tail of 0x222ba360. The mode byte is supplied by the host.
inline void configure_timing(Timing& s, bool accelerated) {
    s.seconds_between = accelerated ? 20.f : 120.f;
    s.seconds_in_combat = accelerated ? 5.f : 10.f;
    s.next_decision = s.seconds_between;
    s.next_combat = s.seconds_in_combat;
}

// 0x222ba420. Refresh can change the pending permission flag; read it
// after the callback, not before. Caller owns state and callback lifetime.
template<class Refresh>
bool admit(Timing& s, float now, Refresh refresh) {
    if (!(s.next_decision <= now)) return false;
    double delay = s.seconds_between;
    if (s.sped_up > 0) {
        --s.sped_up;
        delay *= 0.5;
    }
    s.next_decision = static_cast<float>(delay + now);
    refresh(s);
    if (!s.can_make_decision) return false;
    s.can_make_decision = false;
    return true;
}

// Repeated in 0x222bbbd0 and 0x222b9e80. Numeric channel and decision
// identifiers are retained; no inferred advisor enum names.
constexpr int filtered_decision(int channel, int expected, int proposed) {
    if (channel == 4 || channel == 5) return proposed;
    if ((expected < 2 && proposed < 2 && expected <= proposed) ||
        (expected > 2 && proposed > 2 && expected >= proposed)) return 2;
    return proposed;
}

struct CandidateFlags {
    bool at_least_two; // original +0x8c
    bool below_two;    // original +0x8d
};

// Read live inputs per channel; publish flags after all six callbacks.
// The callback implements the still-unreconstructed 0x222baf30.
template<class ReadExpected, class ReadProposal, class Build>
CandidateFlags scan_candidates(ReadExpected expected, ReadProposal proposal, Build build) {
    CandidateFlags flags{true,true};
    for (int channel = 0; channel < 6; ++channel) {
        const int raw = proposal(channel);
        const int decision = (channel == 4 || channel == 5)
            ? raw : filtered_decision(channel, expected(), raw);
        if (!build(channel, decision)) {
            if (decision < 2) flags.below_two = false;
            else flags.at_least_two = false;
        }
    }
    return flags;
}

struct DeathSample {
    std::int32_t flailing_deaths = 0;
    float next_sample = 0.f; // +0x2c
    float previous_measure = 0.f; // +0x34; exact metric not established
};

// 0x222b9350: strict comparisons, native signed wrap for INT_MIN - 1.
inline void decay_deaths(DeathSample& s, float now, float measure) {
    if (!(now > s.next_sample)) return;
    if (measure > s.previous_measure) {
        if (s.flailing_deaths == std::numeric_limits<std::int32_t>::min())
            s.flailing_deaths = std::numeric_limits<std::int32_t>::max();
        else if (s.flailing_deaths > 0) --s.flailing_deaths;
        else s.flailing_deaths = 0;
    }
    s.previous_measure = measure;
    s.next_sample = static_cast<float>(static_cast<double>(now) + 60.0);
}

// Original 0x222bc0e0 coordinator. Stages are mandatory host operations,
// not implementations of the opaque original callees.
enum class Stage {
    evaluate_previous, clear_pending_slots, build_candidates,
    select_adjustments, clear_candidates, record_decisions, report
};
template<class Refresh, class RunStage>
bool tick(Timing& s, float now, Refresh refresh, RunStage run) {
    if (!admit(s, now, refresh)) return false;
    run(Stage::evaluate_previous);
    run(Stage::clear_pending_slots);
    run(Stage::build_candidates);
    run(Stage::select_adjustments);
    run(Stage::clear_candidates);
    run(Stage::record_decisions);
    run(Stage::report);
    return true;
}
} // namespace sin_native_difficulty
