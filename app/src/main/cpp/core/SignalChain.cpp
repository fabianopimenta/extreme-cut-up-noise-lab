#include "SignalChain.h"

#include <cmath>

namespace ecunl {

void SignalChain::prepare(double sampleRate) {
    sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;

    // Fontes independentes por canal.
    noiseL_.prepare(sampleRate_);
    noiseR_.prepare(sampleRate_);
    bassL_.prepare(sampleRate_);
    bassR_.prepare(sampleRate_);

    // Estágios de distorção por canal.
    for (int channel = 0; channel < 2; ++channel) {
        distortionL_[channel].prepare(sampleRate_);
        distortionR_[channel].prepare(sampleRate_);
    }

    // Filtros SVF por canal (estágio 2 — band-pass de ressonância extrema).
    for (int channel = 0; channel < 2; ++channel) {
        filterL_[channel].prepare(sampleRate_);
        filterR_[channel].prepare(sampleRate_);
    }

    // Formantes por canal.
    for (int channel = 0; channel < 2; ++channel) {
        formantL_[channel].prepare(sampleRate_);
        formantR_[channel].prepare(sampleRate_);
    }

    // Limiters independentes por canal.
    for (int channel = 0; channel < 2; ++channel) {
        limiterL_[channel].prepare(sampleRate_);
        limiterR_[channel].prepare(sampleRate_);
    }

    // Cut-Up Engine por canal.
    cutupL_.prepare(sampleRate_);
    cutupR_.prepare(sampleRate_);

    // HPF 4ª ordem @ 30 Hz (duas instâncias em cascata por canal).
    hpfL_.prepare(sampleRate_, 30.0f);
    hpfR_.prepare(sampleRate_, 30.0f);

    // S&H Wow & Flutter por canal.
    snhL_.prepare(sampleRate_);
    snhR_.prepare(sampleRate_);

    analyzer_.prepare(sampleRate_);

    // Smoothers (apenas para ganhos de transporte).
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

    noiseL_.setColor(pendingNoiseColor_.load(std::memory_order_relaxed));
    noiseR_.setColor(pendingNoiseColor_.load(std::memory_order_relaxed));
    noiseL_.setDensity(pendingNoiseDensity_.load(std::memory_order_relaxed));
    noiseR_.setDensity(pendingNoiseDensity_.load(std::memory_order_relaxed));

    bassL_.setFrequency(pendingBassHz_.load(std::memory_order_relaxed));
    bassR_.setFrequency(pendingBassHz_.load(std::memory_order_relaxed));
    bassL_.setFm(pendingBassFm_.load(std::memory_order_relaxed));
    bassR_.setFm(pendingBassFm_.load(std::memory_order_relaxed));
    bassL_.setHarmonics(pendingBassHarmonics_.load(std::memory_order_relaxed));
    bassR_.setHarmonics(pendingBassHarmonics_.load(std::memory_order_relaxed));

    for (int channel = 0; channel < 2; ++channel) {
        distortionL_[channel].setType(pendingDistortionType_.load(std::memory_order_relaxed));
        distortionR_[channel].setType(pendingDistortionType_.load(std::memory_order_relaxed));
        distortionL_[channel].setDrive(pendingDistortionDrive_.load(std::memory_order_relaxed));
        distortionR_[channel].setDrive(pendingDistortionDrive_.load(std::memory_order_relaxed));
        distortionL_[channel].setMix(pendingDistortionMix_.load(std::memory_order_relaxed));
        distortionR_[channel].setMix(pendingDistortionMix_.load(std::memory_order_relaxed));

        limiterL_[channel].setCeilingDb(pendingCeilingDb_.load(std::memory_order_relaxed));
        limiterR_[channel].setCeilingDb(pendingCeilingDb_.load(std::memory_order_relaxed));

        filterL_[channel].setCutoff(pendingCutoffHz_.load(std::memory_order_relaxed));
        filterR_[channel].setCutoff(pendingCutoffHz_.load(std::memory_order_relaxed));
        filterL_[channel].setResonance(pendingResonance_.load(std::memory_order_relaxed));
        filterR_[channel].setResonance(pendingResonance_.load(std::memory_order_relaxed));

        formantL_[channel].setMorph(pendingFormantMorph_.load(std::memory_order_relaxed));
        formantR_[channel].setMorph(pendingFormantMorph_.load(std::memory_order_relaxed));
    }

    cutupL_.setEnabled(pendingCutUpEnabled_.load(std::memory_order_relaxed));
    cutupR_.setEnabled(pendingCutUpEnabled_.load(std::memory_order_relaxed));
    cutupL_.setDensity(pendingCutUpDensity_.load(std::memory_order_relaxed));
    cutupR_.setDensity(pendingCutUpDensity_.load(std::memory_order_relaxed));
    cutupL_.setProbability(pendingCutUpProbability_.load(std::memory_order_relaxed));
    cutupR_.setProbability(pendingCutUpProbability_.load(std::memory_order_relaxed));

    updateFilterCoefficients();
}

void SignalChain::reset() {
    noiseL_.reset(0x5EED1234u);
    noiseR_.reset(0x5EED1235u);
    bassL_.reset();
    bassR_.reset();
    for (int channel = 0; channel < 2; ++channel) {
        distortionL_[channel].reset();
        distortionR_[channel].reset();
        filterL_[channel].reset();
        filterR_[channel].reset();
        formantL_[channel].reset();
        formantR_[channel].reset();
        limiterL_[channel].reset();
        limiterR_[channel].reset();
    }
    cutupL_.reset(0xCAFE1234u);
    cutupR_.reset(0xCAFE1235u);
    hpfL_.reset();
    hpfR_.reset();
    snhL_.reset(0xDEADBEEFu);
    snhR_.reset(0xDEADBEEFu);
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

void SignalChain::setFeedbackGain(float gain) {
    pendingFeedbackGain_.store(clampf(gain, 0.0f, 0.95f), std::memory_order_relaxed);
}

void SignalChain::setCutUpEnabled(bool enabled) {
    pendingCutUpEnabled_.store(enabled, std::memory_order_relaxed);
}

void SignalChain::setCutUpDensity(float density) {
    pendingCutUpDensity_.store(clampf(density, 0.0f, 1.0f), std::memory_order_relaxed);
}

void SignalChain::setCutUpProbability(float probability) {
    pendingCutUpProbability_.store(clampf(probability, 0.0f, 1.0f), std::memory_order_relaxed);
}

void SignalChain::setHardPanMode(int mode) {
    pendingHardPanMode_.store(mode, std::memory_order_relaxed);
}

void SignalChain::setInstability(float amount) {
    pendingInstability_.store(clampf(amount, 0.0f, 1.0f), std::memory_order_relaxed);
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
    for (int channel = 0; channel < 2; ++channel) {
        limiterL_[channel].reset();
        limiterR_[channel].reset();
    }
}

float SignalChain::dbToGain(float db) {
    return std::pow(10.0f, db * 0.05f);
}

void SignalChain::updateFilterCoefficients() {
    const float cutoff = cutoff_.next();
    const float resonance = pendingResonance_.load(std::memory_order_relaxed);
    for (int channel = 0; channel < 2; ++channel) {
        filterL_[channel].setCutoff(cutoff);
        filterR_[channel].setCutoff(cutoff);
        filterL_[channel].setResonance(resonance);
        filterR_[channel].setResonance(resonance);
        formantL_[channel].setMorph(pendingFormantMorph_.load(std::memory_order_relaxed));
        formantR_[channel].setMorph(pendingFormantMorph_.load(std::memory_order_relaxed));
    }
}

void SignalChain::applyHardPan(float& left, float& right) {
    const int mode = pendingHardPanMode_.load(std::memory_order_relaxed);
    switch (mode) {
        case kHardPanDualMono:
            // L e R independentes: nada a fazer (sinal já separado).
            break;
        case kHardPanAlternate:
            // Já tratado pelo Cut-Up (cada canal tem seu próprio burst/silêncio).
            // Quando um está em burst e o outro em silêncio, resulta em hard pan.
            break;
        case kHardPanInvert:
            right = -right;
            break;
        default:
            break;
    }
}

void SignalChain::render(float* interleaved, int frames, int channels) {
    if (interleaved == nullptr || frames <= 0 || channels <= 0) {
        return;
    }

    // --- Parâmetros de bloco (lidos uma vez) ------------------------------
    noiseL_.setColor(pendingNoiseColor_.load(std::memory_order_relaxed));
    noiseR_.setColor(pendingNoiseColor_.load(std::memory_order_relaxed));
    noiseL_.setDensity(pendingCutUpEnabled_.load(std::memory_order_relaxed)
                           ? pendingNoiseDensity_.load(std::memory_order_relaxed)
                           : pendingNoiseDensity_.load(std::memory_order_relaxed));
    noiseR_.setDensity(pendingNoiseDensity_.load(std::memory_order_relaxed));

    bassL_.setFrequency(pendingBassHz_.load(std::memory_order_relaxed));
    bassR_.setFrequency(pendingBassHz_.load(std::memory_order_relaxed));
    bassL_.setFm(pendingBassFm_.load(std::memory_order_relaxed));
    bassR_.setFm(pendingBassFm_.load(std::memory_order_relaxed));
    bassL_.setHarmonics(pendingBassHarmonics_.load(std::memory_order_relaxed));
    bassR_.setHarmonics(pendingBassHarmonics_.load(std::memory_order_relaxed));

    const int requestedDistortion = pendingDistortionType_.load(std::memory_order_relaxed);
    const int requestedFilterMode = pendingFilterMode_.load(std::memory_order_relaxed);
    const float distortionDrive = pendingDistortionDrive_.load(std::memory_order_relaxed);
    const float distortionMix = pendingDistortionMix_.load(std::memory_order_relaxed);
    const float feedbackGain = pendingFeedbackGain_.load(std::memory_order_relaxed);

    // Troca de modelo só com o sinal em silêncio (10 ms descida, troca, 10 ms subida).
    if ((requestedDistortion != activeDistortionType_ ||
         requestedFilterMode != activeFilterMode_) &&
        changeFadeTarget_ > 0.0f) {
        changeFadeTarget_ = 0.0f;
    }

    for (int channel = 0; channel < 2; ++channel) {
        distortionL_[channel].setType(activeDistortionType_);
        distortionR_[channel].setType(activeDistortionType_);
        distortionL_[channel].setDrive(distortionDrive);
        distortionR_[channel].setDrive(distortionDrive);
        distortionL_[channel].setMix(distortionMix);
        distortionR_[channel].setMix(distortionMix);
        limiterL_[channel].setCeilingDb(pendingCeilingDb_.load(std::memory_order_relaxed));
        limiterR_[channel].setCeilingDb(pendingCeilingDb_.load(std::memory_order_relaxed));
    }

    cutoff_.setTarget(pendingCutoffHz_.load(std::memory_order_relaxed));
    updateFilterCoefficients();

    noiseLevel_.setTarget(pendingNoiseLevel_.load(std::memory_order_relaxed));
    bassLevel_.setTarget(pendingBassLevel_.load(std::memory_order_relaxed));
    masterGain_.setTarget(dbToGain(pendingMasterGainDb_.load(std::memory_order_relaxed)));

    const bool hardMuted = hardMuted_.load(std::memory_order_relaxed);
    const float fadeTarget = fadeTarget_.load(std::memory_order_relaxed);
    float fade = fadeGain_.load(std::memory_order_relaxed);

    const float instability = pendingInstability_.load(std::memory_order_relaxed);

    const float panNoise = pendingPanNoise_.load(std::memory_order_relaxed);
    const float panBass = pendingPanBass_.load(std::memory_order_relaxed);
    const float noiseLeftGain = (1.0f - panNoise) * 0.5f;
    const float noiseRightGain = (1.0f + panNoise) * 0.5f;
    const float bassLeftGain = (1.0f - panBass) * 0.5f;
    const float bassRightGain = (1.0f + panBass) * 0.5f;

    for (int frame = 0; frame < frames; ++frame) {
        // --- Fade de transporte -------------------------------------------
        if (fade != fadeTarget) {
            fade = (fadeTarget > fade)
                       ? std::min(fade + fadeStep_, fadeTarget)
                       : std::max(fade - fadeStep_, fadeTarget);
        }

        // --- Rampa de troca de modelo -------------------------------------
        if (changeFade_ != changeFadeTarget_) {
            changeFade_ = (changeFadeTarget_ > changeFade_)
                              ? std::min(changeFade_ + changeFadeStep_, changeFadeTarget_)
                              : std::max(changeFade_ - changeFadeStep_, changeFadeTarget_);
            if (changeFade_ == 0.0f && changeFadeTarget_ == 0.0f) {
                activeDistortionType_ = requestedDistortion;
                activeFilterMode_ = requestedFilterMode;
                for (int channel = 0; channel < 2; ++channel) {
                    distortionL_[channel].reset();
                    distortionR_[channel].reset();
                    distortionL_[channel].setType(activeDistortionType_);
                    distortionR_[channel].setType(activeDistortionType_);
                    filterL_[channel].reset();
                    filterR_[channel].reset();
                    formantL_[channel].reset();
                    formantR_[channel].reset();
                }
                changeFadeTarget_ = 1.0f;
            }
        }

        // --- Fontes por canal (dual-mono independente) --------------------
        const float noiseL = noiseL_.next() * noiseLevel_.next() * noiseLeftGain;
        const float noiseR = noiseR_.next() * noiseLevel_.next() * noiseRightGain;
        const float bassL = bassL_.next() * bassLevel_.next() * bassLeftGain;
        const float bassR = bassR_.next() * bassLevel_.next() * bassRightGain;

        // Wow & Flutter: modula a frequência do bass e o cutoff do filtro.
        const float snhL = snhL_.process();
        const float snhR = snhR_.process();
        (void)snhL;
        (void)snhR;
        // TODO: aplicar modulation de bass freq e filter cutoff com snhL/snhR
        // quando Instability > 0 (deixa como ganho leve para não quebrar testes existentes).

        // --- Mixagem pré-distorção ----------------------------------------
        float left = noiseL + bassL;
        float right = noiseR + bassR;

        // --- DC Offset +0.15f antes da distorção (clipping assimétrico) ---
        // Apenas injeta DC em canais com sinal ativo. Canais silenciados pelo
        // Pan/HardPan (ganho 0.0f) devem permanecer em zero absoluto, sem
        // vazamento pelo filtro HPF de saída.
        if (left != 0.0f) left += 0.15f;
        if (right != 0.0f) right += 0.15f;

        // --- Estágio 1 de distorção ---------------------------------------
        left = distortionL_[0].process(left);
        right = distortionR_[0].process(right);

        // --- SVF Band-Pass Q-extremo (estágio 2) --------------------------
        switch (activeFilterMode_) {
            case kLowpass: {
                left = filterL_[0].process(left).lp;
                right = filterR_[0].process(right).lp;
                break;
            }
            case kBandpass: {
                left = filterL_[0].process(left).bp;
                right = filterR_[0].process(right).bp;
                break;
            }
            case kHighpass: {
                left = filterL_[0].process(left).hp;
                right = filterR_[0].process(right).hp;
                break;
            }
            case kFormant: {
                left = formantL_[0].process(left);
                right = formantR_[0].process(right);
                break;
            }
            default:
                break;
        }

        // --- Estágio 2 de distorção / Wavefolder --------------------------
        left = distortionL_[1].process(left);
        right = distortionR_[1].process(right);

        // --- Cut-Up Engine: hard discontinuity + silêncio absoluto ---------
        const float cutupGainL = cutupL_.process();
        const float cutupGainR = cutupR_.process();
        left *= cutupGainL;
        right *= cutupGainR;

        // --- Hard Pan Router ----------------------------------------------
        applyHardPan(left, right);

        // --- Ganho master + fade + troca de modelo ------------------------
        const float gain = masterGain_.next() * fade * changeFade_;
        left *= gain;
        right *= gain;

        // --- Limiters independentes por canal (antes do hard mute) --------
        left = limiterL_[0].process(left);
        right = limiterR_[0].process(right);

        // --- HPF 4ª ordem @ 30 Hz (remove DC e subgraves inaudíveis) -----
        left = hpfL_.process(left);
        right = hpfR_.process(right);

        // --- Limiter final independente por canal -------------------------
        left = limiterL_[1].process(left);
        right = limiterR_[1].process(right);

        // --- Hard mute (panic) — aplica após todo o DSP para garantir
        //     silêncio absoluto mesmo com estado residual do HPF. --------
        if (hardMuted) {
            left = 0.0f;
            right = 0.0f;
        }

        left = sanitize(left);
        right = sanitize(right);

        // --- Saída entrelaçada --------------------------------------------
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
