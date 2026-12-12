package com.extremecutupnoise.lab.ui

import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Slider
import androidx.compose.material3.SliderDefaults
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
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import com.extremecutupnoise.lab.audio.AudioController
import com.extremecutupnoise.lab.audio.EngineUiState
import com.extremecutupnoise.lab.audio.HardPanningScenes
import com.extremecutupnoise.lab.audio.NativeEngine
import com.extremecutupnoise.lab.ui.components.Led
import com.extremecutupnoise.lab.ui.components.LevelMeter
import kotlin.math.ln
import kotlin.math.pow
import kotlin.math.roundToInt
import kotlinx.coroutines.delay

/**
 * Fase 6: deck tátil 2x2 always-visible + inspector de canal no terço inferior.
 * O áudio arranca com as 4 lanes ativas; só o Killswitch manual as silencia.
 */
@Composable
fun RackScreen(controller: AudioController) {
    val state by controller.state.collectAsStateWithLifecycle()
    var selectedLane by remember { mutableStateOf(0) }
    var loadTarget by remember { mutableStateOf(0) }
    var showInfo by remember { mutableStateOf(false) }

    val picker = rememberLauncherForActivityResult(
        ActivityResultContracts.OpenDocument(),
    ) { uri ->
        if (uri != null) {
            controller.loadSample(loadTarget, uri)
        }
    }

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
            controller = controller,
            onInfo = {
                controller.refreshEngineInfo()
                showInfo = true
            },
        )

        ScenesBar(controller)

        DeckGrid(
            state = state,
            controller = controller,
            selectedLane = selectedLane,
            onSelect = { selectedLane = it },
            onLoad = { lane ->
                loadTarget = lane
                picker.launch(arrayOf("audio/*"))
            },
            modifier = Modifier
                .fillMaxWidth()
                .weight(1f),
        )

        Inspector(
            state = state,
            controller = controller,
            selectedLane = selectedLane,
            onSelect = { selectedLane = it },
            modifier = Modifier
                .fillMaxWidth()
                .height(300.dp),
        )

        StatusStrip(state)
    }

    if (showInfo) {
        InfoDialog(state) { showInfo = false }
    }
}

// --- Barra superior fixa ----------------------------------------------------

