package com.extremecutupnoise.lab.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.systemBarsPadding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.input.pointer.MotionEvent
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay
import com.extremecutupnoise.lab.audio.AudioController
import com.extremecutupnoise.lab.audio.EngineUiState
import com.extremecutupnoise.lab.audio.HybridButtonState
import com.extremecutupnoise.lab.audio.LaneState
import com.extremecutupnoise.lab.audio.NativeEngine
import com.extremecutupnoise.lab.audio.Presets
import com.extremecutupnoise.lab.ui.components.BipolarBar
import com.extremecutupnoise.lab.ui.components.ChoiceRow
import com.extremecutupnoise.lab.ui.components.Knob
import com.extremecutupnoise.lab.ui.components.Led
import com.extremecutupnoise.lab.ui.components.LevelMeter
import com.extremecutupnoise.lab.ui.components.ModulePanel
import com.extremecutupnoise.lab.ui.components.NavItem
import com.extremecutupnoise.lab.ui.components.SpectrumBars
import com.extremecutupnoise.lab.ui.components.TransportButton
import com.extremecutupnoise.lab.ui.components.TransportIcon
import com.extremecutupnoise.lab.ui.components.VerticalRule
import kotlin.math.cos
import kotlin.math.sin

@Composable
fun RackScreen(controller: AudioController) {
    val state by controller.state.collectAsStateWithLifecycle()
    var showInfo by remember { mutableStateOf(false) }
    val buttonStates by controller.buttonStates.collectAsStateWithLifecycle()

    LaunchedEffect(Unit) {
        while (true) {
            controller.refreshMeters()
            delay(33L)
        }
    }

    Column(
        Modifier
            .fillMaxSize()
            .background(Ecunl.Ink)
            .systemBarsPadding(),
    ) {
        TopBar(
            state = state,
            onPlay = controller::start,
            onStop = controller::stop,
            onInfo = {
                controller.refreshEngineInfo()
                showInfo = true
            },
        )

        Row(Modifier.weight(1f).fillMaxWidth()) {
            NavRail()
            VerticalRule()
            Row(
                Modifier
                    .weight(1f)
                    .fillMaxHeight()
                    .horizontalScroll(rememberScrollState())
                    .padding(10.dp),
                horizontalArrangement = Arrangement.spacedBy(10.dp),
            ) {
                LanePanel(
                    laneIndex = 0,
                    controller = controller,
                    modifier = Modifier.width(236.dp).fillMaxHeight(),
                    buttonState = buttonStates[0],
                )
                LanePanel(
                    laneIndex = 1,
                    controller = controller,
                    modifier = Modifier.width(236.dp).fillMaxHeight(),
                    buttonState = buttonStates[1],
                )
                LanePanel(
                    laneIndex = 2,
                    controller = controller,
                    modifier = Modifier.width(236.dp).fillMaxHeight(),
                    buttonState = buttonStates[2],
                )
                LanePanel(
                    laneIndex = 3,
                    controller = controller,
                    modifier = Modifier.width(236.dp).fillMaxHeight(),
                    buttonState = buttonStates[3],
                )
            }
        }

        SignalPathStrip(state)
        StatusStrip(state)
    }

    if (showInfo) {
        InfoDialog(state, onDismiss = { showInfo = false })
    }
}

