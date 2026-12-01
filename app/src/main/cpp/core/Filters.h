#pragma once

#include "DspMath.h"

namespace ecunl {

// TPT state-variable filter (topology-preserving transform, a.k.a. ZDF SVF).
// Escolhido em vez de biquad direct-form porque continua estável quando o
// cutoff é modulado a alta velocidade, que é o uso normal neste instrumento.
class Svf {
public:
    void prepare(double sampleRate) {
        sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;
        reset();
        setCutoff(1000.0f);
        setResonance(0.707f);
    }

    void reset() {
        ic1_ = 0.0f;
        ic2_ = 0.0f;
    }

    void setCutoff(float hz) {
        const double nyquist = sampleRate_ * 0.5;
        const double f = clampf(hz, 20.0f, static_cast<float>(nyquist * 0.98));
        g_ = static_cast<float>(std::tan(kPi * f / sampleRate_));
        update();
    }

    // Q = 0.707 é Butterworth; acima disso há ressonância.
    void setResonance(float q) {
        q_ = clampf(q, 0.5f, 24.0f);
        update();
    }

    float cutoff() const { return static_cast<float>(g_); }

    struct Outputs {
        float lp;
        float bp;
        float hp;
    };

    Outputs process(float x) {
        const float v3 = x - ic2_;
        const float v1 = a1_ * ic1_ + a2_ * v3;
        const float v2 = ic2_ + a2_ * ic1_ + a3_ * v3;
        ic1_ = 2.0f * v1 - ic1_;
        ic2_ = 2.0f * v2 - ic2_;
        if (!std::isfinite(ic1_) || !std::isfinite(ic2_)) {
            reset();
            return {0.0f, 0.0f, 0.0f};
        }
        return {v2, v1, x - k_ * v1 - v2};
    }

private:
    void update() {
        k_ = 1.0f / q_;
        a1_ = 1.0f / (1.0f + g_ * (g_ + k_));
        a2_ = g_ * a1_;
        a3_ = g_ * a2_;
    }

    double sampleRate_ = 48000.0;
    float g_ = 0.13f;
    float k_ = 1.414f;
    float a1_ = 0.9f;
    float a2_ = 0.12f;
    float a3_ = 0.016f;
    float ic1_ = 0.0f;
    float ic2_ = 0.0f;
    float q_ = 0.707f;
};

// Filtro de um pólo, usado para tilt e para remover DC.
class OnePole {
public:
    void prepare(double sampleRate, float hz) {
        const double rate = sampleRate > 0.0 ? sampleRate : 48000.0;
        coefficient_ = static_cast<float>(1.0 - std::exp(-kTwoPi * hz / rate));
        z_ = 0.0f;
    }

    void reset() { z_ = 0.0f; }

    float lowpass(float x) {
        z_ += coefficient_ * (x - z_);
        return z_;
    }

    float highpass(float x) { return x - lowpass(x); }

private:
    float coefficient_ = 0.01f;
    float z_ = 0.0f;
};

// Banco de formantes de 3 pólos com morfose entre cinco vogais.
// As frequências são médias masculinas; o objectivo é o timbre, não a fidelidade
// fonética.
class FormantBank {
public:
    static constexpr int kFormants = 3;
    static constexpr int kVowels = 5;

    void prepare(double sampleRate) {
        sampleRate_ = sampleRate > 0 ? sampleRate : 48000.0;
        for (int i = 0; i < kFormants; ++i) {
            filters_[i].prepare(sampleRate_);
            filters_[i].setResonance(kQ[i]);
        }
        setMorph(0.0f);
        reset();
    }

    void reset() {
        for (auto& filter : filters_) {
            filter.reset();
        }
    }

    // 0 = A, 0.25 = E, 0.5 = I, 0.75 = O, 1 = U.
    void setMorph(float morph) {
        morph_ = clampf(morph, 0.0f, 1.0f);
        const float position = morph_ * static_cast<float>(kVowels - 1);
        const int index = static_cast<int>(position);
        const int next = index + 1 < kVowels ? index + 1 : kVowels - 1;
        const float fraction = position - static_cast<float>(index);
        for (int i = 0; i < kFormants; ++i) {
            const float a = kVowelTable[index][i];
            const float b = kVowelTable[next][i];
            filters_[i].setCutoff(a + (b - a) * fraction);
        }
    }

    float process(float x) {
        float sum = 0.0f;
        for (int i = 0; i < kFormants; ++i) {
            sum += filters_[i].process(x).bp * kGain[i];
        }
        return sanitize(sum * 1.6f);
    }

private:
    static constexpr float kQ[kFormants] = {9.0f, 11.0f, 13.0f};
    static constexpr float kGain[kFormants] = {1.0f, 0.62f, 0.34f};
    static constexpr float kVowelTable[kVowels][kFormants] = {
        {730.0f, 1090.0f, 2440.0f},  // A
        {530.0f, 1840.0f, 2480.0f},  // E
        {270.0f, 2290.0f, 3010.0f},  // I
        {570.0f, 840.0f, 2410.0f},   // O
        {300.0f, 870.0f, 2240.0f},   // U
    };

    double sampleRate_ = 48000.0;
    float morph_ = 0.0f;
    Svf filters_[kFormants];
};

}  // namespace ecunl