@Composable
private fun TopBar(
    state: EngineUiState,
    controller: AudioController,
    onInfo: () -> Unit,
) {
    Row(
        Modifier
            .fillMaxWidth()
            .height(56.dp)
            .background(Brush.verticalGradient(listOf(Color(0xFF1C1F1B), Color(0xFF0E100E))))
            .border(1.dp, Ecunl.MetalLine.copy(alpha = 0.5f))
            .horizontalScroll(rememberScrollState())
            .padding(horizontal = 8.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(6.dp),
    ) {
        Column(Modifier.width(108.dp)) {
            Text(
                "ECUNL",
                style = LabelStyle.copy(fontSize = 12.sp, letterSpacing = 1.4.sp),
                color = Ecunl.TextPrimary,
            )
            Text(
                "PHASE 6 · 4-LANE",
                style = LabelStyle.copy(fontSize = 7.sp, letterSpacing = 0.8.sp),
                color = Ecunl.TextFaint,
            )
        }

        MiniButton("PLAY", active = state.running, onClick = controller::start)
        MiniButton("STOP", active = !state.running, onClick = controller::stop)
        MiniButton(
            label = if (state.recording) "STOP REC" else "REC",
            active = state.recording,
            accent = Ecunl.Red,
            onClick = controller::toggleRecording,
        )
        MiniButton(
            label = if (state.granularMix > 0f) "GRAN ON" else "GRAN OFF",
            active = state.granularMix > 0f,
            onClick = { controller.setGrainMix(if (state.granularMix > 0f) 0f else 0.5f) },
        )
        MiniButton(
            label = "PANIC",
            accent = Ecunl.Red,
            onClick = controller::panic,
        )
        MiniButton(
            label = if (state.muted) "MUTED" else "MUTE",
            active = state.muted,
            accent = Ecunl.Red,
            onClick = { controller.setMuted(!state.muted) },
        )

        Column(
            Modifier.width(120.dp),
            verticalArrangement = Arrangement.Center,
        ) {
            Row(
                Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceBetween,
            ) {
                Text(
                    "MASTER",
                    style = LabelStyle.copy(fontSize = 7.sp, letterSpacing = 0.8.sp),
                    color = Ecunl.TextFaint,
                )
                Text(
                    String.format("%.1f dB", state.masterDb),
                    style = ValueStyle.copy(fontSize = 9.sp),
                    color = Ecunl.Amber,
                )
            }
            Slider(
                value = state.masterDb,
                onValueChange = controller::setMasterDb,
                valueRange = -40f..0f,
                colors = SliderDefaults.colors(
                    thumbColor = Ecunl.Amber,
                    activeTrackColor = Ecunl.Amber,
                    inactiveTrackColor = Ecunl.MetalLine,
                ),
                modifier = Modifier.fillMaxWidth().height(28.dp),
            )
        }

        Spacer(Modifier.width(6.dp))
        Column(verticalArrangement = Arrangement.spacedBy(2.dp)) {
            LevelMeter(state.rmsL, state.peakL, Modifier.width(84.dp).height(5.dp))
            LevelMeter(state.rmsR, state.peakR, Modifier.width(84.dp).height(5.dp))
        }

        MiniButton("?", onClick = onInfo)
    }
}

/** Faixa compacta de cenas de assinatura (hard panning). */
@Composable
private fun ScenesBar(controller: AudioController) {
    Row(
        Modifier
            .fillMaxWidth()
            .height(42.dp)
            .background(Color(0xFF151715))
            .horizontalScroll(rememberScrollState())
            .padding(horizontal = 6.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(4.dp),
    ) {
        Text(
            "SCENES",
            style = LabelStyle.copy(fontSize = 7.sp, letterSpacing = 1.0.sp),
            color = Ecunl.TextFaint,
        )
        HardPanningScenes.all.forEach { scene ->
            MiniButton(
                label = scene.name.uppercase(),
                active = false,
                accent = Ecunl.Amber,
                modifier = Modifier.width(92.dp),
                onClick = {
                    controller.applyPreset(scene)
                    controller.refreshMeters()
                },
            )
        }
    }
}

// --- Deck tátil 2x2 ---------------------------------------------------------

@Composable
private fun DeckGrid(
    state: EngineUiState,
    controller: AudioController,
    selectedLane: Int,
    onSelect: (Int) -> Unit,
    onLoad: (Int) -> Unit,
    modifier: Modifier = Modifier,
) {
    Column(
        modifier.padding(6.dp),
        verticalArrangement = Arrangement.spacedBy(6.dp),
    ) {
        Row(
            Modifier.fillMaxWidth().weight(1f),
            horizontalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            ChannelCard(0, state, controller, selectedLane, onSelect, onLoad,
                Modifier.weight(1f).fillMaxHeight())
            ChannelCard(1, state, controller, selectedLane, onSelect, onLoad,
                Modifier.weight(1f).fillMaxHeight())
        }
        Row(
            Modifier.fillMaxWidth().weight(1f),
            horizontalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            ChannelCard(2, state, controller, selectedLane, onSelect, onLoad,
                Modifier.weight(1f).fillMaxHeight())
            ChannelCard(3, state, controller, selectedLane, onSelect, onLoad,
                Modifier.weight(1f).fillMaxHeight())
        }
    }
}

private val LaneNames = listOf(
    "NO-INPUT", "PIEZO/METAL", "SUB-MASS", "GLITCH/BEND",
)

private val LaneAccents = listOf(Ecunl.Cyan, Ecunl.Amber, Ecunl.Violet, Ecunl.Lime)

@Composable
private fun ChannelCard(
    laneIndex: Int,
    state: EngineUiState,
    controller: AudioController,
    selectedLane: Int,
    onSelect: (Int) -> Unit,
    onLoad: (Int) -> Unit,
    modifier: Modifier = Modifier,
) {
    val lane = state.lanes[laneIndex]
    val accent = LaneAccents[laneIndex]
    val selected = selectedLane == laneIndex

    Column(
        modifier
            .clip(RoundedCornerShape(6.dp))
            .background(Brush.verticalGradient(listOf(Ecunl.PanelTop, Ecunl.PanelBottom)))
            .border(1.dp, if (selected) accent else Ecunl.MetalLine, RoundedCornerShape(6.dp))
            .padding(7.dp),
        verticalArrangement = Arrangement.spacedBy(5.dp),
    ) {
        // Cabeçalho: canal + nome do ficheiro + LOAD/X
        Row(
            Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Column(Modifier.weight(1f)) {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Led(active = state.running && lane.active, color = accent, size = 6.dp)
                    Spacer(Modifier.width(4.dp))
                    Text(
                        "CH ${laneIndex + 1}",
                        style = LabelStyle.copy(fontSize = 9.sp, letterSpacing = 0.8.sp),
                        color = Ecunl.TextPrimary,
                    )
                }
                Text(
                    lane.sampleName,
                    style = LabelStyle.copy(fontSize = 7.sp),
                    color = Ecunl.TextFaint,
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis,
                )
            }
            MiniButton(
                "LOAD",
                modifier = Modifier.width(46.dp).height(24.dp),
                onClick = { onLoad(laneIndex) },
            )
            Spacer(Modifier.width(3.dp))
            MiniButton(
                "X",
                accent = Ecunl.Red,
                modifier = Modifier.width(26.dp).height(24.dp),
                onClick = { controller.clearSample(laneIndex) },
            )
        }

        Text(
            LaneNames[laneIndex],
            style = LabelStyle.copy(fontSize = 7.sp, letterSpacing = 0.6.sp),
            color = accent.copy(alpha = 0.85f),
            maxLines = 1,
        )

        // Killswitch grande (>= 56 dp)
        KillButton(
            killed = lane.killswitch,
            accent = accent,
            modifier = Modifier.fillMaxWidth(),
            onKill = { controller.setLaneKillswitch(laneIndex, it) },
        )

        // Rodapé: SEQ / PAN / EDIT
        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(4.dp)) {
            MiniButton(
                label = if (lane.clockRunning) "SEQ ON" else "SEQ OFF",
                active = lane.clockRunning,
                accent = accent,
                modifier = Modifier.weight(1f).height(30.dp),
                onClick = {
                    controller.setLaneClockRunning(laneIndex, !lane.clockRunning)
                },
            )
            MiniButton(
                label = when (lane.panRoute) {
                    0 -> "PAN L"
                    1 -> "PAN R"
                    else -> "PAN ALT"
                },
                active = lane.panRoute != 0,
                accent = accent,
                modifier = Modifier.weight(1f).height(30.dp),
                onClick = {
                    controller.setLanePanRoute(laneIndex, (lane.panRoute + 1) % 3)
                },
            )
            MiniButton(
                label = "EDIT",
                active = selected,
                accent = accent,
                modifier = Modifier.weight(1f).height(30.dp),
                onClick = { onSelect(laneIndex) },
            )
        }
    }
}

