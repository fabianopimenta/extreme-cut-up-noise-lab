#pragma once

#include <cstdint>
#include <algorithm>
#include "DspMath.h"

namespace ecunl {

// Cut-Up Engine (Fase 3): Máquina de estados estocástica que fragmenta o fluxo
// sonoro em rajadas (bursts) alternadas com vácuos de silêncio absoluto (0.0f).
// Regra de ouro: Sem smoothing nem crossfade (hard discontinuity / estalo de fita).
class CutUpEngine {
public:
    void prepare(double sampleRate) {
        sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;
        reset(0xCAFE1234u);
    }

    void prepare(double sampleRate, uint32_t seed) {
        sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;
        reset(seed);
    }

    void reset(uint32_t seed) {
        state_ = seed == 0u ? 0xCAFE1234u : seed;
        isBurst_ = true;
        counter_ = 0;
        durationSamples_ = static_cast<int>(0.050 * sampleRate_);
    }

    void setEnabled(bool enabled) {
        enabled_ = enabled;
    }

    void setDensity(float density) {
        density_ = clampf(density, 0.0f, 1.0f);
    }

    void setProbability(float prob) {
        probability_ = clampf(prob, 0.0f, 1.0f);
    }

    float process() {
        if (!enabled_) {
            return 1.0f;
        }

        if (counter_ > 0) {
            --counter_;
            return isBurst_ ? 1.0f : 0.0f;
        }

        // Vácuo/rajada expirou: avança para o próximo estado (hard discontinuity).
        advance();
        return isBurst_ ? 1.0f : 0.0f;
    }

private:
    // Xorshift32 PRNG + máquina de estados: decide se entramos em burst
    // (ganho 1.0) ou silêncio absoluto (ganho 0.0), sem qualquer rampa.
    void advance() {
        state_ ^= state_ << 13;
        state_ ^= state_ >> 17;
        state_ ^= state_ << 5;
        const float rnd = static_cast<float>(static_cast<int32_t>(state_)) * 2.3283064365386963e-10f;
        const float norm = (rnd + 1.0f) * 0.5f; // 0..1

        if (isBurst_) {
            // Transição para silêncio (vácuo estocástico)
            isBurst_ = false;
            // Vácuos de 30ms a 450ms modulados por probabilidade e densidade
            const float silenceMs = 30.0f + 420.0f * (1.0f - density_ * probability_);
            durationSamples_ = static_cast<int>((silenceMs * 0.001f) * sampleRate_ * (0.5f + norm));
        } else {
            // Transição para rajada (burst)
            isBurst_ = true;
            // Rajadas de 12ms a 90ms
            const float burstMs = 12.0f + 78.0f * density_;
            durationSamples_ = static_cast<int>((burstMs * 0.001f) * sampleRate_ * (0.5f + norm));
        }

        if (durationSamples_ < 1) {
            durationSamples_ = 1;
        }
        counter_ = durationSamples_;
    }

    double sampleRate_ = 48000.0;
    uint32_t state_ = 0xCAFE1234u;
    bool enabled_ = false;
    float density_ = 0.5f;
    float probability_ = 0.5f;
    bool isBurst_ = true;
    int counter_ = 0;
    int durationSamples_ = 2400;
};

} // namespace ecunl
