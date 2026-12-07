#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace sin_native_difficulty {

// Values recovered from original 0x22521d84, accessed by 0x222c0700.
// Out-of-range levels are outside the original table's valid domain.
inline constexpr std::array<float,5> decision_multipliers{15.f,12.f,0.f,18.f,20.f};
inline float candidate_weight(float base_weight, std::size_t level) {
    return base_weight * decision_multipliers.at(level);
}

struct Candidate {
    int channel;
    int adjustment;
    float advisor_value;
    float weight;
};

// Value-level model of 0x222bf540, 0x222bf3c0 and the reset at
// 0x222bf510. No retail vector layout or pointer ownership is assumed.
class WeightedCandidates {
public:
    void append(Candidate c) {
        slots_.emplace_back(c);
        total_ = static_cast<float>(static_cast<double>(total_) + c.weight);
    }
    template<class Draw>
    std::optional<Candidate> pop(Draw&& draw) {
        // Original draws even if the candidate list is empty.
        const float threshold = draw(0.f, total_);
        // The retail accumulator stays in x87 registers during the scan.
        // long double is an approximation on hosts with other FP formats.
        long double cumulative = 0;
        for (auto& slot : slots_) {
            if (!slot) continue;
            cumulative += slot->weight;
            if (static_cast<long double>(threshold) <= cumulative) {
                auto selected = slot;
                total_ = static_cast<float>(static_cast<double>(total_) - slot->weight);
                slot.reset();
                return selected;
            }
        }
        return std::nullopt;
    }
    void clear() {
        total_ = 0.f;
        slots_.clear();
    }
    float total() const noexcept { return total_; }
    std::size_t slots() const noexcept { return slots_.size(); }
private:
    std::vector<std::optional<Candidate>> slots_;
    float total_ = 0.f;
};

// 0x222bb0b0: consume a candidate regardless of application success.
// Rejects do not occupy a pending slot. On success, re-read the filtered
// decision before recording. Record owns allocation/publication; a null
// record on allocation failure still consumes one of the two attempts.
// This models ordering, not the opaque adjustment or 32-byte record data.
template<class Draw, class ReadDecision, class Apply, class Record>
std::size_t select_two(WeightedCandidates& pool, Draw draw,
                       ReadDecision read_decision, Apply apply, Record record) {
    std::size_t accepted = 0;
    while (accepted < 2) {
        auto candidate = pool.pop(draw);
        if (!candidate) break;
        if (!apply(candidate->adjustment, read_decision(candidate->channel)))
            continue;
        const int live = read_decision(candidate->channel);
        record(accepted, *candidate, live);
        ++accepted;
    }
    return accepted;
}

} // namespace sin_native_difficulty
