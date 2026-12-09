#pragma once

#include <cstdint>

#include "DspMath.h"

namespace ecunl {

// Gerador de ruído com três cores e um gate de densidade.
//
// O ruído é determinístico (xorshift32) para que os testes de host e uma
// gravação possam ser reproduzidos com a mesma seed.
class NoisePlethora {
public:
    enum Color {
        kWhite = 0,
        kPink = 1,
        kBrown = 2,
    };

    void prepare(double sampleRate) {
        sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;
        reset(kDefaultSeed);
    }

    void prepare(double sampleRate, uint32_t seed) {
        sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;
        reset(seed);
    }

    void reset(uint32_t seed) {
        state_ = seed == 0u ? kDefaultSeed : seed;
        pink_[0] = pink_[1] = pink_[2] = pink_[3] = pink_[4] = pink_[5] = pink_[6] = 0.0f;
        brown_ = 0.0f;
        gateOpen_ = true;
        gateCounter_ = 0;
    }

    void setColor(int color) { color_ = color < kWhite || color > kBrown ? kWhite : color; }

    // 0 = silêncio quase total (grãos raros), 1 = ruído contínuo.
    void setDensity(float density) { density_ = clampf(density, 0.0f, 1.0f); }

    float next() {
        const float white = whiteSample();
        const float colored = colorSample(white);
        return colored * gate();
    }

private:
    float whiteSample() {
        state_ ^= state_ << 13;
        state_ ^= state_ >> 17;
        state_ ^= state_ << 5;
        return static_cast<float>(static_cast<int32_t>(state_)) * 2.3283064365386963e-10f;
    }

    float colorSample(float white) {
        switch (color_) {
            case kPink: {
                // Kellet, versão económica: seis pólos mais um resíduo branco.
                pink_[0] = 0.99886f * pink_[0] + white * 0.0555179f;
                pink_[1] = 0.99332f * pink_[1] + white * 0.0750759f;
                pink_[2] = 0.96900f * pink_[2] + white * 0.1538520f;
                pink_[3] = 0.86650f * pink_[3] + white * 0.3104856f;
                pink_[4] = 0.55000f * pink_[4] + white * 0.5329522f;
                pink_[5] = -0.7616f * pink_[5] - white * 0.0168980f;
                const float pink = pink_[0] + pink_[1] + pink_[2] + pink_[3] + pink_[4] +
                                   pink_[5] + pink_[6] + white * 0.5362f;
                pink_[6] = white * 0.115926f;
                return pink * 0.11f;
            }
            case kBrown: {
                // Integrador com fuga: o passa-baixo dá o -6 dB/oitava.
                brown_ = 0.998f * brown_ + 0.02f * white;
                return sanitize(brown_ * 3.0f);
            }
            default:
                return white * 0.6f;
        }
    }

    float gate() {
        if (density_ >= 0.999f) {
            gateOpen_ = true;
            return 1.0f;
        }
        if (density_ <= 0.001f) {
            return 0.0f;
        }

        if (gateCounter_ > 0) {
            --gateCounter_;
            return gateOpen_ ? 1.0f : 0.0f;
        }

        // Decide o próximo grão: abre com probabilidade igual à densidade.
        const float roll = (whiteSample() + 1.0f) * 0.5f;
        gateOpen_ = roll < density_;
        // 2 a 18 ms por grão, aleatório.
        const float lengthSeconds = 0.002f + 0.016f * ((whiteSample() + 1.0f) * 0.5f);
        gateCounter_ = static_cast<int>(lengthSeconds * static_cast<float>(sampleRate_));
        if (gateCounter_ < 1) {
            gateCounter_ = 1;
        }
        return gateOpen_ ? 1.0f : 0.0f;
    }

    static constexpr uint32_t kDefaultSeed = 0x5EED1234u;

    double sampleRate_ = 48000.0;
    uint32_t state_ = kDefaultSeed;
    int color_ = kWhite;
    float density_ = 1.0f;
    float pink_[7] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    float brown_ = 0.0f;
    bool gateOpen_ = true;
    int gateCounter_ = 0;
};

}  // namespace ecunl
