#pragma once

#include <oboe/Oboe.h>

#include <atomic>
#include <memory>
#include <mutex>
#include <string>

#include "core/SignalChain.h"

namespace ecunl {

// Parameter identifiers shared with Kotlin (see NativeEngine.kt).
enum ParamId : int {
    kParamSineHz = 0,
    kParamSineLevel = 1,
    kParamNoiseLevel = 2,
    kParamMasterDb = 3,
    kParamCeilingDb = 4,
};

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
    int32_t underruns() const { return underruns_.load(std::memory_order_relaxed); }
    int32_t sampleRate() const { return sampleRate_.load(std::memory_order_relaxed); }
    int32_t framesPerBurst() const { return framesPerBurst_.load(std::memory_order_relaxed); }
    int32_t backend() const { return backend_.load(std::memory_order_relaxed); }
    float latencyMs() const;
    std::string lastError() const;
    // Registo das tentativas de abertura do stream (backend, taxa, erro).
    std::string openLog() const;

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

    std::atomic<bool> running_{false};
    std::atomic<bool> desired_{false};
    std::atomic<bool> muted_{true};
    std::atomic<bool> recovering_{false};
    std::atomic<float> rms_[2];
    std::atomic<float> peak_[2];
    std::atomic<int32_t> underruns_{0};
    std::atomic<int32_t> sampleRate_{0};
    std::atomic<int32_t> framesPerBurst_{0};
    std::atomic<int32_t> backend_{0};

    mutable std::mutex errorMutex_;
    std::string lastError_;
    std::string openLog_;
};

}  // namespace ecunl