@Composable
private fun KillButton(
    killed: Boolean,
    accent: Color,
    modifier: Modifier = Modifier,
    onKill: (Boolean) -> Unit,
) {
    Box(
        modifier
            .height(56.dp)
            .clip(RoundedCornerShape(6.dp))
            .background(if (killed) Ecunl.Red.copy(alpha = 0.30f) else Color(0xFF111311))
            .border(1.dp, if (killed) Ecunl.Red else accent.copy(alpha = 0.55f),
                RoundedCornerShape(6.dp))
            .pointerInput(Unit) {
                detectTapGestures(
                    onPress = {
                        onKill(true)
                        tryAwaitRelease()
                        onKill(false)
                    },
                )
            },
        contentAlignment = Alignment.Center,
    ) {
        Column(horizontalAlignment = Alignment.CenterHorizontally) {
            Text(
                if (killed) "KILLED" else "KILLSWITCH",
                style = LabelStyle.copy(fontSize = 10.sp, letterSpacing = 1.2.sp),
                color = if (killed) Ecunl.Red else Ecunl.TextPrimary,
            )
            Text(
                if (killed) "MUTED" else "HOLD TO CUT",
                style = LabelStyle.copy(fontSize = 7.sp, letterSpacing = 0.6.sp),
                color = if (killed) Ecunl.Red.copy(alpha = 0.8f) else Ecunl.TextFaint,
            )
        }
    }
}

