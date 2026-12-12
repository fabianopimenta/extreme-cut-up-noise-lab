package com.extremecutupnoise.lab.audio

import android.content.Context
import android.media.AudioAttributes
import android.media.AudioFocusRequest
import android.media.AudioManager
import android.net.Uri
import android.os.Environment
import android.view.MotionEvent
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.launch
import java.io.File
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

/**
 * Estado de uma única lane (canal) de Cut-Up.
 * Cada lane é 100% independente: PRNG, filtros, distorção, clock de corte próprio.
 * Na Fase 6 todas as lanes arrancam ativas e só o killswitch manual as silencia.
 */
data class LaneState(
    /** Lane audível. Arranca ligada: não há silêncio automático. */
    val active: Boolean = true,
    /** Killswitch manual: corte seco imediato da lane (0.0f), sem fade. */
    val killswitch: Boolean = false,
    /** Sequenciador euclidiano a correr. Pausado mantém o drone contínuo. */
    val clockRunning: Boolean = true,
    /** Roteamento: 0 = L, 1 = R, 2 = L↔R (inversão brusca a cada rising edge) */
    val panRoute: Int = 0,
    /** Destruição não-linear: drive + ressonância/caos (0..1) */
    val destruction: Float = 0.3f,
    /** Taxa de corte: velocidade/densidade dos cortes estocásticos (0..1) */
    val cutRate: Float = 0.5f,
    /** Proporção de silêncio vs rajada (0..1). 0 = sempre som, 1 = quase só silêncio */
    val silenceRatio: Float = 0.3f,
    /** Ganho da lane (0..1) */
    val level: Float = 0.6f,

    // --- Fase 6: fonte externa e timbre -----------------------------------
    /** 0 = SYNTH nativo, 1 = SAMPLE externo, 2 = MIX (50/50) */
    val sourceMode: Int = NativeEngine.SOURCE_SYNTH,
    /** -2.0x a +2.0x. Negativo lê de trás para a frente. */
    val sampleSpeed: Float = 1f,
    /** Início do loop normalizado (0.0 a 0.99) */
    val loopStart: Float = 0f,
    /** Duração do loop normalizada (0.005 a 1.0; micro-loops < 20 ms) */
    val loopLength: Float = 1f,
    /** Reinicia a leitura no início do loop a cada rising edge euclidiano */
    val retrigger: Boolean = false,
    val euclideanSteps: Int = 8,
    val euclideanEvents: Int = 3,
    val cutoffHz: Float = 2000f,
    val resonance: Float = 0.707f,
    /** Nome do ficheiro carregado, ou "NATIVO". */
    val sampleName: String = "NATIVO",
    val sampleLoaded: Boolean = false,
)

data class EngineUiState(
    val running: Boolean = false,
    val muted: Boolean = true,

    // Master
    val masterDb: Float = -12f,
    val ceilingDb: Float = -1f,
    val feedbackGain: Float = 0f,

    // 4 Lanes independentes
    val lanes: List<LaneState> = List(4) { LaneState() },

    // Cut-Up / Hard Pan
    val cutUpEnabled: Boolean = false,
    val cutUpDensity: Float = 0.5f,
    val cutUpProbability: Float = 0.5f,
    val hardPanMode: Int = 0, // 0=Dual Mono, 1=Alternate, 2=Invert

    // Granular Engine
    val instability: Float = 0f,
    val granularSizeMs: Float = 80f,
    val granularDensity: Float = 12f,
    val granularPitchSpread: Float = 0.2f,
    val granularPositionSpray: Float = 0.3f,
    val granularMix: Float = 0f,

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

    /** Obtém o estado de uma lane específica. */
    fun lane(index: Int): LaneState = lanes[index]

    /** Nome legível do modo de hard pan atual. */
    val hardPanModeName: String
        get() = when (hardPanMode) {
            0 -> "Dual Mono"
            1 -> "Alternate L/R"
            2 -> "Invert Phase"
            else -> "Desconhecido"
        }
}

/**
 * Botão híbrido inteligente: detecta toque rápido vs toque longo (~220ms).
 * Estados possíveis: FECHADO, TRAVADO (aberto por toque rápido), SEGURANDO (pressionado).
 */
enum class HybridButtonState {
    CLOSED,      // FECHADO
    LATCHED,     // TRAVADO - aberto por toque rápido
    HOLDING,     // SEGURANDO - dedo pressionado (toque longo)
}

/**
 * Controla o motor nativo, foco de áudio e estado da UI.
 * Cada parâmetro é encaminhado via setters lock-free para o C++.
 */
class AudioController(context: Context) : AutoCloseable {

    private val appContext = context.applicationContext
    private val engine = NativeEngine()
    private val audioManager =
        appContext.getSystemService(Context.AUDIO_SERVICE) as AudioManager

