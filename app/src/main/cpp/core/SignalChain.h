#pragma once

#include <atomic>
#include <cstdint>
#include <vector>

#include "Analyzer.h"
#include "CutUpEngine.h"
#include "Distortion.h"
#include "DspMath.h"
#include "ExtremeBass.h"
#include "Filters.h"
#include "GranularEngine.h"
#include "Limiter.h"
#include "NoisePlethora.h"
#include "Params.h"
#include "SmoothedValue.h"

namespace ecunl {

// Filtro Butterworth 2 ordem passa-alta. Duas instancias em cascata =
// 4 ordem (~24 dB/oct), fixo em 30 Hz na saida final.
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

// Sample & Hold LFO caotico para Wow & Flutter.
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
            step_ = (target_ - current_) / static_cast<float>(holdSamples_);
        }
        current_ += step_;
        return current_;
    }

    void reset(uint32_t seed) {
        state_ = seed == 0u ? 0xEAB12345u : seed;
        current_ = 0.0f;
        target_ = 0.0f;
        step_ = 0.0f;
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

    float current() const { return current_; }

private:
    double sampleRate_ = 48000.0;
    int holdSamples_ = 2400;
    int counter_ = 0;
    float current_ = 0.0f;
    float target_ = 0.0f;
    float step_ = 0.0f;
    uint32_t state_ = 0xEAB12345u;
};

// Grafo de audio da Fase 3 - Dual-Mono Assimetrico com Cut-Up Engine.
//
//   Noise L  --\
//   Bass L    --+--> [DC offset + Dist 1] --> [SVF BP Q-extremo] --> [Dist 2 / Wavefolder]
//   Noise R  --/                                                        --> [Cut-Up Engine]
//   Bass R   --/                                                                      -->
//                                                                                     --> [Hard Pan Router]
//                                                                                     --> [HPF 30 Hz] --> [Limiter L / Limiter R]
//
// Todos os setters sao baratos e podem ser chamados de qualquer thread; so
// render() corre no thread de audio.
class SignalChain {
public:
    enum FilterMode {
        kLowpass = 0,
        kBandpass = 1,
        kHighpass = 2,
        kFormant = 3,
        kBypass = 4,
    };

    // Modo de roteamento estereo (Hard Panning).
    enum HardPanMode {
        kHardPanDualMono = 0,   // L e R independentes simultaneos (descorrelacionados)
        kHardPanAlternate = 1,  // cada burst do Cut-Up dispara 100 % L ou 100 % R
        kHardPanInvert = 2,     // inversao de fase L/R (correlacao ~ -1.0)
    };

    void prepare(double sampleRate);
    void reset();

    // --- Ruido (parametros 0-2) -------------------------------------------
    void setNoiseLevel(float level);
    void setNoiseColor(int color);
    void setNoiseDensity(float density);

    // --- Graves (parametros 3-6) ------------------------------------------
    void setBassHz(float hz);
    void setBassLevel(float level);
    void setBassFm(float amount);
    void setBassHarmonics(float amount);

    // --- Distorcao (parametros 7-9) ---------------------------------------
    void setDistortionType(int type);
    void setDistortionDrive(float drive);
    void setDistortionMix(float mix);

    // --- Filtro / Formantes (parametros 10-13) ----------------------------
    void setFilterMode(int mode);
    void setFilterCutoff(float hz);
    void setFilterResonance(float q);
    void setFormantMorph(float morph);

    // --- Pan legado (parametros 14-15) ------------------------------------
    void setPanNoise(float pan);
    void setPanBass(float pan);

    // --- Master / Ceiling (parametros 16-17) ------------------------------
    void setMasterGainDb(float db);
    void setCeilingDb(float db);

    // --- Feedback (parametro 18) ------------------------------------------
    void setFeedbackGain(float gain);

    // --- Cut-Up (parametros 19-21) ----------------------------------------
    void setCutUpEnabled(bool enabled);
    void setCutUpDensity(float density);
    void setCutUpProbability(float probability);

    // --- Hard Pan / Instability (parametros 22-23) ------------------------
    void setHardPanMode(int mode);
    void setInstability(float amount);

    // --- Lane params (parametros 3-26, 6 por lane x 4 lanes) --------------
    void setLaneActive(int lane, bool active);
    void setLanePanRoute(int lane, int route);
    void setLaneDestruction(int lane, float value);
    void setLaneCutRate(int lane, float value);
    void setLaneSilenceRatio(int lane, float value);
    void setLaneLevel(int lane, float value);

