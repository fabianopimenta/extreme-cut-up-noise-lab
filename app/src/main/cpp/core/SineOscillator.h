#pragma once

#include "DspMath.h"

namespace ecunl {

class SineOscillator {
public:
    void prepare(double sampleRate) {
        sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;
        phase_ = 0.0f;
    }

    void reset() { phase_ = 0.0f; }

    void setFrequency(float hz) {
        frequency_ = clampf(hz, 1.0f, 20000.0f);
    }

    float frequency() const { return frequency_; }

    float process() {
        const float value = std::sin(phase_);
        phase_ += kTwoPi * frequency_ / static_cast<float>(sampleRate_);
        if (phase_ >= kTwoPi) {
            phase_ -= kTwoPi;
        }
        return value;
    }

private:
    double sampleRate_ = 48000.0;
    float frequency_ = 60.0f;
    float phase_ = 0.0f;
};

}  // namespace ecunl
