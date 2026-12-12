#pragma once

#include <oboe/Oboe.h>

#include <atomic>
#include <memory>
#include <mutex>
#include <string>

#include "core/Analyzer.h"
#include "core/Params.h"
#include "core/Recorder.h"
#include "core/SignalChain.h"

namespace ecunl {

class AudioEngine final : public oboe::AudioStreamDataCallback,
                          public oboe::AudioStreamErrorCallback {
public:
    AudioEngine() = default;
    ~AudioEngine() override;

    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;

    bool start();
    void stop();
    bool isRunning() const { return running_.load(std::memory_order_acquire); }

    void setParam(int id, float value);
    void setMuted(bool muted);
    void panic();

    oboe::DataCallbackResult onAudioReady(oboe::AudioStream* stream,
                                          void* audioData,
                                          int32_t numFrames) override;

    bool onError(oboe::AudioStream* stream, oboe::Result error) override;
    void onErrorAfterClose(oboe::AudioStream* stream, oboe::Result error) override;

    float rms(int channel) const;
    float peak(int channel) const;
    float correlation() const { return correlation_.load(std::memory_order_relaxed); }
    float envelope() const { return envelope_.load(std::memory_order_relaxed); }
    float transientDensity() const { return transients_.load(std::memory_order_relaxed); }
    float band(int index) const;
    int32_t underruns() const { return underruns_.load(std::memory_order_relaxed); }
    int32_t sampleRate() const { return sampleRate_.load(std::memory_order_relaxed); }
    int32_t framesPerBurst() const { return framesPerBurst_.load(std::memory_order_relaxed); }
    int32_t backend() const { return backend_.load(std::memory_order_relaxed); }
    float latencyMs() const;
    std::string lastError() const;
    // Registo das tentativas de abertura do stream (backend, taxa, erro).
    std::string openLog() const;
    // Feedback loop (microfonia): ganho aplicado ao áudio que já passou pelo
    // chain e foi gravado, criando uma iteração controlada.
    // kParamFeedbackGain é definido no enum Params::ParamId (valor 18).
    float feedbackGain() const { return feedbackGain_; }
    void setFeedbackGain(float gain);

    // Feedback loop (microfonia): ring buffer circular FIXO (~2 s estéreo @ 48 kHz).
    // feedbackWriteIdx_ avança a cada push; o onAudioReady lê do mesmo buffer.
    static constexpr int kFeedbackFrames = 192000;  // 2 s estéreo @ 48 kHz
    void feedbackPush(const float* interleaved, int frames);

    // Fase 6: sample externo por lane (MP3/WAV descodificado em Kotlin).
    void loadLaneSample(int lane, const float* data, int frames) {
        chain_.loadLaneSample(lane, data, frames);
    }
    void clearLaneSample(int lane) { chain_.clearLaneSample(lane); }

    // Gravação WAV (escrita fora do thread de áudio).
    bool startRecording(const std::string& path, int bitDepth);
    void stopRecording();
    bool isRecording() const { return recorder_.isRecording(); }
    int64_t recordedFrames() const { return recorder_.framesWritten(); }
    int64_t droppedFrames() const { return recorder_.droppedFrames(); }
    std::string recordingPath() const { return recorder_.path(); }
    std::string recordingError() const { return recorder_.lastError(); }

private:
    bool openStream(oboe::AudioApi api, oboe::SharingMode sharing, int32_t sampleRate,
                    bool allowConversion,
                    oboe::PerformanceMode performanceMode = oboe::PerformanceMode::LowLatency);
    void closeStreamLocked();
    void setLastError(const std::string& message);
    void appendOpenLog(const std::string& line);

    mutable std::mutex controlMutex_;
    std::shared_ptr<oboe::AudioStream> stream_;

    SignalChain chain_;
    Recorder recorder_;
    std::vector<float> feedbackRing_; // ring buffer circular (2s estéreo @ 48k)
    int feedbackWriteIdx_ = 0;
    int feedbackReadIdx_ = 0;

    float feedbackGain_ = 0.0f;

    std::atomic<bool> running_{false};
    std::atomic<bool> desired_{false};
    std::atomic<bool> muted_{true};
    std::atomic<bool> recovering_{false};
    std::atomic<float> rms_[2];
    std::atomic<float> peak_[2];
    std::atomic<float> correlation_{0.0f};
    std::atomic<float> envelope_{0.0f};
    std::atomic<float> transients_{0.0f};
    std::atomic<float> bands_[Analyzer::kBands];
    std::atomic<int32_t> underruns_{0};
    std::atomic<int32_t> sampleRate_{0};
    std::atomic<int32_t> framesPerBurst_{0};
    std::atomic<int32_t> backend_{0};

    mutable std::mutex errorMutex_;
    std::string lastError_;
    std::string openLog_;
};

}  // namespace ecunl
