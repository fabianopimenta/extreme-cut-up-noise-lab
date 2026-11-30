#pragma once

#include <cmath>

namespace ecunl {

// One-pole parameter smoother. Prevents zipper noise on every gain/level change
// and gives the engine its start/stop fades without allocating.
class SmoothedValue {
public:
    void prepare(double sampleRate, float milliseconds) {
        const double rate = sampleRate > 0.0 ? sampleRate : 48000.0;
        const double time = milliseconds > 0.0 ? milliseconds / 1000.0 : 0.001;
        const float coefficient = static_cast<float>(1.0 - std::exp(-1.0 / (rate * time)));
        coefficient_ = coefficient > 0.0f && coefficient < 1.0f ? coefficient : 0.001f;
    }

    void reset(float value) {
        current_ = value;
        target_ = value;
    }

    void setTarget(float value) { target_ = value; }

    float target() const { return target_; }

    float current() const { return current_; }

    float next() {
        current_ += (target_ - current_) * coefficient_;
        if (std::fabs(target_ - current_) < 1.0e-6f) {
            current_ = target_;
        }
        return current_;
    }

    bool settled() const { return current_ == target_; }

private:
    float coefficient_ = 0.001f;
    float current_ = 0.0f;
    float target_ = 0.0f;
};

}  // namespace ecunl
