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

}  // extern "C"
