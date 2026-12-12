#include "AudioEngine.h"

#include <android/log.h>
#include <dlfcn.h>
#include <oboe/Utilities.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <thread>

namespace ecunl {

namespace {
constexpr const char* kLogTag = "ECUNL";
constexpr int32_t kPreferredSampleRate = 48000;
constexpr int32_t kFramesPerCallback = 192;
constexpr int32_t kChannelCount = 2;
}  // namespace

AudioEngine::~AudioEngine() {
    stop();
}

// Feedback loop: ring buffer circular FIXO (~2 s estéreo @ 48 kHz).
// O callback push() escreve o bloco atual no fim; onAudioReady lê do início
// (readIdx_) o bloco anterior, lagando writeIdx_ por exatamente um callback.
void AudioEngine::feedbackPush(const float* interleaved, int frames) {
    const int total = frames * kChannelCount;
    if (static_cast<int>(feedbackRing_.size()) != kFeedbackFrames) {
        feedbackRing_.assign(kFeedbackFrames, 0.0f);
        feedbackWriteIdx_ = 0;
    }
    const int space = kFeedbackFrames - feedbackWriteIdx_;
    const int copy = std::min(total, space);
    float* writePtr = feedbackRing_.data() + feedbackWriteIdx_;
    std::copy_n(interleaved, copy, writePtr);
    if (copy < total) {
        std::copy_n(interleaved + copy, total - copy, feedbackRing_.data());
    }
    feedbackWriteIdx_ = (feedbackWriteIdx_ + total) % kFeedbackFrames;
}

bool AudioEngine::start() {
    std::lock_guard<std::mutex> lock(controlMutex_);

    if (stream_) {
        return true;
    }

    desired_.store(true, std::memory_order_release);
    {
        std::lock_guard<std::mutex> logLock(errorMutex_);
        openLog_.clear();
    }
    {
        char line[96];
        std::snprintf(line, sizeof(line), "sdk=%d aaudio sup=%d rec=%d",
                      oboe::getSdkVersion(),
                      oboe::AudioStreamBuilder::isAAudioSupported() ? 1 : 0,
                      oboe::AudioStreamBuilder::isAAudioRecommended() ? 1 : 0);
        appendOpenLog(line);
    }
    {
        // Sonda independente: se o Oboe diz que o AAudio nao existe, isto diz
        // por que razao o dlopen falhou (o Oboe engole o dlerror).
        void* probe = dlopen("libaaudio.so", RTLD_NOW);
        char line[256];
        if (probe != nullptr) {
            std::snprintf(line, sizeof(line), "libaaudio=ok");
        } else {
            const char* reason = dlerror();
            std::snprintf(line, sizeof(line), "libaaudio=fail(%s)",
                          reason != nullptr ? reason : "?");
        }
        appendOpenLog(line);
    }

    // Ordem das tentativas. Shared antes de Exclusive: o modo exclusivo falha
    // em muitos aparelhos quando a taxa pedida nao e' a nativa do hardware.
    // Nos caminhos AAudio a conversao fica desligada para nao forcar a camada
    // filtrada do Oboe; so o ultimo recurso a aceita.
    const bool opened =
        openStream(oboe::AudioApi::AAudio, oboe::SharingMode::Shared, kPreferredSampleRate,
                   false) ||
        openStream(oboe::AudioApi::AAudio, oboe::SharingMode::Exclusive, kPreferredSampleRate,
                   false) ||
        openStream(oboe::AudioApi::AAudio, oboe::SharingMode::Shared, 0, false) ||
        // Efeitos de marca (Dolby, Mi Sound, Diract) recusam o caminho de baixa
        // latencia em varios aparelhos; o modo normal costuma abrir na mesma.
        openStream(oboe::AudioApi::AAudio, oboe::SharingMode::Shared, kPreferredSampleRate, false,
                   oboe::PerformanceMode::None) ||
        openStream(oboe::AudioApi::Unspecified, oboe::SharingMode::Shared, 0, true);

    if (!opened || !stream_) {
        running_.store(false, std::memory_order_release);
        setLastError("No audio stream could be opened");
        return false;
    }

    const int32_t rate = stream_->getSampleRate();
    sampleRate_.store(rate, std::memory_order_relaxed);
    framesPerBurst_.store(stream_->getFramesPerBurst(), std::memory_order_relaxed);
    backend_.store(static_cast<int32_t>(stream_->getAudioApi()), std::memory_order_relaxed);

    chain_.prepare(static_cast<double>(rate));
    chain_.setMuted(false);
    chain_.setRunning(true);

    const oboe::Result result = stream_->requestStart();
    if (result != oboe::Result::OK) {
        setLastError(std::string("requestStart failed: ") + oboe::convertToText(result));
        closeStreamLocked();
        running_.store(false, std::memory_order_release);
        return false;
    }

    running_.store(true, std::memory_order_release);
    __android_log_print(ANDROID_LOG_INFO, kLogTag,
                        "Audio started: %.0f Hz, burst %d, api %d, latency ~%.1f ms",
                        static_cast<double>(rate), stream_->getFramesPerBurst(),
                        static_cast<int32_t>(stream_->getAudioApi()), latencyMs());
    {
        char line[160];
        std::snprintf(line, sizeof(line), "ok api=%d rate=%d burst=%d",
                      static_cast<int32_t>(stream_->getAudioApi()), rate,
                      stream_->getFramesPerBurst());
        appendOpenLog(line);
    }
    return true;
}

void AudioEngine::stop() {
    std::lock_guard<std::mutex> lock(controlMutex_);
    desired_.store(false, std::memory_order_release);
    recorder_.stop();

    if (!stream_) {
        running_.store(false, std::memory_order_release);
        return;
    }

    chain_.setRunning(false);
    std::this_thread::sleep_for(std::chrono::milliseconds(190));

    stream_->requestStop();
    closeStreamLocked();
    running_.store(false, std::memory_order_release);
}

bool AudioEngine::openStream(oboe::AudioApi api, oboe::SharingMode sharing, int32_t sampleRate,
                             bool allowConversion, oboe::PerformanceMode performanceMode) {
    oboe::AudioStreamBuilder builder;
    builder.setDirection(oboe::Direction::Output)
        ->setPerformanceMode(performanceMode)
        ->setSharingMode(sharing)
        ->setFormat(oboe::AudioFormat::Float)
        ->setChannelCount(kChannelCount)
        ->setUsage(oboe::Usage::Media)
        ->setContentType(oboe::ContentType::Music)
        ->setFramesPerDataCallback(kFramesPerCallback)
        ->setDataCallback(this)
        ->setErrorCallback(this)
        ->setAudioApi(api);

    if (allowConversion) {
        builder.setChannelConversionAllowed(true)
            ->setFormatConversionAllowed(true)
            ->setSampleRateConversionQuality(oboe::SampleRateConversionQuality::Medium);
    }

    if (sampleRate > 0) {
        builder.setSampleRate(sampleRate);
    }

    std::shared_ptr<oboe::AudioStream> stream;
    const oboe::Result result = builder.openStream(stream);
    if (result != oboe::Result::OK || !stream) {
        __android_log_print(ANDROID_LOG_WARN, kLogTag, "openStream(api %d, sharing %d) failed: %s",
                            static_cast<int>(api), static_cast<int>(sharing),
                            oboe::convertToText(result));
        char line[176];
        std::snprintf(line, sizeof(line), "api=%d %s %d pm=%d: %s", static_cast<int>(api),
                      sharing == oboe::SharingMode::Exclusive ? "excl" : "shared", sampleRate,
                      static_cast<int>(performanceMode), oboe::convertToText(result));
        appendOpenLog(line);
        return false;
    }

    stream_ = stream;
    return true;
}

void AudioEngine::closeStreamLocked() {
    if (stream_) {
        stream_->close();
        stream_.reset();
    }
    framesPerBurst_.store(0, std::memory_order_relaxed);
}

void AudioEngine::setParam(int id, float value) {
    // --- Fase 6: parametros por lane (IDs 37-80) ---------------------------
    if (id >= kParamLaneKillswitch0 && id <= kParamLaneKillswitch3) {
        chain_.setLaneKillswitch(id - kParamLaneKillswitch0, value > 0.5f);
        return;
    }
    if (id >= kParamLaneClock0 && id <= kParamLaneClock3) {
        chain_.setLaneClockRunning(id - kParamLaneClock0, value > 0.5f);
        return;
    }
    if (id >= kParamLaneSourceMode0 && id <= kParamLaneSourceMode3) {
        chain_.setLaneSourceMode(id - kParamLaneSourceMode0, static_cast<int>(value));
        return;
    }
    if (id >= kParamLaneSampleSpeed0 && id <= kParamLaneSampleSpeed3) {
        chain_.setLaneSampleSpeed(id - kParamLaneSampleSpeed0, value);
        return;
    }
    if (id >= kParamLaneLoopStart0 && id <= kParamLaneLoopStart3) {
        chain_.setLaneLoopStart(id - kParamLaneLoopStart0, value);
        return;
    }
    if (id >= kParamLaneLoopLength0 && id <= kParamLaneLoopLength3) {
        chain_.setLaneLoopLength(id - kParamLaneLoopLength0, value);
        return;
    }
    if (id >= kParamLaneRetrigger0 && id <= kParamLaneRetrigger3) {
        chain_.setLaneRetrigger(id - kParamLaneRetrigger0, value > 0.5f);
        return;
    }
    if (id >= kParamLaneEuclideanSteps0 && id <= kParamLaneEuclideanSteps3) {
        chain_.setLaneEuclideanSteps(id - kParamLaneEuclideanSteps0, static_cast<int>(value));
        return;
    }
    if (id >= kParamLaneEuclideanEvents0 && id <= kParamLaneEuclideanEvents3) {
        chain_.setLaneEuclideanEvents(id - kParamLaneEuclideanEvents0, static_cast<int>(value));
        return;
    }
    if (id >= kParamLaneCutoff0 && id <= kParamLaneCutoff3) {
        chain_.setLaneCutoff(id - kParamLaneCutoff0, value);
        return;
    }
    if (id >= kParamLaneResonance0 && id <= kParamLaneResonance3) {
        chain_.setLaneResonance(id - kParamLaneResonance0, value);
        return;
    }

    switch (id) {
        case kParamLane0Active:
            chain_.setLaneActive(0, value > 0.5f);
            break;
        case kParamLane0PanRoute:
            chain_.setLanePanRoute(0, static_cast<int>(value) & 3);
            break;
        case kParamLane0Destruction:
            chain_.setLaneDestruction(0, value);
            break;
        case kParamLane0CutRate:
            chain_.setLaneCutRate(0, value);
            break;
        case kParamLane0SilenceRatio:
            chain_.setLaneSilenceRatio(0, value);
            break;
        case kParamLane0Level:
            chain_.setLaneLevel(0, value);
            break;
        case kParamLane1Active:
            chain_.setLaneActive(1, value > 0.5f);
            break;
        case kParamLane1PanRoute:
            chain_.setLanePanRoute(1, static_cast<int>(value) & 3);
            break;
        case kParamLane1Destruction:
            chain_.setLaneDestruction(1, value);
            break;
        case kParamLane1CutRate:
            chain_.setLaneCutRate(1, value);
            break;
        case kParamLane1SilenceRatio:
            chain_.setLaneSilenceRatio(1, value);
            break;
        case kParamLane1Level:
            chain_.setLaneLevel(1, value);
            break;
        case kParamLane2Active:
            chain_.setLaneActive(2, value > 0.5f);
            break;
        case kParamLane2PanRoute:
            chain_.setLanePanRoute(2, static_cast<int>(value) & 3);
            break;
        case kParamLane2Destruction:
            chain_.setLaneDestruction(2, value);
            break;
        case kParamLane2CutRate:
            chain_.setLaneCutRate(2, value);
            break;
        case kParamLane2SilenceRatio:
            chain_.setLaneSilenceRatio(2, value);
            break;
        case kParamLane2Level:
            chain_.setLaneLevel(2, value);
            break;
        case kParamLane3Active:
            chain_.setLaneActive(3, value > 0.5f);
            break;
        case kParamLane3PanRoute:
            chain_.setLanePanRoute(3, static_cast<int>(value) & 3);
            break;
        case kParamLane3Destruction:
            chain_.setLaneDestruction(3, value);
            break;
        case kParamLane3CutRate:
            chain_.setLaneCutRate(3, value);
            break;
        case kParamLane3SilenceRatio:
            chain_.setLaneSilenceRatio(3, value);
            break;
        case kParamLane3Level:
            chain_.setLaneLevel(3, value);
            break;
        case kParamMasterDb:
            chain_.setMasterGainDb(value);
            break;
        case kParamCeilingDb:
            chain_.setCeilingDb(value);
            break;
        case kParamFeedbackGain: {
            const float clamped = std::clamp(value, 0.0f, 1.0f);
            setFeedbackGain(clamped);          // loop de feedback do AudioEngine
            chain_.setFeedbackGain(clamped);   // exposto para uso futuro no chain
            break;
        }
        case kParamHardPanMode:
            chain_.setHardPanMode(static_cast<int>(value));
            break;
        case kParamInstability:
            chain_.setInstability(value);
            break;
        case kParamCutUpEnabled:
            chain_.setCutUpEnabled(value > 0.5f);
            break;
        case kParamCutUpDensity:
            chain_.setCutUpDensity(value);
            break;
        case kParamCutUpProbability:
            chain_.setCutUpProbability(value);
            break;
        case kParamGranularSizeMs:
            chain_.setGrainSizeMs(value);
            break;
        case kParamGranularDensity:
            chain_.setGrainDensity(value);
            break;
        case kParamGranularPitchSpread:
            chain_.setGrainPitchSpread(value);
            break;
        case kParamGranularPositionSpray:
            chain_.setGrainPositionSpray(value);
            break;
        case kParamGranularMix:
            chain_.setGrainMix(value);
            break;
        default:
            break;
    }
}

void AudioEngine::setFeedbackGain(float gain) {
    feedbackGain_ = std::clamp(gain, 0.0f, 0.95f);
}

float AudioEngine::band(int index) const {
    if (index < 0 || index >= Analyzer::kBands) {
        return 0.0f;
    }
    return bands_[index].load(std::memory_order_relaxed);
}

bool AudioEngine::startRecording(const std::string& path, int bitDepth) {
    if (!running_.load(std::memory_order_acquire)) {
        setLastError("Erro de gravação: O motor de áudio não está rodando.");
        __android_log_print(ANDROID_LOG_ERROR, kLogTag, "Gravação falhou: motor parado.");
        return false;
    }
    const int32_t rate = sampleRate_.load(std::memory_order_relaxed);
    const bool ok = recorder_.start(path, rate > 0 ? rate : 48000, kChannelCount, bitDepth);
    if (!ok) {
        setLastError("Erro no gravador: " + recorder_.lastError());
        __android_log_print(ANDROID_LOG_ERROR, kLogTag, "Recorder start falhou: %s", recorder_.lastError().c_str());
    } else {
        __android_log_print(ANDROID_LOG_INFO, kLogTag, "Gravação iniciada: %s", path.c_str());
    }
    return ok;
}

void AudioEngine::stopRecording() { recorder_.stop(); }

void AudioEngine::setMuted(bool muted) {
    muted_.store(muted, std::memory_order_relaxed);
    chain_.setMuted(muted);
}

void AudioEngine::panic() {
    muted_.store(true, std::memory_order_relaxed);
    chain_.panic();
}

oboe::DataCallbackResult AudioEngine::onAudioReady(oboe::AudioStream* stream,
                                                   void* audioData,
                                                   int32_t numFrames) {
    auto* output = static_cast<float*>(audioData);
    chain_.render(output, numFrames, kChannelCount);

    // Feedback loop (microfonia controlada): soma ao output o que foi processado
    // no bloco anterior, multiplicado pelo ganho de feedback.
    if (feedbackGain_ > 0.0f && static_cast<int>(feedbackRing_.size()) == kFeedbackFrames) {
        const int total = numFrames * kChannelCount;
        const int space = kFeedbackFrames - feedbackReadIdx_;
        const int copy = std::min(total, space);
        // Copia do ring buffer (potencialmente fragmentado) para o output
        const float* readPtr = feedbackRing_.data() + feedbackReadIdx_;
        for (int i = 0; i < copy; ++i) {
            output[i] += feedbackGain_ * readPtr[i];
        }
        if (copy < total) {
            for (int i = copy; i < total; ++i) {
                output[i] += feedbackGain_ * feedbackRing_[i - copy];
            }
        }
        feedbackReadIdx_ = (feedbackReadIdx_ + total) % kFeedbackFrames;
    }
    feedbackPush(output, numFrames);

    rms_[0].store(chain_.rms(0), std::memory_order_relaxed);
    rms_[1].store(chain_.rms(1), std::memory_order_relaxed);
    peak_[0].store(chain_.peak(0), std::memory_order_relaxed);
    peak_[1].store(chain_.peak(1), std::memory_order_relaxed);
    correlation_.store(chain_.correlation(), std::memory_order_relaxed);
    envelope_.store(chain_.envelope(), std::memory_order_relaxed);
    transients_.store(chain_.transientDensity(), std::memory_order_relaxed);
    for (int band = 0; band < Analyzer::kBands; ++band) {
        bands_[band].store(chain_.band(band), std::memory_order_relaxed);
    }

    // Cópia para o anel do gravador: sem locks, sem alocação, sem I/O.
    recorder_.push(output, numFrames, kChannelCount);

    if (stream != nullptr) {
        // Leitura atomica no backend; nao bloqueia nem aloca.
        const oboe::ResultWithValue<int32_t> xruns = stream->getXRunCount();
        if (xruns) {
            underruns_.store(xruns.value(), std::memory_order_relaxed);
        }
    }

    return oboe::DataCallbackResult::Continue;
}

bool AudioEngine::onError(oboe::AudioStream* /*stream*/, oboe::Result error) {
    setLastError(std::string("Audio error: ") + oboe::convertToText(error));
    __android_log_print(ANDROID_LOG_ERROR, kLogTag, "Audio error: %s", oboe::convertToText(error));
    return false;
}

void AudioEngine::onErrorAfterClose(oboe::AudioStream* /*stream*/, oboe::Result error) {
    __android_log_print(ANDROID_LOG_WARN, kLogTag, "Stream disconnected (%s), recovering",
                        oboe::convertToText(error));

    if (!desired_.load(std::memory_order_acquire)) {
        return;
    }
    if (recovering_.exchange(true, std::memory_order_acq_rel)) {
        return;
    }

    {
        std::lock_guard<std::mutex> lock(controlMutex_);
        stream_.reset();
        running_.store(false, std::memory_order_release);
    }

    const bool restarted = start();
    if (!restarted) {
        setLastError("Audio route changed and the stream could not be reopened");
    }
    recovering_.store(false, std::memory_order_release);
}

float AudioEngine::rms(int channel) const {
    return rms_[channel == 0 ? 0 : 1].load(std::memory_order_relaxed);
}

float AudioEngine::peak(int channel) const {
    return peak_[channel == 0 ? 0 : 1].load(std::memory_order_relaxed);
}

float AudioEngine::latencyMs() const {
    const int32_t rate = sampleRate_.load(std::memory_order_relaxed);
    const int32_t burst = framesPerBurst_.load(std::memory_order_relaxed);
    if (rate <= 0 || burst <= 0) {
        return 0.0f;
    }
    return (1000.0f * static_cast<float>(burst) * 2.0f) / static_cast<float>(rate);
}

std::string AudioEngine::lastError() const {
    std::lock_guard<std::mutex> lock(errorMutex_);
    return lastError_;
}

std::string AudioEngine::openLog() const {
    std::lock_guard<std::mutex> lock(errorMutex_);
    return openLog_;
}

void AudioEngine::appendOpenLog(const std::string& line) {
    std::lock_guard<std::mutex> lock(errorMutex_);
    if (!openLog_.empty()) {
        openLog_ += " | ";
    }
    openLog_ += line;
}

void AudioEngine::setLastError(const std::string& message) {
    std::lock_guard<std::mutex> lock(errorMutex_);
    lastError_ = message;
}

}  // namespace ecunl
