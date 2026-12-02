package com.extremecutupnoise.lab.audio

import android.content.Context
import android.media.AudioAttributes
import android.media.AudioFocusRequest
import android.media.AudioManager
import android.os.Environment
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update
import java.io.File
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

data class EngineUiState(
    val running: Boolean = false,
    val muted: Boolean = true,

    // Noise Plethora
    val noiseLevel: Float = 0.30f,
    val noiseColor: Int = NativeEngine.NOISE_WHITE,
    val noiseDensity: Float = 1f,
    val panNoise: Float = 0f,

    // Extreme Bass
    val bassHz: Float = 55f,
    val bassLevel: Float = 0.40f,
    val bassFm: Float = 0f,
    val bassHarmonics: Float = 0.2f,
    val panBass: Float = 0f,

    // Distortion
    val distType: Int = NativeEngine.DIST_CLEAN,
    val distDrive: Float = 0.35f,
    val distMix: Float = 0f,

    // Filter / formants
    val filterMode: Int = NativeEngine.FILTER_LP,
    val cutoffHz: Float = 6000f,
    val resonance: Float = 0.707f,
    val formantMorph: Float = 0f,

    // Master
    val masterDb: Float = -12f,
    val ceilingDb: Float = -1f,

    // Feedback
    val feedbackGain: Float = 0f,

    // Hard Pan / Instability
    val hardPanMode: Int = 0, // SignalChain::HardPanMode::kHardPanDualMono
    val instability: Float = 0f,

    // Cut-Up
    val cutUpEnabled: Boolean = false,
    val cutUpDensity: Float = 0.5f,
    val cutUpProbability: Float = 0.5f,

    // Meters
    val rmsL: Float = 0f,
    val rmsR: Float = 0f,
    val peakL: Float = 0f,
    val peakR: Float = 0f,
    val correlation: Float = 0f,
    val transientDensity: Float = 0f,
    val bands: List<Float> = List(12) { 0f },

    // Engine info
    val sampleRate: Int = 0,
    val burst: Int = 0,
    val latencyMs: Float = 0f,
    val backend: Int = 0,
    val underruns: Int = 0,
    val openLog: String = "",
    val error: String? = null,

    // Recording
    val recording: Boolean = false,
    val bitDepth: Int = NativeEngine.BIT_DEPTH_24,
    val recordedFrames: Long = 0L,
    val droppedFrames: Long = 0L,
    val recordingPath: String = "",
    val recordingError: String = "",
) {
    /** Duração da gravação em segundos. */
    val recordedSeconds: Float
        get() = if (sampleRate > 0) recordedFrames.toFloat() / sampleRate else 0f
}

/**
 * Owns the native engine and audio focus. Every parameter is forwarded to the
 * lock-free native setters; the audio callback never waits on this class.
 */
class AudioController(context: Context) : AutoCloseable {

    private val appContext = context.applicationContext
    private val engine = NativeEngine()
    private val audioManager =
        appContext.getSystemService(Context.AUDIO_SERVICE) as AudioManager

    private val _state = MutableStateFlow(EngineUiState())
    val state: StateFlow<EngineUiState> = _state.asStateFlow()

    private var focusRequest: AudioFocusRequest? = null
    private var closed = false

    private val focusListener = AudioManager.OnAudioFocusChangeListener { change ->
        when (change) {
            AudioManager.AUDIOFOCUS_LOSS,
            AudioManager.AUDIOFOCUS_LOSS_TRANSIENT -> stop()
            AudioManager.AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK -> setMuted(true)
            AudioManager.AUDIOFOCUS_GAIN -> setMuted(false)
        }
    }

    init {
        engine.setMuted(true)
        applyAll(_state.value)
    }

    fun toggle() {
        if (_state.value.running) stop() else start()
    }

    fun start() {
        if (closed || _state.value.running) return

        if (!requestFocus()) {
            _state.update { it.copy(error = "Foco de áudio negado pelo sistema") }
            return
        }

        applyAll(_state.value)
        val started = engine.start()
        if (!started) {
            abandonFocus()
            _state.update {
                it.copy(
                    running = false,
                    muted = true,
                    error = engine.lastError() ?: "Falha ao abrir o fluxo de áudio",
                )
            }
            return
        }

        engine.setMuted(false)
        _state.update {
            it.copy(
                running = true,
                muted = false,
                error = null,
                sampleRate = engine.sampleRate(),
                burst = engine.framesPerBurst(),
                latencyMs = engine.latencyMs(),
                backend = engine.backend(),
                openLog = engine.openLog(),
            )
        }
        startKeepAlive()
    }

