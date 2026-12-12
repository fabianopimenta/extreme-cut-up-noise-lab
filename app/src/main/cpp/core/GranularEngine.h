#pragma once

#include <cmath>
#include <cstdint>
#include <algorithm>
#include "DspMath.h"

namespace ecunl {

class GranularEngine {
public:
    static constexpr int kBufferSize = 65536; // potencia de 2, ~1.36 s @ 48 kHz
    static constexpr int kBufferMask = kBufferSize - 1;
    static constexpr int kMaxGrains = 8;

    struct Grain {
        double readPos = 0.0;
        int counter = 0;
        int totalSamples = 0;
        float rate = 1.0f;
        float gain = 0.7f;
        bool active = false;
    };

    GranularEngine() = default;

    void prepare(double sampleRate) {
        sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;
        reset();
    }

    void reset() {
        writeHead_ = 0;
        triggerCounter_ = 0;
        std::fill(std::begin(bufferL_), std::end(bufferL_), 0.0f);
        std::fill(std::begin(bufferR_), std::end(bufferR_), 0.0f);
        for (int i = 0; i < kMaxGrains; ++i) {
            grainsL_[i] = Grain{};
            grainsR_[i] = Grain{};
        }
        rng_ = 0xC0FFEE12u; // 32-bit valido
    }

    void setGrainSizeMs(float ms) { grainSizeMs_ = clampf(ms, 10.0f, 500.0f); }
    void setGrainDensity(float density) { grainDensity_ = clampf(density, 1.0f, 40.0f); }
    void setPitchSpread(float semitones) { pitchSpread_ = clampf(semitones, 0.0f, 2.0f); }
    void setPositionSpray(float spray) { positionSpray_ = clampf(spray, 0.0f, 1.0f); }
    void setGrainMix(float mix) { grainMix_ = clampf(mix, 0.0f, 1.0f); }

    // Processa com trigger euclidiano: dispara grain apenas na borda de subida
    // (rising edge) do pulso, nunca durante todo o estado ativo. Isso evita
    // estourar o limite de vozes e gerar zumbido metalico continuo.
    void process(float& left, float& right, bool euclideanTrigger = false) {
        // Grava continuamente no ring buffer para engate instantaneo sem silencio inicial
        bufferL_[writeHead_] = left;
        bufferR_[writeHead_] = right;
        writeHead_ = (writeHead_ + 1) & kBufferMask;

        if (grainMix_ <= 0.0f) return;

        // Deteccao de borda de subida: dispara apenas quando o pulso euclidiano
        // sobe de falso para verdadeiro (rising edge).
        bool euclideanEdge = euclideanTrigger && !prevEuclidean_;
        prevEuclidean_ = euclideanTrigger;

        // Trigger estocastico (densidade) OU trigger euclidiano na borda
        bool trigger = euclideanEdge;
        if (!trigger) {
            const int triggerInterval = std::max(1, static_cast<int>(sampleRate_ / grainDensity_));
            triggerCounter_++;
            if (triggerCounter_ >= triggerInterval) {
                triggerCounter_ = 0;
                trigger = true;
            }
        }

        if (trigger) {
            spawnGrain(grainsL_);
            spawnGrain(grainsR_);
        }

        float granularL = 0.0f;
        float granularR = 0.0f;
        int activeL = 0, activeR = 0;

        for (int i = 0; i < kMaxGrains; ++i) {
            if (grainsL_[i].active) {
                granularL += processGrain(grainsL_[i], bufferL_);
                ++activeL;
            }
            if (grainsR_[i].active) {
                granularR += processGrain(grainsR_[i], bufferR_);
                ++activeR;
            }
        }

        // Normalizacao suave por sqrt(N) para preservar energia sem bombear volume
        if (activeL > 1) granularL /= std::sqrt(static_cast<float>(activeL));
        if (activeR > 1) granularR /= std::sqrt(static_cast<float>(activeR));

        left = left * (1.0f - grainMix_) + granularL * grainMix_;
        right = right * (1.0f - grainMix_) + granularR * grainMix_;
    }

private:
    void spawnGrain(Grain* grains) {
        for (int i = 0; i < kMaxGrains; ++i) {
            if (!grains[i].active) {
                const int grainSamples = std::max(16, static_cast<int>(grainSizeMs_ * 0.001 * sampleRate_));

                // Pitch spread simetrico em semitons [-pitchSpread_, +pitchSpread_]
                float semitoneOffset = nextBipolar() * pitchSpread_;
                float rate = std::pow(2.0f, semitoneOffset / 12.0f);

                // Garante margem segura atras do writeHead_ mesmo quando rate > 1.0
                double requiredSpan = static_cast<double>(grainSamples) * std::max(1.0f, rate) + 4.0;
                double maxSprayBack = static_cast<double>(kBufferSize / 2) * static_cast<double>(positionSpray_) * nextUnipolar();
                double startPos = static_cast<double>(writeHead_) - requiredSpan - maxSprayBack;

                while (startPos < 0.0) startPos += static_cast<double>(kBufferSize);

                grains[i] = Grain{
                    .readPos = startPos,
                    .counter = grainSamples,
                    .totalSamples = grainSamples,
                    .rate = rate,
                    .gain = 0.8f,
                    .active = true
                };
                return;
            }
        }
    }

