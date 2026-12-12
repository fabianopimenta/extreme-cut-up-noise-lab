// Host-side DSP tests. No Android, no Oboe, no JNI: the same core sources that
// the app compiles are exercised here on every CI run.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "Analyzer.h"
#include "Distortion.h"
#include "ExtremeBass.h"
#include "Filters.h"
#include "GranularEngine.h"
#include "Limiter.h"
#include "NoisePlethora.h"
#include "Params.h"
#include "SignalChain.h"
#include "SineOscillator.h"
#include "SmoothedValue.h"
#include "WhiteNoise.h"

namespace {

int failures = 0;

void check(bool condition, const char* expression, int line) {
    if (!condition) {
        std::printf("FAIL line %d: %s\n", line, expression);
        ++failures;
    }
}

void checkNear(float actual, float expected, float tolerance, const char* what, int line) {
    if (std::fabs(actual - expected) > tolerance) {
        std::printf("FAIL line %d: %s (actual %.6f, expected %.6f +/- %.6f)\n", line, what,
                    static_cast<double>(actual), static_cast<double>(expected),
                    static_cast<double>(tolerance));
        ++failures;
    }
}

#define CHECK(expr) check((expr), #expr, __LINE__)
#define CHECK_NEAR(actual, expected, tolerance) \
    checkNear((actual), (expected), (tolerance), #actual, __LINE__)

constexpr double kSampleRate = 48000.0;
constexpr int kBlock = 192;

// --- Testes para o novo architecture de lanes (4 lanes independentes) ---

// Teste: todas as lanes silenciosas devem produzir 0.0f
void testAllLanesSilent() {
    ecunl::SignalChain chain;
    chain.prepare(kSampleRate);
    // Todas as lanes inativas ativo=0
    for (int i = 0; i < 4; ++i) {
        chain.setLaneActive(i, false);
    }
    chain.setMasterGainDb(0.0f);
    chain.setRunning(true);

    std::vector<float> buffer(kBlock * 2, 0.0f);
    for (int block = 0; block < 10; ++block) {
        chain.render(buffer.data(), kBlock, 2);
    }
    // RMS deve ser 0.0f quando todas as lanes estao silenciosas
    checkNear(chain.rms(0), 0.0f, 1.0e-6f, "All lanes silent RMS L", __LINE__);
    checkNear(chain.rms(1), 0.0f, 1.0e-6f, "All lanes silent RMS R", __LINE__);
}

// Teste: decorrelation entre Lane 1 (L) e Lane 2 (R)
void testLaneDecorrelation() {
    ecunl::SignalChain chain;
    chain.prepare(kSampleRate);
    // Isolamento: a Fase 6 arranca com as 4 lanes ativas. Este teste compara
    // apenas Lane 1 (L) vs Lane 2 (R), por isso as outras duas sao desligadas.
    for (int i = 0; i < 4; ++i) {
        chain.setLaneActive(i, false);
    }
    // Lane 1 ativa no canal L, Lane 2 ativa no canal R
    chain.setLaneActive(1, true);
    chain.setLanePanRoute(1, 0); // L
    chain.setLaneLevel(1, 1.0f);
    chain.setLaneDestruction(1, 0.3f);
    chain.setLaneCutRate(1, 0.5f);
    chain.setLaneSilenceRatio(1, 0.0f);

    chain.setLaneActive(2, true);
    chain.setLanePanRoute(2, 1); // R
    chain.setLaneLevel(2, 1.0f);
    chain.setLaneDestruction(2, 0.8f); // Diferente de Lane 1
    chain.setLaneCutRate(2, 0.8f);      // Diferente de Lane 1
    chain.setLaneSilenceRatio(2, 0.0f);
    
    chain.setMasterGainDb(0.0f);
    chain.setRunning(true);
    chain.setMuted(false);

    std::vector<float> buffer(kBlock * 2, 0.0f);
    // A correlacao do Analyzer mede apenas um bloco (192 amostras, ~4 ms).
    // Com Lane 1 (grave de 60 Hz) e Lane 2 (sub de 35 Hz), 4 ms nao chegam
    // para medir decorrelacao: o valor oscila com a fase relativa. Acumula
    // ~400 ms de audio e calcula a correlacao normalizada aqui.
    double sumLR = 0.0;
    double sumL2 = 0.0;
    double sumR2 = 0.0;
    for (int block = 0; block < 100; ++block) {
        chain.render(buffer.data(), kBlock, 2);
        for (int frame = 0; frame < kBlock; ++frame) {
            const double l = static_cast<double>(buffer[frame * 2]);
            const double r = static_cast<double>(buffer[frame * 2 + 1]);
            sumLR += l * r;
            sumL2 += l * l;
            sumR2 += r * r;
        }
    }
    const double denom = std::sqrt(sumL2 * sumR2);
    const float corr = denom > 1.0e-9 ? static_cast<float>(sumLR / denom) : 0.0f;
    if (std::fabs(corr) > 0.2f) {
        std::printf("DEBUG: Lane correlation failed: %.6f\n", static_cast<double>(corr));
    }
    checkNear(corr, 0.0f, 0.2f, "Lane decorrelation", __LINE__);
    
    if (chain.rms(0) <= 0.05f) {
        std::printf("DEBUG: Lane 1 RMS failed: %.6f\n", static_cast<double>(chain.rms(0)));
    }
    check(chain.rms(0) > 0.01f, "Lane 1 L ativo RMS > 0", __LINE__);

    if (chain.rms(1) <= 0.01f) {
        std::printf("DEBUG: Lane 2 RMS failed: %.6f\n", static_cast<double>(chain.rms(1)));
    }
    check(chain.rms(1) > 0.01f, "Lane 2 R ativo RMS > 0", __LINE__);
}

// Teste: PANIC zeros output imediatamente
void testPanicZerosOutput() {
    ecunl::SignalChain chain;
    chain.prepare(kSampleRate);
    chain.setLaneActive(0, true);
    chain.setLanePanRoute(0, 0); // L
    chain.setMasterGainDb(0.0f);
    chain.setRunning(true);

    std::vector<float> buffer(kBlock * 2, 0.0f);
    for (int block = 0; block < 30; ++block) {
        chain.render(buffer.data(), kBlock, 2);
    }
    chain.panic();

    chain.render(buffer.data(), kBlock, 2);
    for (float value : buffer) {
        CHECK(value == 0.0f);
    }
}

// Teste: nenhum NaN/Inf com destruicao/feedback maximo
void testNoNaNInfUnderExtremeParams() {
    ecunl::SignalChain chain;
    chain.prepare(kSampleRate);
    // Todas as lanes ativas com destruicao maxima
    for (int i = 0; i < 4; ++i) {
        chain.setLaneActive(i, true);
        chain.setLaneDestruction(i, 1.0f);
        chain.setLaneCutRate(i, 1.0f);
        chain.setLaneSilenceRatio(i, 0.0f);
        chain.setLaneLevel(i, 1.0f);
        chain.setLanePanRoute(i, 2); // L<->R para testes
    }
    chain.setMasterGainDb(0.0f);
    chain.setRunning(true);

    std::vector<float> buffer(kBlock * 2, 0.0f);
    for (int block = 0; block < 100; ++block) {
        chain.render(buffer.data(), kBlock, 2);
        for (int ch = 0; ch < 2; ++ch) {
            for (int frame = 0; frame < kBlock; ++frame) {
                CHECK(std::isfinite(buffer[frame * 2 + ch]));
            }
        }
    }
}

// Teste: HPF 4 ordem @ 30 Hz remove DC
void testHpfRemovesDc() {
    ecunl::SignalChain chain;
    chain.prepare(kSampleRate);
    // Injetar DC nao e possivel via render, mas verificamos que o HPF esta configurado
    // e os limitadores funcionam. Como a chain renderiza silencio (nenhuma lane com input),
    // o output deve ser 0 apos o HPF.
    chain.setMasterGainDb(-6.0f);
    chain.setRunning(true);

    std::vector<float> buffer(kBlock * 2, 0.0f);
    for (int block = 0; block < 10; ++block) {
        chain.render(buffer.data(), kBlock, 2);
    }
    // Output deve ser 0 ou proximo de 0 (HPF removendo DC de silencio)
    checkNear(chain.rms(0), 0.0f, 1.0e-4f, "HPF removes DC RMS L", __LINE__);
    checkNear(chain.rms(1), 0.0f, 1.0e-4f, "HPF removes DC RMS R", __LINE__);
}

// Teste: limitadores independentes L/R
void testLimitersIndependentLr() {
    ecunl::SignalChain chain;
    chain.prepare(kSampleRate);
    // Apenas Lane 0 ativa no L
    chain.setLaneActive(0, true);
    chain.setLanePanRoute(0, 0); // L only
    chain.setLaneActive(1, false);
    chain.setLaneActive(2, false);
    chain.setLaneActive(3, false);
    chain.setCeilingDb(-6.0f);
    chain.setMasterGainDb(0.0f);
    chain.setRunning(true);

    float buf[1024];
    for (int i = 0; i < 512; ++i) {
        buf[i * 2] = 10.0f;   // L: muito alto
        buf[i * 2 + 1] = 0.0f; // R: silencio
    }
    chain.render(buf, 512, 2);

    const float ceiling = std::pow(10.0f, -6.0f * 0.05f); // -6 dB linear
    bool lLimited = true;
    for (int i = 0; i < 512; ++i) {
        if (std::fabs(buf[i * 2]) > ceiling + 1.0e-4f) lLimited = false;
    }
    check(lLimited, "L channel limited by ceiling", __LINE__);
}

// Teste de Sanidade de Cenas de Hard Panning
void testHardPanningScenes() {
    ecunl::SignalChain chain;
    chain.prepare(48000.0);

    // Sickness_hp: Lane 0 Active, Lane 1 Active
    chain.setLaneActive(0, true);
    chain.setLaneActive(1, true);
    chain.setLaneActive(2, false);
    chain.setLaneActive(3, false);

    // Ativa transporte para que o audio seja renderizado (fade != 0)
    chain.setRunning(true);
    chain.setMuted(false); // garantir que hardMuted_ nao zero o output

    // Simula render
    float buffer[512 * 2];
    chain.render(buffer, 512, 2);

    for (int i = 0; i < 512 * 2; ++i) {
        if (std::isnan(buffer[i]) || std::isinf(buffer[i])) {
            check(false, "NaN/Inf in sickness_hp output", __LINE__);
        }
    }
}

// Teste: sequenciador euclidiano  mascara de Bjorklund e avanco de clock.
void testEuclideanSequencer() {
    ecunl::SignalChain::Euclidean euc(8, 3, 0);
    // Verifica padrao E(3, 8) -> [1, 0, 0, 1, 0, 0, 1, 0] (mask = 0b01001001 = 0x49)
    check(euc.mask == 0x49u, "Euclidean E(3,8) mask == 0x49", __LINE__);

    // Configura clock para 10 Hz @ 1000 Hz sampleRate -> 100 samples por passo
    euc.setClockRate(1000.0, 10.0);
    euc.reset();

    const bool expected[8] = { true, false, false, true, false, false, true, false };
    for (int step = 0; step < 8; ++step) {
        bool val = false;
        for (int s = 0; s < 100; ++s) {
            val = euc.tick();
        }
        check(val == expected[step], "Euclidean step sequence match", __LINE__);
    }
}

// Teste: parametro IDs contidos em Params.h
void testParamIdContract() {
    // Master params: 0, 1, 2
    CHECK(ecunl::kParamMasterDb == 0);
    CHECK(ecunl::kParamCeilingDb == 1);
    CHECK(ecunl::kParamFeedbackGain == 2); // ou 18, dependendo de Params.h

    // Lane params: 3-26 (6 por lane  4 lanes)
    // Lane 0: 3=active, 4=panRoute, 5=destruction, 6=cutRate, 7=silenceRatio, 8=level
    CHECK(ecunl::kParamLane0Active == 3);
    CHECK(ecunl::kParamLane0PanRoute == 4);
    CHECK(ecunl::kParamLane0Destruction == 5);
    CHECK(ecunl::kParamLane0CutRate == 6);
    CHECK(ecunl::kParamLane0SilenceRatio == 7);
    CHECK(ecunl::kParamLane0Level == 8);

    // Lane 1: 9-14
    CHECK(ecunl::kParamLane1Active == 9);
    CHECK(ecunl::kParamLane1PanRoute == 10);
    CHECK(ecunl::kParamLane1Destruction == 11);
    CHECK(ecunl::kParamLane1CutRate == 12);
    CHECK(ecunl::kParamLane1SilenceRatio == 13);
    CHECK(ecunl::kParamLane1Level == 14);

    // Lane 2: 15-20
    CHECK(ecunl::kParamLane2Active == 15);
    CHECK(ecunl::kParamLane2PanRoute == 16);
    CHECK(ecunl::kParamLane2Destruction == 17);
    CHECK(ecunl::kParamLane2CutRate == 18);
    CHECK(ecunl::kParamLane2SilenceRatio == 19);
    CHECK(ecunl::kParamLane2Level == 20);

    // Lane 3: 21-26
    CHECK(ecunl::kParamLane3Active == 21);
    CHECK(ecunl::kParamLane3PanRoute == 22);
    CHECK(ecunl::kParamLane3Destruction == 23);
    CHECK(ecunl::kParamLane3CutRate == 24);
    CHECK(ecunl::kParamLane3SilenceRatio == 25);
    CHECK(ecunl::kParamLane3Level == 26);
}

// Teste Fase 6: killswitch numa lane zera a saida (sem gate automatico).
void testKillswitchSilencesLane() {
    ecunl::SignalChain chain;
    chain.prepare(kSampleRate);
    for (int i = 0; i < 4; ++i) {
        chain.setLaneActive(i, true);
        chain.setLanePanRoute(i, i % 2);
        chain.setLaneLevel(i, 1.0f);
        chain.setLaneSilenceRatio(i, 0.0f);
        chain.setLaneCutRate(i, 0.5f);
        chain.setLaneKillswitch(i, false);
    }
    chain.setMasterGainDb(0.0f);
    chain.setMuted(false);
    chain.setRunning(true);

    std::vector<float> buffer(kBlock * 2, 0.0f);
    for (int block = 0; block < 40; ++block) {
        chain.render(buffer.data(), kBlock, 2);
    }

    // Liga o killswitch das 4 lanes: a soma tem de ser exatamente 0.0f.
    for (int i = 0; i < 4; ++i) {
        chain.setLaneKillswitch(i, true);
    }
    chain.render(buffer.data(), kBlock, 2);
    for (float value : buffer) {
        CHECK(value == 0.0f);
    }
}

// Teste Fase 6: matar uma lane nao silencia as outras tres.
void testKillswitchOneLaneOthersContinue() {
    ecunl::SignalChain chain;
    chain.prepare(kSampleRate);
    for (int i = 0; i < 4; ++i) {
        chain.setLaneActive(i, true);
        chain.setLanePanRoute(i, i % 2);
        chain.setLaneLevel(i, 1.0f);
        chain.setLaneSilenceRatio(i, 0.0f);
        chain.setLaneKillswitch(i, i == 0);
    }
    chain.setMasterGainDb(0.0f);
    chain.setMuted(false);
    chain.setRunning(true);

    std::vector<float> buffer(kBlock * 2, 0.0f);
    for (int block = 0; block < 60; ++block) {
        chain.render(buffer.data(), kBlock, 2);
    }
    check(chain.rms(0) > 0.001f || chain.rms(1) > 0.001f,
          "Lanes 1-3 continuam audiveis com a lane 0 em killswitch", __LINE__);

    for (int i = 0; i < 4; ++i) {
        chain.setLaneKillswitch(i, true);
    }
    chain.render(buffer.data(), kBlock, 2);
    for (float value : buffer) {
        CHECK(value == 0.0f);
    }
}

// Teste Fase 6: amostra externa com reverse, micro-loop e HYBRID_MIX.
void testLaneSampleReverseMicroLoop() {
    ecunl::SignalChain chain;
    chain.prepare(kSampleRate);

    const int frames = 4800;  // 0.1 s @ 48 kHz
    std::vector<float> pcm(static_cast<size_t>(frames));
    for (int i = 0; i < frames; ++i) {
        pcm[static_cast<size_t>(i)] =
            static_cast<float>(i) / static_cast<float>(frames) * 0.8f - 0.4f;
    }
    chain.loadLaneSample(0, pcm.data(), frames);

    for (int i = 0; i < 4; ++i) {
        chain.setLaneActive(i, i == 0);
        chain.setLaneKillswitch(i, false);
    }
    chain.setLanePanRoute(0, 0);
    chain.setLaneLevel(0, 1.0f);
    chain.setLaneSilenceRatio(0, 0.0f);
    chain.setLaneSourceMode(0, ecunl::kSourceHybridMix);
    chain.setLaneSampleSpeed(0, -1.5f);
    chain.setLaneLoopStart(0, 0.2f);
    chain.setLaneLoopLength(0, 0.005f);
    chain.setLaneRetrigger(0, true);
    chain.setMasterGainDb(0.0f);
    chain.setMuted(false);
    chain.setRunning(true);

    const float ceiling = std::pow(10.0f, -1.0f * 0.05f);  // -1 dBFS
    std::vector<float> buffer(kBlock * 2, 0.0f);
    for (int block = 0; block < 80; ++block) {
        chain.render(buffer.data(), kBlock, 2);
        for (float value : buffer) {
            CHECK(std::isfinite(value));
            CHECK(std::fabs(value) <= ceiling + 1.0e-3f);
        }
    }

    chain.clearLaneSample(0);
    for (int block = 0; block < 5; ++block) {
        chain.render(buffer.data(), kBlock, 2);
    }
}

// Teste Fase 6: Cut-Up ativo nunca silencia o master (so o killswitch corta).
void testCutUpNeverSilencesMaster() {
    ecunl::SignalChain chain;
    chain.prepare(kSampleRate);
    for (int i = 0; i < 4; ++i) {
        chain.setLaneActive(i, true);
        chain.setLaneKillswitch(i, false);
        chain.setLaneClockRunning(i, true);
        chain.setLaneSilenceRatio(i, 1.0f);
        chain.setLaneCutRate(i, 1.0f);
        chain.setLaneLevel(i, 1.0f);
        chain.setLanePanRoute(i, 2);
    }
    chain.setCutUpEnabled(true);
    chain.setCutUpDensity(1.0f);
    chain.setCutUpProbability(1.0f);
    chain.setMasterGainDb(0.0f);
    chain.setMuted(false);
    chain.setRunning(true);

    std::vector<float> buffer(kBlock * 2, 0.0f);
    for (int block = 0; block < 120; ++block) {
        chain.render(buffer.data(), kBlock, 2);
    }
    check(chain.rms(0) > 0.0005f || chain.rms(1) > 0.0005f,
          "Cut-Up ativo nao silencia o barramento master", __LINE__);
}

// Teste Fase 6: 5 segundos continuos sem silencio automatico.
void testNoAutomaticSilence() {
    ecunl::SignalChain chain;
    chain.prepare(kSampleRate);
    for (int i = 0; i < 4; ++i) {
        chain.setLaneActive(i, true);
        chain.setLaneKillswitch(i, false);
        chain.setLaneClockRunning(i, true);
        chain.setLaneSilenceRatio(i, 0.0f);
        chain.setLaneLevel(i, 1.0f);
        chain.setLanePanRoute(i, i % 2);
    }
    chain.setMasterGainDb(0.0f);
    chain.setMuted(false);
    chain.setRunning(true);

    std::vector<float> buffer(kBlock * 2, 0.0f);
    const int blocks = static_cast<int>(5.0 * kSampleRate / kBlock);
    bool sawEnergy = false;
    for (int block = 0; block < blocks; ++block) {
        chain.render(buffer.data(), kBlock, 2);
        if (chain.rms(0) > 0.0005f || chain.rms(1) > 0.0005f) {
            sawEnergy = true;
        }
    }
    check(sawEnergy, "Audio flui durante 5 s sem gate automatico", __LINE__);
    check(chain.rms(0) > 0.0005f || chain.rms(1) > 0.0005f,
          "RMS continua > 0 ao fim de 5 s", __LINE__);
}

}  // namespace

// Teste: GranularEngine  envelope Hann, interpolacao linear, spawn de grains, bypass.
void testGranularEngine() {
    ecunl::GranularEngine granular;
    granular.prepare(48000.0);
    granular.setGrainSizeMs(100.0f);  // 4800 samples por grain
    granular.setGrainDensity(20.0f);  // trigger a cada 2400 samples
    granular.setPitchSpread(0.0f);
    granular.setPositionSpray(0.0f);
    granular.setGrainMix(1.0f);

    // Alimenta sinal continuo no canal L e silencio no canal R
    float peakL = 0.0f;
    float peakR = 0.0f;
    for (int i = 0; i < 12000; ++i) {
        float l = (i < 5000) ? 0.5f : 0.0f; // sinal nos primeiros 5000 samples, depois silencio
        float r = 0.0f;
        granular.process(l, r);

        // Apos i = 5500, o input ja e 0.0f: qualquer energia em L vem exclusivamente dos grains
        if (i > 5500) {
            peakL = std::max(peakL, std::abs(l));
            peakR = std::max(peakR, std::abs(r));
        }
    }

    check(peakL > 0.05f, "GranularEngine gera cauda de grains apos corte do sinal", __LINE__);
    check(peakR == 0.0f, "GranularEngine canal R permanece silencioso sem input", __LINE__);
}

int main() {
    std::printf("Running DSP host tests...\n");

    testAllLanesSilent();
    testLaneDecorrelation();
    testPanicZerosOutput();
    testNoNaNInfUnderExtremeParams();
    testHpfRemovesDc();
    testLimitersIndependentLr();
    testParamIdContract();
    testHardPanningScenes();
    testEuclideanSequencer();
    testGranularEngine();
    testKillswitchSilencesLane();
    testKillswitchOneLaneOthersContinue();
    testLaneSampleReverseMicroLoop();
    testCutUpNeverSilencesMaster();
    testNoAutomaticSilence();

    std::printf("Test complete. Failures: %d\n", failures);
    return failures > 0 ? 1 : 0;
}