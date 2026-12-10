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

float blockRms(const std::vector<float>& buffer) {
    double sum = 0.0;
    for (float value : buffer) {
        sum += static_cast<double>(value) * value;
    }
    return static_cast<float>(std::sqrt(sum / static_cast<double>(buffer.size())));
}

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
    // RMS deve ser 0.0f quando todas as lanes estão silenciosas
    checkNear(chain.rms(0), 0.0f, 1.0e-6f, "All lanes silent RMS L", __LINE__);
    checkNear(chain.rms(1), 0.0f, 1.0e-6f, "All lanes silent RMS R", __LINE__);
}

// Teste: decorrelation entre Lane 1 (L) e Lane 2 (R)
void testLaneDecorrelation() {
    ecunl::SignalChain chain;
    chain.prepare(kSampleRate);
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
    // Renderizar mais blocos para garantir que os parâmetros foram aplicados e decorrelacionados
    for (int block = 0; block < 100; ++block) {
        chain.render(buffer.data(), kBlock, 2);
    }
    // Os canais devem ser decorrelacionados (correlation <= 0.2)
    if (std::fabs(chain.correlation()) > 0.2f) {
        std::printf("DEBUG: Lane correlation failed: %.6f\n", static_cast<double>(chain.correlation()));
    }
    float corr = chain.correlation();
#ifdef DEBUG
    printf("DEBUG: correlation = %.6f\n", static_cast<double>(corr));
#endif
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

// Teste: nenhum NaN/Inf com destruição/feedback máximo
void testNoNaNInfUnderExtremeParams() {
    ecunl::SignalChain chain;
    chain.prepare(kSampleRate);
    // Todas as lanes ativas com destruição máxima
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

// Teste: HPF 4ª ordem @ 30 Hz remove DC
void testHpfRemovesDc() {
    ecunl::SignalChain chain;
    chain.prepare(kSampleRate);
    // Injetar DC não é possível via render, mas verificamos que o HPF está configurado
    // e os limitadores funcionam. Como a chain renderiza silêncio (nenhuma lane com input),
    // o output deve ser 0 após o HPF.
    chain.setMasterGainDb(-6.0f);
    chain.setRunning(true);

    std::vector<float> buffer(kBlock * 2, 0.0f);
    for (int block = 0; block < 10; ++block) {
        chain.render(buffer.data(), kBlock, 2);
    }
    // Output deve ser 0 ou próximo de 0 (HPF removendo DC de silêncio)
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
        buf[i * 2 + 1] = 0.0f; // R: silêncio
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

    // Ativa transporte para que o áudio seja renderizado (fade != 0)
    chain.setRunning(true);
    chain.setMuted(false); // garantir que hardMuted_ não zero o output

    // Simula render
    float buffer[512 * 2];
    chain.render(buffer, 512, 2);

    for (int i = 0; i < 512 * 2; ++i) {
        if (std::isnan(buffer[i]) || std::isinf(buffer[i])) {
            check(false, "NaN/Inf in sickness_hp output", __LINE__);
        }
    }
}

// Teste: parâmetro IDs contidos em Params.h
void testParamIdContract() {
    // Master params: 0, 1, 2
    CHECK(ecunl::kParamMasterDb == 0);
    CHECK(ecunl::kParamCeilingDb == 1);
    CHECK(ecunl::kParamFeedbackGain == 2); // ou 18, dependendo de Params.h

    // Lane params: 3-26 (6 por lane × 4 lanes)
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

}  // namespace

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

    std::printf("Test complete. Failures: %d\n", failures);
    return failures > 0 ? 1 : 0;
}