    // --- Fase 6: killswitch, clock, sampler e timbre por lane ---------------
    void setLaneKillswitch(int lane, bool on);
    void setLaneClockRunning(int lane, bool on);
    void setLaneSourceMode(int lane, int mode);
    void setLaneSampleSpeed(int lane, float speed);
    void setLaneLoopStart(int lane, float norm);
    void setLaneLoopLength(int lane, float norm);
    void setLaneRetrigger(int lane, bool on);
    void setLaneEuclideanSteps(int lane, int steps);
    void setLaneEuclideanEvents(int lane, int events);
    void setLaneCutoff(int lane, float hz);
    void setLaneResonance(int lane, float q);

    // Copia PCM mono para o buffer pre-alocado da lane. Chamado fora do
    // thread de audio: zera validFrames, copia e republica com release.
    void loadLaneSample(int lane, const float* data, int frames);
    void clearLaneSample(int lane);

    // --- Granular Engine (parametros 32-36) ---------------------------------
    void setGrainSizeMs(float ms);
    void setGrainDensity(float density);
    void setGrainPitchSpread(float semitones);
    void setGrainPositionSpray(float spray);
    void setGrainMix(float mix);

    // Fade de transporte: rampa linear de 150 ms.
    void setRunning(bool running);
    bool fadeSettled() const;

    // Silencia com a mesma rampa do transporte (sem clique).
    void setMuted(bool muted);

    // Silencio imediato para o panic.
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
    struct Lane;

    void updateFilterCoefficients();
    void applyHardPan(float& left, float& right, bool euclideanActive = false);
    static float dbToGain(float db);

    // Fase 6: geracao de fonte e leitura de amostra por lane.
    // `shValue` e `destruction` vem do snapshot por bloco (sem atomics no loop).
    float renderLaneSource(int laneIndex, Lane& lane, bool euclideanEdge, float shValue,
                           float destruction);
    float readLaneSample(Lane& lane, int valid, bool retriggerEdge);

    double sampleRate_ = 48000.0;

public:
    // Secuencer euclidiano (Fase 5): zero alocacoes, bitmask ate 32 passos.
    // Cada lane tem seu proprio configuracao de passos/eventos e clock independente.
    struct Euclidean {
        int steps = 8;
        int events = 3;
        int position = 0;
        uint32_t mask = 0;

        // Clock musical: amostras por etapa completa do padrao
        double sampleCounter = 0.0;
        double samplesPerStep = 6000.0; // Default: 8 Hz @ 48kHz (semicolcheias a 120 BPM)

        Euclidean(int s = 8, int e = 3, int initialOffset = 0) {
            configure(s, e, initialOffset);
        }

        void setClockRate(double sampleRate, double stepHz) {
            if (sampleRate > 0.0 && stepHz > 0.0) {
                samplesPerStep = sampleRate / stepHz;
            }
        }

        void reset() {
            position = 0;
            sampleCounter = 0.0;
        }

        // Configurar padrao: steps (1-32), events (0-steps), initialOffset (0=pro-pisca)
        void configure(int s, int e, int initialOffset = 0) {
            steps = (s < 1) ? 1 : (s > 32 ? 32 : s);
            events = (e < 0) ? 0 : (e > steps ? steps : e);
            position = ((initialOffset % steps) + steps) % steps;
            mask = 0;

            if (events == 0) return;

            // Distribuicao euclidiana exata (Bjorklund) em O(steps) sem alocacao
            // Inicia bucket em steps - events para gerar o padrao classico [1,0,0,1,0,0,1,0] (Tresillo)
            int bucket = steps - events;
            for (int i = 0; i < steps; ++i) {
                bucket += events;
                if (bucket >= steps) {
                    bucket -= steps;
                    mask |= (1u << i);
                }
            }
        }

        // Avanca o clock por sample (chamar uma vez por frame no loop de render)
        bool tick() {
            bool active = (mask & (1u << position)) != 0;
            sampleCounter += 1.0;
            if (sampleCounter >= samplesPerStep) {
                sampleCounter -= samplesPerStep;
                position = (position + 1) % steps;
            }
            return active;
        }
    };

private:
    // Estrutura de Lane (4 lanes independentes).
    struct Lane {
        // Tamanho maximo do buffer de amostra: 15 s mono @ 48 kHz.
        static constexpr int kMaxSampleFrames = 720000;
        // Tamanho do delay de feedback interno (no-input) da Lane 0.
        static constexpr int kFeedbackMax = 64;