    /**
     * Paragem normal: o motor desce o fade de 150 ms e só depois fecha o
     * stream. Nao se silencia antes, senao o corte seria imediato.
     */
    fun stop() {
        engine.stop()
        stopKeepAlive()
        abandonFocus()
        _state.update {
            it.copy(
                running = false,
                muted = true,
                recording = false,
                recordedFrames = 0L,
                rmsL = 0f,
                rmsR = 0f,
                peakL = 0f,
                peakR = 0f,
                correlation = 0f,
                transientDensity = 0f,
                bands = List(12) { 0f },
                underruns = 0,
            )
        }
    }

    /**
     * O áudio continua com o ecrã bloqueado: um serviço em primeiro plano
     * mantém o processo vivo enquanto o motor está a tocar.
     */
    private fun startKeepAlive() {
        try {
            AudioKeepAliveService.start(appContext)
        } catch (e: RuntimeException) {
            // Restrição de arranque em segundo plano: o áudio continua, mas
            // sem garantia de sobreviver ao bloqueio do ecrã.
            _state.update { it.copy(error = "Serviço em segundo plano indisponível: ${e.message}") }
        }
    }

    private fun stopKeepAlive() {
        AudioKeepAliveService.stop(appContext)
    }

    /** Emergency path: hard silence, then close the stream. O gain do utilizador
     *  nao e' alterado, para que o proximo PLAY volte ao nivel definido. */
    fun panic() {
        engine.panic()
        stop()
    }

    fun setMuted(muted: Boolean) {
        engine.setMuted(muted)
        _state.update { it.copy(muted = muted) }
    }

    // --- Noise Plethora ---------------------------------------------------

    fun setNoiseLevel(value: Float) {
        engine.setParam(NativeEngine.PARAM_NOISE_LEVEL, value)
        _state.update { it.copy(noiseLevel = value) }
    }

    fun setNoiseColor(color: Int) {
        engine.setParam(NativeEngine.PARAM_NOISE_COLOR, color.toFloat())
        _state.update { it.copy(noiseColor = color) }
    }

    fun setNoiseDensity(value: Float) {
        engine.setParam(NativeEngine.PARAM_NOISE_DENSITY, value)
        _state.update { it.copy(noiseDensity = value) }
    }

    fun setPanNoise(value: Float) {
        engine.setParam(NativeEngine.PARAM_PAN_NOISE, value)
        _state.update { it.copy(panNoise = value) }
    }

    // --- Extreme Bass -----------------------------------------------------

    fun setBassHz(value: Float) {
        engine.setParam(NativeEngine.PARAM_BASS_HZ, value)
        _state.update { it.copy(bassHz = value) }
    }

    fun setBassLevel(value: Float) {
        engine.setParam(NativeEngine.PARAM_BASS_LEVEL, value)
        _state.update { it.copy(bassLevel = value) }
    }

    fun setBassFm(value: Float) {
        engine.setParam(NativeEngine.PARAM_BASS_FM, value)
        _state.update { it.copy(bassFm = value) }
    }

    fun setBassHarmonics(value: Float) {
        engine.setParam(NativeEngine.PARAM_BASS_HARMONICS, value)
        _state.update { it.copy(bassHarmonics = value) }
    }

    fun setPanBass(value: Float) {
        engine.setParam(NativeEngine.PARAM_PAN_BASS, value)
        _state.update { it.copy(panBass = value) }
    }

    // --- Distortion -------------------------------------------------------

    fun setDistType(type: Int) {
        engine.setParam(NativeEngine.PARAM_DIST_TYPE, type.toFloat())
        _state.update { it.copy(distType = type) }
    }

    fun setDistDrive(value: Float) {
        engine.setParam(NativeEngine.PARAM_DIST_DRIVE, value)
        _state.update { it.copy(distDrive = value) }
    }

    fun setDistMix(value: Float) {
        engine.setParam(NativeEngine.PARAM_DIST_MIX, value)
        _state.update { it.copy(distMix = value) }
    }

    // --- Filter / formants ------------------------------------------------

    fun setFilterMode(mode: Int) {
        engine.setParam(NativeEngine.PARAM_FILTER_MODE, mode.toFloat())
        _state.update { it.copy(filterMode = mode) }
    }