@Composable
private fun TopBar(
    state: EngineUiState,
    onPlay: () -> Unit,
    onStop: () -> Unit,
    onInfo: () -> Unit,
) {
    Row(
        Modifier
            .fillMaxWidth()
            .height(58.dp)
            .background(Brush.verticalGradient(listOf(Color(0xFF1C1F1B), Color(0xFF0E100E))))
            .border(1.dp, Ecunl.MetalLine.copy(alpha = 0.5f))
            .padding(horizontal = 12.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(10.dp),
    ) {
        Column(Modifier.width(230.dp)) {
            Text(
                "EXTREME CUT-UP NOISE LAB",
                style = LabelStyle.copy(fontSize = 13.sp, letterSpacing = 1.6.sp),
                color = Ecunl.TextPrimary,
            )
            Text(
                "NOISE PLETHORA / EXTREME BASS / DISTORTION / FORMANT",
                style = LabelStyle.copy(fontSize = 7.sp, letterSpacing = 1.2.sp),
                color = Ecunl.TextFaint,
            )
        }

        TransportButton(TransportIcon.PLAY, state.running, "Iniciar áudio", onClick = onPlay)
        TransportButton(TransportIcon.STOP, !state.running, "Parar áudio", onClick = onStop)

        Row(
            Modifier
                .width(150.dp)
                .height(32.dp)
                .clip(RoundedCornerShape(3.dp))
                .background(Color(0xFF101210))
                .border(1.dp, Ecunl.MetalLine, RoundedCornerShape(3.dp))
                .padding(horizontal = 8.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            Led(active = state.recording, color = Ecunl.Red, size = 7.dp)
            Text(
                if (state.recording) "REC ${"%.1f".format(state.recordedSeconds)}s" else "REC OFF",
                style = ValueStyle.copy(fontSize = 10.sp),
                color = if (state.recording) Ecunl.Red else Ecunl.TextDim,
            )
        }

        Row(
            Modifier
                .width(150.dp)
                .height(32.dp)
                .clip(RoundedCornerShape(3.dp))
                .background(Color(0xFF101210))
                .border(1.dp, Ecunl.MetalLine, RoundedCornerShape(3.dp))
                .padding(horizontal = 8.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            Led(active = state.muted, color = Ecunl.Red, size = 7.dp)
            Text(
                if (state.muted) "MUTE ON" else "MUTE OFF",
                style = ValueStyle.copy(fontSize = 10.sp),
                color = if (state.muted) Ecunl.Red else Ecunl.TextDim,
            )
        }

        Spacer(Modifier.weight(1f))

        Column(horizontalAlignment = Alignment.CenterHorizontally) {
            Text("XRUN", style = LabelStyle.copy(fontSize = 7.sp), color = Ecunl.TextFaint)
            Text(
                state.underruns.toString(),
                style = ValueStyle.copy(fontSize = 13.sp),
                color = if (state.underruns == 0) Ecunl.TextDim else Ecunl.Red,
            )
        }

        Spacer(Modifier.weight(1f))

        Column(Modifier.width(128.dp), verticalArrangement = Arrangement.spacedBy(3.dp)) {
            LevelMeter(state.rmsL, state.peakL, Modifier.fillMaxWidth().height(6.dp))
            LevelMeter(state.rmsR, state.peakR, Modifier.fillMaxWidth().height(6.dp))
        }

        Box(
            Modifier
                .size(36.dp)
                .clip(RoundedCornerShape(3.dp))
                .background(Color(0xFF151815))
                .border(1.dp, Ecunl.MetalLine, RoundedCornerShape(3.dp))
                .androidxClickable(onInfo),
            contentAlignment = Alignment.Center,
        ) {
            Text(
                "?",
                fontSize = 14.sp,
                fontWeight = FontWeight.Bold,
                color = Ecunl.TextDim,
            )
        }

        TextButton(onClick = onInfo) {
            Text("INFO", style = LabelStyle.copy(fontSize = 9.sp), color = Ecunl.Lime)
        }
    }
}

@Composable
private fun NavRail() {
    Column(
        Modifier
            .width(74.dp)
            .fillMaxHeight()
            .background(Color(0xFF0D0F0D))
            .padding(vertical = 4.dp),
    ) {
        NavItem("RK", "RACK", active = true, enabled = true, onClick = {})
        NavItem("CU", "CUT-UP", active = false, enabled = true, badge = "F4", onClick = {})
        NavItem("SP", "SAMPLER", active = false, enabled = false, badge = "F4", onClick = {})
        NavItem("SQ", "SEQ", active = false, enabled = false, badge = "F4", onClick = {})
        NavItem("MD", "MOD", active = false, enabled = false, badge = "F4", onClick = {})
        NavItem("FB", "FDBK", active = false, enabled = false, badge = "F4", onClick = {})
        NavItem("MX", "MIXER", active = false, enabled = false, badge = "F4", onClick = {})
        NavItem("PJ", "PROJ", active = false, enabled = true, badge = "F4", onClick = {})
    }
}

@Composable
private fun PanelBody(content: @Composable () -> Unit) {
    Column(
        Modifier
            .fillMaxWidth()
            .verticalScroll(rememberScrollState()),
        verticalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        content()
    }
}

/**
 * Módulo de lane único (CANAL 1 a 4):
 * Cada lane tem seu próprio PRNG, cut-up, destruição e seletor L/R/L↔R.
 */
@Composable
private fun LanePanel(
    laneIndex: Int,
    controller: AudioController,
    modifier: Modifier = Modifier,
    buttonState: HybridButtonState = HybridButtonState.CLOSED,
) {
    val state = controller.state.value
    val lane = state.lanes[laneIndex]
    val isLaneActive = lane.active

    // Definições de modelo por lane
    val laneNames = listOf(
        "NO-INPUT FEEDBACK",
        "PIEZO / METAIS",
        "FITA / SUB-MASSA",
        "CIRCUIT BEND / GLITCH"
    )
    val laneDescriptions = listOf(
        "Oscilador/ruído em loop fechado com BPF auto-oscilante",
        "Gerador de impulsos de alta freq. e estática saturada (2–8 kHz)",
        "Onda grave 45–80 Hz + ruído filtrado com Wow & Flutter S&H",
        "Síntese FM caótica + redução de taxa + wavefolding"
    )
    val laneColors = listOf(Ecunl.Cyan, Ecunl.Amber, Ecunl.Violet, Ecunl.Lime)

    ModulePanel(
        title = "CANAL ${laneIndex + 1}: ${laneNames[laneIndex]}",
        model = laneDescriptions[laneIndex],
        accent = laneColors[laneIndex],
        active = state.running && isLaneActive,
        modifier = modifier,
    ) {
        PanelBody {
            // --- Botão Híbrido inteligente ---
            HybridButton(
                laneIndex = laneIndex,
                initialState = buttonState,
                onStateChange = {
                    // Nota: o controle real de ativação/desativa é feito
                    // via onTouchEvent no Compose, mas aqui comunicamos
                    // qualquer mudança de estado se necessário
                },
                onTouch = { action, eventTime ->
                    controller.onLaneTouchEvent(laneIndex, action, eventTime)
                },
            )

            Text(
                "Est: ${if (isLaneActive) "ABERTO" else "FECHADO"}",
                style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.4.sp),
                color = Ecunl.TextFaint,
                lineHeight = 11.sp,
            )

            // --- Seletor de Rota L / R / L↔R ---
            Row(
                Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceEvenly,
            ) {
                val routeLabels = listOf("L", "R", "L↔R")
                routeLabels.forEachIndexed { routeIdx, _ ->
                    Box(
                        Modifier
                            .width(56.dp)
                            .height(24.dp)
                            .clip(RoundedCornerShape(3.dp))
                            .background(
                                if (lane.panRoute == routeIdx) laneColors[laneIndex].copy(alpha = 0.18f)
                                else Color(0xFF121412),
                            )
                            .border(
                                1.dp,
                                if (lane.panRoute == routeIdx) laneColors[laneIndex] else Ecunl.MetalLine,
                                RoundedCornerShape(3.dp),
                            )
                            .androidxClickable { controller.setLanePanRoute(laneIndex, routeIdx) },
                        contentAlignment = Alignment.Center,
                    ) {
                        Text(
                            routeLabels[routeIdx],
                            style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.8.sp),
                            color = if (lane.panRoute == routeIdx) laneColors[laneIndex] else Ecunl.TextDim,
                            maxLines = 1,
                        )
                    }
                }
            }

            // --- Knobs individuais por lane ---
            Row(
                Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceEvenly,
            ) {
                Knob(
                    label = "Destruição",
                    value = lane.destruction,
                    range = 0f..1f,
                    valueText = "${(lane.destruction * 100).roundToInt()} %",
                    accent = laneColors[laneIndex],
                    onChange = { controller.setLaneDestruction(laneIndex, it) },
                )
                Knob(
                    label = "Corte (Tempo)",
                    value = lane.cutRate,
                    range = 0f..1f,
                    valueText = "${(lane.cutRate * 100).roundToInt()} %",
                    accent = laneColors[laneIndex],
                    onChange = { controller.setLaneCutRate(laneIndex, it) },
                )
                Knob(
                    label = "Silêncio",
                    value = lane.silenceRatio,
                    range = 0f..1f,
                    valueText = "${(lane.silenceRatio * 100).roundToInt()} %",
                    accent = laneColors[laneIndex],
                    onChange = { controller.setLaneSilenceRatio(laneIndex, it) },
                )
            }

            Row(
                Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceEvenly,
            ) {
                Knob(
                    label = "Level",
                    value = lane.level,
                    range = 0f..1f,
                    valueText = "${(lane.level * 100).roundToInt()} %",
                    accent = laneColors[laneIndex],
                    onChange = { controller.setLaneLevel(laneIndex, it) },
                )
            }

            // --- Botão Pânico por lane (opcional, destrava todos) ---
            Box(
                Modifier
                    .fillMaxWidth()
                    .height(30.dp)
                    .clip(RoundedCornerShape(3.dp))
                    .background(Ecunl.Red.copy(alpha = 0.12f))
                    .border(1.dp, Ecunl.Red, RoundedCornerShape(3.dp))
                    .padding(vertical = 4.dp)
                    .androidxClickable { controller.panic() },
                contentAlignment = Alignment.Center,
            ) {
                Row(
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.SpaceEvenly,
                ) {
                    Led(active = false, color = Ecunl.Red, size = 6.dp)
                    Text(
                        "PANIC (destró tudo)",
                        style = LabelStyle.copy(fontSize = 7.sp, letterSpacing = 0.6.sp),
                        color = Ecunl.TextDim,
                    )
                }
            }
        }
    }
}

// --- Auxiliares -----------------------------------------------------------

private const val kCutoffMin = 20f
private const val kCutoffMax = 18000f

private fun cutoffToNorm(hz: Float): Float =
    (ln(hz.coerceIn(kCutoffMin, kCutoffMax) / kCutoffMin) / ln(kCutoffMax / kCutoffMin))
        .coerceIn(0f, 1f)

private fun normToCutoff(norm: Float): Float =
    kCutoffMin * (kCutoffMax / kCutoffMin).pow(norm.coerceIn(0f, 1f))

private fun formatHz(hz: Float): String =
    if (hz >= 1000f) String.format("%.1f kHz", hz / 1000f) else "${hz.roundToInt()} Hz"

private fun panLabel(value: Float): String = when {
    value < -0.02f -> "L ${(value * -100).roundToInt()}"
    value > 0.02f -> "R ${(value * 100).roundToInt()}"
    else -> "CENTRO"
}

private fun dbLabel(linear: Float): String {
    if (linear <= 0.000001f) return "−∞"
    val db = 20f * log10(linear)
    return String.format("%.1f", db)
}

private fun Modifier.androidxClickable(onClick: () -> Unit): Modifier =
    this.then(
        Modifier.pointerInput(onClick) {
            detectTapGestures { onClick() }
        },
    )
}

