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
        const float diff = target_ - current_;
        // Se o alvo e' zero e o valor corrente estiver abaixo do limiar de ruido de float,
        // force zero exato para evitar residuos nos testes DSP.
        if (target_ == 0.0f && std::fabs(current_) < 5.0e-6f) {
            current_ = 0.0f;
            return current_;
        }
        // Abaixo deste valor o alvo e' inaudivel em qualquer ganho; assenta
        // exatamente para que settled() seja determinista.
        if (std::fabs(diff) < kEpsilon) {
            current_ = target_;
            return current_;
        }
        const float previous = current_;
        current_ += diff * coefficient_;
        // Num float de 32 bits o incremento pode ficar abaixo da resolucao do
        // valor atual e o smoother ficaria preso para sempre a meio caminho.
        if (current_ == previous) {
            current_ = target_;
        }
        return current_;
    }

    bool settled() const { return current_ == target_; }

private:
    static constexpr float kEpsilon = 5.0e-6f;
    float coefficient_ = 0.001f;
    float current_ = 0.0f;
    float target_ = 0.0f;
};

}  // namespace ecunl
