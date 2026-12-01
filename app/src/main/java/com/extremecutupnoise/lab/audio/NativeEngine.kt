package com.extremecutupnoise.lab.audio

/**
 * Thin Kotlin wrapper around the native Oboe engine.
 *
 * Only the handle is guarded: parameters are atomics on the C++ side and are
 * safe to send while audio is running. No call here blocks the audio thread.
 */
class NativeEngine : AutoCloseable {

    private val lock = Any()
    private var handle: Long = nativeCreate()

    val isRunning: Boolean
        get() = synchronized(lock) { handle != 0L && nativeIsRunning(handle) }

    fun start(): Boolean = synchronized(lock) {
        if (handle == 0L) false else nativeStart(handle)
    }

    fun stop() = synchronized(lock) {
        if (handle != 0L) nativeStop(handle)
    }

    fun setParam(id: Int, value: Float) {
        val current = synchronized(lock) { handle }
        if (current != 0L) nativeSetParam(current, id, value)
    }

    fun setMuted(muted: Boolean) {
        val current = synchronized(lock) { handle }
        if (current != 0L) nativeSetMuted(current, muted)
    }

    fun panic() {
        val current = synchronized(lock) { handle }
        if (current != 0L) nativePanic(current)
    }

    fun rms(channel: Int): Float {
        val current = synchronized(lock) { handle }
        return if (current != 0L) nativeRms(current, channel) else 0f
    }

    fun peak(channel: Int): Float {
        val current = synchronized(lock) { handle }
        return if (current != 0L) nativePeak(current, channel) else 0f
    }

    fun sampleRate(): Int = synchronized(lock) { if (handle != 0L) nativeSampleRate(handle) else 0 }

    fun framesPerBurst(): Int =
        synchronized(lock) { if (handle != 0L) nativeFramesPerBurst(handle) else 0 }

    fun backend(): Int = synchronized(lock) { if (handle != 0L) nativeBackend(handle) else 0 }

    fun latencyMs(): Float = synchronized(lock) { if (handle != 0L) nativeLatencyMs(handle) else 0f }

    fun underruns(): Int = synchronized(lock) { if (handle != 0L) nativeUnderruns(handle) else 0 }

    fun lastError(): String? = synchronized(lock) {
        if (handle == 0L) null else nativeLastError(handle)
    }

    fun openLog(): String = synchronized(lock) {
        if (handle == 0L) "" else nativeOpenLog(handle) ?: ""
    }

    override fun close() = synchronized(lock) {
        if (handle != 0L) {
            nativeStop(handle)
            nativeDestroy(handle)
            handle = 0L
        }
    }

    private external fun nativeCreate(): Long
    private external fun nativeDestroy(handle: Long)
    private external fun nativeStart(handle: Long): Boolean
    private external fun nativeStop(handle: Long)
    private external fun nativeIsRunning(handle: Long): Boolean
    private external fun nativeSetParam(handle: Long, id: Int, value: Float)
    private external fun nativeSetMuted(handle: Long, muted: Boolean)
    private external fun nativePanic(handle: Long)
    private external fun nativeRms(handle: Long, channel: Int): Float
    private external fun nativePeak(handle: Long, channel: Int): Float
    private external fun nativeUnderruns(handle: Long): Int
    private external fun nativeSampleRate(handle: Long): Int
    private external fun nativeFramesPerBurst(handle: Long): Int
    private external fun nativeBackend(handle: Long): Int
    private external fun nativeLatencyMs(handle: Long): Float
    private external fun nativeLastError(handle: Long): String?
    private external fun nativeOpenLog(handle: Long): String?

    companion object {
        const val PARAM_SINE_HZ = 0
        const val PARAM_SINE_LEVEL = 1
        const val PARAM_NOISE_LEVEL = 2
        const val PARAM_MASTER_DB = 3
        const val PARAM_CEILING_DB = 4

        // Valores de oboe::AudioApi: Unspecified = 0, OpenSLES = 1, AAudio = 2.
        const val BACKEND_UNSPECIFIED = 0
        const val BACKEND_OPENSL = 1
        const val BACKEND_AAUDIO = 2

        /** Nome legivel do backend a partir do valor de oboe::AudioApi. */
        fun backendName(backend: Int): String = when (backend) {
            BACKEND_AAUDIO -> "AAudio"
            BACKEND_OPENSL -> "OpenSL ES"
            else -> "não aberto"
        }

        init {
            System.loadLibrary("ecunl")
        }
    }
}