    private val _state = MutableStateFlow(EngineUiState())
    val state: StateFlow<EngineUiState> = _state.asStateFlow()

    // Controle de estado dos botões híbridos por lane (para UI)
    private val _buttonStates = MutableStateFlow(List(4) { HybridButtonState.CLOSED })
    val buttonStates: StateFlow<List<HybridButtonState>> = _buttonStates.asStateFlow()

    // Timestamps para detecção de toque longo
    private val pressTimes = LongArray(4) { 0L }
    private val isPointerDown = BooleanArray(4) { false }
    private val hasTriggeredLatched = BooleanArray(4) { false }

    private var focusRequest: AudioFocusRequest? = null
    private var closed = false
    private val sampleScope = CoroutineScope(SupervisorJob() + Dispatchers.IO)

    companion object {
        const val MAX_SAMPLE_FRAMES = 720000
    }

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
     * Paragem normal: fade de 150 ms no motor nativo, depois fecha stream.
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
        // Reseta botões híbridos
        _buttonStates.value = List(4) { HybridButtonState.CLOSED }
    }

    private fun startKeepAlive() {
        try {
            AudioKeepAliveService.start(appContext)
        } catch (e: RuntimeException) {
            _state.update { it.copy(error = "Serviço em segundo plano indisponível: ${e.message}") }
        }
    }

    private fun stopKeepAlive() {
        AudioKeepAliveService.stop(appContext)
    }

    /** Emergency: silêncio duro imediato, não altera ganhos do usuário. */
    fun panic() {
        engine.panic()
        stop()
    }

    fun setMuted(muted: Boolean) {
        engine.setMuted(muted)
        _state.update { it.copy(muted = muted) }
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

    // --- Cut-Up / Hard Pan -------------------------------------------------

    fun setCutUpEnabled(enabled: Boolean) {
        engine.setParam(NativeEngine.PARAM_CUT_UP_ENABLED, if (enabled) 1f else 0f)
        _state.update { it.copy(cutUpEnabled = enabled) }
    }

    fun setCutUpDensity(value: Float) {
        engine.setParam(NativeEngine.PARAM_CUT_UP_DENSITY, value)
        _state.update { it.copy(cutUpDensity = value.coerceIn(0f, 1f)) }
    }

    fun setCutUpProbability(value: Float) {
        engine.setParam(NativeEngine.PARAM_CUT_UP_PROBABILITY, value)
        _state.update { it.copy(cutUpProbability = value.coerceIn(0f, 1f)) }
    }

    fun setHardPanMode(mode: Int) {
        engine.setParam(NativeEngine.PARAM_HARD_PAN_MODE, mode.toFloat())
        _state.update { it.copy(hardPanMode = mode.coerceIn(0, 2)) }
    }

    fun setInstability(value: Float) {
        engine.setParam(NativeEngine.PARAM_INSTABILITY, value)
        _state.update { it.copy(instability = value.coerceIn(0f, 1f)) }
    }

    // --- Granular Controls --------------------------------------------------

    fun setGrainSizeMs(value: Float) {
        engine.setParam(NativeEngine.PARAM_GRANULAR_SIZE_MS, value)
        _state.update { it.copy(granularSizeMs = value.coerceIn(10f, 500f)) }
    }

    fun setGrainDensity(value: Float) {
        engine.setParam(NativeEngine.PARAM_GRANULAR_DENSITY, value)
        _state.update { it.copy(granularDensity = value.coerceIn(1f, 40f)) }
    }

    fun setGrainPitchSpread(value: Float) {
        engine.setParam(NativeEngine.PARAM_GRANULAR_PITCH_SPREAD, value)
        _state.update { it.copy(granularPitchSpread = value.coerceIn(0f, 2f)) }
    }

    fun setGrainPositionSpray(value: Float) {
        engine.setParam(NativeEngine.PARAM_GRANULAR_POSITION_SPRAY, value)
        _state.update { it.copy(granularPositionSpray = value.coerceIn(0f, 1f)) }
    }

    fun setGrainMix(value: Float) {
        engine.setParam(NativeEngine.PARAM_GRANULAR_MIX, value)
        _state.update { it.copy(granularMix = value.coerceIn(0f, 1f)) }
    }

    // --- Lane Controls ----------------------------------------------------

    /** Define todos os parâmetros de uma lane e atualiza o estado. */
    fun setLane(laneIndex: Int, block: LaneState.() -> LaneState) {
        val currentState = _state.value
        val currentLane = currentState.lanes[laneIndex]
        val newLane = currentLane.block()
        val newLanes = currentState.lanes.toMutableList().also { it[laneIndex] = newLane }
        _state.update { it.copy(lanes = newLanes) }
        applyLane(laneIndex, newLane)
    }

    private fun applyLane(index: Int, lane: LaneState) {
        val i = index.coerceIn(0, 3)
        engine.setParam(NativeEngine.PARAM_LANE_ACTIVE[i], if (lane.active) 1f else 0f)
        engine.setParam(NativeEngine.PARAM_LANE_PAN_ROUTE[i], lane.panRoute.toFloat())
        engine.setParam(NativeEngine.PARAM_LANE_DESTRUCTION[i], lane.destruction)
        engine.setParam(NativeEngine.PARAM_LANE_CUT_RATE[i], lane.cutRate)
        engine.setParam(NativeEngine.PARAM_LANE_SILENCE_RATIO[i], lane.silenceRatio)
        engine.setParam(NativeEngine.PARAM_LANE_LEVEL[i], lane.level)

        engine.setParam(NativeEngine.PARAM_LANE_KILLSWITCH[i], if (lane.killswitch) 1f else 0f)
        engine.setParam(NativeEngine.PARAM_LANE_CLOCK[i], if (lane.clockRunning) 1f else 0f)
        engine.setParam(NativeEngine.PARAM_LANE_SOURCE_MODE[i], lane.sourceMode.toFloat())
        engine.setParam(NativeEngine.PARAM_LANE_SAMPLE_SPEED[i], lane.sampleSpeed)
        engine.setParam(NativeEngine.PARAM_LANE_LOOP_START[i], lane.loopStart)
        engine.setParam(NativeEngine.PARAM_LANE_LOOP_LENGTH[i], lane.loopLength)
        engine.setParam(NativeEngine.PARAM_LANE_RETRIGGER[i], if (lane.retrigger) 1f else 0f)
        engine.setParam(NativeEngine.PARAM_LANE_EUCLIDEAN_STEPS[i], lane.euclideanSteps.toFloat())
        engine.setParam(NativeEngine.PARAM_LANE_EUCLIDEAN_EVENTS[i], lane.euclideanEvents.toFloat())
        engine.setParam(NativeEngine.PARAM_LANE_CUTOFF[i], lane.cutoffHz)
        engine.setParam(NativeEngine.PARAM_LANE_RESONANCE[i], lane.resonance)
    }

    // Convenience setters for UI
    fun setLaneActive(index: Int, active: Boolean) {
        setLane(index) { copy(active = active) }
    }

    fun setLanePanRoute(index: Int, route: Int) {
        setLane(index) { copy(panRoute = route.coerceIn(0, 2)) }
    }

    fun setLaneDestruction(index: Int, value: Float) {
        setLane(index) { copy(destruction = value.coerceIn(0f, 1f)) }
    }

    fun setLaneCutRate(index: Int, value: Float) {
        setLane(index) { copy(cutRate = value.coerceIn(0f, 1f)) }
    }

    fun setLaneSilenceRatio(index: Int, value: Float) {
        setLane(index) { copy(silenceRatio = value.coerceIn(0f, 1f)) }
    }

    fun setLaneLevel(index: Int, value: Float) {
        setLane(index) { copy(level = value.coerceIn(0f, 1f)) }
    }

    // --- Fase 6: killswitch, clock, sampler e timbre por lane -------------

    fun setLaneKillswitch(index: Int, on: Boolean) {
        setLane(index) { copy(killswitch = on) }
    }

    fun setLaneClockRunning(index: Int, on: Boolean) {
        setLane(index) { copy(clockRunning = on) }
    }

    fun setLaneSourceMode(index: Int, mode: Int) {
        setLane(index) { copy(sourceMode = mode.coerceIn(0, 2)) }
    }

    fun setLaneSampleSpeed(index: Int, speed: Float) {
        setLane(index) { copy(sampleSpeed = speed.coerceIn(-2f, 2f)) }
    }

    fun setLaneLoopStart(index: Int, value: Float) {
        setLane(index) { copy(loopStart = value.coerceIn(0f, 0.99f)) }
    }

    fun setLaneLoopLength(index: Int, value: Float) {
        setLane(index) { copy(loopLength = value.coerceIn(0.005f, 1f)) }
    }

    fun setLaneRetrigger(index: Int, on: Boolean) {
        setLane(index) { copy(retrigger = on) }
    }

    fun setLaneEuclidean(index: Int, steps: Int, events: Int) {
        setLane(index) {
            val s = steps.coerceIn(1, 32)
            copy(euclideanSteps = s, euclideanEvents = events.coerceIn(0, s))
        }
    }

    fun setLaneCutoff(index: Int, hz: Float) {
        setLane(index) { copy(cutoffHz = hz.coerceIn(20f, 18000f)) }
    }

    fun setLaneResonance(index: Int, q: Float) {
        setLane(index) { copy(resonance = q.coerceIn(0.5f, 24f)) }
    }

    /**
     * Descodifica MP3/WAV/OGG/FLAC de [uri] e carrega no buffer nativo da lane.
     * Corre em Dispatchers.IO; nunca bloqueia o thread de audio.
     */
    fun loadSample(laneIndex: Int, uri: Uri) {
        val index = laneIndex.coerceIn(0, 3)
        sampleScope.launch {
            val pcm = SampleDecoder.decode(appContext, uri)
            if (pcm == null || pcm.isEmpty()) {
                _state.update { it.copy(error = "Falha ao descodificar a amostra") }
                return@launch
            }
            val frames = pcm.size.coerceAtMost(MAX_SAMPLE_FRAMES)
            engine.loadLaneSample(index, pcm, frames)

            val name = uri.lastPathSegment?.substringAfterLast('/') ?: "SAMPLE"
            _state.update { st ->
                val lanes = st.lanes.toMutableList()
                lanes[index] = lanes[index].copy(
                    sampleName = name,
                    sampleLoaded = true,
                    sourceMode = NativeEngine.SOURCE_SAMPLE,
                )
                st.copy(lanes = lanes)
            }
            applyLane(index, _state.value.lanes[index])
        }
    }

    fun clearSample(laneIndex: Int) {
        val index = laneIndex.coerceIn(0, 3)
        engine.clearLaneSample(index)
        setLane(index) {
            copy(
                sampleName = "NATIVO",
                sampleLoaded = false,
                sourceMode = NativeEngine.SOURCE_SYNTH,
            )
        }
    }

    // --- Hybrid Button Logic ----------------------------------------------
    // Chamado pelo Compose via pointerInput para detectar toque rápido vs longo

    /**
     * Processa evento de toque no botão híbrido de uma lane.
     * Deve ser chamado no `pointerInput` do Composable do botão.
     */
    fun onLaneTouchEvent(laneIndex: Int, action: Int, eventTime: Long) {
        val state = _state.value
        val lane = state.lanes[laneIndex]
        val buttonState = _buttonStates.value[laneIndex]

        when (action) {
            MotionEvent.ACTION_DOWN -> {
                pressTimes[laneIndex] = eventTime
                isPointerDown[laneIndex] = true
                hasTriggeredLatched[laneIndex] = false

                if (buttonState == HybridButtonState.CLOSED) {
                    // Abre imediatamente ao tocar
                    setLaneActive(laneIndex, true)
                    _buttonStates.value = _buttonStates.value.toMutableList().also { it[laneIndex] = HybridButtonState.HOLDING }
                } else if (buttonState == HybridButtonState.LATCHED) {
                    // Já estava travado aberto -> fecha (toque rápido)
                    setLaneActive(laneIndex, false)
                    _buttonStates.value = _buttonStates.value.toMutableList().also { it[laneIndex] = HybridButtonState.CLOSED }
                }
            }
            MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> {
                if (isPointerDown[laneIndex]) {
                    val pressDuration = eventTime - pressTimes[laneIndex]
                    val wasHolding = _buttonStates.value[laneIndex] == HybridButtonState.HOLDING

                    isPointerDown[laneIndex] = false

                    if (wasHolding) {
                        if (pressDuration < 220L) {
                            // Toque rápido (< 220ms): trava aberto
                            _buttonStates.value = _buttonStates.value.toMutableList().also { it[laneIndex] = HybridButtonState.LATCHED }
                        } else {
                            // Toque longo (>= 220ms): solta o dedo -> fecha
                            setLaneActive(laneIndex, false)
                            _buttonStates.value = _buttonStates.value.toMutableList().also { it[laneIndex] = HybridButtonState.CLOSED }
                        }
                    }
                }
            }
        }
    }

    // --- Gravação ---------------------------------------------------------

    fun setBitDepth(bitDepth: Int) {
        _state.update { it.copy(bitDepth = bitDepth) }
    }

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
        engine.setParam(NativeEngine.PARAM_MASTER_DB, state.masterDb)
        engine.setParam(NativeEngine.PARAM_CEILING_DB, state.ceilingDb)
        engine.setParam(NativeEngine.PARAM_FEEDBACK_GAIN, state.feedbackGain)
        engine.setParam(NativeEngine.PARAM_INSTABILITY, state.instability)

        // Granular
        engine.setParam(NativeEngine.PARAM_GRANULAR_SIZE_MS, state.granularSizeMs)
        engine.setParam(NativeEngine.PARAM_GRANULAR_DENSITY, state.granularDensity)
        engine.setParam(NativeEngine.PARAM_GRANULAR_PITCH_SPREAD, state.granularPitchSpread)
        engine.setParam(NativeEngine.PARAM_GRANULAR_POSITION_SPRAY, state.granularPositionSpray)
        engine.setParam(NativeEngine.PARAM_GRANULAR_MIX, state.granularMix)

        for (i in 0..3) {
            applyLane(i, state.lanes[i])
        }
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
        sampleScope.cancel()
        abandonFocus()
        engine.close()
    }
}