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

    fun correlation(): Float = synchronized(lock) { if (handle != 0L) nativeCorrelation(handle) else 0f }

    fun envelope(): Float = synchronized(lock) { if (handle != 0L) nativeEnvelope(handle) else 0f }

    fun transientDensity(): Float =
        synchronized(lock) { if (handle != 0L) nativeTransientDensity(handle) else 0f }

    fun band(index: Int): Float = synchronized(lock) { if (handle != 0L) nativeBand(handle, index) else 0f }

    fun startRecording(path: String, bitDepth: Int): Boolean = synchronized(lock) {
        if (handle == 0L) false else nativeStartRecording(handle, path, bitDepth)
    }

    fun stopRecording() = synchronized(lock) {
        if (handle != 0L) nativeStopRecording(handle)
    }

    fun isRecording(): Boolean = synchronized(lock) { handle != 0L && nativeIsRecording(handle) }

    fun recordedFrames(): Long = synchronized(lock) { if (handle != 0L) nativeRecordedFrames(handle) else 0L }

    fun droppedFrames(): Long = synchronized(lock) { if (handle != 0L) nativeDroppedFrames(handle) else 0L }

    fun recordingPath(): String = synchronized(lock) {
        if (handle == 0L) "" else nativeRecordingPath(handle) ?: ""
    }

    fun recordingError(): String = synchronized(lock) {
        if (handle == 0L) "" else nativeRecordingError(handle) ?: ""
    }

    fun loadLaneSample(laneIndex: Int, pcm: FloatArray, numFrames: Int) {
        val current = synchronized(lock) { handle }
        if (current != 0L) nativeLoadLaneSample(current, laneIndex, pcm, numFrames)
    }

    fun clearLaneSample(laneIndex: Int) {
        val current = synchronized(lock) { handle }
        if (current != 0L) nativeClearLaneSample(current, laneIndex)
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
    private external fun nativeCorrelation(handle: Long): Float
    private external fun nativeEnvelope(handle: Long): Float
    private external fun nativeTransientDensity(handle: Long): Float
    private external fun nativeBand(handle: Long, index: Int): Float
    private external fun nativeStartRecording(handle: Long, path: String, bitDepth: Int): Boolean
    private external fun nativeStopRecording(handle: Long)
    private external fun nativeIsRecording(handle: Long): Boolean
    private external fun nativeRecordedFrames(handle: Long): Long
    private external fun nativeDroppedFrames(handle: Long): Long
    private external fun nativeRecordingPath(handle: Long): String?
    private external fun nativeRecordingError(handle: Long): String?
    private external fun nativeLoadLaneSample(handle: Long, lane: Int, pcm: FloatArray, frames: Int)
    private external fun nativeClearLaneSample(handle: Long, lane: Int)

    companion object {
        // --- Parâmetros master (IDs 0-2, canônicos em Params.h) ---
        const val PARAM_MASTER_DB = 0
        const val PARAM_CEILING_DB = 1
        const val PARAM_FEEDBACK_GAIN = 2

        // --- Parâmetros de lane (IDs 3-26, 6 por lane × 4 lanes) ---
        // Lane 0 (No-Input Feedback)
        const val PARAM_LANE0_ACTIVE = 3
        const val PARAM_LANE0_PAN_ROUTE = 4
        const val PARAM_LANE0_DESTRUCTION = 5
        const val PARAM_LANE0_CUT_RATE = 6
        const val PARAM_LANE0_SILENCE_RATIO = 7
        const val PARAM_LANE0_LEVEL = 8

        // Lane 1 (Piezo / Sucata Metálica)
        const val PARAM_LANE1_ACTIVE = 9
        const val PARAM_LANE1_PAN_ROUTE = 10
        const val PARAM_LANE1_DESTRUCTION = 11
        const val PARAM_LANE1_CUT_RATE = 12
        const val PARAM_LANE1_SILENCE_RATIO = 13
        const val PARAM_LANE1_LEVEL = 14

        // Lane 2 (Fita Cassete / Sub-Massa)
        const val PARAM_LANE2_ACTIVE = 15
        const val PARAM_LANE2_PAN_ROUTE = 16
        const val PARAM_LANE2_DESTRUCTION = 17
        const val PARAM_LANE2_CUT_RATE = 18
        const val PARAM_LANE2_SILENCE_RATIO = 19
        const val PARAM_LANE2_LEVEL = 20

        // Lane 3 (Circuit Bend / Glitch)
        const val PARAM_LANE3_ACTIVE = 21
        const val PARAM_LANE3_PAN_ROUTE = 22
        const val PARAM_LANE3_DESTRUCTION = 23
        const val PARAM_LANE3_CUT_RATE = 24
        const val PARAM_LANE3_SILENCE_RATIO = 25
        const val PARAM_LANE3_LEVEL = 26

        // Arrays por lane para os parametros originais (IDs 3-26).
        val PARAM_LANE_ACTIVE = intArrayOf(3, 9, 15, 21)
        val PARAM_LANE_PAN_ROUTE = intArrayOf(4, 10, 16, 22)
        val PARAM_LANE_DESTRUCTION = intArrayOf(5, 11, 17, 23)
        val PARAM_LANE_CUT_RATE = intArrayOf(6, 12, 18, 24)
        val PARAM_LANE_SILENCE_RATIO = intArrayOf(7, 13, 19, 25)
        val PARAM_LANE_LEVEL = intArrayOf(8, 14, 20, 26)

        // Cut-Up / Hard Pan / Instability (IDs 27-31)
        const val PARAM_CUT_UP_ENABLED = 27
        const val PARAM_CUT_UP_DENSITY = 28
        const val PARAM_CUT_UP_PROBABILITY = 29
        const val PARAM_HARD_PAN_MODE = 30
        const val PARAM_INSTABILITY = 31

        // Granular Engine (IDs 32-36)
        const val PARAM_GRANULAR_SIZE_MS = 32
        const val PARAM_GRANULAR_DENSITY = 33
        const val PARAM_GRANULAR_PITCH_SPREAD = 34
        const val PARAM_GRANULAR_POSITION_SPRAY = 35

        const val PARAM_GRANULAR_MIX = 36

        // --- Fase 6: killswitch / clock / sampler por lane (IDs 37-80) ---
        val PARAM_LANE_KILLSWITCH = intArrayOf(37, 38, 39, 40)
        val PARAM_LANE_CLOCK = intArrayOf(41, 42, 43, 44)
        val PARAM_LANE_SOURCE_MODE = intArrayOf(45, 46, 47, 48)
        val PARAM_LANE_SAMPLE_SPEED = intArrayOf(49, 50, 51, 52)
        val PARAM_LANE_LOOP_START = intArrayOf(53, 54, 55, 56)
        val PARAM_LANE_LOOP_LENGTH = intArrayOf(57, 58, 59, 60)
        val PARAM_LANE_RETRIGGER = intArrayOf(61, 62, 63, 64)
        val PARAM_LANE_EUCLIDEAN_STEPS = intArrayOf(65, 66, 67, 68)
        val PARAM_LANE_EUCLIDEAN_EVENTS = intArrayOf(69, 70, 71, 72)
        val PARAM_LANE_CUTOFF = intArrayOf(73, 74, 75, 76)
        val PARAM_LANE_RESONANCE = intArrayOf(77, 78, 79, 80)

        // Fonte por lane (Fase 6)
        const val SOURCE_SYNTH = 0
        const val SOURCE_SAMPLE = 1
        const val SOURCE_MIX = 2

        const val NOISE_WHITE = 0
        const val NOISE_PINK = 1
        const val NOISE_BROWN = 2

        const val FILTER_LP = 0
        const val FILTER_BP = 1
        const val FILTER_HP = 2
        const val FILTER_FORMANT = 3
        const val FILTER_BYPASS = 4

        const val DIST_CLEAN = 0
        const val DIST_SOFT = 1
        const val DIST_HARD = 2
        const val DIST_FOLD = 3
        const val DIST_ASYMMETRIC = 4
        const val DIST_CRUSH = 5

        const val BIT_DEPTH_16 = 16
        const val BIT_DEPTH_24 = 24
        const val BIT_DEPTH_FLOAT = 32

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