// --- Inspector de canal -----------------------------------------------------

@Composable
private fun Inspector(
    state: EngineUiState,
    controller: AudioController,
    selectedLane: Int,
    onSelect: (Int) -> Unit,
    modifier: Modifier = Modifier,
) {
    val lane = state.lanes[selectedLane.coerceIn(0, 3)]
    val accent = LaneAccents[selectedLane.coerceIn(0, 3)]

    Column(
        modifier
            .background(Color(0xFF0F110F))
            .border(1.dp, Ecunl.MetalLine.copy(alpha = 0.6f))
            .padding(8.dp),
        verticalArrangement = Arrangement.spacedBy(6.dp),
    ) {
        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(4.dp)) {
            for (index in 0..3) {
                MiniButton(
                    label = "CH ${index + 1}",
                    active = selectedLane == index,
                    accent = LaneAccents[index],
                    modifier = Modifier.weight(1f).height(30.dp),
                    onClick = { onSelect(index) },
                )
            }
        }

        Row(
            Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(4.dp),
        ) {
            Text(
                "SOURCE",
                style = LabelStyle.copy(fontSize = 7.sp, letterSpacing = 0.8.sp),
                color = Ecunl.TextFaint,
            )
            MiniButton(
                "SYNTH",
                active = lane.sourceMode == NativeEngine.SOURCE_SYNTH,
                accent = accent,
                modifier = Modifier.weight(1f).height(28.dp),
                onClick = { controller.setLaneSourceMode(selectedLane, NativeEngine.SOURCE_SYNTH) },
            )
            MiniButton(
                "SAMPLE",
                active = lane.sourceMode == NativeEngine.SOURCE_SAMPLE,
                accent = accent,
                enabled = lane.sampleLoaded,
                modifier = Modifier.weight(1f).height(28.dp),
                onClick = { controller.setLaneSourceMode(selectedLane, NativeEngine.SOURCE_SAMPLE) },
            )
            MiniButton(
                "MIX",
                active = lane.sourceMode == NativeEngine.SOURCE_MIX,
                accent = accent,
                enabled = lane.sampleLoaded,
                modifier = Modifier.weight(1f).height(28.dp),
                onClick = { controller.setLaneSourceMode(selectedLane, NativeEngine.SOURCE_MIX) },
            )
        }

        Column(
            Modifier
                .fillMaxWidth()
                .weight(1f)
                .verticalScroll(rememberScrollState()),
            verticalArrangement = Arrangement.spacedBy(2.dp),
        ) {
            // --- Amostra externa ------------------------------------------
            Row(
                Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(6.dp),
            ) {
                LabeledSlider(
                    label = "SPEED / REV",
                    valueText = String.format("%.2fx", lane.sampleSpeed),
                    value = lane.sampleSpeed,
                    range = -2f..2f,
                    accent = accent,
                    enabled = lane.sampleLoaded,
                    modifier = Modifier.weight(1f),
                    onChange = { controller.setLaneSampleSpeed(selectedLane, it) },
                )
                MiniButton(
                    "REV",
                    active = lane.sampleSpeed < 0f,
                    accent = accent,
                    enabled = lane.sampleLoaded,
                    modifier = Modifier.width(48.dp).height(30.dp),
                    onClick = {
                        controller.setLaneSampleSpeed(
                            selectedLane,
                            if (lane.sampleSpeed < 0f) -lane.sampleSpeed else -lane.sampleSpeed,
                        )
                    },
                )
            }

            LabeledSlider(
                label = "START",
                valueText = "${(lane.loopStart * 100).roundToInt()} %",
                value = lane.loopStart,
                range = 0f..0.99f,
                accent = accent,
                enabled = lane.sampleLoaded,
                onChange = { controller.setLaneLoopStart(selectedLane, it) },
            )
            LabeledSlider(
                label = "LOOP SIZE",
                valueText = "${(lane.loopLength * 100).roundToInt()} %",
                value = lane.loopLength,
                range = 0.005f..1f,
                accent = accent,
                enabled = lane.sampleLoaded,
                onChange = { controller.setLaneLoopLength(selectedLane, it) },
            )
            MiniButton(
                label = if (lane.retrigger) "SEQ TRIG: ON" else "SEQ TRIG: OFF",
                active = lane.retrigger,
                accent = accent,
                enabled = lane.sampleLoaded,
                modifier = Modifier.fillMaxWidth().height(28.dp),
                onClick = { controller.setLaneRetrigger(selectedLane, !lane.retrigger) },
            )

            Spacer(Modifier.height(4.dp))

            // --- DSP da lane ----------------------------------------------
            LabeledSlider(
                label = "CUTOFF",
                valueText = formatHz(lane.cutoffHz),
                value = cutoffToNorm(lane.cutoffHz),
                range = 0f..1f,
                accent = accent,
                onChange = { controller.setLaneCutoff(selectedLane, normToCutoff(it)) },
            )
            LabeledSlider(
                label = "RESONANCE",
                valueText = String.format("%.2f", lane.resonance),
                value = lane.resonance,
                range = 0.5f..24f,
                accent = accent,
                onChange = { controller.setLaneResonance(selectedLane, it) },
            )
            LabeledSlider(
                label = "DRIVE / DESTRUCTION",
                valueText = "${(lane.destruction * 100).roundToInt()} %",
                value = lane.destruction,
                range = 0f..1f,
                accent = accent,
                onChange = { controller.setLaneDestruction(selectedLane, it) },
            )
            LabeledSlider(
                label = "LEVEL",
                valueText = "${(lane.level * 100).roundToInt()} %",
                value = lane.level,
                range = 0f..1f,
                accent = accent,
                onChange = { controller.setLaneLevel(selectedLane, it) },
            )
            LabeledSlider(
                label = "EUCLIDEAN STEPS",
                valueText = "${lane.euclideanSteps}",
                value = lane.euclideanSteps.toFloat(),
                range = 1f..32f,
                accent = accent,
                onChange = {
                    controller.setLaneEuclidean(
                        selectedLane,
                        it.roundToInt(),
                        lane.euclideanEvents,
                    )
                },
            )
            LabeledSlider(
                label = "EUCLIDEAN EVENTS",
                valueText = "${lane.euclideanEvents}",
                value = lane.euclideanEvents.toFloat(),
                range = 0f..lane.euclideanSteps.toFloat(),
                accent = accent,
                onChange = {
                    controller.setLaneEuclidean(
                        selectedLane,
                        lane.euclideanSteps,
                        it.roundToInt(),
                    )
                },
            )
        }
    }
}

