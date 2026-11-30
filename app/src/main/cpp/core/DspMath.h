#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ecunl {

inline constexpr double kPi = 3.14159265358979323846;
inline constexpr float kTwoPi = 6.28318530717958647692f;

inline float clampf(float value, float lo, float hi) {
    return std::min(hi, std::max(lo, value));
}

inline float sanitize(float value) {
    return std::isfinite(value) ? value : 0.0f;
}

inline float dbToGain(float db) {
    return std::pow(10.0f, db * 0.05f);
}

inline float gainToDb(float gain) {
    return 20.0f * std::log10(std::max(gain, 1.0e-9f));
}

}  // namespace ecunl
