#include <jni.h>

#include <string>

#include "AudioEngine.h"

namespace {

ecunl::AudioEngine* fromHandle(jlong handle) {
    return reinterpret_cast<ecunl::AudioEngine*>(handle);
}

}  // namespace

extern "C" {

JNIEXPORT jlong JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeCreate(JNIEnv*, jobject) {
    return reinterpret_cast<jlong>(new ecunl::AudioEngine());
}

JNIEXPORT void JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeDestroy(JNIEnv*, jobject, jlong handle) {
    auto* engine = fromHandle(handle);
    if (engine != nullptr) {
        engine->stop();
        delete engine;
    }
}

JNIEXPORT jboolean JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeStart(JNIEnv*, jobject, jlong handle) {
    auto* engine = fromHandle(handle);
    return engine != nullptr && engine->start() ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeStop(JNIEnv*, jobject, jlong handle) {
    auto* engine = fromHandle(handle);
    if (engine != nullptr) {
        engine->stop();
    }
}

JNIEXPORT jboolean JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeIsRunning(JNIEnv*, jobject, jlong handle) {
    auto* engine = fromHandle(handle);
    return engine != nullptr && engine->isRunning() ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeSetParam(JNIEnv*, jobject, jlong handle,
                                                                 jint id, jfloat value) {
    auto* engine = fromHandle(handle);
    if (engine != nullptr) {
        engine->setParam(id, value);
    }
}

JNIEXPORT void JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeSetMuted(JNIEnv*, jobject, jlong handle,
                                                                 jboolean muted) {
    auto* engine = fromHandle(handle);
    if (engine != nullptr) {
        engine->setMuted(muted == JNI_TRUE);
    }
}

JNIEXPORT void JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativePanic(JNIEnv*, jobject, jlong handle) {
    auto* engine = fromHandle(handle);
    if (engine != nullptr) {
        engine->panic();
    }
}

JNIEXPORT jfloat JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeRms(JNIEnv*, jobject, jlong handle,
                                                            jint channel) {
    auto* engine = fromHandle(handle);
    return engine != nullptr ? engine->rms(channel) : 0.0f;
}

JNIEXPORT jfloat JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativePeak(JNIEnv*, jobject, jlong handle,
                                                             jint channel) {
    auto* engine = fromHandle(handle);
    return engine != nullptr ? engine->peak(channel) : 0.0f;
}

JNIEXPORT jint JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeUnderruns(JNIEnv*, jobject, jlong handle) {
    auto* engine = fromHandle(handle);
    return engine != nullptr ? engine->underruns() : 0;
}

JNIEXPORT jint JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeSampleRate(JNIEnv*, jobject, jlong handle) {
    auto* engine = fromHandle(handle);
    return engine != nullptr ? engine->sampleRate() : 0;
}

JNIEXPORT jint JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeFramesPerBurst(JNIEnv*, jobject,
                                                                       jlong handle) {
    auto* engine = fromHandle(handle);
    return engine != nullptr ? engine->framesPerBurst() : 0;
}

JNIEXPORT jint JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeBackend(JNIEnv*, jobject, jlong handle) {
    auto* engine = fromHandle(handle);
    return engine != nullptr ? engine->backend() : 0;
}

JNIEXPORT jfloat JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeLatencyMs(JNIEnv*, jobject, jlong handle) {
    auto* engine = fromHandle(handle);
    return engine != nullptr ? engine->latencyMs() : 0.0f;
}

JNIEXPORT jstring JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeLastError(JNIEnv* env, jobject,
                                                                  jlong handle) {
    auto* engine = fromHandle(handle);
    const std::string message = engine != nullptr ? engine->lastError() : std::string();
    return env->NewStringUTF(message.c_str());
}

JNIEXPORT jstring JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeOpenLog(JNIEnv* env, jobject, jlong handle) {
    auto* engine = fromHandle(handle);
    const std::string message = engine != nullptr ? engine->openLog() : std::string();
    return env->NewStringUTF(message.c_str());
}

JNIEXPORT jfloat JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeCorrelation(JNIEnv*, jobject,
                                                                    jlong handle) {
    auto* engine = fromHandle(handle);
    return engine != nullptr ? engine->correlation() : 0.0f;
}

JNIEXPORT jfloat JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeEnvelope(JNIEnv*, jobject, jlong handle) {
    auto* engine = fromHandle(handle);
    return engine != nullptr ? engine->envelope() : 0.0f;
}

JNIEXPORT jfloat JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeTransientDensity(JNIEnv*, jobject,
                                                                        jlong handle) {
    auto* engine = fromHandle(handle);
    return engine != nullptr ? engine->transientDensity() : 0.0f;
}

JNIEXPORT jfloat JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeBand(JNIEnv*, jobject, jlong handle,
                                                             jint index) {
    auto* engine = fromHandle(handle);
    return engine != nullptr ? engine->band(index) : 0.0f;
}

JNIEXPORT jboolean JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeStartRecording(JNIEnv* env, jobject,
                                                                       jlong handle, jstring path,
                                                                       jint bitDepth) {
    auto* engine = fromHandle(handle);
    if (engine == nullptr || path == nullptr) {
        return JNI_FALSE;
    }
    const char* chars = env->GetStringUTFChars(path, nullptr);
    if (chars == nullptr) {
        return JNI_FALSE;
    }
    const std::string filePath(chars);
    env->ReleaseStringUTFChars(path, chars);
    return engine->startRecording(filePath, bitDepth) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeStopRecording(JNIEnv*, jobject,
                                                                      jlong handle) {
    auto* engine = fromHandle(handle);
    if (engine != nullptr) {
        engine->stopRecording();
    }
}

JNIEXPORT jboolean JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeIsRecording(JNIEnv*, jobject,
                                                                    jlong handle) {
    auto* engine = fromHandle(handle);
    return engine != nullptr && engine->isRecording() ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jlong JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeRecordedFrames(JNIEnv*, jobject,
                                                                      jlong handle) {
    auto* engine = fromHandle(handle);
    return engine != nullptr ? static_cast<jlong>(engine->recordedFrames()) : 0;
}

JNIEXPORT jlong JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeDroppedFrames(JNIEnv*, jobject,
                                                                     jlong handle) {
    auto* engine = fromHandle(handle);
    return engine != nullptr ? static_cast<jlong>(engine->droppedFrames()) : 0;
}

JNIEXPORT jstring JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeRecordingPath(JNIEnv* env, jobject,
                                                                     jlong handle) {
    auto* engine = fromHandle(handle);
    const std::string path = engine != nullptr ? engine->recordingPath() : std::string();
    return env->NewStringUTF(path.c_str());
}

JNIEXPORT jstring JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeRecordingError(JNIEnv* env, jobject,
                                                                      jlong handle) {
    auto* engine = fromHandle(handle);
    const std::string message = engine != nullptr ? engine->recordingError() : std::string();
    return env->NewStringUTF(message.c_str());
}

JNIEXPORT void JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeLoadLaneSample(JNIEnv* env, jobject,
                                                                      jlong handle, jint lane,
                                                                      jfloatArray pcm,
                                                                      jint frames) {
    auto* engine = fromHandle(handle);
    if (engine == nullptr || pcm == nullptr || frames <= 0) {
        return;
    }
    const jsize length = env->GetArrayLength(pcm);
    jint count = frames < length ? frames : length;
    if (count <= 0) {
        return;
    }
    jfloat* data = env->GetFloatArrayElements(pcm, nullptr);
    if (data == nullptr) {
        return;
    }
    // loadLaneSample() faz o handshake sampleLoading: publica true, drena a
    // thread de audio (15 ms), copia e volta a publicar false. Chamar sempre
    // fora da thread de audio (Dispatchers.IO).
    engine->loadLaneSample(static_cast<int>(lane), data, static_cast<int>(count));
    // JNI_ABORT: o Kotlin mantem a sua copia, nao precisamos de escrever de volta.
    env->ReleaseFloatArrayElements(pcm, data, JNI_ABORT);
}

JNIEXPORT void JNICALL
Java_com_extremecutupnoise_lab_audio_NativeEngine_nativeClearLaneSample(JNIEnv*, jobject,
                                                                       jlong handle, jint lane) {
    auto* engine = fromHandle(handle);
    if (engine != nullptr) {
        engine->clearLaneSample(static_cast<int>(lane));
    }
}

}  // extern "C"