    fun setCutoffHz(hz: Float) {
        engine.setParam(NativeEngine.PARAM_FILTER_CUTOFF, hz)
        _state.update { it.copy(cutoffHz = hz) }
    }

    fun setResonance(value: Float) {
        engine.setParam(NativeEngine.PARAM_FILTER_RESO, value)
        _state.update { it.copy(resonance = value) }
    }

    fun setFormantMorph(value: Float) {
        engine.setParam(NativeEngine.PARAM_FORMANT_MORPH, value)
        _state.update { it.copy(formantMorph = value) }
    }

    // --- Master -----------------------------------------------------------

    fun setMasterDb(value: Float) {
        engine.setParam(NativeEngine.PARAM_MASTER_DB, value)
        _state.update { it.copy(masterDb = value) }
    }

    fun setCeilingDb(value: Float) {
        engine.setParam(NativeEngine.PARAM_CEILING_DB, value)
        _state.update { it.copy(ceilingDb = value) }
    }

    fun setFeedbackGain(value: Float) {
        engine.setParam(NativeEngine.PARAM_FEEDBACK_GAIN, value)
        _state.update { it.copy(feedbackGain = value) }
    }

    fun setHardPanMode(mode: Int) {
        engine.setParam(NativeEngine.PARAM_HARD_PAN_MODE, mode.toFloat())
        _state.update { it.copy(hardPanMode = mode) }
    }

    fun setInstability(value: Float) {
        engine.setParam(NativeEngine.PARAM_INSTABILITY, value)
        _state.update { it.copy(instability = value) }
    }

    // --- Cut-Up -----------------------------------------------------------

    fun setCutUpEnabled(enabled: Boolean) {
        engine.setParam(NativeEngine.PARAM_CUT_UP_ENABLED, if (enabled) 1f else 0f)
        _state.update { it.copy(cutUpEnabled = enabled) }
    }

    fun setCutUpDensity(value: Float) {
        engine.setParam(NativeEngine.PARAM_CUT_UP_DENSITY, value)
        _state.update { it.copy(cutUpDensity = value) }
    }

    fun setCutUpProbability(value: Float) {
        engine.setParam(NativeEngine.PARAM_CUT_UP_PROBABILITY, value)
        _state.update { it.copy(cutUpProbability = value) }
    }

    // --- Gravação ---------------------------------------------------------

    fun setBitDepth(bitDepth: Int) {
        _state.update { it.copy(bitDepth = bitDepth) }
    }

    /**
     * Grava a saída master para um WAV em `Android/data/.../files/Music`.
     * Sem permissões e sem MediaStore: o ficheiro fica acessível por USB.
     */
    fun toggleRecording() {
        val current = _state.value
        if (current.recording) {
            engine.stopRecording()
            _state.update {
                it.copy(
                    recording = false,
                    recordingPath = engine.recordingPath(),
                    recordedFrames = engine.recordedFrames(),
                    droppedFrames = engine.droppedFrames(),
                    recordingError = engine.recordingError(),
                )
            }
            return
        }

        if (!current.running) {
            _state.update { it.copy(recordingError = "Inicie o motor antes de gravar") }
            return
        }

        val directory = appContext.getExternalFilesDir(Environment.DIRECTORY_MUSIC)
            ?: appContext.filesDir
        if (!directory.exists()) {
            directory.mkdirs()
        }
        val stamp = SimpleDateFormat("yyyyMMdd-HHmmss", Locale.US).format(Date())
        val file = File(directory, "ECUNL-$stamp.wav")

        val started = engine.startRecording(file.absolutePath, current.bitDepth)
        _state.update {
            it.copy(
                recording = started,
                recordingPath = if (started) file.absolutePath else "",
                recordedFrames = 0L,
                droppedFrames = 0L,
                recordingError = if (started) "" else {
                    engine.recordingError().ifEmpty { "Falha ao iniciar a gravação" }
                },
            )
        }
    }

    // --- Telemetria -------------------------------------------------------

