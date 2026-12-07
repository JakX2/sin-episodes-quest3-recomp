#pragma once
#include <array>
#include <cstdint>
#include <limits>

namespace sin_retail_rng {
// Native value-level reconstruction. No retail object layout or vtable ABI.
class UniformStream {
public:
    void seed(std::int32_t value) noexcept {
        state_ = value > 0 ? -value : value;
        shuffle_value_ = 0;
    }
    std::int32_t next() noexcept {
        if (state_ <= 0 || shuffle_value_ == 0) {
            // Retail NEG INT_MIN wraps and then takes the signed <1 branch.
            state_ = state_ == std::numeric_limits<std::int32_t>::min()
                ? 1 : (state_ < 0 ? -state_ : 1);
            for (int j = 39; j >= 0; --j) {
                advance();
                if (j < 32) table_[static_cast<unsigned>(j)] = state_;
            }
            shuffle_value_ = table_[0];
        }
        advance();
        const auto j = static_cast<unsigned>(shuffle_value_) / 67108864u;
        shuffle_value_ = table_[j];
        table_[j] = state_;
        return shuffle_value_;
    }
    std::int32_t random_int(std::int32_t low, std::int32_t high) noexcept {
        const std::uint32_t width = static_cast<std::uint32_t>(high)
            - static_cast<std::uint32_t>(low) + 1u;
        if (width <= 1u || width - 1u > 0x7fffffffu) return low;
        const auto ceiling = 0x7fffffffu - (0x80000000u % width);
        std::uint32_t draw;
        do { draw = static_cast<std::uint32_t>(next()); } while (draw > ceiling);
        const auto bits = static_cast<std::uint32_t>(low) + draw % width;
        return static_cast<std::int32_t>(bits <= 0x7fffffffu
            ? static_cast<std::int64_t>(bits)
            : static_cast<std::int64_t>(bits) - 0x100000000LL);
    }
    float random_float(float low, float high) noexcept {
        // Original explicitly rounds the normalized draw to binary32.
        // Native double approximates final x87 expression; not an x87 emulator.
        float unit = static_cast<float>(static_cast<double>(next()) * 4.656612875245797e-10);
        if (static_cast<double>(unit) > 0.99999988) unit = 0.9999998807907104f;
        return static_cast<float>((static_cast<double>(high) - low) * unit + low);
    }
private:
    void advance() noexcept {
        state_ = static_cast<std::int32_t>(
            (static_cast<std::int64_t>(state_) * 16807) % 2147483647);
    }
    std::int32_t state_ = 0;
    std::int32_t shuffle_value_ = 0;
    std::array<std::int32_t, 32> table_{};
};

// Borrow a host-owned stream. Both game modules may share one stream when
// the host chooses to reproduce the retail process-global routing.
class EngineRandom001 {
public:
    explicit EngineRandom001(UniformStream& stream) noexcept : stream_(stream) {}
    void set_seed(std::int32_t) noexcept {} // retail engine slot 0 is RET 4
    float random_float(float low, float high) noexcept {
        return stream_.random_float(low, high);
    }
    std::int32_t random_int(std::int32_t low, std::int32_t high) noexcept {
        return stream_.random_int(low, high);
    }
private:
    UniformStream& stream_;
};
} // namespace sin_retail_rng