        NoisePlethora noise;
        ExtremeBass bass;
        Distortion distortion[2];
        Svf filter[2];
        FormantBank formant[2];
        CutUpEngine cutup;
        Limiter limiter[2];

        // --- Parametros de estado (escritos fora do thread de audio) ---------
        // Todos atomicos: os setters correm na thread JNI/UI enquanto render()
        // os le. O snapshot por bloco evita leituras repetidas no loop quente.
        std::atomic<bool> active{false};
        std::atomic<int> panRoute{0}; // 0=L, 1=R, 2=L<->R alternado por rising edge
        std::atomic<float> level{0.5f};

        std::atomic<float> destruction{0.3f};
        std::atomic<float> cutRate{0.5f};
        std::atomic<float> silenceRatio{0.3f};

        std::atomic<int> noiseColor{NoisePlethora::kWhite};

        // Sequenciador euclidiano (Fase 5/6) - padroes ritmicos por lane.
        Euclidean euclidean;
        bool euclideanPrev = false; // deteccao de rising edge

        // LFO Sample & Hold persistente por lane (Wow/Flutter). O estado vive
        // aqui e nunca e reiniciado por bloco; so prepare()/reset() o tocam.
        SAndH shLfo;

        // --- Fase 6: killswitch / clock / sampler ----------------------------
        std::atomic<bool> killswitch{false};
        std::atomic<bool> clockRunning{true};
        std::atomic<int> sourceMode{kSourceNativeSynth};
        std::atomic<float> sampleSpeed{1.0f};
        std::atomic<float> loopStartNorm{0.0f};
        std::atomic<float> loopLengthNorm{1.0f};
        std::atomic<bool> retriggerOnEuclidean{false};
        std::atomic<float> cutoffHz{2000.0f};
        std::atomic<float> resonance{0.707f};

        // Buffer PCM mono pre-alocado em prepare(). Nunca alocado em render().
        std::vector<float> sampleBuffer;
        std::atomic<int> validFrames{0};

        // Handshake de carga: true enquanto o buffer esta a ser copiado.
        // readLaneSample() devolve 0.0f imediatamente neste estado.
        std::atomic<bool> sampleLoading{false};

        // --- Estado exclusivo do thread de audio -----------------------------
        std::atomic<double> sampleReadPos{0.0};

        // Pulso do Cut-Up (usado apenas para alternancia/retrigger; nunca
        // para silenciar o barramento).
        bool cutupPrev = true;

        // Feedback curto (Lane 0 no-input feedback).
        float feedbackBuffer[kFeedbackMax] = {};
        int feedbackWrite = 0;
        float feedbackState = 0.0f;

        // Pan alternado por lane (panRoute == 2).
        bool altLeft = true;

        // Envelope de pitch do grave (Lane 2).
        int bassEnvSamples = 0;

        // Reducao de taxa (Lane 3) e ring modulator (Lane 1/3).
        float sampleHold = 0.0f;
        int sampleHoldCounter = 0;
        double ringPhase = 0.0;
    };
    Lane lanes_[4];

    Analyzer analyzer_;

    // Limiters brickwall independentes L e R na saida master.
    Limiter limiterL_;
    Limiter limiterR_;
    // Ultimo ceiling efetivo aplicado aos limiters (thread de audio).
    // Evita chamar setCeilingDb() em todos os blocos.
    float lastCeilingDb_ = 100.0f;
    GranularEngine granular_;

    // Smoothers (apenas para ganhos de transporte, nunca para gates de corte).
    SmoothedValue noiseLevel_;
    SmoothedValue bassLevel_;
    SmoothedValue masterGain_;
    SmoothedValue cutoff_;

    // Fade de arranque/paragem: corte seco (sem rampa).
    std::atomic<float> fadeTarget_{0.0f};
    std::atomic<float> fadeGain_{0.0f};

    // Fase de alternancia L/R para kHardPanAlternate.
    bool hardPanAltOnLeft_ = true;
    int hardPanAltCounter_ = 0;

    // Parametros pendentes (ativados no proximo bloco de audio).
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

    // Fase 6: configuracao euclidiana pendente por lane (escrita fora do
    // thread de audio; aplicada no inicio de render() apenas quando muda).
    std::atomic<int> pendingLaneSteps_[4];
    std::atomic<int> pendingLaneEvents_[4];

    std::atomic<bool> hardMuted_{true};

    // Estado de feedback (compartilhado com AudioEngine via ring buffer).
    float feedbackGain_ = 0.0f;
};

}  // namespace ecunl
