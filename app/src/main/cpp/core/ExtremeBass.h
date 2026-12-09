#pragma once

#include "DspMath.h"

namespace ecunl {

// Fonte de graves: senoide de afinação contínua, modulação de frequência e
// harmónicos. O objectivo é peso e movimento, não um baixo realista.
class ExtremeBass {
public:
    void prepare(double sampleRate) {
        sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;
        reset();
    }

    void prepare(double sampleRate, uint32_t seed) {
        sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;
        reset(seed);
    }

    void reset() {
        carrier_ = 0.0f;
        modulator_ = 0.0f;
        phase_ = 0.0;
    }

    void reset(uint32_t seed) {
        // Inicializa fase pseudoaleatória a partir da seed — isso decorrelaciona
        // as lanes graves sem alterar o timbre (mesma frequência, fase diferente).
        const double twoPi = 2.0f * kTwoPi;
        phase_ = static_cast<double>(seed) / static_cast<double>(UINT32_MAX) * twoPi;
        carrier_ = static_cast<float>(std::sin(phase_));
        modulator_ = 0.0f;
    }

    // 30–150 Hz.
    void setFrequency(float hz) { frequency_ = clampf(hz, 20.0f, 400.0f); }

    // 0 = senoide pura, 1 = FM agressiva.
    void setFm(float amount) { fm_ = clampf(amount, 0.0f, 1.0f); }

    // 0 = só fundamental, 1 = 2.º e 3.º harmónicos bem audíveis.
    void setHarmonics(float amount) { harmonics_ = clampf(amount, 0.0f, 1.0f); }

    float next() {
        const float twoPi = kTwoPi;
        const float increment = twoPi * frequency_ / static_cast<float>(sampleRate_);

        // Modulador a 1.5x: dá o movimento "metálico" típico do módulo.
        modulator_ += increment * 1.5f;
        if (modulator_ >= twoPi) {
            modulator_ -= twoPi;
        }
        const float modulation = std::sin(modulator_) * fm_ * 2.0f;

        carrier_ += increment * (1.0f + modulation);
        if (carrier_ >= twoPi) {
            carrier_ -= twoPi;
        } else if (carrier_ < 0.0f) {
            carrier_ += twoPi;
        }

        const float fundamental = std::sin(carrier_);
        const float second = std::sin(carrier_ * 2.0f) * 0.5f;
        const float third = std::sin(carrier_ * 3.0f) * 0.25f;

        const float shaped = fundamental + harmonics_ * (second + third);
        // Saturação suave: mantém o grave denso sem passar de ±1.
        return sanitize(std::tanh(shaped));
    }

private:
    double sampleRate_ = 48000.0;
    float frequency_ = 60.0f;
    float fm_ = 0.0f;
    float harmonics_ = 0.2f;
    float carrier_ = 0.0f;
    float modulator_ = 0.0f;
    double phase_ = 0.0;
};

}  // namespace ecunl