    fun refreshMeters() {
        if (closed) return
        if (!_state.value.running) {
            _state.update {
                if (it.rmsL == 0f && it.rmsR == 0f && it.peakL == 0f && it.peakR == 0f) it
                else it.copy(rmsL = 0f, rmsR = 0f, peakL = 0f, peakR = 0f)
            }
            return
        }

        val bands = List(12) { engine.band(it) }
        _state.update {
            it.copy(
                rmsL = engine.rms(0),
                rmsR = engine.rms(1),
                peakL = engine.peak(0),
                peakR = engine.peak(1),
                correlation = engine.correlation(),
                transientDensity = engine.transientDensity(),
                bands = bands,
                underruns = engine.underruns(),
                sampleRate = engine.sampleRate(),
                burst = engine.framesPerBurst(),
                latencyMs = engine.latencyMs(),
                backend = engine.backend(),
                recordedFrames = if (it.recording) engine.recordedFrames() else it.recordedFrames,
                droppedFrames = if (it.recording) engine.droppedFrames() else it.droppedFrames,
            )
        }
    }

    /** Recolhe o estado do motor para o dialogo INFO (inclui o registo de abertura). */
    fun refreshEngineInfo() {
        if (closed) return
        _state.update {
            it.copy(
                sampleRate = engine.sampleRate(),
                burst = engine.framesPerBurst(),
                latencyMs = engine.latencyMs(),
                backend = engine.backend(),
                underruns = engine.underruns(),
                openLog = engine.openLog(),
            )
        }
    }

    private fun applyAll(state: EngineUiState) {
        engine.setParam(NativeEngine.PARAM_NOISE_LEVEL, state.noiseLevel)
        engine.setParam(NativeEngine.PARAM_NOISE_COLOR, state.noiseColor.toFloat())
        engine.setParam(NativeEngine.PARAM_NOISE_DENSITY, state.noiseDensity)
        engine.setParam(NativeEngine.PARAM_PAN_NOISE, state.panNoise)

        engine.setParam(NativeEngine.PARAM_BASS_HZ, state.bassHz)
        engine.setParam(NativeEngine.PARAM_BASS_LEVEL, state.bassLevel)
        engine.setParam(NativeEngine.PARAM_BASS_FM, state.bassFm)
        engine.setParam(NativeEngine.PARAM_BASS_HARMONICS, state.bassHarmonics)
        engine.setParam(NativeEngine.PARAM_PAN_BASS, state.panBass)

        engine.setParam(NativeEngine.PARAM_DIST_TYPE, state.distType.toFloat())
        engine.setParam(NativeEngine.PARAM_DIST_DRIVE, state.distDrive)
        engine.setParam(NativeEngine.PARAM_DIST_MIX, state.distMix)

        engine.setParam(NativeEngine.PARAM_FILTER_MODE, state.filterMode.toFloat())
        engine.setParam(NativeEngine.PARAM_FILTER_CUTOFF, state.cutoffHz)
        engine.setParam(NativeEngine.PARAM_FILTER_RESO, state.resonance)
        engine.setParam(NativeEngine.PARAM_FORMANT_MORPH, state.formantMorph)

        engine.setParam(NativeEngine.PARAM_MASTER_DB, state.masterDb)
        engine.setParam(NativeEngine.PARAM_CEILING_DB, state.ceilingDb)

        engine.setParam(NativeEngine.PARAM_FEEDBACK_GAIN, state.feedbackGain)
        engine.setParam(NativeEngine.PARAM_HARD_PAN_MODE, state.hardPanMode.toFloat())
        engine.setParam(NativeEngine.PARAM_INSTABILITY, state.instability)

        engine.setParam(NativeEngine.PARAM_CUT_UP_ENABLED, if (state.cutUpEnabled) 1f else 0f)
        engine.setParam(NativeEngine.PARAM_CUT_UP_DENSITY, state.cutUpDensity)
        engine.setParam(NativeEngine.PARAM_CUT_UP_PROBABILITY, state.cutUpProbability)
    }

    /** Aplica um preset artístico ao motor e ao estado da UI. */
    fun applyPreset(preset: Preset) {
        preset.apply(this)
    }

    private fun requestFocus(): Boolean {
        if (focusRequest != null) return true

        val attributes = AudioAttributes.Builder()
            .setUsage(AudioAttributes.USAGE_MEDIA)
            .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC)
            .build()

        val request = AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN)
            .setAudioAttributes(attributes)
            .setOnAudioFocusChangeListener(focusListener)
            .build()

        val result = audioManager.requestAudioFocus(request)
        if (result == AudioManager.AUDIOFOCUS_REQUEST_GRANTED) {
            focusRequest = request
            return true
        }
        return false
    }

    private fun abandonFocus() {
        focusRequest?.let { audioManager.abandonAudioFocusRequest(it) }
        focusRequest = null
    }

    override fun close() {
        if (closed) return
        closed = true
        abandonFocus()
        engine.close()
    }
}