@Composable
private fun LabeledSlider(
    label: String,
    valueText: String,
    value: Float,
    range: ClosedFloatingPointRange<Float>,
    accent: Color,
    modifier: Modifier = Modifier,
    enabled: Boolean = true,
    onChange: (Float) -> Unit,
) {
    Column(modifier.fillMaxWidth()) {
        Row(
            Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
        ) {
            Text(
                label,
                style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.7.sp),
                color = if (enabled) Ecunl.TextDim else Ecunl.TextFaint,
            )
            Text(
                valueText,
                style = ValueStyle.copy(fontSize = 11.sp),
                color = if (enabled) accent else Ecunl.TextFaint,
            )
        }
        Slider(
            value = value.coerceIn(range.start, range.endInclusive),
            onValueChange = onChange,
            valueRange = range,
            enabled = enabled,
            colors = SliderDefaults.colors(
                thumbColor = accent,
                activeTrackColor = accent,
                inactiveTrackColor = Ecunl.MetalLine,
            ),
            modifier = Modifier.fillMaxWidth().height(30.dp),
        )
    }
}

// --- Barras inferiores ------------------------------------------------------

@Composable
private fun StatusStrip(state: EngineUiState) {
    Row(
        Modifier
            .fillMaxWidth()
            .height(24.dp)
            .background(Color(0xFF0E100E))
            .padding(horizontal = 10.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(14.dp),
    ) {
        Text(
            if (state.running) "MOTOR ON" else "MOTOR OFF",
            style = LabelStyle.copy(fontSize = 7.sp),
            color = if (state.running) Ecunl.Lime else Ecunl.TextDim,
        )
        Text(
            if (state.muted) "MUTE ON" else "MUTE OFF",
            style = LabelStyle.copy(fontSize = 7.sp),
            color = if (state.muted) Ecunl.Red else Ecunl.TextDim,
        )
        Text(
            "HardPan ${state.hardPanModeName}",
            style = LabelStyle.copy(fontSize = 7.sp),
            color = Ecunl.TextDim,
        )
        Spacer(Modifier.weight(1f))
        Text(
            "XRUN ${state.underruns}",
            style = LabelStyle.copy(fontSize = 7.sp),
            color = if (state.underruns == 0) Ecunl.TextFaint else Ecunl.Red,
        )
    }
}

@Composable
private fun InfoDialog(state: EngineUiState, onDismiss: () -> Unit) {
    AlertDialog(
        onDismissRequest = onDismiss,
        containerColor = Color(0xFF151715),
        title = {
            Text(
                "EXTREME CUT-UP NOISE LAB",
                style = LabelStyle.copy(fontSize = 11.sp),
                color = Ecunl.TextPrimary,
            )
        },
        text = {
            Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                Text(
                    "Fase 6 · 4 lanes híbridas (synth + MP3/WAV) · killswitch por lane · " +
                        "hard pan · granular 8 vozes.",
                    style = LabelStyle.copy(fontSize = 9.sp),
                    color = Ecunl.TextDim,
                )
                Text(
                    "Status: ${if (state.running) "Ativo" else "Parado"} · " +
                        "Underruns: ${state.underruns}",
                    style = LabelStyle.copy(fontSize = 8.sp),
                    color = Ecunl.Cyan,
                )
            }
        },
        confirmButton = {
            TextButton(onClick = onDismiss) {
                Text("FECHAR", color = Ecunl.Amber)
            }
        },
    )
}

