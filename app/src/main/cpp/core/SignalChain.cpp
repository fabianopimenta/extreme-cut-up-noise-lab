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
    fade_.prepare(sampleRate_, 150.0f);

    sineLevel_.reset(pendingSineLevel_.load(std::memory_order_relaxed));
    noiseLevel_.reset(pendingNoiseLevel_.load(std::memory_order_relaxed));
    masterGain_.reset(dbToGain(pendingMasterGainDb_.load(std::memory_order_relaxed)));
    fade_.reset(0.0f);

    rms_[0] = rms_[1] = 0.0f;
    peak_[0] = peak_[1] = 0.0f;
}

void SignalChain::reset() {
    sine_.reset();
    limiter_.reset();
    noise_.seed(0x5EED1234u);
    fade_.reset(0.0f);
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
    fade_.setTarget(running ? 1.0f : 0.0f);
}

bool SignalChain::fadeSettled() const {
    return fade_.settled();
}

void SignalChain::setMuted(bool muted) {
    muted_.store(muted, std::memory_order_relaxed);
    if (muted) {
        limiter_.reset();
    }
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

    const bool muted = muted_.load(std::memory_order_relaxed);

    double sumSquares[2] = {0.0, 0.0};
    float blockPeak[2] = {0.0f, 0.0f};

    for (int frame = 0; frame < frames; ++frame) {
        float sample = sine_.process() * sineLevel_.next();
        sample += noise_.process() * noiseLevel_.next();
        sample *= masterGain_.next() * fade_.next();

        if (muted) {
            sample = 0.0f;
        } else {
            sample = limiter_.process(sample);
        }

        sample = sanitize(sample);

        for (int channel = 0; channel < channels; ++channel) {
            interleaved[frame * channels + channel] = sample;
        }
    }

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
