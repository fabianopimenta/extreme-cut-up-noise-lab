#pragma once

#include <atomic>

#include "Analyzer.h"
#include "Distortion.h"
#include "ExtremeBass.h"
#include "Filters.h"
#include "Limiter.h"
#include "NoisePlethora.h"
#include "SmoothedValue.h"

namespace ecunl {

// Grafo de áudio da Fase 2, independente de Android para poder ser testado no
// host.
//
//   Noise Plethora --\
//                     >-- pan/mix -- distorção -- filtro/formantes -- gain -- limiter
//   Extreme Bass   --/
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

    void prepare(double sampleRate);
    void reset();

    void setNoiseLevel(float level);
    void setNoiseColor(int color);
    void setNoiseDensity(float density);

    void setBassHz(float hz);
    void setBassLevel(float level);
    void setBassFm(float amount);
    void setBassHarmonics(float amount);

    void setDistortionType(int type);
    void setDistortionDrive(float drive);
    void setDistortionMix(float mix);

    void setFilterMode(int mode);
    void setFilterCutoff(float hz);
    void setFilterResonance(float q);
    void setFormantMorph(float morph);

    void setPanNoise(float pan);
    void setPanBass(float pan);

    void setMasterGainDb(float db);
    void setCeilingDb(float db);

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

private:
    void updateFilterCoefficients();
    static void panGains(float pan, float& left, float& right);

    double sampleRate_ = 48000.0;

    NoisePlethora noiseL_;
    NoisePlethora noiseR_;
    ExtremeBass bassL_;
    ExtremeBass bassR_;
    Distortion distortionL_[2]; // 2 stages? or 1?
    Distortion distortionR_[2];
    Svf filterL_[2];
    Svf filterR_[2];
    FormantBank formantL_[2];
    FormantBank formantR_[2];
    Limiter limiterL_[2];
    Limiter limiterR_[2];
    CutUpEngine cutupL_;
    CutUpEngine cutupR_;
    Analyzer analyzer_;

    SmoothedValue noiseLevel_;
    SmoothedValue bassLevel_;
    SmoothedValue masterGain_;
    SmoothedValue cutoff_;

    // Fade de arranque/paragem: rampa linear de 150 ms, para chegar mesmo a
    // zero num tempo previsível.
    std::atomic<float> fadeTarget_{0.0f};
    std::atomic<float> fadeGain_{0.0f};
    float fadeStep_ = 0.0f;

    // Troca de modelo (distorcao / modo de filtro) sem estalo: o sinal desce
    // a zero em 10 ms, os modelos novos entram e o sinal sobe outra vez.
    int activeDistortionType_ = Distortion::kClean;
    int activeFilterMode_ = kLowpass;
    float changeFade_ = 1.0f;
    float changeFadeTarget_ = 1.0f;
    float changeFadeStep_ = 0.0f;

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
    std::atomic<bool> hardMuted_{true};
};

}  // namespace ecunl