// --- Componentes e auxiliares ----------------------------------------------

@Composable
private fun MiniButton(
    label: String,
    modifier: Modifier = Modifier,
    active: Boolean = false,
    accent: Color = Ecunl.Lime,
    enabled: Boolean = true,
    onClick: () -> Unit,
) {
    val border = when {
        !enabled -> Color(0xFF232622)
        active -> accent
        else -> Ecunl.MetalLine
    }
    val textColor = when {
        !enabled -> Ecunl.TextFaint
        active -> accent
        else -> Ecunl.TextDim
    }
    Box(
        modifier
            .height(30.dp)
            .clip(RoundedCornerShape(4.dp))
            .background(if (active) accent.copy(alpha = 0.18f) else Color(0xFF141614))
            .border(1.dp, border, RoundedCornerShape(4.dp))
            .pointerInput(enabled) {
                if (enabled) {
                    detectTapGestures { onClick() }
                }
            }
            .padding(horizontal = 6.dp),
        contentAlignment = Alignment.Center,
    ) {
        Text(
            label,
            style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.5.sp),
            color = textColor,
            maxLines = 1,
            overflow = TextOverflow.Ellipsis,
            textAlign = TextAlign.Center,
        )
    }
}

private const val kCutoffMin = 20f
private const val kCutoffMax = 18000f

private fun cutoffToNorm(hz: Float): Float =
    (ln(hz.coerceIn(kCutoffMin, kCutoffMax) / kCutoffMin) / ln(kCutoffMax / kCutoffMin))
        .coerceIn(0f, 1f)

private fun normToCutoff(norm: Float): Float =
    kCutoffMin * (kCutoffMax / kCutoffMin).pow(norm.coerceIn(0f, 1f))

private fun formatHz(hz: Float): String =
    if (hz >= 1000f) String.format("%.1f kHz", hz / 1000f) else "${hz.roundToInt()} Hz"
