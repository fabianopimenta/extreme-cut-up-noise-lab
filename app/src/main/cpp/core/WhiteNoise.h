#pragma once

#include <cstdint>

namespace ecunl {

// Uniform white noise in [-1, 1] using xorshift32. Deterministic per seed,
// allocation-free and safe to call from the audio thread.
class WhiteNoise {
public:
    explicit WhiteNoise(uint32_t seed = 0x9E3779B9u) : state_(seed == 0 ? 0x9E3779B9u : seed) {}

    void seed(uint32_t value) { state_ = value == 0 ? 0x9E3779B9u : value; }

    float process() {
        state_ ^= state_ << 13;
        state_ ^= state_ >> 17;
        state_ ^= state_ << 5;
        return static_cast<float>(state_) * (2.0f / 4294967295.0f) - 1.0f;
    }

private:
    uint32_t state_;
};

}  // namespace ecunl