    float processGrain(Grain& grain, const float* buffer) {
        // Envelope retangular com fade-in/out linear de 5 samples (~0.1 ms
        // @ 48 kHz) para preservar transientes secos sem clicar.
        constexpr int kFadeSamples = 5;
        const int elapsed = grain.totalSamples - grain.counter;
        float env = 1.0f;
        if (elapsed < kFadeSamples) {
            env = static_cast<float>(elapsed) / static_cast<float>(kFadeSamples);
        } else if (grain.counter < kFadeSamples) {
            env = static_cast<float>(grain.counter) / static_cast<float>(kFadeSamples);
        }

        int idx0 = static_cast<int>(grain.readPos) & kBufferMask;
        int idx1 = (idx0 + 1) & kBufferMask;
        float frac = static_cast<float>(grain.readPos - std::floor(grain.readPos));

        float sample = buffer[idx0] + frac * (buffer[idx1] - buffer[idx0]);
        sample *= env * grain.gain;

        grain.readPos += static_cast<double>(grain.rate);
        if (grain.readPos >= static_cast<double>(kBufferSize)) {
            grain.readPos -= static_cast<double>(kBufferSize);
        }

        grain.counter--;
        if (grain.counter <= 0) {
            grain.active = false;
        }
        return sample;
    }

    // Retorna [0.0f, 1.0f]
    float nextUnipolar() {
        rng_ ^= rng_ << 13;
        rng_ ^= rng_ >> 17;
        rng_ ^= rng_ << 5;
        return static_cast<float>(rng_) * 2.3283064365386963e-10f;
    }

    // Retorna [-1.0f, +1.0f]
    float nextBipolar() {
        return nextUnipolar() * 2.0f - 1.0f;
    }

    static constexpr float kPi = 3.14159265358979323846f;

    double sampleRate_ = 48000.0;
    float bufferL_[kBufferSize] = {};
    float bufferR_[kBufferSize] = {};
    int writeHead_ = 0;
    int triggerCounter_ = 0;
    Grain grainsL_[kMaxGrains];
    Grain grainsR_[kMaxGrains];
    uint32_t rng_ = 0xC0FFEE12u;
    bool prevEuclidean_ = false; // para deteccao de rising edge do sequencer euclidiano

    float grainSizeMs_ = 80.0f;
    float grainDensity_ = 12.0f;
    float pitchSpread_ = 0.2f;
    float positionSpray_ = 0.3f;
    float grainMix_ = 0.0f;
};

} // namespace ecunl
