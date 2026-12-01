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
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.systemBarsPadding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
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
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.lifecycle.Lifecycle
import androidx.lifecycle.LifecycleEventObserver
import androidx.lifecycle.compose.LocalLifecycleOwner
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import com.extremecutupnoise.lab.audio.AudioController
import com.extremecutupnoise.lab.audio.EngineUiState
import com.extremecutupnoise.lab.ui.components.Knob
import com.extremecutupnoise.lab.ui.components.LevelMeter
import com.extremecutupnoise.lab.ui.components.Led
import com.extremecutupnoise.lab.ui.components.ModeChip
import com.extremecutupnoise.lab.ui.components.ModulePanel
import com.extremecutupnoise.lab.ui.components.NavItem
import com.extremecutupnoise.lab.ui.components.TransportButton
import com.extremecutupnoise.lab.ui.components.TransportIcon
import com.extremecutupnoise.lab.ui.components.VerticalRule
import kotlinx.coroutines.delay
import kotlin.math.log10
import kotlin.math.roundToInt

@Composable
fun RackScreen(controller: AudioController) {
    val state by controller.state.collectAsStateWithLifecycle()
    val lifecycleOwner = LocalLifecycleOwner.current
    var showInfo by remember { mutableStateOf(false) }

    LaunchedEffect(Unit) {
        while (true) {
            controller.refreshMeters()
            delay(33L)
        }
    }

    DisposableEffect(lifecycleOwner) {
        val observer = LifecycleEventObserver { _, event ->
            if (event == Lifecycle.Event.ON_STOP) controller.stop()
        }
        lifecycleOwner.lifecycle.addObserver(observer)
        onDispose {
            lifecycleOwner.lifecycle.removeObserver(observer)
            controller.stop()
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
            onInfo = { showInfo = true },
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
                SourcePanel(state, controller, Modifier.width(242.dp).fillMaxHeight())
                MasterPanel(state, controller, Modifier.width(242.dp).fillMaxHeight())
                AnalyzerPanel(state, Modifier.width(206.dp).fillMaxHeight())
                SafetyPanel(state, controller, Modifier.width(214.dp).fillMaxHeight())
            }
        }

        ModeBar()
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
                "SYNTHESIS / PROCESSING / CUT-UP / FEEDBACK",
                style = LabelStyle.copy(fontSize = 7.sp, letterSpacing = 1.2.sp),
                color = Ecunl.TextFaint,
            )
        }

        TransportButton(TransportIcon.PLAY, state.running, "Iniciar áudio", onClick = onPlay)
        TransportButton(TransportIcon.STOP, !state.running, "Parar áudio", onClick = onStop)

        Box(
            Modifier
                .width(150.dp)
                .height(32.dp)
                .clip(RoundedCornerShape(3.dp))
                .background(Color(0xFF101210))
                .border(1.dp, Ecunl.MetalLine, RoundedCornerShape(3.dp)),
            contentAlignment = Alignment.Center,
        ) {
            Row(
                Modifier.fillMaxWidth().padding(horizontal = 8.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Text("INIT / TESTE", style = LabelStyle.copy(fontSize = 9.sp), color = Ecunl.TextDim)
                Spacer(Modifier.weight(1f))
                Text("▾", fontSize = 10.sp, color = Ecunl.TextFaint)
            }
        }

        Column(horizontalAlignment = Alignment.CenterHorizontally) {
            Text("BPM", style = LabelStyle.copy(fontSize = 7.sp), color = Ecunl.TextFaint)
            Text("—", style = ValueStyle.copy(fontSize = 13.sp), color = Ecunl.TextFaint)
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
        NavItem("CU", "CUT-UP", active = false, enabled = false, badge = "F3", onClick = {})
        NavItem("SP", "SAMPLER", active = false, enabled = false, badge = "F4", onClick = {})
        NavItem("SQ", "SEQ", active = false, enabled = false, badge = "F4", onClick = {})
        NavItem("MD", "MOD", active = false, enabled = false, badge = "F4", onClick = {})
        NavItem("FB", "FDBK", active = false, enabled = false, badge = "F4", onClick = {})
        NavItem("MX", "MIXER", active = false, enabled = false, badge = "F4", onClick = {})
        NavItem("PJ", "PROJ", active = false, enabled = false, badge = "F3", onClick = {})
    }
}

