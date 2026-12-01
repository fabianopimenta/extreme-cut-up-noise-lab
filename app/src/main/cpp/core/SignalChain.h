#pragma once

#include <atomic>

#include "Limiter.h"
#include "SineOscillator.h"
#include "SmoothedValue.h"
#include "WhiteNoise.h"

namespace ecunl {

// Android-free DSP chain used by both the Oboe engine and the host tests.
// All setters are cheap and callable from any thread; the render() method is
// the only one that must run on the audio thread.
class SignalChain {
public:
    void prepare(double sampleRate);
    void reset();

    void setSineFrequency(float hz);
    void setSineLevel(float level);
    void setNoiseLevel(float level);
    void setMasterGainDb(float db);
    void setCeilingDb(float db);

    // Fade target: true ramps up (~150 ms), false ramps down (~150 ms).
    void setRunning(bool running);
    bool fadeSettled() const;

    // Silencia com a mesma rampa do transporte (sem clique).
    void setMuted(bool muted);

    // Silencio imediato para o panic: zera o ganho e o envelope do limiter.
    void panic();

    void render(float* interleaved, int frames, int channels);

    float rms(int channel) const;
    float peak(int channel) const;

    double sampleRate() const { return sampleRate_; }

private:
    double sampleRate_ = 48000.0;
    SineOscillator sine_;
    WhiteNoise noise_{0x5EED1234u};
    Limiter limiter_;
    SmoothedValue sineLevel_;
    SmoothedValue noiseLevel_;
    SmoothedValue masterGain_;
    // Fade de arranque/paragem: rampa linear de 150 ms. Nao usa o smoother
    // one-pole porque o fecho do stream exige que o ganho chegue mesmo a zero
    // num tempo previsivel; um one-pole nunca "acaba" e o corte seria audivel.
    std::atomic<float> fadeTarget_{0.0f};
    std::atomic<float> fadeGain_{0.0f};
    float fadeStep_ = 0.0f;

    std::atomic<float> sineFrequencyHz_{60.0f};
    std::atomic<float> pendingSineLevel_{0.35f};
    std::atomic<float> pendingNoiseLevel_{0.25f};
    std::atomic<float> pendingMasterGainDb_{-12.0f};
    std::atomic<float> pendingCeilingDb_{-1.0f};
    std::atomic<bool> hardMuted_{true};

    float rms_[2] = {0.0f, 0.0f};
    float peak_[2] = {0.0f, 0.0f};
};

}  // namespace ecunl