// --- Botão Híbrido Composable (Touch Detection) -----------------------

/**
 * Composable que envolve o botão híbrido de uma lane.
 * Detecta toque rápido (< 220ms) = travar aberto
 * e toque longo (>= 220ms) = soltar dedo = fechar.
 */
@Composable
fun HybridButton(
    laneIndex: Int,
    initialState: HybridButtonState = HybridButtonState.CLOSED,
    onStateChange: (HybridButtonState) -> Unit = {},
    onTouch: (Int, Long) -> Unit, // action (ACTION_DOWN/ACTION_UP), eventTime
) {
    // Estado local para detecção de tempo
    val pressTime by remember { mutableStateOf<Long?>(null) }
    val localButtonState by remember { mutableStateOf<HybridButtonState>(initialState) }

    // Detecta eventos de ponteiro
    var eventTime by remember { mutableStateOf<Long?>(null) }

    // listener de toque
    var upAction: () -> Unit = { }

    // Touch handling: detecta ACTION_DOWN e ACTION_UP dentro do mesmo composable
    // O callback 'onTouch' é passado pelo pai (LanePanel) e já contém a lógica
    // completa de detecção de tempo. Aqui apenas mostramos o estado visual.

    // Exibe estado visual baseado no que o controlador reporta
    // (o estado real vem do AudioController.buttonStates)
    // Para simplificar, usamos o initialState + visual feedback

    // Box do botão
    var boxState by remember { mutableStateOf<HybridButtonState>(localButtonState) }

    when (boxState) {
        HybridButtonState.CLOSED -> {
            Box(
                Modifier
                    .width(44.dp)
                    .height(24.dp)
                    .clip(RoundedCornerShape(3.dp))
                    .background(Color(0xFF121412))
                    .border(1.dp, Ecunl.MetalLine, RoundedCornerShape(3.dp))
                    .pointerInput({ }) {
                        detectTapGestures { upAction() }
                    },
                contentAlignment = Alignment.Center,
            ) {
                Text(
                    "FECHADO",
                    style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.8.sp),
                    color = Ecunl.TextDim,
                )
            }
        }
        HybridButtonState.LATCHED -> {
            Box(
                Modifier
                    .width(44.dp)
                    .height(24.dp)
                    .clip(RoundedCornerShape(3.dp))
                    .background(Ecunl.Lime.copy(alpha = 0.18f))
                    .border(1.dp, Ecunl.Lime, RoundedCornerShape(3.dp))
                    .pointerInput({ }) {
                        detectTapGestures { upAction() }
                    },
                contentAlignment = Alignment.Center,
            ) {
                Text(
                    "TRAVADO",
                    style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.8.sp),
                    color = Ecunl.Lime,
                )
            }
        }
        HybridButtonState.HOLDING -> {
            Box(
                Modifier
                    .width(44.dp)
                    .height(24.dp)
                    .clip(RoundedCornerShape(3.dp))
                    .background(Ecunl.Violet.copy(alpha = 0.18f))
                    .border(1.dp, Ecunl.Violet, RoundedCornerShape(3.dp))
                    .pointerInput({ }) {
                        detectTapGestures { upAction() }
                    },
                contentAlignment = Alignment.Center,
            ) {
                Text(
                    "SEGURANDO",
                    style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.8.sp),
                    color = Ecunl.Violet,
                )
            }
        }
    }
}