@Composable
private fun SourcePanel(
    state: EngineUiState,
    controller: AudioController,
    modifier: Modifier = Modifier,
) {
    ModulePanel(
        title = "SOURCE",
        model = "FASE 1 · TEST SIGNAL",
        accent = Ecunl.Lime,
        active = state.running,
        modifier = modifier,
    ) {
        Text(
            "Sinal de verificação do motor. Não é um módulo artístico: prova que o caminho DSP está vivo.",
            style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.4.sp),
            color = Ecunl.TextFaint,
            lineHeight = 11.sp,
        )
        Spacer(Modifier.height(10.dp))
        Row(
            Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceEvenly,
        ) {
            Knob(
                label = "Sub Hz",
                value = state.sineHz,
                range = 30f..150f,
                valueText = "${state.sineHz.roundToInt()} Hz",
                enabled = true,
                accent = Ecunl.Amber,
                onChange = controller::setSineHz,
            )
            Knob(
                label = "Sine",
                value = state.sineLevel,
                range = 0f..1f,
                valueText = "${(state.sineLevel * 100).roundToInt()} %",
                enabled = true,
                onChange = controller::setSineLevel,
            )
            Knob(
                label = "Noise",
                value = state.noiseLevel,
                range = 0f..1f,
                valueText = "${(state.noiseLevel * 100).roundToInt()} %",
                enabled = true,
                accent = Ecunl.Cyan,
                onChange = controller::setNoiseLevel,
            )
        }
        Spacer(Modifier.height(10.dp))
        Text(
            "Arraste os knobs na vertical. Os valores são aplicados sem interromper o áudio.",
            style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.4.sp),
            color = Ecunl.TextFaint,
            lineHeight = 11.sp,
        )
    }
}

@Composable
private fun MasterPanel(
    state: EngineUiState,
    controller: AudioController,
    modifier: Modifier = Modifier,
) {
    ModulePanel(
        title = "MASTER",
        model = "LIMITER / CEILING",
        accent = Ecunl.Lime,
        active = state.running && !state.muted,
        modifier = modifier,
    ) {
        Row(
            Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceEvenly,
        ) {
            Knob(
                label = "Gain",
                value = state.masterDb,
                range = -60f..0f,
                valueText = "${state.masterDb.roundToInt()} dB",
                accent = Ecunl.Lime,
                onChange = controller::setMasterDb,
            )
            Knob(
                label = "Ceiling",
                value = state.ceilingDb,
                range = -12f..0f,
                valueText = String.format("%.1f dB", state.ceilingDb),
                accent = Ecunl.Amber,
                onChange = controller::setCeilingDb,
            )
        }

        Spacer(Modifier.height(10.dp))
        Row(
            Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            Text("MUTE", style = LabelStyle.copy(fontSize = 8.sp), color = Ecunl.TextDim)
            Spacer(Modifier.weight(1f))
            Box(
                Modifier
                    .size(width = 52.dp, height = 24.dp)
                    .clip(RoundedCornerShape(3.dp))
                    .background(if (state.muted) Ecunl.Red.copy(alpha = 0.22f) else Color(0xFF151815))
                    .border(
                        1.dp,
                        if (state.muted) Ecunl.Red else Ecunl.MetalLine,
                        RoundedCornerShape(3.dp),
                    )
                    .androidxClickable { controller.setMuted(!state.muted) },
                contentAlignment = Alignment.Center,
            ) {
                Text(
                    if (state.muted) "ON" else "OFF",
                    style = ValueStyle.copy(fontSize = 10.sp),
                    color = if (state.muted) Ecunl.Red else Ecunl.TextDim,
                )
            }
        }

        Spacer(Modifier.height(12.dp))
        Column(Modifier.fillMaxWidth(), verticalArrangement = Arrangement.spacedBy(4.dp)) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text("L", style = LabelStyle.copy(fontSize = 8.sp), color = Ecunl.TextFaint, modifier = Modifier.width(12.dp))
                LevelMeter(state.rmsL, state.peakL, Modifier.weight(1f).height(8.dp))
                Spacer(Modifier.width(6.dp))
                Text(dbLabel(state.rmsL), style = ValueStyle.copy(fontSize = 9.sp), color = Ecunl.TextDim)
            }
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text("R", style = LabelStyle.copy(fontSize = 8.sp), color = Ecunl.TextFaint, modifier = Modifier.width(12.dp))
                LevelMeter(state.rmsR, state.peakR, Modifier.weight(1f).height(8.dp))
                Spacer(Modifier.width(6.dp))
                Text(dbLabel(state.rmsR), style = ValueStyle.copy(fontSize = 9.sp), color = Ecunl.TextDim)
            }
        }
    }
}

