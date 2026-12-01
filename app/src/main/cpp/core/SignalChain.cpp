#include "SignalChain.h"

namespace ecunl {

void SignalChain::prepare(double sampleRate) {
    sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;
    sine_.prepare(sampleRate_);
    limiter_.prepare(sampleRate_);
    limiter_.setCeilingDb(pendingCeilingDb_.load(std::memory_order_relaxed));

    sineLevel_.prepare(sampleRate_, 20.0f);
    noiseLevel_.prepare(sampleRate_, 20.0f);
    masterGain_.prepare(sampleRate_, 20.0f);

    // 150 ms exatos, independentes do smoother dos ganhos.
    fadeStep_ = static_cast<float>(1.0 / (sampleRate_ * 0.150));
    fadeGain_.store(0.0f, std::memory_order_relaxed);
    fadeTarget_.store(0.0f, std::memory_order_relaxed);

    sineLevel_.reset(pendingSineLevel_.load(std::memory_order_relaxed));
    noiseLevel_.reset(pendingNoiseLevel_.load(std::memory_order_relaxed));
    masterGain_.reset(dbToGain(pendingMasterGainDb_.load(std::memory_order_relaxed)));

    rms_[0] = rms_[1] = 0.0f;
    peak_[0] = peak_[1] = 0.0f;
}

void SignalChain::reset() {
    sine_.reset();
    limiter_.reset();
    noise_.seed(0x5EED1234u);
    fadeGain_.store(0.0f, std::memory_order_relaxed);
    fadeTarget_.store(0.0f, std::memory_order_relaxed);
    rms_[0] = rms_[1] = 0.0f;
    peak_[0] = peak_[1] = 0.0f;
}

void SignalChain::setSineFrequency(float hz) {
    sineFrequencyHz_.store(clampf(hz, 20.0f, 2000.0f), std::memory_order_relaxed);
}

void SignalChain::setSineLevel(float level) {
    pendingSineLevel_.store(clampf(level, 0.0f, 1.0f), std::memory_order_relaxed);
}

void SignalChain::setNoiseLevel(float level) {
    pendingNoiseLevel_.store(clampf(level, 0.0f, 1.0f), std::memory_order_relaxed);
}

void SignalChain::setMasterGainDb(float db) {
    pendingMasterGainDb_.store(clampf(db, -60.0f, 0.0f), std::memory_order_relaxed);
}

void SignalChain::setCeilingDb(float db) {
    pendingCeilingDb_.store(clampf(db, -24.0f, 0.0f), std::memory_order_relaxed);
}

void SignalChain::setRunning(bool running) {
    fadeTarget_.store(running ? 1.0f : 0.0f, std::memory_order_relaxed);
}

bool SignalChain::fadeSettled() const {
    return fadeGain_.load(std::memory_order_relaxed) ==
           fadeTarget_.load(std::memory_order_relaxed);
}

void SignalChain::setMuted(bool muted) {
    if (muted) {
        fadeTarget_.store(0.0f, std::memory_order_relaxed);
    } else {
        hardMuted_.store(false, std::memory_order_relaxed);
        fadeTarget_.store(1.0f, std::memory_order_relaxed);
    }
}

void SignalChain::panic() {
    hardMuted_.store(true, std::memory_order_relaxed);
    fadeTarget_.store(0.0f, std::memory_order_relaxed);
    fadeGain_.store(0.0f, std::memory_order_relaxed);
    limiter_.reset();
}

void SignalChain::render(float* interleaved, int frames, int channels) {
    if (interleaved == nullptr || frames <= 0 || channels <= 0) {
        return;
    }

    sine_.setFrequency(sineFrequencyHz_.load(std::memory_order_relaxed));
    sineLevel_.setTarget(pendingSineLevel_.load(std::memory_order_relaxed));
    noiseLevel_.setTarget(pendingNoiseLevel_.load(std::memory_order_relaxed));
    masterGain_.setTarget(dbToGain(pendingMasterGainDb_.load(std::memory_order_relaxed)));
    limiter_.setCeilingDb(pendingCeilingDb_.load(std::memory_order_relaxed));

    const bool hardMuted = hardMuted_.load(std::memory_order_relaxed);

    double sumSquares[2] = {0.0, 0.0};
    float blockPeak[2] = {0.0f, 0.0f};

    const float fadeTarget = fadeTarget_.load(std::memory_order_relaxed);
    float fade = fadeGain_.load(std::memory_order_relaxed);

    for (int frame = 0; frame < frames; ++frame) {
        if (fade != fadeTarget) {
            fade = (fadeTarget > fade) ? std::min(fade + fadeStep_, fadeTarget)
                                       : std::max(fade - fadeStep_, fadeTarget);
        }

        float sample = sine_.process() * sineLevel_.next();
        sample += noise_.process() * noiseLevel_.next();
        sample *= masterGain_.next() * fade;

        if (hardMuted) {
            sample = 0.0f;
        } else {
            sample = limiter_.process(sample);
        }

        sample = sanitize(sample);

        for (int channel = 0; channel < channels; ++channel) {
            interleaved[frame * channels + channel] = sample;
        }
    }

    fadeGain_.store(fade, std::memory_order_relaxed);

    const int measuredChannels = channels < 2 ? channels : 2;
    for (int frame = 0; frame < frames; ++frame) {
        for (int channel = 0; channel < measuredChannels; ++channel) {
            const float value = interleaved[frame * channels + channel];
            sumSquares[channel] += static_cast<double>(value) * value;
            blockPeak[channel] = std::max(blockPeak[channel], std::fabs(value));
        }
    }

    for (int channel = 0; channel < 2; ++channel) {
        if (channel < measuredChannels) {
            rms_[channel] = static_cast<float>(std::sqrt(sumSquares[channel] / frames));
            peak_[channel] = blockPeak[channel];
        } else {
            rms_[channel] = rms_[0];
            peak_[channel] = peak_[0];
        }
    }
}

float SignalChain::rms(int channel) const {
    return rms_[channel == 0 ? 0 : 1];
}

float SignalChain::peak(int channel) const {
    return peak_[channel == 0 ? 0 : 1];
}

}  // namespace ecunl
