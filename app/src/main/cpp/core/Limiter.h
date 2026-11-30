#pragma once

#include "DspMath.h"

namespace ecunl {

// Brickwall peak limiter with instant attack and exponential release.
// Guarantees |output| <= ceiling once the detector has seen the sample,
// which is what the safety layer of the instrument relies on.
class Limiter {
public:
    void prepare(double sampleRate) {
        const double rate = sampleRate > 0.0 ? sampleRate : 48000.0;
        releaseCoefficient_ = static_cast<float>(std::exp(-1.0 / (rate * 0.080)));
        envelope_ = 0.0f;
    }

    void setCeilingDb(float db) {
        ceilingLinear_ = dbToGain(clampf(db, -24.0f, 0.0f));
    }

    float ceilingLinear() const { return ceilingLinear_; }

    void reset() { envelope_ = 0.0f; }

    float process(float input) {
        const float magnitude = std::fabs(input);
        if (magnitude > envelope_) {
            envelope_ = magnitude;
        } else {
            envelope_ = releaseCoefficient_ * envelope_ +
                        (1.0f - releaseCoefficient_) * magnitude;
        }

        if (envelope_ <= 1.0e-6f) {
            return input;
        }

        const float gain = std::min(1.0f, ceilingLinear_ / envelope_);
        return input * gain;
    }

private:
    float ceilingLinear_ = dbToGain(-1.0f);
    float envelope_ = 0.0f;
    float releaseCoefficient_ = 0.999f;
};

}  // namespace ecunl
