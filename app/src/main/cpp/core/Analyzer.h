#pragma once

#include "DspMath.h"
#include "Filters.h"

namespace ecunl {

// Analisador barato e determinístico: RMS, pico, envelope, correlação estéreo,
// densidade de transientes e doze bandas logarítmicas.
//
// As bandas usam um banco de filtros passa-banda em vez de FFT: dá menos
// resolução em frequência, mas não aloca, não tem janelas e o custo é
// previsível — o que importa num callback de tempo real.
class Analyzer {
public:
    static constexpr int kBands = 12;

    void prepare(double sampleRate) {
        sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;

        // 40 Hz a 16 kHz, doze bandas logarítmicas.
        const float low = 40.0f;
        const float high = 16000.0f;
        const float ratio = std::pow(high / low, 1.0f / static_cast<float>(kBands));
        float center = low;
        for (int i = 0; i < kBands; ++i) {
            bandFilters_[i].prepare(sampleRate_);
            bandFilters_[i].setCutoff(center);
            bandFilters_[i].setResonance(3.5f);
            center *= ratio;
        }

        attack_ = static_cast<float>(1.0 - std::exp(-1.0 / (sampleRate_ * 0.003)));
        release_ = static_cast<float>(1.0 - std::exp(-1.0 / (sampleRate_ * 0.150)));
        fastAttack_ = static_cast<float>(1.0 - std::exp(-1.0 / (sampleRate_ * 0.001)));
        slowRelease_ = static_cast<float>(1.0 - std::exp(-1.0 / (sampleRate_ * 0.120)));
        cooldownSamples_ = static_cast<int>(sampleRate_ * 0.040);
        reportSamples_ = static_cast<int>(sampleRate_);
        reset();
    }

    void reset() {
        for (int i = 0; i < kBands; ++i) {
            bandFilters_[i].reset();
            band_[i] = 0.0f;
        }
        rms_[0] = rms_[1] = 0.0f;
        peak_[0] = peak_[1] = 0.0f;
        envelope_ = 0.0f;
        fastEnvelope_ = 0.0f;
        slowEnvelope_ = 0.0f;
        correlation_ = 0.0f;
        transientDensity_ = 0.0f;
        events_ = 0;
        cooldown_ = 0;
        sinceReport_ = 0;
    }

    void process(const float* interleaved, int frames, int channels) {
        if (interleaved == nullptr || frames <= 0 || channels <= 0) {
            return;
        }

        double sumSquares[2] = {0.0, 0.0};
        double sumLR = 0.0;
        float blockPeak[2] = {0.0f, 0.0f};
        const int measured = channels < 2 ? channels : 2;

        for (int frame = 0; frame < frames; ++frame) {
            float mono = 0.0f;
            float left = 0.0f;
            float right = 0.0f;

            for (int channel = 0; channel < measured; ++channel) {
                const float value = interleaved[frame * channels + channel];
                sumSquares[channel] += static_cast<double>(value) * value;
                const float magnitude = std::fabs(value);
                if (magnitude > blockPeak[channel]) {
                    blockPeak[channel] = magnitude;
                }
                mono += value;
                if (channel == 0) {
                    left = value;
                } else {
                    right = value;
                }
            }
            if (measured == 1) {
                right = left;
            }
            mono *= 0.5f;
            sumLR += static_cast<double>(left) * right;

            // Envelope de pico com ataque rápido e queda lenta.
            const float magnitude = std::fabs(mono);
            envelope_ += (magnitude > envelope_ ? attack_ : release_) * (magnitude - envelope_);
            if (!std::isfinite(envelope_)) {
                envelope_ = 0.0f;
            }

            // Transientes: subida rápida acima do envelope lento.
            fastEnvelope_ += fastAttack_ * (magnitude - fastEnvelope_);
            slowEnvelope_ += slowRelease_ * (magnitude - slowEnvelope_);
            if (cooldown_ > 0) {
                --cooldown_;
            } else if (fastEnvelope_ > slowEnvelope_ * 1.8f && fastEnvelope_ > 0.02f) {
                ++events_;
                cooldown_ = cooldownSamples_;
            }
            if (++sinceReport_ >= reportSamples_) {
                transientDensity_ = static_cast<float>(events_);
                events_ = 0;
                sinceReport_ = 0;
            }

            for (int band = 0; band < kBands; ++band) {
                const float value = std::fabs(bandFilters_[band].process(mono).bp);
                const float coefficient = value > band_[band] ? attack_ : release_;
                band_[band] += coefficient * (value - band_[band]);
            }
        }

        for (int channel = 0; channel < 2; ++channel) {
            if (channel < measured) {
                rms_[channel] = static_cast<float>(std::sqrt(sumSquares[channel] / frames));
                peak_[channel] = blockPeak[channel];
            } else {
                rms_[channel] = rms_[0];
                peak_[channel] = peak_[0];
            }
        }

        const double leftEnergy = sumSquares[0];
        const double rightEnergy = sumSquares[1];
        const double product = std::sqrt(leftEnergy * rightEnergy);
        correlation_ = product > 1.0e-9 ? static_cast<float>(sumLR / product) : 0.0f;
        correlation_ = clampf(correlation_, -1.0f, 1.0f);
    }

    float rms(int channel) const { return rms_[channel == 0 ? 0 : 1]; }
    float peak(int channel) const { return peak_[channel == 0 ? 0 : 1]; }
    float envelope() const { return envelope_; }
    float correlation() const { return correlation_; }
    float transientDensity() const { return transientDensity_; }
    float band(int index) const {
        return index >= 0 && index < kBands ? band_[index] : 0.0f;
    }

private:
    double sampleRate_ = 48000.0;
    Svf bandFilters_[kBands];
    float band_[kBands] = {};
    float rms_[2] = {0.0f, 0.0f};
    float peak_[2] = {0.0f, 0.0f};
    float envelope_ = 0.0f;
    float fastEnvelope_ = 0.0f;
    float slowEnvelope_ = 0.0f;
    float correlation_ = 0.0f;
    float transientDensity_ = 0.0f;
    float attack_ = 0.01f;
    float release_ = 0.001f;
    float fastAttack_ = 0.02f;
    float slowRelease_ = 0.0005f;
    int events_ = 0;
    int cooldown_ = 0;
    int cooldownSamples_ = 1920;
    int sinceReport_ = 0;
    int reportSamples_ = 48000;
};

}  // namespace ecunl
