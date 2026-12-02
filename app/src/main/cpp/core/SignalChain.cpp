#include "SignalChain.h"

#include <cmath>

namespace ecunl {

void SignalChain::prepare(double sampleRate) {
    sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;

    // Lane independentes: inicializa todos os 4 lanes.
    for (int i = 0; i < 4; ++i) {
        lanes_[i].noise.prepare(sampleRate_);
        lanes_[i].bass.prepare(sampleRate_);
        for (int channel = 0; channel < 2; ++channel) {
            lanes_[i].distortion[channel].prepare(sampleRate_);
            lanes_[i].filter[channel].prepare(sampleRate_);
            lanes_[i].formant[channel].prepare(sampleRate_);
            lanes_[i].limiter[channel].prepare(sampleRate_);
        }
        lanes_[i].cutup.prepare(sampleRate_);
    }

    analyzer_.prepare(sampleRate_);

    // Smoothers (apenas para ganhos de transporte, nunca para gates de corte).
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

    // Inicializar parâmetros de cada lane a partir dos pending
    for (int i = 0; i < 4; ++i) {
        // Os parâmetros de lane (active, panRoute, destruction, cutRate, silenceRatio, level)
        // são aplicados no render(); aqui apenas deixamos os pending prontos.
    }
}

void SignalChain::reset() {
    for (int i = 0; i < 4; ++i) {
        lanes_[i].noise.reset(0x5EED1234u + i);
        lanes_[i].bass.reset();
        for (int channel = 0; channel < 2; ++channel) {
            lanes_[i].distortion[channel].reset();
            lanes_[i].filter[channel].reset();
            lanes_[i].formant[channel].reset();
            lanes_[i].limiter[channel].reset();
        }
        lanes_[i].cutup.reset(0xCAFE1234u + i);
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
    // Zera o output de todas as lanes imediatamente.
    for (int i = 0; i < 4; ++i) {
        // O output será zerado pelo hardMuted check no render().
    }
}

float SignalChain::dbToGain(float db) {
    return std::pow(10.0f, db * 0.05f);
}

void SignalChain::updateFilterCoefficients() {
    const float cutoff = cutoff_.next();
    const float resonance = pendingResonance_.load(std::memory_order_relaxed);
    // Aplica o cutoff/resonance a todos os 4 lanes.
    for (int i = 0; i < 4; ++i) {
        for (int channel = 0; channel < 2; ++channel) {
            lanes_[i].filter[channel].setCutoff(cutoff);
            lanes_[i].filter[channel].setResonance(resonance);
        }
        // Formant bank também recebendo o morph global (ou pode ser por lane).
        // Aqui usamos o morph global para consistência.
        lanes_[i].formant[0].setMorph(pendingFormantMorph_.load(std::memory_order_relaxed));
        lanes_[i].formant[1].setMorph(pendingFormantMorph_.load(std::memory_order_relaxed));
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

    // --- Atualização dos parâmetros de cada lane baseado nos pendentes ---
    for (int i = 0; i < 4; ++i) {
        // Os parâmetros de lane (active, panRoute, destruction, cutRate, silenceRatio, level)
        // são lidos diretamente de lanes_[i] no render loop abaixo.
        // Aqui podemos atualizar qualquer estado específico por lane se necessário.
        // Por agora, os parâmetros são aplicados inline no loop de frames.
    }

    const bool hardMuted = hardMuted_.load(std::memory_order_relaxed);
    const float fadeTarget = fadeTarget_.load(std::memory_order_relaxed);
    float fade = fadeGain_.load(std::memory_order_relaxed);
    const float gainMaster = masterGain_.next() * fade;

    for (int frame = 0; frame < frames; ++frame) {
        // --- Fade de transporte -------------------------------------------
        if (fade != fadeTarget) {
            fade = (fadeTarget > fade)
                       ? std::min(fade + fadeStep_, fadeTarget)
                       : std::max(fade - fadeStep_, fadeTarget);
        }

        float leftSum = 0.0f;
        float rightSum = 0.0f;

        // --- Mixagem das 4 lanes ------------------------------------------
        for (int i = 0; i < 4; ++i) {
            if (!lanes_[i].active) continue;

            // Processamento completo de cada lane:
            // Lane: Ruído + Bass -> Disto1 -> SVF -> Disto2 -> CutUp -> Limiter

            float laneOut = lanes_[i].noise.next() + lanes_[i].bass.next();

            // Estágio 1 de distorção
            laneOut = lanes_[i].distortion[0].process(laneOut);

            // SVF Band-Pass Q-extremo (estágio 2)
            laneOut = lanes_[i].filter[0].process(laneOut).bp;

            // Estágio 2 de distorção / Wavefolder
            laneOut = lanes_[i].distortion[1].process(laneOut);

            // Cut-Up Engine: hard discontinuity + silêncio absoluto
            laneOut *= lanes_[i].cutup.process();

            // Roteamento de pan: 0=L, 1=R, 2=L<->R
            float panL = 0.5f, panR = 0.5f;
            if (lanes_[i].panRoute == 0) { panL = 1.0f; panR = 0.0f; }
            else if (lanes_[i].panRoute == 1) { panL = 0.0f; panR = 1.0f; }

            leftSum += laneOut * panL * lanes_[i].level;
            rightSum += laneOut * panR * lanes_[i].level;
        }

        // --- Saída master + fade ------------------------------------------
        float left = leftSum * gainMaster;
        float right = rightSum * gainMaster;

        // --- Hard mute (panic) --------------------------------------------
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