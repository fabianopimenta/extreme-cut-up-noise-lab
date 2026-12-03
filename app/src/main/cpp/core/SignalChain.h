#pragma once

#include <atomic>

#include "Analyzer.h"
#include "CutUpEngine.h"
#include "Distortion.h"
#include "DspMath.h"
#include "ExtremeBass.h"
#include "Filters.h"
#include "Limiter.h"
#include "NoisePlethora.h"
#include "SmoothedValue.h"

namespace ecunl {

// Filtro Butterworth 2ª ordem passa-alta. Duas instâncias em cascata =
// 4ª ordem (~24 dB/oct), fixo em 30 Hz na saída final.
struct BiquadHPF {
    void prepare(double sampleRate, float cutoffHz) {
        sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;
        setCutoff(cutoffHz);
        x1_ = 0.0f;
        x2_ = 0.0f;
        y1_ = 0.0f;
        y2_ = 0.0f;
    }

    void setCutoff(float cutoffHz) {
        const float w0 = 2.0f * kPi * cutoffHz / static_cast<float>(sampleRate_);
        const float q = 0.707f;
        const float alpha = std::sin(w0) / (2.0f * q);
        const float cosW0 = std::cos(w0);

        const float b0 = (1.0f + cosW0) * 0.5f;
        const float b1 = -(1.0f + cosW0);
        const float b2 = (1.0f + cosW0) * 0.5f;
        const float a0 = 1.0f + alpha;
        const float a1 = -2.0f * cosW0;
        const float a2 = 1.0f - alpha;

        b0_ = b0 / a0;
        b1_ = b1 / a0;
        b2_ = b2 / a0;
        a1_ = a1 / a0;
        a2_ = a2 / a0;
    }

    float process(float in) {
        const float out = b0_ * in + b1_ * x1_ + b2_ * x2_ - a1_ * y1_ - a2_ * y2_;
        x2_ = x1_;
        x1_ = in;
        y2_ = y1_;
        y1_ = out;
        return out;
    }

    void reset() {
        x1_ = 0.0f;
        x2_ = 0.0f;
        y1_ = 0.0f;
        y2_ = 0.0f;
    }

private:
    static constexpr float kPi = 3.14159265358979323846f;

    double sampleRate_ = 48000.0;
    float b0_ = 0.0f, b1_ = 0.0f, b2_ = 0.0f, a1_ = 0.0f, a2_ = 0.0f;
    float x1_ = 0.0f, x2_ = 0.0f, y1_ = 0.0f, y2_ = 0.0f;
};

// Sample & Hold LFO caótico para Wow & Flutter.
// A cada `holdSamples` sorteia um novo valor em [-1, 1] e interpola linearmente.
struct SAndH {
    void prepare(double sampleRate) {
        sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;
        holdSamples_ = static_cast<int>(0.050 * sampleRate_);
        counter_ = 0;
        current_ = 0.0f;
        target_ = 0.0f;
        state_ = 0xEAB12345u;
    }

    float process() {
        if (--counter_ <= 0) {
            counter_ = holdSamples_;
            target_ = nextFloat();
        }
        const float step = (target_ - current_) / static_cast<float>(holdSamples_);
        current_ += step;
        return current_;
    }

    void reset(uint32_t seed) {
        state_ = seed == 0u ? 0xEAB12345u : seed;
        current_ = 0.0f;
        target_ = 0.0f;
        counter_ = 0;
    }

    float nextFloat() {
        state_ ^= state_ << 13;
        state_ ^= state_ >> 17;
        state_ ^= state_ << 5;
        const float rnd =
            static_cast<float>(static_cast<int32_t>(state_)) * 2.3283064365386963e-10f;
        return (rnd + 1.0f) * 0.5f - 0.5f;
    }

private:
    double sampleRate_ = 48000.0;
    int holdSamples_ = 2400;
    int counter_ = 0;
    float current_ = 0.0f;
    float target_ = 0.0f;
    uint32_t state_ = 0xEAB12345u;
};

// Grafo de áudio da Fase 3 — Dual-Mono Assimétrico com Cut-Up Engine.
//
//   Noise L  --\
//   Bass L    --+--> [DC offset + Dist 1] --> [SVF BP Q-extremo] --> [Dist 2 / Wavefolder]
//   Noise R  --/                                                        --> [Cut-Up Engine]
//   Bass R   --/                                                                      -->
//                                                                                     --> [Hard Pan Router]
//                                                                                     --> [HPF 30 Hz] --> [Limiter L / Limiter R]
//
// Todos os setters são baratos e podem ser chamados de qualquer thread; só
// render() corre no thread de áudio.
class SignalChain {
public:
    enum FilterMode {
        kLowpass = 0,
        kBandpass = 1,
        kHighpass = 2,
        kFormant = 3,
        kBypass = 4,
    };

    // Modo de roteamento estéreo (Hard Panning).
    enum HardPanMode {
        kHardPanDualMono = 0,   // L e R independentes simultâneos (descorrelacionados)
        kHardPanAlternate = 1,  // cada burst do Cut-Up dispara 100 % L ou 100 % R
        kHardPanInvert = 2,     // inversão de fase L/R (correlação → -1.0)
    };

    void prepare(double sampleRate);
    void reset();

    // --- Ruído (parâmetros 0-2) -------------------------------------------
    void setNoiseLevel(float level);
    void setNoiseColor(int color);
    void setNoiseDensity(float density);

    // --- Graves (parâmetros 3-6) ------------------------------------------
    void setBassHz(float hz);
    void setBassLevel(float level);
    void setBassFm(float amount);
    void setBassHarmonics(float amount);

    // --- Distorção (parâmetros 7-9) ---------------------------------------
    void setDistortionType(int type);
    void setDistortionDrive(float drive);
    void setDistortionMix(float mix);

