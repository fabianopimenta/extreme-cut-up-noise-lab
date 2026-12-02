#include "SignalChain.h"

namespace ecunl {

void SignalChain::prepare(double sampleRate) {
    sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;

    noise_.prepare(sampleRate_);
    bass_.prepare(sampleRate_);
    for (int channel = 0; channel < 2; ++channel) {
        distortion_[channel].prepare(sampleRate_);
        filter_[channel].prepare(sampleRate_);
        formant_[channel].prepare(sampleRate_);
        limiter_[channel].prepare(sampleRate_);
    }
    analyzer_.prepare(sampleRate_);

    noiseLevel_.prepare(sampleRate_, 20.0f);
    bassLevel_.prepare(sampleRate_, 20.0f);
    masterGain_.prepare(sampleRate_, 20.0f);
    cutoff_.prepare(sampleRate_, 30.0f);

    // 150 ms exatos, independentes do smoother dos ganhos.
    fadeStep_ = static_cast<float>(1.0 / (sampleRate_ * 0.150));
    fadeGain_.store(0.0f, std::memory_order_relaxed);
    fadeTarget_.store(0.0f, std::memory_order_relaxed);

    // 10 ms para trocar de modelo sem estalo.
    changeFadeStep_ = static_cast<float>(1.0 / (sampleRate_ * 0.010));
    changeFade_ = 1.0f;
    changeFadeTarget_ = 1.0f;
    activeDistortionType_ = pendingDistortionType_.load(std::memory_order_relaxed);
    activeFilterMode_ = pendingFilterMode_.load(std::memory_order_relaxed);

    noiseLevel_.reset(pendingNoiseLevel_.load(std::memory_order_relaxed));
    bassLevel_.reset(pendingBassLevel_.load(std::memory_order_relaxed));
    masterGain_.reset(dbToGain(pendingMasterGainDb_.load(std::memory_order_relaxed)));
    cutoff_.reset(pendingCutoffHz_.load(std::memory_order_relaxed));

    noise_.setColor(pendingNoiseColor_.load(std::memory_order_relaxed));
    noise_.setDensity(pendingNoiseDensity_.load(std::memory_order_relaxed));
    bass_.setFrequency(pendingBassHz_.load(std::memory_order_relaxed));
    bass_.setFm(pendingBassFm_.load(std::memory_order_relaxed));
    bass_.setHarmonics(pendingBassHarmonics_.load(std::memory_order_relaxed));

    for (int channel = 0; channel < 2; ++channel) {
        distortion_[channel].setType(pendingDistortionType_.load(std::memory_order_relaxed));
        distortion_[channel].setDrive(pendingDistortionDrive_.load(std::memory_order_relaxed));
        distortion_[channel].setMix(pendingDistortionMix_.load(std::memory_order_relaxed));
        limiter_[channel].setCeilingDb(pendingCeilingDb_.load(std::memory_order_relaxed));
        formant_[channel].setMorph(pendingFormantMorph_.load(std::memory_order_relaxed));
    }
    updateFilterCoefficients();
}

void SignalChain::reset() {
    noise_.reset(0x5EED1234u);
    bass_.reset();
    for (int channel = 0; channel < 2; ++channel) {
        distortion_[channel].reset();
        filter_[channel].reset();
        formant_[channel].reset();
        limiter_[channel].reset();
    }
    analyzer_.reset();
    fadeGain_.store(0.0f, std::memory_order_relaxed);
    fadeTarget_.store(0.0f, std::memory_order_relaxed);
}

void SignalChain::setNoiseLevel(float level) {
    pendingNoiseLevel_.store(clampf(level, 0.0f, 1.0f), std::memory_order_relaxed);
}

void SignalChain::setNoiseColor(int color) {
    pendingNoiseColor_.store(color, std::memory_order_relaxed);
}

void SignalChain::setNoiseDensity(float density) {
    pendingNoiseDensity_.store(clampf(density, 0.0f, 1.0f), std::memory_order_relaxed);
}

void SignalChain::setBassHz(float hz) {
    pendingBassHz_.store(clampf(hz, 30.0f, 150.0f), std::memory_order_relaxed);
}

void SignalChain::setBassLevel(float level) {
    pendingBassLevel_.store(clampf(level, 0.0f, 1.0f), std::memory_order_relaxed);
}

void SignalChain::setBassFm(float amount) {
    pendingBassFm_.store(clampf(amount, 0.0f, 1.0f), std::memory_order_relaxed);
}

void SignalChain::setBassHarmonics(float amount) {
    pendingBassHarmonics_.store(clampf(amount, 0.0f, 1.0f), std::memory_order_relaxed);
}

void SignalChain::setDistortionType(int type) {
    pendingDistortionType_.store(type, std::memory_order_relaxed);
}

void SignalChain::setDistortionDrive(float drive) {
    pendingDistortionDrive_.store(clampf(drive, 0.0f, 1.0f), std::memory_order_relaxed);
}

void SignalChain::setDistortionMix(float mix) {
    pendingDistortionMix_.store(clampf(mix, 0.0f, 1.0f), std::memory_order_relaxed);
}

void SignalChain::setFilterMode(int mode) {
    pendingFilterMode_.store(mode, std::memory_order_relaxed);
}

void SignalChain::setFilterCutoff(float hz) {
    pendingCutoffHz_.store(clampf(hz, 20.0f, 18000.0f), std::memory_order_relaxed);
}

void SignalChain::setFilterResonance(float q) {
    pendingResonance_.store(clampf(q, 0.5f, 24.0f), std::memory_order_relaxed);
}

void SignalChain::setFormantMorph(float morph) {
    pendingFormantMorph_.store(clampf(morph, 0.0f, 1.0f), std::memory_order_relaxed);
}

void SignalChain::setPanNoise(float pan) {
    pendingPanNoise_.store(clampf(pan, -1.0f, 1.0f), std::memory_order_relaxed);
}

void SignalChain::setPanBass(float pan) {
    pendingPanBass_.store(clampf(pan, -1.0f, 1.0f), std::memory_order_relaxed);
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
    limiter_[0].reset();
    limiter_[1].reset();
}

void SignalChain::panGains(float pan, float& left, float& right) {
    // Pan de potência constante: -1 = esquerda, 0 = centro, +1 = direita.
    const float angle = (pan + 1.0f) * 0.25f * kPi;
    left = std::cos(angle);
    right = std::sin(angle);
}

void SignalChain::updateFilterCoefficients() {
    const float cutoff = cutoff_.next();
    const float resonance = pendingResonance_.load(std::memory_order_relaxed);
    for (int channel = 0; channel < 2; ++channel) {
        filter_[channel].setCutoff(cutoff);
        filter_[channel].setResonance(resonance);
        formant_[channel].setMorph(pendingFormantMorph_.load(std::memory_order_relaxed));
    }
}

void SignalChain::render(float* interleaved, int frames, int channels) {
    if (interleaved == nullptr || frames <= 0 || channels <= 0) {
        return;
    }

    // Parâmetros de bloco.
    noise_.setColor(pendingNoiseColor_.load(std::memory_order_relaxed));
    noise_.setDensity(pendingNoiseDensity_.load(std::memory_order_relaxed));
    bass_.setFrequency(pendingBassHz_.load(std::memory_order_relaxed));
    bass_.setFm(pendingBassFm_.load(std::memory_order_relaxed));
    bass_.setHarmonics(pendingBassHarmonics_.load(std::memory_order_relaxed));

    const int requestedDistortion = pendingDistortionType_.load(std::memory_order_relaxed);
    const int requestedFilterMode = pendingFilterMode_.load(std::memory_order_relaxed);
    const float distortionDrive = pendingDistortionDrive_.load(std::memory_order_relaxed);
    const float distortionMix = pendingDistortionMix_.load(std::memory_order_relaxed);

    // Troca de modelo (distorcao ou modo de filtro) so com o sinal em
    // silencio: 10 ms de descida, troca, 10 ms de subida.
    if ((requestedDistortion != activeDistortionType_ ||
         requestedFilterMode != activeFilterMode_) &&
        changeFadeTarget_ > 0.0f) {
        changeFadeTarget_ = 0.0f;
    }

    for (int channel = 0; channel < 2; ++channel) {
        distortion_[channel].setType(activeDistortionType_);
        distortion_[channel].setDrive(distortionDrive);
        distortion_[channel].setMix(distortionMix);
        limiter_[channel].setCeilingDb(pendingCeilingDb_.load(std::memory_order_relaxed));
    }

    cutoff_.setTarget(pendingCutoffHz_.load(std::memory_order_relaxed));
    updateFilterCoefficients();

    float noiseLeft = 0.0f;
    float noiseRight = 0.0f;
    float bassLeft = 0.0f;
    float bassRight = 0.0f;
    panGains(pendingPanNoise_.load(std::memory_order_relaxed), noiseLeft, noiseRight);
    panGains(pendingPanBass_.load(std::memory_order_relaxed), bassLeft, bassRight);

    noiseLevel_.setTarget(pendingNoiseLevel_.load(std::memory_order_relaxed));
    bassLevel_.setTarget(pendingBassLevel_.load(std::memory_order_relaxed));
    masterGain_.setTarget(dbToGain(pendingMasterGainDb_.load(std::memory_order_relaxed)));

    const bool hardMuted = hardMuted_.load(std::memory_order_relaxed);
    const float fadeTarget = fadeTarget_.load(std::memory_order_relaxed);
    float fade = fadeGain_.load(std::memory_order_relaxed);

    for (int frame = 0; frame < frames; ++frame) {
        if (fade != fadeTarget) {
            fade = (fadeTarget > fade) ? std::min(fade + fadeStep_, fadeTarget)
                                       : std::max(fade - fadeStep_, fadeTarget);
        }

        // Rampa de troca de modelo: quando chega a zero, os modelos pendentes
        // entram com o filtro e a distorcao ja limpos.
        if (changeFade_ != changeFadeTarget_) {
            changeFade_ = (changeFadeTarget_ > changeFade_)
                              ? std::min(changeFade_ + changeFadeStep_, changeFadeTarget_)
                              : std::max(changeFade_ - changeFadeStep_, changeFadeTarget_);
            if (changeFade_ == 0.0f && changeFadeTarget_ == 0.0f) {
                activeDistortionType_ = requestedDistortion;
                activeFilterMode_ = requestedFilterMode;
                for (int channel = 0; channel < 2; ++channel) {
                    distortion_[channel].reset();
                    distortion_[channel].setType(activeDistortionType_);
                    filter_[channel].reset();
                    formant_[channel].reset();
                }
                changeFadeTarget_ = 1.0f;
            }
        }

        const float noise = noise_.next() * noiseLevel_.next();
        const float bass = bass_.next() * bassLevel_.next();

        float left = noise * noiseLeft + bass * bassLeft;
        float right = noise * noiseRight + bass * bassRight;

        left = distortion_[0].process(left);
        right = distortion_[1].process(right);

        switch (activeFilterMode_) {
            case kLowpass: {
                left = filter_[0].process(left).lp;
                right = filter_[1].process(right).lp;
                break;
            }
            case kBandpass: {
                left = filter_[0].process(left).bp;
                right = filter_[1].process(right).bp;
                break;
            }
            case kHighpass: {
                left = filter_[0].process(left).hp;
                right = filter_[1].process(right).hp;
                break;
            }
            case kFormant: {
                left = formant_[0].process(left);
                right = formant_[1].process(right);
                break;
            }
            default:
                break;
        }

        const float gain = masterGain_.next() * fade * changeFade_;
        left *= gain;
        right *= gain;

        if (hardMuted) {
            left = 0.0f;
            right = 0.0f;
        } else {
            left = limiter_[0].process(left);
            right = limiter_[1].process(right);
        }

        left = sanitize(left);
        right = sanitize(right);

        if (channels == 1) {
            interleaved[frame] = left;
        } else {
            interleaved[frame * channels] = left;
            interleaved[frame * channels + 1] = right;
            for (int channel = 2; channel < channels; ++channel) {
                interleaved[frame * channels + channel] = 0.0f;
            }
        }
    }

    fadeGain_.store(fade, std::memory_order_relaxed);
    analyzer_.process(interleaved, frames, channels);
}

}  // namespace ecunl
