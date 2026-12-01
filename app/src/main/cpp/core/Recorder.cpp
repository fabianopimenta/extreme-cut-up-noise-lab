#include "Recorder.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fstream>

#include "DspMath.h"

namespace ecunl {

namespace {
constexpr size_t kHeaderBytes = 44;

void writeU32(std::ofstream& file, uint32_t value) {
    const char bytes[4] = {static_cast<char>(value & 0xFF), static_cast<char>((value >> 8) & 0xFF),
                           static_cast<char>((value >> 16) & 0xFF),
                           static_cast<char>((value >> 24) & 0xFF)};
    file.write(bytes, 4);
}

void writeU16(std::ofstream& file, uint16_t value) {
    const char bytes[2] = {static_cast<char>(value & 0xFF), static_cast<char>((value >> 8) & 0xFF)};
    file.write(bytes, 2);
}

void writeTag(std::ofstream& file, const char* tag) { file.write(tag, 4); }
}  // namespace

Recorder::Recorder() : ring_(kRingFloats, 0.0f) {}

Recorder::~Recorder() { stop(); }

bool Recorder::start(const std::string& path, int sampleRate, int channels, int bitDepth) {
    stop();

    if (path.empty() || sampleRate <= 0 || channels <= 0) {
        setError("Parâmetros de gravação inválidos");
        return false;
    }
    if (bitDepth != kPcm16 && bitDepth != kPcm24 && bitDepth != kFloat32) {
        setError("Profundidade de bits inválida");
        return false;
    }

    path_ = path;
    sampleRate_ = sampleRate;
    channels_ = channels;
    bitDepth_ = bitDepth;
    dataBytes_ = 0;
    framesWritten_.store(0, std::memory_order_relaxed);
    droppedFrames_.store(0, std::memory_order_relaxed);
    writeIndex_.store(0, std::memory_order_relaxed);
    readIndex_.store(0, std::memory_order_relaxed);
    {
        std::lock_guard<std::mutex> lock(errorMutex_);
        error_.clear();
    }

    {
        std::ofstream probe(path_, std::ios::binary | std::ios::trunc);
        if (!probe) {
            setError("Não foi possível criar o ficheiro");
            return false;
        }
    }

    stopRequested_.store(false, std::memory_order_relaxed);
    recording_.store(true, std::memory_order_release);
    writer_ = std::thread(&Recorder::writerLoop, this);
    return true;
}

void Recorder::stop() {
    // Corta primeiro o produtor: sem isto o callback continuaria a encher o
    // anel e o writer nunca chegava a ver o anel vazio (join infinito).
    recording_.store(false, std::memory_order_release);
    stopRequested_.store(true, std::memory_order_release);
    // O thread pode ja ter terminado sozinho (erro de disco); mesmo assim e'
    // preciso fazer join, senao o destrutor de std::thread chama terminate.
    if (writer_.joinable()) {
        writer_.join();
    }
}

void Recorder::push(const float* interleaved, int frames, int channels) {
    if (interleaved == nullptr || frames <= 0 || channels <= 0) {
        return;
    }
    if (!recording_.load(std::memory_order_acquire)) {
        return;
    }

    const size_t write = writeIndex_.load(std::memory_order_relaxed);
    const size_t read = readIndex_.load(std::memory_order_acquire);
    const size_t freeFloats = kRingFloats - 1 - ((write + kRingFloats - read) % kRingFloats);
    const size_t wanted = static_cast<size_t>(frames) * static_cast<size_t>(channels);

    if (wanted > freeFloats) {
        const int64_t lost = static_cast<int64_t>((wanted - freeFloats) / static_cast<size_t>(channels));
        droppedFrames_.fetch_add(lost, std::memory_order_relaxed);
        return;
    }

    const size_t firstChunk = std::min(wanted, kRingFloats - write);
    std::memcpy(ring_.data() + write, interleaved, firstChunk * sizeof(float));
    if (wanted > firstChunk) {
        std::memcpy(ring_.data(), interleaved + firstChunk, (wanted - firstChunk) * sizeof(float));
    }

    writeIndex_.store((write + wanted) % kRingFloats, std::memory_order_release);
}

std::string Recorder::lastError() const {
    std::lock_guard<std::mutex> lock(errorMutex_);
    return error_;
}

std::string Recorder::path() const { return path_; }

void Recorder::setError(const std::string& message) {
    std::lock_guard<std::mutex> lock(errorMutex_);
    error_ = message;
}

void Recorder::writerLoop() {
    std::ofstream file(path_, std::ios::binary | std::ios::trunc);
    if (!file) {
        setError("Não foi possível abrir o ficheiro para escrita");
        recording_.store(false, std::memory_order_release);
        return;
    }

    writeHeader(file);
    file.seekp(static_cast<std::streamoff>(kHeaderBytes));

    std::vector<float> scratch;
    std::vector<char> encoded;

    while (!stopRequested_.load(std::memory_order_acquire) ||
           readIndex_.load(std::memory_order_relaxed) !=
               writeIndex_.load(std::memory_order_acquire)) {
        const size_t write = writeIndex_.load(std::memory_order_acquire);
        const size_t read = readIndex_.load(std::memory_order_relaxed);

        if (write == read) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }

        size_t available = (write + kRingFloats - read) % kRingFloats;
        const size_t firstChunk = std::min(available, kRingFloats - read);
        scratch.assign(ring_.begin() + static_cast<long>(read),
                       ring_.begin() + static_cast<long>(read + firstChunk));
        if (available > firstChunk) {
            scratch.insert(scratch.end(), ring_.begin(),
                           ring_.begin() + static_cast<long>(available - firstChunk));
        }
        readIndex_.store((read + available) % kRingFloats, std::memory_order_release);

        const int bytesPerSample = bitDepth_ / 8;
        encoded.resize(scratch.size() * static_cast<size_t>(bytesPerSample));

        size_t cursor = 0;
        for (float sample : scratch) {
            const float clamped = clampf(sample, -1.0f, 1.0f);
            if (bitDepth_ == kFloat32) {
                std::memcpy(&encoded[cursor], &sample, sizeof(float));
                cursor += sizeof(float);
            } else if (bitDepth_ == kPcm16) {
                const int32_t value = static_cast<int32_t>(std::lround(clamped * 32767.0f));
                encoded[cursor++] = static_cast<char>(value & 0xFF);
                encoded[cursor++] = static_cast<char>((value >> 8) & 0xFF);
            } else {
                const int32_t value = static_cast<int32_t>(std::lround(clamped * 8388607.0f));
                encoded[cursor++] = static_cast<char>(value & 0xFF);
                encoded[cursor++] = static_cast<char>((value >> 8) & 0xFF);
                encoded[cursor++] = static_cast<char>((value >> 16) & 0xFF);
            }
        }

        file.write(encoded.data(), static_cast<std::streamsize>(encoded.size()));
        if (!file) {
            setError("Falha de escrita no ficheiro");
            break;
        }

        dataBytes_ += static_cast<int64_t>(encoded.size());
        framesWritten_.fetch_add(
            static_cast<int64_t>(scratch.size() / static_cast<size_t>(channels_)),
            std::memory_order_relaxed);
    }

