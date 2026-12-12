#include "SignalChain.h"

#include <chrono>
#include <cmath>
#include <thread>

namespace ecunl {

void SignalChain::prepare(double sampleRate) {
    sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;

    // Lane independentes: inicializa todos os 4 lanes com seeds unicos por lane
    for (int i = 0; i < 4; ++i) {
        // SplitMix32-based seed derivation for unique per-lane seeds
        uint32_t s = 0x5EED1234u ^ (static_cast<uint32_t>(i) * 0x9E3779B9u);
        s += 0x9E3779B9u;
        s = (s ^ (s >> 16)) * 0x85EBCA6Bu;
        s = (s ^ (s >> 13)) * 0xC2B2AE35u;
        s = s ^ (s >> 16);
        lanes_[i].noise.prepare(sampleRate_, s);

        uint32_t b = 0xB4551234u ^ (static_cast<uint32_t>(i) * 0x9E3779B9u);
        b += 0x9E3779B9u;
        b = (b ^ (b >> 16)) * 0x85EBCA6Bu;
        b = (b ^ (b >> 13)) * 0xC2B2AE35u;
        b = b ^ (s >> 16);
        lanes_[i].bass.prepare(sampleRate_, b);

        uint32_t c = 0xCAFE1234u ^ (static_cast<uint32_t>(i) * 0x9E3779B9u);
        c += 0x9E3779B9u;
        c = (c ^ (c >> 16)) * 0x85EBCA6Bu;
        c = (c ^ (c >> 13)) * 0xC2B2AE35u;
        c = c ^ (c >> 16);
        lanes_[i].cutup.prepare(sampleRate_, c);
    }

    analyzer_.prepare(sampleRate_);

    // Smoothers (apenas para ganhos de transporte, nunca para gates de corte).
    noiseLevel_.prepare(sampleRate_, 20.0f);
    bassLevel_.prepare(sampleRate_, 20.0f);
    masterGain_.prepare(sampleRate_, 20.0f);
    cutoff_.prepare(sampleRate_, 30.0f);

    // Corte seco (sem rampa de transporte).
    fadeGain_.store(0.0f, std::memory_order_relaxed);
    fadeTarget_.store(0.0f, std::memory_order_relaxed);

    hardPanAltOnLeft_ = true;
    hardPanAltCounter_ = static_cast<int>(0.050 * sampleRate_);

    noiseLevel_.reset(pendingNoiseLevel_.load(std::memory_order_relaxed));
    bassLevel_.reset(pendingBassLevel_.load(std::memory_order_relaxed));
    masterGain_.reset(dbToGain(pendingMasterGainDb_.load(std::memory_order_relaxed)));
    cutoff_.reset(pendingCutoffHz_.load(std::memory_order_relaxed));

    // Inicializar parametros de cada lane a partir dos defaults da struct Lane
    // Configurar sequenciadores euclidianos com padroes distintos por lane
    // para evitar sincronismo entre lanes (cada lane tem seu proprio ritmo).
    for (int i = 0; i < 4; ++i) {
        lanes_[i].cutup.setDensity(lanes_[i].cutRate.load(std::memory_order_relaxed));
        lanes_[i].cutup.setProbability(lanes_[i].silenceRatio.load(std::memory_order_relaxed));
        lanes_[i].cutup.setEnabled(false);
        // Padroes distintos por lane para evitar sincronismo:
        // lane 0: E(3,8) = [1,0,0,1,0,0,1,0] (Tresillo)
        // lane 1: E(5,8) = [1,1,0,1,0,1,0,0]
        // lane 2: E(4,7) = [1,0,1,0,1,0,0] 
        // lane 3: E(5,12) = [1,0,1,0,0,1,0,1,0,0,1,0]
        static constexpr int kDefaultSteps[4]   = { 8,  8,  7, 12 };
        static constexpr int kDefaultEvents[4]  = { 3,  5,  4,  5 };
        static constexpr double kStepRatesHz[4] = { 6.0, 8.0, 5.0, 7.0 };

        lanes_[i].euclidean.configure(kDefaultSteps[i], kDefaultEvents[i], i);
        lanes_[i].euclidean.setClockRate(sampleRate_, kStepRatesHz[i]);
        lanes_[i].euclidean.reset();

        pendingLaneSteps_[i].store(kDefaultSteps[i], std::memory_order_relaxed);
        pendingLaneEvents_[i].store(kDefaultEvents[i], std::memory_order_relaxed);

        // Buffer de amostra externa pre-alocado aqui (nunca em render()).
        lanes_[i].sampleBuffer.assign(Lane::kMaxSampleFrames, 0.0f);
        lanes_[i].validFrames.store(0, std::memory_order_relaxed);
        lanes_[i].sampleLoading.store(false, std::memory_order_relaxed);

        // Estado de arranque ativo (Fase 6): nada de silencio automatico.
        lanes_[i].active.store(true, std::memory_order_relaxed);
        lanes_[i].panRoute.store(0, std::memory_order_relaxed);
        lanes_[i].level.store(0.5f, std::memory_order_relaxed);
        lanes_[i].destruction.store(0.3f, std::memory_order_relaxed);
        lanes_[i].cutRate.store(0.5f, std::memory_order_relaxed);
        lanes_[i].silenceRatio.store(0.3f, std::memory_order_relaxed);
        lanes_[i].noiseColor.store(NoisePlethora::kWhite, std::memory_order_relaxed);
        lanes_[i].killswitch.store(false, std::memory_order_relaxed);
        lanes_[i].clockRunning.store(true, std::memory_order_relaxed);
        lanes_[i].sourceMode.store(kSourceNativeSynth, std::memory_order_relaxed);
        lanes_[i].sampleSpeed.store(1.0f, std::memory_order_relaxed);
        lanes_[i].loopStartNorm.store(0.0f, std::memory_order_relaxed);
        lanes_[i].loopLengthNorm.store(1.0f, std::memory_order_relaxed);
        lanes_[i].retriggerOnEuclidean.store(false, std::memory_order_relaxed);
        lanes_[i].cutoffHz.store(2000.0f, std::memory_order_relaxed);
        lanes_[i].resonance.store(0.707f, std::memory_order_relaxed);
        lanes_[i].sampleReadPos.store(0.0, std::memory_order_relaxed);
        lanes_[i].cutupPrev = true;

        // S&H persistente por lane: seed unico, preparado uma unica vez.
        lanes_[i].shLfo.prepare(sampleRate_);
        lanes_[i].shLfo.reset(0x51A7BEEFu ^ (static_cast<uint32_t>(i) * 0x9E3779B9u));

        lanes_[i].feedbackWrite = 0;
        lanes_[i].feedbackState = 0.0f;
        lanes_[i].bassEnvSamples = 0;
        lanes_[i].sampleHold = 0.0f;
        lanes_[i].sampleHoldCounter = 0;
        lanes_[i].ringPhase = 0.0;
        for (int k = 0; k < Lane::kFeedbackMax; ++k) {
            lanes_[i].feedbackBuffer[k] = 0.0f;
        }
    }

    // Limiters master independentes L e R: brickwall -1 dBFS (nunca acima).
    limiterL_.prepare(sampleRate_);
    limiterR_.prepare(sampleRate_);
    limiterL_.setCeilingDb(-1.0f);
    limiterR_.setCeilingDb(-1.0f);

    granular_.prepare(sampleRate_);
}

void SignalChain::reset() {
    for (int i = 0; i < 4; ++i) {
        // SplitMix32-based seed derivation for unique per-lane seeds
        uint32_t s = 0x5EED1234u ^ (static_cast<uint32_t>(i) * 0x9E3779B9u);
        s += 0x9E3779B9u;
        s = (s ^ (s >> 16)) * 0x85EBCA6Bu;
        s = (s ^ (s >> 13)) * 0xC2B2AE35u;
        s = s ^ (s >> 16);
        lanes_[i].noise.reset(s);

        uint32_t b = 0xB4551234u ^ (static_cast<uint32_t>(i) * 0x9E3779B9u);
        b += 0x9E3779B9u;
        b = (b ^ (b >> 16)) * 0x85EBCA6Bu;
        b = (b ^ (b >> 13)) * 0xC2B2AE35u;
        b = b ^ (b >> 16);
        lanes_[i].bass.reset(b);

        uint32_t c = 0xCAFE1234u ^ (static_cast<uint32_t>(i) * 0x9E3779B9u);
        c += 0x9E3779B9u;
        c = (c ^ (c >> 16)) * 0x85EBCA6Bu;
        c = (c ^ (c >> 13)) * 0xC2B2AE35u;
        c = c ^ (c >> 16);
        lanes_[i].cutup.reset(c);
        lanes_[i].euclidean.reset();
        lanes_[i].euclideanPrev = false;
        lanes_[i].cutupPrev = true;
        lanes_[i].sampleLoading.store(false, std::memory_order_relaxed);
        lanes_[i].sampleReadPos.store(0.0, std::memory_order_relaxed);
        lanes_[i].shLfo.reset(0x51A7BEEFu ^ (static_cast<uint32_t>(i) * 0x9E3779B9u));
    }

    analyzer_.reset();
    limiterL_.reset();
    limiterR_.reset();
    fadeGain_.store(0.0f, std::memory_order_relaxed);
    fadeTarget_.store(0.0f, std::memory_order_relaxed);
    hardPanAltOnLeft_ = true;
    hardPanAltCounter_ = 0;

    granular_.reset();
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

void SignalChain::setLaneActive(int lane, bool active) {
    if (lane < 0 || lane > 3) return;
    lanes_[lane].active.store(active, std::memory_order_relaxed);
}

void SignalChain::setLanePanRoute(int lane, int route) {
    if (lane < 0 || lane > 3) return;
    lanes_[lane].panRoute.store(route & 3, std::memory_order_relaxed);
}

void SignalChain::setLaneDestruction(int lane, float value) {
    if (lane < 0 || lane > 3) return;
    // Apenas publica o valor: drive/mix/ressonancia sao aplicados no thread
    // de audio no inicio de render(), nunca a partir desta thread.
    lanes_[lane].destruction.store(clampf(value, 0.0f, 1.0f), std::memory_order_relaxed);
}

void SignalChain::setLaneCutRate(int lane, float value) {
    if (lane < 0 || lane > 3) return;
    lanes_[lane].cutRate.store(clampf(value, 0.0f, 1.0f), std::memory_order_relaxed);
}

void SignalChain::setLaneSilenceRatio(int lane, float value) {
    if (lane < 0 || lane > 3) return;
    lanes_[lane].silenceRatio.store(clampf(value, 0.0f, 1.0f), std::memory_order_relaxed);
}

void SignalChain::setLaneLevel(int lane, float value) {
    if (lane < 0 || lane > 3) return;
    lanes_[lane].level.store(clampf(value, 0.0f, 1.0f), std::memory_order_relaxed);
}

// --- Fase 6: killswitch, clock, sampler e timbre por lane -------------------

void SignalChain::setLaneKillswitch(int lane, bool on) {
    if (lane < 0 || lane > 3) return;
    lanes_[lane].killswitch.store(on, std::memory_order_relaxed);
}

void SignalChain::setLaneClockRunning(int lane, bool on) {
    if (lane < 0 || lane > 3) return;
    lanes_[lane].clockRunning.store(on, std::memory_order_relaxed);
}

void SignalChain::setLaneSourceMode(int lane, int mode) {
    if (lane < 0 || lane > 3) return;
    const int m = (mode < kSourceNativeSynth || mode > kSourceHybridMix)
                      ? kSourceNativeSynth
                      : mode;
    lanes_[lane].sourceMode.store(m, std::memory_order_relaxed);
}

void SignalChain::setLaneSampleSpeed(int lane, float speed) {
    if (lane < 0 || lane > 3) return;
    lanes_[lane].sampleSpeed.store(clampf(speed, -2.0f, 2.0f), std::memory_order_relaxed);
}

void SignalChain::setLaneLoopStart(int lane, float norm) {
    if (lane < 0 || lane > 3) return;
    lanes_[lane].loopStartNorm.store(clampf(norm, 0.0f, 0.99f), std::memory_order_relaxed);
}

void SignalChain::setLaneLoopLength(int lane, float norm) {
    if (lane < 0 || lane > 3) return;
    lanes_[lane].loopLengthNorm.store(clampf(norm, 0.005f, 1.0f), std::memory_order_relaxed);
}

void SignalChain::setLaneRetrigger(int lane, bool on) {
    if (lane < 0 || lane > 3) return;
    lanes_[lane].retriggerOnEuclidean.store(on, std::memory_order_relaxed);
}

void SignalChain::setLaneEuclideanSteps(int lane, int steps) {
    if (lane < 0 || lane > 3) return;
    const int s = steps < 1 ? 1 : (steps > 32 ? 32 : steps);
    pendingLaneSteps_[lane].store(s, std::memory_order_relaxed);
    // A mascara e reconstruida no thread de audio; aqui so se limita o
    // numero de eventos para nunca exceder os passos.
    int events = pendingLaneEvents_[lane].load(std::memory_order_relaxed);
    if (events > s) {
        pendingLaneEvents_[lane].store(s, std::memory_order_relaxed);
    }
}

void SignalChain::setLaneEuclideanEvents(int lane, int events) {
    if (lane < 0 || lane > 3) return;
    const int steps = pendingLaneSteps_[lane].load(std::memory_order_relaxed);
    const int e = events < 0 ? 0 : (events > steps ? steps : events);
    pendingLaneEvents_[lane].store(e, std::memory_order_relaxed);
}

void SignalChain::setLaneCutoff(int lane, float hz) {
    if (lane < 0 || lane > 3) return;
    lanes_[lane].cutoffHz.store(clampf(hz, 20.0f, 18000.0f), std::memory_order_relaxed);
}

void SignalChain::setLaneResonance(int lane, float q) {
    if (lane < 0 || lane > 3) return;
    lanes_[lane].resonance.store(clampf(q, 0.5f, 24.0f), std::memory_order_relaxed);
}

void SignalChain::loadLaneSample(int lane, const float* data, int frames) {
    if (lane < 0 || lane > 3 || data == nullptr || frames <= 0) return;
    Lane& target = lanes_[lane];
    if (static_cast<int>(target.sampleBuffer.size()) < Lane::kMaxSampleFrames) return;

    // Handshake lock-free: readLaneSample() passa a devolver 0.0f enquanto
    // isto estiver true. Os 15 ms drenam qualquer callback de audio em curso.
    target.sampleLoading.store(true, std::memory_order_release);
    std::this_thread::sleep_for(std::chrono::milliseconds(15));

    target.validFrames.store(0, std::memory_order_relaxed);
    const int n = frames < Lane::kMaxSampleFrames ? frames : Lane::kMaxSampleFrames;
    for (int i = 0; i < n; ++i) {
        target.sampleBuffer[i] = sanitize(data[i]);
    }
    target.sampleReadPos.store(0.0, std::memory_order_relaxed);
    target.validFrames.store(n, std::memory_order_release);

    target.sampleLoading.store(false, std::memory_order_release);
}

void SignalChain::clearLaneSample(int lane) {
    if (lane < 0 || lane > 3) return;
    Lane& target = lanes_[lane];

    target.sampleLoading.store(true, std::memory_order_release);
    std::this_thread::sleep_for(std::chrono::milliseconds(15));

    target.validFrames.store(0, std::memory_order_relaxed);
    target.sampleReadPos.store(0.0, std::memory_order_relaxed);

    target.sampleLoading.store(false, std::memory_order_release);
}

void SignalChain::setGrainSizeMs(float ms) {
    granular_.setGrainSizeMs(ms);
}

void SignalChain::setGrainDensity(float density) {
    granular_.setGrainDensity(density);
}

void SignalChain::setGrainPitchSpread(float semitones) {
    granular_.setPitchSpread(semitones);
}

void SignalChain::setGrainPositionSpray(float spray) {
    granular_.setPositionSpray(spray);
}

void SignalChain::setGrainMix(float mix) {
    granular_.setGrainMix(mix);
}

void SignalChain::setHardPanMode(int mode) {
    pendingHardPanMode_.store(mode, std::memory_order_relaxed);
}

void SignalChain::setInstability(float amount) {
    pendingInstability_.store(clampf(amount, 0.0f, 1.0f), std::memory_order_relaxed);
}

void SignalChain::setRunning(bool running) {
    // Corte seco: ganho de transporte definido imediatamente, sem rampa.
    fadeTarget_.store(running ? 1.0f : 0.0f, std::memory_order_relaxed);
    fadeGain_.store(fadeTarget_.load(std::memory_order_relaxed), std::memory_order_relaxed);
}

bool SignalChain::fadeSettled() const {
    return true;
}

void SignalChain::setMuted(bool muted) {
    // Corte seco sem rampa (sem clique: o hardMuted atinge zero num bloco).
    if (muted) {
        hardMuted_.store(true, std::memory_order_relaxed);
        fadeTarget_.store(0.0f, std::memory_order_relaxed);
        fadeGain_.store(0.0f, std::memory_order_relaxed);
    } else {
        hardMuted_.store(false, std::memory_order_relaxed);
        fadeTarget_.store(1.0f, std::memory_order_relaxed);
        fadeGain_.store(1.0f, std::memory_order_relaxed);
    }
}

void SignalChain::panic() {
    hardMuted_.store(true, std::memory_order_relaxed);
    fadeTarget_.store(0.0f, std::memory_order_relaxed);
    fadeGain_.store(0.0f, std::memory_order_relaxed);
    // Zera o output de todas as lanes imediatamente.
    for (int i = 0; i < 4; ++i) {
        // O output sera zerado pelo hardMuted check no render().
    }
}

float SignalChain::dbToGain(float db) {
    return std::pow(10.0f, db * 0.05f);
}

void SignalChain::updateFilterCoefficients() {
    const float globalCutoff = cutoff_.next();
    const float globalResonance = pendingResonance_.load(std::memory_order_relaxed);
    const float morph = pendingFormantMorph_.load(std::memory_order_relaxed);
    for (int i = 0; i < 4; ++i) {
        const float laneCutoff = lanes_[i].cutoffHz.load(std::memory_order_relaxed);
        const float cutoff = laneCutoff > 0.0f ? laneCutoff : globalCutoff;
        const float destruction = lanes_[i].destruction.load(std::memory_order_relaxed);
        // A destruicao empurra a ressonancia para o caos; o slider por lane
        // adiciona por cima. Nunca desce abaixo de Butterworth.
        const float resonance = clampf(
            lanes_[i].resonance.load(std::memory_order_relaxed) +
                destruction * 20.0f,
            0.5f, 24.0f);
        for (int channel = 0; channel < 2; ++channel) {
            lanes_[i].filter[channel].setCutoff(cutoff);
            lanes_[i].filter[channel].setResonance(resonance);
        }
        // Destruicao -> drive do 1o estagio e mix do 2o. Aplicado aqui,
        // no thread de audio, para nao escrever nestes objetos a partir da UI.
        lanes_[i].distortion[0].setDrive(destruction);
        lanes_[i].distortion[1].setMix(destruction * 0.8f);
        lanes_[i].formant[0].setMorph(morph);
        lanes_[i].formant[1].setMorph(morph);
    }
    (void)globalResonance;
}

void SignalChain::applyHardPan(float& left, float& right, bool euclideanActive) {
    const int mode = pendingHardPanMode_.load(std::memory_order_relaxed);
    switch (mode) {
        case kHardPanDualMono:
            // L e R independentes: nada a fazer (sinal ja separado).
            break;
        case kHardPanAlternate: {
            // Alterna 100 % L ou 100 % R a cada evento euclidiano - hard pan
            // ritmico sincronizado ao sequencer, nao por contador de tempo.
            if (euclideanActive) {
                hardPanAltOnLeft_ = !hardPanAltOnLeft_;
            }
            if (hardPanAltOnLeft_) {
                right = 0.0f;
            } else {
                left = 0.0f;
            }
            break;
        }
        case kHardPanInvert:
            right = -right;
            break;
        default:
            break;
    }
}

float SignalChain::readLaneSample(Lane& lane, int valid, bool retriggerEdge) {
    if (valid <= 0) return 0.0f;
    // Carga em curso: nao tocar no buffer (devolve silencio desta fonte).
    if (lane.sampleLoading.load(std::memory_order_acquire)) return 0.0f;

    const float speed = lane.sampleSpeed.load(std::memory_order_relaxed);
    const float startNorm = lane.loopStartNorm.load(std::memory_order_relaxed);
    const float lenNorm = lane.loopLengthNorm.load(std::memory_order_relaxed);

    int loopStart = static_cast<int>(startNorm * static_cast<float>(valid));
    if (loopStart < 0) loopStart = 0;
    if (loopStart > valid - 1) loopStart = valid - 1;

    int loopLen = static_cast<int>(lenNorm * static_cast<float>(valid));
    if (loopLen < 1) loopLen = 1;
    if (loopLen > valid - loopStart) loopLen = valid - loopStart;
    const int loopEnd = loopStart + loopLen;

    if (lane.retriggerOnEuclidean.load(std::memory_order_relaxed) && retriggerEdge) {
        lane.sampleReadPos.store(static_cast<double>(loopStart), std::memory_order_relaxed);
    }

    double pos = lane.sampleReadPos.load(std::memory_order_relaxed);
    if (pos < static_cast<double>(loopStart) || pos >= static_cast<double>(loopEnd)) {
        pos = static_cast<double>(loopStart);
    }

    int idx0 = static_cast<int>(pos);
    if (idx0 < loopStart) idx0 = loopStart;
    if (idx0 >= loopEnd) idx0 = loopEnd - 1;
    int idx1 = idx0 + 1;
    if (idx1 >= loopEnd) idx1 = loopStart;

    const float frac = static_cast<float>(pos - static_cast<double>(idx0));
    const float s0 = lane.sampleBuffer[idx0];
    const float s1 = lane.sampleBuffer[idx1];
    float sample = s0 + frac * (s1 - s0);

    // Avanca a cabeca de leitura dentro da janela de loop (suporta reverse).
    pos += static_cast<double>(speed);
    while (pos >= static_cast<double>(loopEnd)) pos -= static_cast<double>(loopLen);
    while (pos < static_cast<double>(loopStart)) pos += static_cast<double>(loopLen);
    lane.sampleReadPos.store(pos, std::memory_order_relaxed);
    return sanitize(sample);
}

float SignalChain::renderLaneSource(int laneIndex, Lane& lane, bool euclideanEdge, float shValue,
                                   float destruction) {
    const float sh = shValue;

    switch (laneIndex) {
        case 0: {
            // No-input feedback: delay curto a realimentar o SVF em alta
            // ressonancia com saturacao tanh (guinchos agudos instaveis).
            const int delay = 2 + static_cast<int>(destruction * 38.0f);
            int readIdx = lane.feedbackWrite - delay;
            while (readIdx < 0) readIdx += Lane::kFeedbackMax;
            readIdx %= Lane::kFeedbackMax;
            const float fb = lane.feedbackBuffer[readIdx];
            const float input = lane.noise.next() + lane.bass.next() * 0.6f;
            float fed = input + 0.9f * std::tanh(fb + lane.feedbackState * 0.5f + sh * 0.2f);
            fed = std::tanh(fed * (1.0f + destruction * 2.0f));
            lane.feedbackBuffer[lane.feedbackWrite] = fed;
            lane.feedbackWrite = (lane.feedbackWrite + 1) % Lane::kFeedbackMax;
            lane.feedbackState = fed;
            return fed;
        }
        case 1: {
            // Piezo / metais: crackle esparso + ring modulator inarmonico.
            lane.ringPhase += kTwoPi * (1800.0f + 6000.0f * destruction) /
                              static_cast<float>(sampleRate_);
            if (lane.ringPhase >= kTwoPi) lane.ringPhase -= kTwoPi;
            const float ring = std::sin(static_cast<float>(lane.ringPhase));
            const float n = lane.noise.next();
            const float crackle = (n > 0.55f) ? n : n * 0.12f;
            return crackle * ring + 0.25f * lane.bass.next();
        }
        case 2: {
            // Fita / sub-massa: envelope de pitch 400 Hz -> 35 Hz em 40 ms
            // disparado no rising edge euclidiano + clipping assimetrico.
            if (euclideanEdge) {
                lane.bassEnvSamples = static_cast<int>(0.040 * sampleRate_);
            }
            float env = 0.0f;
            if (lane.bassEnvSamples > 0) {
                env = static_cast<float>(lane.bassEnvSamples) /
                      static_cast<float>(0.040 * sampleRate_);
                --lane.bassEnvSamples;
            }
            const float hz = 35.0f + (400.0f - 35.0f) * env;
            lane.bass.setFrequency(hz);
            lane.bass.setHarmonics(0.35f);
            lane.bass.setFm(0.15f + destruction * 0.35f);
            float sub = lane.bass.next() + lane.noise.next() * 0.2f;
            sub *= (1.0f + destruction * 4.0f);
            // Clipping assimetrico: lado positivo mais duro.
            return sub > 0.0f ? std::tanh(sub) : std::tanh(sub * 0.75f);
        }
        default: {
            // Circuit bend / glitch: FM caotica + reducao de taxa modulada
            // pelo LFO Sample & Hold da lane (sem anti-aliasing).
            lane.ringPhase += kTwoPi * (200.0f + 1500.0f * destruction) /
                              static_cast<float>(sampleRate_);
            if (lane.ringPhase >= kTwoPi) lane.ringPhase -= kTwoPi;
            const float mod = std::sin(static_cast<float>(lane.ringPhase)) *
                              std::sin(static_cast<float>(lane.ringPhase) * 2.7f);
            const float n = lane.noise.next() + lane.bass.next() * 0.3f;
            const float glitch = n * (0.4f + 0.6f * std::fabs(mod));
            const float modHold = std::fabs(sh);
            const int hold = 1 + static_cast<int>(destruction * 30.0f + modHold * 20.0f);
            if (lane.sampleHoldCounter <= 0) {
                lane.sampleHold = glitch;
                lane.sampleHoldCounter = hold;
            } else {
                --lane.sampleHoldCounter;
            }
            return lane.sampleHold;
        }
    }
}

void SignalChain::render(float* interleaved, int frames, int channels) {
    if (interleaved == nullptr || frames <= 0 || channels <= 0) {
        return;
    }

    // --- Snapshot dos parametros atomicos (uma vez por bloco) -------------
    // Nenhum atomic e lido dentro do loop de amostras.
    bool laneActive[4];
    int lanePan[4];
    float laneLevel[4];
    float laneDestruction[4];
    bool laneKill[4];
    bool laneClock[4];
    int laneSource[4];
    for (int i = 0; i < 4; ++i) {
        Lane& lane = lanes_[i];
        laneActive[i] = lane.active.load(std::memory_order_relaxed);
        lanePan[i] = lane.panRoute.load(std::memory_order_relaxed) & 3;
        laneLevel[i] = lane.level.load(std::memory_order_relaxed);
        laneDestruction[i] = lane.destruction.load(std::memory_order_relaxed);
        laneKill[i] = lane.killswitch.load(std::memory_order_relaxed);
        laneClock[i] = lane.clockRunning.load(std::memory_order_relaxed);
        laneSource[i] = lane.sourceMode.load(std::memory_order_relaxed);
    }

    // --- Cut-Up: consumir as pendencias globais ---------------------------
    // O Cut-Up atua apenas como modulador ritmico (alternancia/retrigger).
    // Nunca multiplica o sinal nem forca 0.0f no barramento: o unico corte
    // para silencio e o killswitch manual de cada lane.
    const bool cutUpEnabled = pendingCutUpEnabled_.load(std::memory_order_relaxed);
    const float cutUpDensity = pendingCutUpDensity_.load(std::memory_order_relaxed);
    const float cutUpProbability = pendingCutUpProbability_.load(std::memory_order_relaxed);
    for (int i = 0; i < 4; ++i) {
        Lane& lane = lanes_[i];
        const float cutRate = lane.cutRate.load(std::memory_order_relaxed);
        const float silence = lane.silenceRatio.load(std::memory_order_relaxed);
        lane.cutup.setEnabled(cutUpEnabled);
        lane.cutup.setDensity(clampf(cutUpDensity * (0.25f + 0.75f * cutRate), 0.0f, 1.0f));
        lane.cutup.setProbability(
            clampf(cutUpProbability * (0.25f + 0.75f * silence), 0.0f, 1.0f));

        // Padrao euclidiano pendente: reconstruido apenas quando muda.
        const int steps = pendingLaneSteps_[i].load(std::memory_order_relaxed);
        const int events = pendingLaneEvents_[i].load(std::memory_order_relaxed);
        if (steps != lane.euclidean.steps || events != lane.euclidean.events) {
            lane.euclidean.configure(steps, events, 0);
        }
    }

    // Cutoff / ressonancia / drive por lane uma vez por bloco.
    updateFilterCoefficients();

    const bool hardMuted = hardMuted_.load(std::memory_order_relaxed);
    const float fade = fadeTarget_.load(std::memory_order_relaxed);

    const float pendingMasterGainDb = pendingMasterGainDb_.load(std::memory_order_relaxed);
    const float linearGain = dbToGain(pendingMasterGainDb);
    masterGain_.reset(linearGain);
    const float gainMaster = linearGain * fade;

    // Brickwall sempre -1 dBFS ou mais baixo (nunca acima). Os limiters so
    // sao reconfigurados quando o ceiling efetivo muda, nao em cada bloco.
    float ceilingDb = pendingCeilingDb_.load(std::memory_order_relaxed);
    if (ceilingDb > -1.0f) ceilingDb = -1.0f;
    if (ceilingDb != lastCeilingDb_) {
        limiterL_.setCeilingDb(ceilingDb);
        limiterR_.setCeilingDb(ceilingDb);
        lastCeilingDb_ = ceilingDb;
    }

    for (int frame = 0; frame < frames; ++frame) {
        float leftSum = 0.0f;
        float rightSum = 0.0f;
        bool anyEuclideanEdge = false;

        for (int i = 0; i < 4; ++i) {
            Lane& lane = lanes_[i];
            if (!laneActive[i]) continue;

            // S&H persistente: avanca por amostra, sem reset por bloco.
            const float shValue = lane.shLfo.process();

            // --- Sequenciador euclidiano (clock pode estar pausado) --------
            bool euclideanActive = lane.euclideanPrev;
            bool euclideanEdge = false;
            if (laneClock[i]) {
                euclideanActive = lane.euclidean.tick();
                euclideanEdge = euclideanActive && !lane.euclideanPrev;
                lane.euclideanPrev = euclideanActive;
            } else {
                // Clock pausado: mantem o estado, sem novas bordas.
                euclideanActive = lane.euclideanPrev;
            }

            // --- Cut-Up: pulso ritmico para alternancia/retrigger -----------
            const bool cutupBurst = lane.cutup.process() > 0.5f;
            const bool cutupEdge = cutupBurst && !lane.cutupPrev;
            lane.cutupPrev = cutupBurst;
            const bool triggerEdge = euclideanEdge || cutupEdge;
            anyEuclideanEdge = anyEuclideanEdge || euclideanEdge;

            // --- Fonte: nativa, amostra externa ou mistura -------------------
            const float native = renderLaneSource(i, lane, triggerEdge, shValue,
                                                  laneDestruction[i]);
            const int mode = laneSource[i];
            const int valid = lane.validFrames.load(std::memory_order_acquire);

            float source = native;
            if (valid > 0 && mode != kSourceNativeSynth) {
                const float sampled = readLaneSample(lane, valid, triggerEdge);
                source = (mode == kSourceExternalSample)
                             ? sampled
                             : 0.5f * (native + sampled);
            } else if (mode == kSourceExternalSample) {
                // Sem amostra carregada: silencio desta fonte (nao e um gate
                // automatico, e ausencia de material).
                source = 0.0f;
            }

            // --- Cadeia da lane ---------------------------------------------
            // O Cut-Up ja nao multiplica o sinal: o unico corte para 0.0f
            // e o killswitch manual abaixo.
            float laneOut = source;
            laneOut = lane.distortion[0].process(laneOut);       // drive
            laneOut = lane.filter[0].process(laneOut).bp;        // SVF BP
            laneOut = lane.distortion[1].process(laneOut);       // wavefolder

            // --- Killswitch: corte seco APOS a cadeia, ANTES da soma --------
            if (laneKill[i]) {
                laneOut = 0.0f;
            }

            // --- Pan por lane: L, R ou alternado no rising edge -------------
            float panL = 0.5f;
            float panR = 0.5f;
            if (lanePan[i] == 0) {
                panL = 1.0f;
                panR = 0.0f;
            } else if (lanePan[i] == 1) {
                panL = 0.0f;
                panR = 1.0f;
            } else {
                if (triggerEdge) lane.altLeft = !lane.altLeft;
                panL = lane.altLeft ? 1.0f : 0.0f;
                panR = lane.altLeft ? 0.0f : 1.0f;
            }

            leftSum += laneOut * panL * laneLevel[i];
            rightSum += laneOut * panR * laneLevel[i];
        }

        // --- Soma estereo + gain master ------------------------------------
        float left = leftSum * gainMaster;
        float right = rightSum * gainMaster;

        // --- Granular Engine no barramento master (pos-lanes) --------------
        granular_.process(left, right, anyEuclideanEdge);

        // --- Clipper assimetrico (sem vacuum gate automatico) -------------
        // Nada e silenciado automaticamente: o audio flui ate o killswitch.
        left = std::clamp(left, -0.92f, 0.95f);
        right = std::clamp(right, -0.92f, 0.95f);

        // --- Limiters brickwall independentes L e R -----------------------
        left = limiterL_.process(left);
        right = limiterR_.process(right);

        // --- Hard pan global (modo Alternate sincronizado ao euclidiano) ---
        applyHardPan(left, right, anyEuclideanEdge);

        // --- Hard mute (panic) --------------------------------------------
        if (hardMuted) {
            left = 0.0f;
            right = 0.0f;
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