@Composable
private fun AnalyzerPanel(
    state: EngineUiState,
    modifier: Modifier = Modifier,
) {
    ModulePanel(
        title = "ANALYZER",
        model = "RMS / PEAK",
        accent = Ecunl.Cyan,
        active = state.running,
        modifier = modifier,
    ) {
        Readout("RMS L", dbLabel(state.rmsL))
        Readout("RMS R", dbLabel(state.rmsR))
        Readout("PEAK L", dbLabel(state.peakL))
        Readout("PEAK R", dbLabel(state.peakR))
        Spacer(Modifier.height(8.dp))
        Text(
            "Espectro, waveform e vetorscópio entram na Fase 2, quando houver sinal musical para analisar.",
            style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.4.sp),
            color = Ecunl.TextFaint,
            lineHeight = 11.sp,
        )
    }
}

@Composable
private fun SafetyPanel(
    state: EngineUiState,
    controller: AudioController,
    modifier: Modifier = Modifier,
) {
    ModulePanel(
        title = "SAFETY",
        model = "PANIC / OUTPUT",
        accent = Ecunl.Red,
        active = state.running,
        modifier = modifier,
    ) {
        Box(
            Modifier
                .fillMaxWidth()
                .height(46.dp)
                .clip(RoundedCornerShape(3.dp))
                .background(Ecunl.Red.copy(alpha = 0.16f))
                .border(1.dp, Ecunl.Red, RoundedCornerShape(3.dp))
                .androidxClickable { controller.panic() },
            contentAlignment = Alignment.Center,
        ) {
            Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                Led(active = true, color = Ecunl.Red, size = 8.dp)
                Text("PANIC / MUTE", style = LabelStyle.copy(fontSize = 10.sp), color = Ecunl.Red)
            }
        }
        Spacer(Modifier.height(10.dp))
        Text(
            "O áudio inicia a −12 dB, com fade de 150 ms e teto configurável. O limiter é brickwall: a saída não passa do ceiling.",
            style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.4.sp),
            color = Ecunl.TextFaint,
            lineHeight = 11.sp,
        )
        Spacer(Modifier.height(8.dp))
        Text(
            "Use auscultadores em volume baixo. Feedback não existe nesta fase.",
            style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.4.sp),
            color = Ecunl.TextFaint,
            lineHeight = 11.sp,
        )
        if (state.error != null) {
            Spacer(Modifier.height(8.dp))
            Text(
                state.error,
                style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.2.sp),
                color = Ecunl.Red,
                lineHeight = 11.sp,
            )
        }
    }
}