    // --- Filtro / Formantes (parâmetros 10-13) ----------------------------
    void setFilterMode(int mode);
    void setFilterCutoff(float hz);
    void setFilterResonance(float q);
    void setFormantMorph(float morph);

    // --- Pan legado (parâmetros 14-15) ------------------------------------
    void setPanNoise(float pan);
    void setPanBass(float pan);

    // --- Master / Ceiling (parâmetros 16-17) ------------------------------
    void setMasterGainDb(float db);
    void setCeilingDb(float db);

    // --- Feedback (parâmetro 18) ------------------------------------------
    void setFeedbackGain(float gain);

    // --- Cut-Up (parâmetros 19-21) ----------------------------------------
    void setCutUpEnabled(bool enabled);
    void setCutUpDensity(float density);
    void setCutUpProbability(float probability);

    // --- Hard Pan / Instability (parâmetros 22-23) ------------------------
    void setHardPanMode(int mode);
    void setInstability(float amount);

    // --- Lane params (parâmetros 3-26, 6 por lane × 4 lanes) --------------
    void setLaneActive(int lane, bool active);
    void setLanePanRoute(int lane, int route);
    void setLaneDestruction(int lane, float value);
    void setLaneCutRate(int lane, float value);
    void setLaneSilenceRatio(int lane, float value);
    void setLaneLevel(int lane, float value);

    // Fade de transporte: rampa linear de 150 ms.
    void setRunning(bool running);
    bool fadeSettled() const;

    // Silencia com a mesma rampa do transporte (sem clique).
    void setMuted(bool muted);

    // Silêncio imediato para o panic.
    void panic();

    void render(float* interleaved, int frames, int channels);

    float rms(int channel) const { return analyzer_.rms(channel); }
    float peak(int channel) const { return analyzer_.peak(channel); }
    float correlation() const { return analyzer_.correlation(); }
    float envelope() const { return analyzer_.envelope(); }
    float transientDensity() const { return analyzer_.transientDensity(); }
    float band(int index) const { return analyzer_.band(index); }

    double sampleRate() const { return sampleRate_; }

    float feedbackGain() const { return feedbackGain_; }

private:
    void updateFilterCoefficients();
    void applyHardPan(float& left, float& right);
    static float dbToGain(float db);

    double sampleRate_ = 48000.0;

    // Estrutura de Lane (4 lanes independentes).
    struct Lane {
        NoisePlethora noise;
        ExtremeBass bass;
        Distortion distortion[2];
        Svf filter[2];
        FormantBank formant[2];
        CutUpEngine cutup;
        Limiter limiter[2];
        
        bool active = false;
        int panRoute = 0; // 0=L, 1=R, 2=L<->R
        float level = 0.5f;

        // Destruição (drive de distorção), taxa de corte (densidade do cut-up)
        // e silêncio (probabilidade de silêncio do cut-up).
        float destruction = 0.3f;
        float cutRate = 0.5f;
        float silenceRatio = 0.3f;

        // Cor do ruído por lane (kWhite/kPink/kBrown).
        int noiseColor = NoisePlethora::kWhite;
    };
    Lane lanes_[4];

    Analyzer analyzer_;

    // Limiters brickwall independentes L e R na saída master.
    Limiter limiterL_;
    Limiter limiterR_;

    // Smoothers (apenas para ganhos de transporte, nunca para gates de corte).
    SmoothedValue noiseLevel_;
    SmoothedValue bassLevel_;
    SmoothedValue masterGain_;
    SmoothedValue cutoff_;

    // Fade de arranque/paragem: corte seco (sem rampa).
    std::atomic<float> fadeTarget_{0.0f};
    std::atomic<float> fadeGain_{0.0f};

    // Fase de alternância L/R para kHardPanAlternate.
    bool hardPanAltOnLeft_ = true;
    int hardPanAltCounter_ = 0;

    // Parâmetros pendentes (ativados no próximo bloco de áudio).
    std::atomic<float> pendingNoiseLevel_{0.25f};
    std::atomic<int> pendingNoiseColor_{NoisePlethora::kWhite};
    std::atomic<float> pendingNoiseDensity_{1.0f};

    std::atomic<float> pendingBassHz_{60.0f};
    std::atomic<float> pendingBassLevel_{0.35f};
    std::atomic<float> pendingBassFm_{0.0f};
    std::atomic<float> pendingBassHarmonics_{0.2f};

    std::atomic<int> pendingDistortionType_{Distortion::kClean};
    std::atomic<float> pendingDistortionDrive_{0.0f};
    std::atomic<float> pendingDistortionMix_{0.0f};

    std::atomic<int> pendingFilterMode_{kLowpass};
    std::atomic<float> pendingCutoffHz_{2000.0f};
    std::atomic<float> pendingResonance_{0.707f};
    std::atomic<float> pendingFormantMorph_{0.0f};

    std::atomic<float> pendingPanNoise_{0.0f};
    std::atomic<float> pendingPanBass_{0.0f};

    std::atomic<float> pendingMasterGainDb_{-12.0f};
    std::atomic<float> pendingCeilingDb_{-1.0f};

    std::atomic<float> pendingFeedbackGain_{0.0f};

    std::atomic<bool> pendingCutUpEnabled_{false};
    std::atomic<float> pendingCutUpDensity_{0.5f};
    std::atomic<float> pendingCutUpProbability_{0.5f};

    std::atomic<int> pendingHardPanMode_{kHardPanDualMono};
    std::atomic<float> pendingInstability_{0.0f};

    std::atomic<bool> hardMuted_{true};

    // Estado de feedback (compartilhado com AudioEngine via ring buffer).
    float feedbackGain_ = 0.0f;
};

}  // namespace ecunl