    file.flush();
    patchHeader(file);
    file.close();
    recording_.store(false, std::memory_order_release);
}

void Recorder::writeHeader(std::ofstream& file) {
    file.seekp(0);
    writeTag(file, "RIFF");
    writeU32(file, 0);
    writeTag(file, "WAVE");
    writeTag(file, "fmt ");
    writeU32(file, 16);
    writeU16(file, bitDepth_ == kFloat32 ? 3 : 1);
    writeU16(file, static_cast<uint16_t>(channels_));
    writeU32(file, static_cast<uint32_t>(sampleRate_));
    const uint32_t blockAlign =
        static_cast<uint32_t>(channels_ * (bitDepth_ / 8));
    writeU32(file, static_cast<uint32_t>(sampleRate_) * blockAlign);
    writeU16(file, static_cast<uint16_t>(blockAlign));
    writeU16(file, static_cast<uint16_t>(bitDepth_));
    writeTag(file, "data");
    writeU32(file, 0);
    file.flush();
}

void Recorder::patchHeader(std::ofstream& file) {
    const uint32_t dataSize = static_cast<uint32_t>(dataBytes_);
    file.seekp(4);
    writeU32(file, dataSize + static_cast<uint32_t>(kHeaderBytes - 8));
    file.seekp(40);
    writeU32(file, dataSize);
    file.flush();
}

}  // namespace ecunl