@Composable
private fun Readout(label: String, value: String) {
    Row(
        Modifier.fillMaxWidth().padding(vertical = 3.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Text(label, style = LabelStyle.copy(fontSize = 8.sp), color = Ecunl.TextDim)
        Spacer(Modifier.weight(1f))
        Text(value, style = ValueStyle.copy(fontSize = 11.sp), color = Ecunl.TextPrimary)
    }
}

@Composable
private fun ModeBar() {
    Row(
        Modifier
            .fillMaxWidth()
            .height(40.dp)
            .background(Color(0xFF0D0F0D))
            .padding(horizontal = 10.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(6.dp),
    ) {
        Text("MODE", style = LabelStyle.copy(fontSize = 8.sp), color = Ecunl.TextFaint)
        ModeChip("01", "END CUT", tag = "F5")
        ModeChip("02", "COLLISION MATRIX", tag = "F5")
        ModeChip("03", "AMBIENT DECAY", tag = "F5")
        ModeChip("04", "SYSTEM FAILURE", tag = "F5")
        ModeChip("05", "HARSH NOISE WALL", tag = "F5")
        ModeChip("06", "EXTREME BASS", tag = "F5")
    }
}

@Composable
private fun StatusStrip(state: EngineUiState) {
    val backend = when (state.backend) {
        1 -> "AAUDIO"
        2 -> "OPENSL"
        else -> "—"
    }
    Row(
        Modifier
            .fillMaxWidth()
            .height(26.dp)
            .background(Color(0xFF070807))
            .padding(horizontal = 12.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(16.dp),
    ) {
        StatusItem("SR", if (state.sampleRate > 0) "${state.sampleRate} Hz" else "—")
        StatusItem("BURST", if (state.burst > 0) "${state.burst} fr" else "—")
        StatusItem("LAT", if (state.latencyMs > 0f) String.format("%.1f ms", state.latencyMs) else "—")
        StatusItem("API", backend)
        StatusItem("XRUN", state.underruns.toString())
        Spacer(Modifier.weight(1f))
        Text(
            "FASE 1 · ENGINE + UI SHELL · 0.1.0",
            style = LabelStyle.copy(fontSize = 7.sp, letterSpacing = 1.0.sp),
            color = Ecunl.TextFaint,
        )
        Led(active = state.running, size = 6.dp)
    }
}

@Composable
private fun StatusItem(label: String, value: String) {
    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(5.dp)) {
        Text(label, style = LabelStyle.copy(fontSize = 7.sp), color = Ecunl.TextFaint)
        Text(value, style = ValueStyle.copy(fontSize = 9.sp), color = Ecunl.TextDim)
    }
}

@Composable
private fun InfoDialog(state: EngineUiState, onDismiss: () -> Unit) {
    AlertDialog(
        onDismissRequest = onDismiss,
        title = {
            Text(
                "MOTOR DE ÁUDIO",
                style = LabelStyle.copy(fontSize = 13.sp, letterSpacing = 1.6.sp),
                color = Ecunl.Lime,
            )
        },
        text = {
            Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                Text("Sample rate: ${state.sampleRate} Hz", color = Ecunl.TextPrimary, fontFamily = FontFamily.Monospace, fontSize = 12.sp)
                Text("Frames por callback: ${state.burst}", color = Ecunl.TextPrimary, fontFamily = FontFamily.Monospace, fontSize = 12.sp)
                Text("Latência estimada: ${String.format("%.1f", state.latencyMs)} ms", color = Ecunl.TextPrimary, fontFamily = FontFamily.Monospace, fontSize = 12.sp)
                Text("Backend: ${if (state.backend == 1) "AAudio" else if (state.backend == 2) "OpenSL ES" else "não aberto"}", color = Ecunl.TextPrimary, fontFamily = FontFamily.Monospace, fontSize = 12.sp)
                Text("Underruns: ${state.underruns}", color = Ecunl.TextPrimary, fontFamily = FontFamily.Monospace, fontSize = 12.sp)
                if (state.openLog.isNotEmpty()) {
                    Text("Abertura: ${state.openLog}", color = Ecunl.TextDim, fontFamily = FontFamily.Monospace, fontSize = 10.sp, lineHeight = 13.sp)
                }
                Spacer(Modifier.height(4.dp))
                Text(
                    "Fase 1 entrega apenas o motor, o limiter, o medidor e o shell de interface. Cut-up, sampler, granular, sequenciador e feedback pertencem às fases seguintes e não estão simulados.",
                    color = Ecunl.TextDim,
                    fontSize = 12.sp,
                    lineHeight = 16.sp,
                )
            }
        },
        confirmButton = {
            TextButton(onClick = onDismiss) {
                Text("FECHAR", style = LabelStyle.copy(fontSize = 10.sp), color = Ecunl.Lime)
            }
        },
        containerColor = Color(0xFF151815),
    )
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
