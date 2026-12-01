package com.extremecutupnoise.lab.audio

import android.content.Context
import android.media.AudioAttributes
import android.media.AudioFocusRequest
import android.media.AudioManager
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update

data class EngineUiState(
    val running: Boolean = false,
    val sineHz: Float = 60f,
    val sineLevel: Float = 0.35f,
    val noiseLevel: Float = 0.25f,
    val masterDb: Float = -12f,
    val ceilingDb: Float = -1f,
    val muted: Boolean = true,
    val rmsL: Float = 0f,
    val rmsR: Float = 0f,
    val peakL: Float = 0f,
    val peakR: Float = 0f,
    val sampleRate: Int = 0,
    val burst: Int = 0,
    val latencyMs: Float = 0f,
    val backend: Int = 0,
    val underruns: Int = 0,
    val openLog: String = "",
    val error: String? = null,
)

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
                rmsL = 0f,
                rmsR = 0f,
                peakL = 0f,
                peakR = 0f,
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

    fun setSineHz(value: Float) {
        engine.setParam(NativeEngine.PARAM_SINE_HZ, value)
        _state.update { it.copy(sineHz = value) }
    }

    fun setSineLevel(value: Float) {
        engine.setParam(NativeEngine.PARAM_SINE_LEVEL, value)
        _state.update { it.copy(sineLevel = value) }
    }

    fun setNoiseLevel(value: Float) {
        engine.setParam(NativeEngine.PARAM_NOISE_LEVEL, value)
        _state.update { it.copy(noiseLevel = value) }
    }

    fun setMasterDb(value: Float) {
        engine.setParam(NativeEngine.PARAM_MASTER_DB, value)
        _state.update { it.copy(masterDb = value) }
    }

    fun setCeilingDb(value: Float) {
        engine.setParam(NativeEngine.PARAM_CEILING_DB, value)
        _state.update { it.copy(ceilingDb = value) }
    }

    fun refreshMeters() {
        if (closed) return
        if (!_state.value.running) {
            _state.update {
                if (it.rmsL == 0f && it.rmsR == 0f && it.peakL == 0f && it.peakR == 0f) it
                else it.copy(rmsL = 0f, rmsR = 0f, peakL = 0f, peakR = 0f)
            }
            return
        }

        _state.update {
            it.copy(
                rmsL = engine.rms(0),
                rmsR = engine.rms(1),
                peakL = engine.peak(0),
                peakR = engine.peak(1),
                underruns = engine.underruns(),
                sampleRate = engine.sampleRate(),
                burst = engine.framesPerBurst(),
                latencyMs = engine.latencyMs(),
                backend = engine.backend(),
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
        engine.setParam(NativeEngine.PARAM_SINE_HZ, state.sineHz)
        engine.setParam(NativeEngine.PARAM_SINE_LEVEL, state.sineLevel)
        engine.setParam(NativeEngine.PARAM_NOISE_LEVEL, state.noiseLevel)
        engine.setParam(NativeEngine.PARAM_MASTER_DB, state.masterDb)
        engine.setParam(NativeEngine.PARAM_CEILING_DB, state.ceilingDb)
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
