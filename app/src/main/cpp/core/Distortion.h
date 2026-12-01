#pragma once

#include "DspMath.h"

namespace ecunl {

// Estágio de distorção com cinco modelos e mistura seca/molhada.
// O ganho de entrada é compensado no fim para que subir o drive mude o timbre
// sem mudar o volume percebido.
class Distortion {
public:
    enum Type {
        kClean = 0,
        kSoft = 1,
        kHard = 2,
        kFold = 3,
        kAsymmetric = 4,
        kCrush = 5,
    };

    void prepare(double sampleRate) {
        sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;
        reset();
    }

    void reset() {
        held_ = 0.0f;
        holdCounter_ = 0;
    }

    void setType(int type) { type_ = type < kClean || type > kCrush ? kClean : type; }

    // 0..1 mapeado para ganho 1..40.
    void setDrive(float drive) { drive_ = clampf(drive, 0.0f, 1.0f); }

    void setMix(float mix) { mix_ = clampf(mix, 0.0f, 1.0f); }

    float process(float input) {
        const float dry = input;
        float wet = dry;

        switch (type_) {
            case kSoft: {
                const float gain = 1.0f + drive_ * 39.0f;
                wet = std::tanh(dry * gain) / (1.0f + drive_ * 2.0f);
                break;
            }
            case kHard: {
                const float gain = 1.0f + drive_ * 39.0f;
                wet = clampf(dry * gain, -1.0f, 1.0f) * 0.7f;
                break;
            }
            case kFold: {
                const float gain = 1.0f + drive_ * 12.0f;
                // Dobra por senoide: repete sem descontinuidade em qualquer
                // amplitude, ao contrário de um fold linear.
                wet = std::sin(dry * gain * kPi * 0.5f) * 0.8f;
                break;
            }
            case kAsymmetric: {
                const float gain = 1.0f + drive_ * 29.0f;
                const float biased = dry * gain + 0.25f;
                wet = (std::tanh(biased) - std::tanh(0.25f)) * 0.9f;
                break;
            }
            case kCrush: {
                // Redução de bits e de taxa em simultâneo.
                const float bits = 16.0f - drive_ * 13.0f;
                const float steps = std::pow(2.0f, bits);
                const int hold = 1 + static_cast<int>(drive_ * 24.0f);
                if (--holdCounter_ <= 0) {
                    holdCounter_ = hold;
                    held_ = std::round(dry * steps) / steps;
                }
                wet = held_;
                break;
            }
            default:
                wet = dry;
                break;
        }

        const float mixed = dry * (1.0f - mix_) + wet * mix_;
        return sanitize(clampf(mixed, -4.0f, 4.0f));
    }

private:
    double sampleRate_ = 48000.0;
    int type_ = kClean;
    float drive_ = 0.0f;
    float mix_ = 0.0f;
    float held_ = 0.0f;
    int holdCounter_ = 0;
};

}  // namespace ecunl
