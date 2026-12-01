// Host-side DSP tests. No Android, no Oboe, no JNI: the same core sources that
// the app compiles are exercised here on every CI run.

#include <cmath>
#include <cstdio>
#include <vector>

#include "Limiter.h"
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

void testSineFrequency() {
    ecunl::SineOscillator oscillator;
    oscillator.prepare(kSampleRate);
    oscillator.setFrequency(1000.0f);

    int crossings = 0;
    float previous = oscillator.process();
    for (int i = 0; i < static_cast<int>(kSampleRate); ++i) {
        const float value = oscillator.process();
        if ((previous <= 0.0f && value > 0.0f) || (previous >= 0.0f && value < 0.0f)) {
            ++crossings;
        }
        previous = value;
    }

    // 1 kHz over one second -> 2000 zero crossings, one sample of tolerance.
    CHECK(crossings >= 1998 && crossings <= 2002);
}

void testWhiteNoiseBounds() {
    ecunl::WhiteNoise noise(0x12345678u);
    double sumSquares = 0.0;
    for (int i = 0; i < 100000; ++i) {
        const float value = noise.process();
        CHECK(value >= -1.0f && value <= 1.0f);
        sumSquares += static_cast<double>(value) * value;
    }
    const double rms = std::sqrt(sumSquares / 100000.0);
    CHECK(rms > 0.55 && rms < 0.60);
}

void testSmoothedValueConverges() {
    ecunl::SmoothedValue smoother;
    smoother.prepare(kSampleRate, 10.0f);
    smoother.reset(0.0f);
    smoother.setTarget(1.0f);

    float value = 0.0f;
    for (int i = 0; i < static_cast<int>(kSampleRate); ++i) {
        value = smoother.next();
    }
    CHECK_NEAR(value, 1.0f, 0.001f);
    CHECK(smoother.settled());
}

void testLimiterCeiling() {
    ecunl::Limiter limiter;
    limiter.prepare(kSampleRate);
    limiter.setCeilingDb(-6.0f);

    const float ceiling = ecunl::dbToGain(-6.0f);
    float maximum = 0.0f;
    for (int i = 0; i < static_cast<int>(kSampleRate); ++i) {
        const float input = 3.0f * std::sin(ecunl::kTwoPi * 100.0f * static_cast<float>(i) / 48000.0f);
        const float output = limiter.process(input);
        if (i > 480) {
            maximum = std::max(maximum, std::fabs(output));
        }
    }
    CHECK(maximum <= ceiling + 1.0e-4f);
}

void testPanicIsSilent() {
    ecunl::SignalChain chain;
    chain.prepare(kSampleRate);
    chain.setSineLevel(1.0f);
    chain.setNoiseLevel(1.0f);
    chain.setMasterGainDb(0.0f);
    chain.setMuted(false);
    chain.setRunning(true);

    std::vector<float> buffer(192 * 2, 0.0f);
    for (int block = 0; block < 60; ++block) {
        chain.render(buffer.data(), 192, 2);
    }
    CHECK(chain.rms(0) > 0.1f);

    chain.panic();

    chain.render(buffer.data(), 192, 2);
    for (float value : buffer) {
        CHECK(value == 0.0f);
    }
}

void testChainFadeAndStereo() {
    ecunl::SignalChain chain;
    chain.prepare(kSampleRate);
    chain.setSineLevel(0.5f);
    chain.setNoiseLevel(0.0f);
    chain.setMasterGainDb(0.0f);
    chain.setCeilingDb(0.0f);
    chain.setMuted(false);
    chain.setRunning(true);

    std::vector<float> buffer(192 * 2, 0.0f);
    for (int block = 0; block < 60; ++block) {
        chain.render(buffer.data(), 192, 2);
    }

    CHECK(chain.rms(0) > 0.2f);
    for (int frame = 0; frame < 192; ++frame) {
        CHECK_NEAR(buffer[frame * 2], buffer[frame * 2 + 1], 1.0e-6f);
    }
}

void testChainRespectsCeiling() {
    ecunl::SignalChain chain;
    chain.prepare(kSampleRate);
    chain.setSineLevel(1.0f);
    chain.setNoiseLevel(0.0f);
    chain.setMasterGainDb(0.0f);
    chain.setCeilingDb(-9.0f);
    chain.setMuted(false);
    chain.setRunning(true);

    const float ceiling = ecunl::dbToGain(-9.0f);
    std::vector<float> buffer(192 * 2, 0.0f);
    float maximum = 0.0f;
    for (int block = 0; block < 300; ++block) {
        chain.render(buffer.data(), 192, 2);
        for (float value : buffer) {
            maximum = std::max(maximum, std::fabs(value));
        }
    }
    CHECK(maximum <= ceiling + 1.0e-4f);
    CHECK(maximum > ceiling * 0.9f);
}

void testFadeTargetReachesZero() {
    ecunl::SignalChain chain;
    chain.prepare(kSampleRate);
    chain.setRunning(true);

    std::vector<float> buffer(192 * 2, 0.0f);
    for (int block = 0; block < 2000; ++block) {
        chain.render(buffer.data(), 192, 2);
    }
    CHECK(chain.fadeSettled());

    chain.setRunning(false);
    for (int block = 0; block < 2000; ++block) {
        chain.render(buffer.data(), 192, 2);
    }
    CHECK(chain.fadeSettled());
}

// Regressao do defeito reportado no aparelho: STOP cortava o audio a seco.
// A rampa de 150 ms tem de ser continua, monotona e terminar em zero exato.
void testFadeOutIsRampNotCut() {
    ecunl::SignalChain chain;
    chain.setSineFrequency(2000.0f);
    chain.setSineLevel(0.5f);
    chain.setNoiseLevel(0.0f);
    chain.setMasterGainDb(0.0f);
    chain.setCeilingDb(0.0f);
    chain.prepare(kSampleRate);
    chain.setMuted(false);
    chain.setRunning(true);

    std::vector<float> buffer(192 * 2, 0.0f);
    for (int block = 0; block < 100 && !chain.fadeSettled(); ++block) {
        chain.render(buffer.data(), 192, 2);
    }
    CHECK(chain.fadeSettled());

    chain.setRunning(false);

    int blocks = 0;
    float previousPeak = 0.5f;
    bool monotonic = true;
    while (!chain.fadeSettled() && blocks < 1000) {
        chain.render(buffer.data(), 192, 2);
        float peak = 0.0f;
        for (float value : buffer) {
            peak = std::max(peak, std::fabs(value));
        }
        if (peak > previousPeak + 1.0e-4f) {
            monotonic = false;
        }
        previousPeak = peak;
        ++blocks;
    }

    CHECK(chain.fadeSettled());
    CHECK(monotonic);
    // 150 ms a 48 kHz = 7200 amostras = 37,5 blocos de 192.
    CHECK(blocks >= 36 && blocks <= 39);
}

}  // namespace

int main() {
    testSineFrequency();
    testWhiteNoiseBounds();
    testSmoothedValueConverges();
    testLimiterCeiling();
    testPanicIsSilent();
    testChainFadeAndStereo();
    testChainRespectsCeiling();
    testFadeTargetReachesZero();
    testFadeOutIsRampNotCut();

    if (failures == 0) {
        std::printf("All DSP tests passed.\n");
        return 0;
    }

    std::printf("%d DSP check(s) failed.\n", failures);
    return 1;
}
