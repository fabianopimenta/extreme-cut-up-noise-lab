#pragma once

#include <atomic>
#include <cstdint>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace ecunl {

// Gravador WAV com escrita fora do thread de áudio.
//
// O callback só copia para um anel sem locks; um thread próprio converte e
// escreve no disco. Se o disco atrasar, perdem-se amostras e o contador
// droppedFrames() diz quantas — nunca se bloqueia o áudio para gravar.
class Recorder {
public:
    enum BitDepth {
        kPcm16 = 16,
        kPcm24 = 24,
        kFloat32 = 32,
    };

    Recorder();
    ~Recorder();

    Recorder(const Recorder&) = delete;
    Recorder& operator=(const Recorder&) = delete;

    bool start(const std::string& path, int sampleRate, int channels, int bitDepth);
    void stop();

    bool isRecording() const { return recording_.load(std::memory_order_acquire); }

    // Chamado no thread de áudio. Nunca bloqueia nem aloca.
    void push(const float* interleaved, int frames, int channels);

    int64_t framesWritten() const { return framesWritten_.load(std::memory_order_relaxed); }
    int64_t droppedFrames() const { return droppedFrames_.load(std::memory_order_relaxed); }
    std::string lastError() const;
    std::string path() const;

private:
    void writerLoop();
    void writeHeader(std::ofstream& file);
    void patchHeader(std::ofstream& file);
    void setError(const std::string& message);

    static constexpr size_t kRingFloats = 1u << 25;  // ~5,8 min estéreo a 48 kHz (gravações até 5 min)

    std::vector<float> ring_;
    std::atomic<size_t> writeIndex_{0};
    std::atomic<size_t> readIndex_{0};

    std::atomic<bool> recording_{false};
    std::atomic<bool> stopRequested_{false};
    std::atomic<int64_t> framesWritten_{0};
    std::atomic<int64_t> droppedFrames_{0};

    std::thread writer_;
    std::string path_;
    int sampleRate_ = 48000;
    int channels_ = 2;
    int bitDepth_ = kPcm16;
    int64_t dataBytes_ = 0;
    std::string error_;

    mutable std::mutex errorMutex_;
};

}  // namespace ecunl
