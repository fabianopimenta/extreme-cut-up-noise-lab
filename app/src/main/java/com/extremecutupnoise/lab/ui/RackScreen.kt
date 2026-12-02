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
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import com.extremecutupnoise.lab.audio.AudioController
import com.extremecutupnoise.lab.audio.EngineUiState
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
import kotlinx.coroutines.delay
import kotlin.math.ln
import kotlin.math.log10
import kotlin.math.pow
import kotlin.math.roundToInt

@Composable
fun RackScreen(controller: AudioController) {
    val state by controller.state.collectAsStateWithLifecycle()
    var showInfo by remember { mutableStateOf(false) }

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
                NoisePanel(state, controller, Modifier.width(236.dp).fillMaxHeight())
                BassPanel(state, controller, Modifier.width(236.dp).fillMaxHeight())
                DistortionPanel(state, controller, Modifier.width(236.dp).fillMaxHeight())
                FilterPanel(state, controller, Modifier.width(236.dp).fillMaxHeight())
                AnalyzerPanel(state, Modifier.width(250.dp).fillMaxHeight())
                MasterPanel(state, controller, Modifier.width(226.dp).fillMaxHeight())
                RecorderPanel(state, controller, Modifier.width(250.dp).fillMaxHeight())
                CutUpPanel(state, controller, Modifier.width(250.dp).fillMaxHeight())
            }
        }

        PresetBar(controller, state)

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
        NavItem("PJ", "PROJ", active = false, enabled = false, badge = "F3", onClick = {})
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

@Composable
private fun NoisePanel(
    state: EngineUiState,
    controller: AudioController,
    modifier: Modifier = Modifier,
) {
    ModulePanel(
        title = "NOISE PLETHORA",
        model = "WHITE / PINK / BROWN",
        accent = Ecunl.Cyan,
        active = state.running && state.noiseLevel > 0.001f,
        modifier = modifier,
    ) {
        PanelBody {
            ChoiceRow(
                options = listOf("WHITE", "PINK", "BROWN"),
                selected = state.noiseColor,
                accent = Ecunl.Cyan,
                onSelect = controller::setNoiseColor,
            )
            Row(
                Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceEvenly,
            ) {
                Knob(
                    label = "Level",
                    value = state.noiseLevel,
                    range = 0f..1f,
                    valueText = "${(state.noiseLevel * 100).roundToInt()} %",
                    accent = Ecunl.Cyan,
                    onChange = controller::setNoiseLevel,
                )
                Knob(
                    label = "Density",
                    value = state.noiseDensity,
                    range = 0f..1f,
                    valueText = "${(state.noiseDensity * 100).roundToInt()} %",
                    accent = Ecunl.Cyan,
                    onChange = controller::setNoiseDensity,
                )
            }
            PanControl(
                value = state.panNoise,
                accent = Ecunl.Cyan,
                onChange = controller::setPanNoise,
            )
            Text(
                "Densidade abaixo de 100% abre grãos de 2–18 ms: o ruído passa a gaguejar em vez de soprar.",
                style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.4.sp),
                color = Ecunl.TextFaint,
                lineHeight = 11.sp,
            )
        }
    }
}

@Composable
private fun BassPanel(
    state: EngineUiState,
    controller: AudioController,
    modifier: Modifier = Modifier,
) {
    ModulePanel(
        title = "EXTREME BASS",
        model = "30–150 Hz / FM / HARMONICS",
        accent = Ecunl.Amber,
        active = state.running && state.bassLevel > 0.001f,
        modifier = modifier,
    ) {
        PanelBody {
            Row(
                Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceEvenly,
            ) {
                Knob(
                    label = "Freq",
                    value = state.bassHz,
                    range = 30f..150f,
                    valueText = "${state.bassHz.roundToInt()} Hz",
                    accent = Ecunl.Amber,
                    onChange = controller::setBassHz,
                )
                Knob(
                    label = "Level",
                    value = state.bassLevel,
                    range = 0f..1f,
                    valueText = "${(state.bassLevel * 100).roundToInt()} %",
                    accent = Ecunl.Amber,
                    onChange = controller::setBassLevel,
                )
            }
            Row(
                Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceEvenly,
            ) {
                Knob(
                    label = "FM",
                    value = state.bassFm,
                    range = 0f..1f,
                    valueText = "${(state.bassFm * 100).roundToInt()} %",
                    accent = Ecunl.Amber,
                    onChange = controller::setBassFm,
                )
                Knob(
                    label = "Harm",
                    value = state.bassHarmonics,
                    range = 0f..1f,
                    valueText = "${(state.bassHarmonics * 100).roundToInt()} %",
                    accent = Ecunl.Amber,
                    onChange = controller::setBassHarmonics,
                )
            }
            PanControl(
                value = state.panBass,
                accent = Ecunl.Amber,
                onChange = controller::setPanBass,
            )
            Text(
                "Abaixo de 45 Hz o telemóvel não reproduz: o peso vem dos harmónicos, não do fundamental.",
                style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.4.sp),
                color = Ecunl.TextFaint,
                lineHeight = 11.sp,
            )
        }
    }
}

@Composable
private fun DistortionPanel(
    state: EngineUiState,
    controller: AudioController,
    modifier: Modifier = Modifier,
) {
    ModulePanel(
        title = "DISTORTION",
        model = "SIX MODELS / DRY-WET",
        accent = Ecunl.Violet,
        active = state.running && state.distMix > 0.001f,
        modifier = modifier,
    ) {
        PanelBody {
            ChoiceRow(
                options = listOf("CLEAN", "SOFT", "HARD", "FOLD", "ASYM", "CRUSH"),
                selected = state.distType,
                accent = Ecunl.Violet,
                onSelect = controller::setDistType,
            )
            Row(
                Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceEvenly,
            ) {
                Knob(
                    label = "Drive",
                    value = state.distDrive,
                    range = 0f..1f,
                    valueText = "${(state.distDrive * 100).roundToInt()} %",
                    accent = Ecunl.Violet,
                    onChange = controller::setDistDrive,
                )
                Knob(
                    label = "Mix",
                    value = state.distMix,
                    range = 0f..1f,
                    valueText = "${(state.distMix * 100).roundToInt()} %",
                    accent = Ecunl.Violet,
                    onChange = controller::setDistMix,
                )
            }
            Text(
                "Drive sobe o ganho para o modelo e o estágio compensa no fim: o timbre muda, o volume não dispara.",
                style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.4.sp),
                color = Ecunl.TextFaint,
                lineHeight = 11.sp,
            )
        }
    }
}

@Composable
private fun FilterPanel(
    state: EngineUiState,
    controller: AudioController,
    modifier: Modifier = Modifier,
) {
    val formantActive = state.filterMode == NativeEngine.FILTER_FORMANT
    ModulePanel(
        title = "FILTER",
        model = "SVF / FORMANT BANK",
        accent = Ecunl.Lime,
        active = state.running && state.filterMode != NativeEngine.FILTER_BYPASS,
        modifier = modifier,
    ) {
        PanelBody {
            ChoiceRow(
                options = listOf("LP", "BP", "HP", "VOCAL", "BYPASS"),
                selected = state.filterMode,
                accent = Ecunl.Lime,
                onSelect = controller::setFilterMode,
            )
            Row(
                Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceEvenly,
            ) {
                Knob(
                    label = "Cutoff",
                    value = cutoffToNorm(state.cutoffHz),
                    range = 0f..1f,
                    valueText = formatHz(state.cutoffHz),
                    enabled = !formantActive,
                    accent = Ecunl.Lime,
                    onChange = { controller.setCutoffHz(normToCutoff(it)) },
                )
                Knob(
                    label = "Reso",
                    value = state.resonance,
                    range = 0.5f..24f,
                    valueText = String.format("%.2f", state.resonance),
                    enabled = !formantActive,
                    accent = Ecunl.Lime,
                    onChange = controller::setResonance,
                )
            }
            Knob(
                label = "Vowel morph",
                value = state.formantMorph,
                range = 0f..1f,
                valueText = vowelLabel(state.formantMorph),
                enabled = formantActive,
                accent = Ecunl.Lime,
                onChange = controller::setFormantMorph,
            )
            Text(
                if (formantActive) {
                    "Três formantes em paralelo, A→E→I→O→U. Cutoff e ressonância ficam desligados neste modo."
                } else {
                    "Filtro de variável de estado: estável com o cutoff a ser arrastado. Escolha VOCAL para o banco de formantes."
                },
                style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.4.sp),
                color = Ecunl.TextFaint,
                lineHeight = 11.sp,
            )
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
        model = "12 BANDS / STEREO",
        accent = Ecunl.Cyan,
        active = state.running,
        modifier = modifier,
    ) {
        PanelBody {
            SpectrumBars(
                bands = state.bands,
                modifier = Modifier.fillMaxWidth().height(74.dp),
                accent = Ecunl.Cyan,
            )
            Row(
                Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.spacedBy(10.dp),
            ) {
                Text("40 Hz", style = LabelStyle.copy(fontSize = 7.sp), color = Ecunl.TextFaint)
                Spacer(Modifier.weight(1f))
                Text("16 kHz", style = LabelStyle.copy(fontSize = 7.sp), color = Ecunl.TextFaint)
            }
            Readout("RMS L", dbLabel(state.rmsL))
            Readout("RMS R", dbLabel(state.rmsR))
            Readout("PEAK L", dbLabel(state.peakL))
            Readout("PEAK R", dbLabel(state.peakR))
            Spacer(Modifier.height(2.dp))
            Text("CORRELAÇÃO", style = LabelStyle.copy(fontSize = 7.sp), color = Ecunl.TextFaint)
            BipolarBar(
                value = state.correlation,
                modifier = Modifier.fillMaxWidth().height(8.dp),
                accent = Ecunl.Cyan,
            )
            Row(Modifier.fillMaxWidth()) {
                Text("-1 mono oposto", style = LabelStyle.copy(fontSize = 7.sp), color = Ecunl.TextFaint)
                Spacer(Modifier.weight(1f))
                Text("+1 mono igual", style = LabelStyle.copy(fontSize = 7.sp), color = Ecunl.TextFaint)
            }
            Readout("TRANSIENTES/s", state.transientDensity.roundToInt().toString())
        }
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
        PanelBody {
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
                Knob(
                    label = "Feedback",
                    value = state.feedbackGain,
                    range = 0f..0.9f,
                    valueText = String.format("%.2f", state.feedbackGain),
                    accent = Ecunl.Cyan,
                    onChange = controller::setFeedbackGain,
                )
            }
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
}

@Composable
private fun RecorderPanel(
    state: EngineUiState,
    controller: AudioController,
    modifier: Modifier = Modifier,
) {
    ModulePanel(
        title = "SAFETY / REC",
        model = "PANIC / WAV",
        accent = Ecunl.Red,
        active = state.recording,
        modifier = modifier,
    ) {
        PanelBody {
            Box(
                Modifier
                    .fillMaxWidth()
                    .height(42.dp)
                    .clip(RoundedCornerShape(3.dp))
                    .background(Ecunl.Red.copy(alpha = 0.16f))
                    .border(1.dp, Ecunl.Red, RoundedCornerShape(3.dp))
                    .androidxClickable { controller.panic() },
                contentAlignment = Alignment.Center,
            ) {
                Row(
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.spacedBy(8.dp),
                ) {
                    Led(active = true, color = Ecunl.Red, size = 8.dp)
                    Text("PANIC", style = LabelStyle.copy(fontSize = 10.sp), color = Ecunl.Red)
                }
            }

            Box(
                Modifier
                    .fillMaxWidth()
                    .height(38.dp)
                    .clip(RoundedCornerShape(3.dp))
                    .background(if (state.recording) Ecunl.Red.copy(alpha = 0.22f) else Color(0xFF151815))
                    .border(
                        1.dp,
                        if (state.recording) Ecunl.Red else Ecunl.MetalLine,
                        RoundedCornerShape(3.dp),
                    )
                    .androidxClickable { controller.toggleRecording() },
                contentAlignment = Alignment.Center,
            ) {
                Text(
                    if (state.recording) "■ PARAR GRAVAÇÃO" else "● GRAVAR WAV",
                    style = LabelStyle.copy(fontSize = 9.sp, letterSpacing = 1.0.sp),
                    color = if (state.recording) Ecunl.Red else Ecunl.TextPrimary,
                )
            }

            ChoiceRow(
                options = listOf("16 BIT", "24 BIT", "FLOAT"),
                selected = when (state.bitDepth) {
                    NativeEngine.BIT_DEPTH_16 -> 0
                    NativeEngine.BIT_DEPTH_FLOAT -> 2
                    else -> 1
                },
                accent = Ecunl.Amber,
                onSelect = {
                    controller.setBitDepth(
                        when (it) {
                            0 -> NativeEngine.BIT_DEPTH_16
                            2 -> NativeEngine.BIT_DEPTH_FLOAT
                            else -> NativeEngine.BIT_DEPTH_24
                        },
                    )
                },
            )

            Readout("DURAÇÃO", String.format("%.1f s", state.recordedSeconds))
            Readout("AMOSTRAS PERDIDAS", state.droppedFrames.toString())
            if (state.recordingPath.isNotEmpty()) {
                Text(
                    state.recordingPath.substringAfterLast('/'),
                    style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.3.sp),
                    color = Ecunl.TextDim,
                )
                Text(
                    "Android/data/com.extremecutupnoise.lab/files/Music",
                    style = LabelStyle.copy(fontSize = 7.sp, letterSpacing = 0.2.sp),
                    color = Ecunl.TextFaint,
                    lineHeight = 10.sp,
                )
            }
            if (state.recordingError.isNotEmpty()) {
                Text(
                    state.recordingError,
                    style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.2.sp),
                    color = Ecunl.Red,
                    lineHeight = 11.sp,
                )
            }
            if (state.error != null) {
                Text(
                    state.error,
                    style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.2.sp),
                    color = Ecunl.Red,
                    lineHeight = 11.sp,
                )
            }
            Text(
                "Use auscultadores em volume baixo. O PANIC corta o som de imediato e não altera o GAIN.",
                style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.4.sp),
                color = Ecunl.TextFaint,
                lineHeight = 11.sp,
            )
        }
    }
}

@Composable
private fun PanControl(
    value: Float,
    accent: Color,
    onChange: (Float) -> Unit,
) {
    Column(Modifier.fillMaxWidth(), verticalArrangement = Arrangement.spacedBy(3.dp)) {
        Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
            Text("PAN", style = LabelStyle.copy(fontSize = 8.sp), color = Ecunl.TextDim)
            Spacer(Modifier.weight(1f))
            Text(panLabel(value), style = ValueStyle.copy(fontSize = 9.sp), color = Ecunl.TextDim)
        }
        BipolarBar(value = value, modifier = Modifier.fillMaxWidth().height(8.dp), accent = accent)
        Row(
            Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            listOf(-1f to "L", -0.5f to "L50", 0f to "C", 0.5f to "R50", 1f to "R").forEach { (target, label) ->
                Box(
                    Modifier
                        .weight(1f)
                        .height(20.dp)
                        .clip(RoundedCornerShape(2.dp))
                        .background(Color(0xFF121412))
                        .border(1.dp, Ecunl.MetalLine, RoundedCornerShape(2.dp))
                        .androidxClickable { onChange(target) },
                    contentAlignment = Alignment.Center,
                ) {
                    Text(label, style = LabelStyle.copy(fontSize = 7.sp), color = Ecunl.TextDim)
                }
            }
        }
    }
}

@Composable
private fun Readout(label: String, value: String) {
    Row(
        Modifier.fillMaxWidth().padding(vertical = 2.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Text(label, style = LabelStyle.copy(fontSize = 8.sp), color = Ecunl.TextDim)
        Spacer(Modifier.weight(1f))
        Text(value, style = ValueStyle.copy(fontSize = 11.sp), color = Ecunl.TextPrimary)
    }
}

/** Caminho real do sinal, tal como está ligado no grafo nativo. */
@Composable
private fun SignalPathStrip(state: EngineUiState) {
    Row(
        Modifier
            .fillMaxWidth()
            .height(34.dp)
            .background(Color(0xFF0D0F0D))
            .padding(horizontal = 10.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(6.dp),
    ) {
        Text("SIGNAL", style = LabelStyle.copy(fontSize = 7.sp), color = Ecunl.TextFaint)
        PathNode("NOISE", state.noiseLevel > 0.001f, Ecunl.Cyan)
        PathArrow()
        PathNode("BASS", state.bassLevel > 0.001f, Ecunl.Amber)
        PathArrow()
        PathNode("PAN", true, Ecunl.TextDim)
        PathArrow()
        PathNode("DIST", state.distMix > 0.001f, Ecunl.Violet)
        PathArrow()
        PathNode("FILTER", state.filterMode != NativeEngine.FILTER_BYPASS, Ecunl.Lime)
        PathArrow()
        PathNode("GAIN", true, Ecunl.TextDim)
        PathArrow()
        PathNode("LIMIT", true, Ecunl.Red)
        Spacer(Modifier.weight(1f))
        Text(
            "FASE 4 · CUT-UP & HARD PAN · 0.4.0",
            style = LabelStyle.copy(fontSize = 7.sp, letterSpacing = 1.0.sp),
            color = Ecunl.TextFaint,
        )
    }
}

@Composable
private fun PathNode(label: String, active: Boolean, color: Color) {
    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(4.dp)) {
        Led(active = active, color = color, size = 5.dp)
        Text(
            label,
            style = LabelStyle.copy(fontSize = 7.sp, letterSpacing = 0.8.sp),
            color = if (active) Ecunl.TextDim else Ecunl.TextFaint,
        )
    }
}

@Composable
private fun PathArrow() {
    Text("›", fontSize = 11.sp, color = Ecunl.TextFaint)
}

@Composable
private fun StatusStrip(state: EngineUiState) {
    val backend = when (state.backend) {
        NativeEngine.BACKEND_AAUDIO -> "AAUDIO"
        NativeEngine.BACKEND_OPENSL -> "OPENSL"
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
            Column(
                Modifier
                    .heightIn(max = 420.dp)
                    .verticalScroll(rememberScrollState()),
                verticalArrangement = Arrangement.spacedBy(6.dp),
            ) {
                Text("Sample rate: ${state.sampleRate} Hz", color = Ecunl.TextPrimary, fontFamily = FontFamily.Monospace, fontSize = 12.sp)
                Text("Frames por callback: ${if (state.burst == 0) "— (motor parado)" else state.burst.toString()}", color = Ecunl.TextPrimary, fontFamily = FontFamily.Monospace, fontSize = 12.sp)
                Text("Latência estimada: ${if (state.burst == 0) "—" else String.format("%.1f ms", state.latencyMs)}", color = Ecunl.TextPrimary, fontFamily = FontFamily.Monospace, fontSize = 12.sp)
                Text("Backend: ${NativeEngine.backendName(state.backend)}", color = Ecunl.TextPrimary, fontFamily = FontFamily.Monospace, fontSize = 12.sp)
                Text("Underruns: ${state.underruns}", color = Ecunl.TextPrimary, fontFamily = FontFamily.Monospace, fontSize = 12.sp)
                if (state.openLog.isNotEmpty()) {
                    Text("Abertura: ${state.openLog}", color = Ecunl.TextDim, fontFamily = FontFamily.Monospace, fontSize = 10.sp, lineHeight = 13.sp)
                }
                Spacer(Modifier.height(4.dp))
                Text(
                    "Fase 4 liga ao grafo Noise Plethora, Extreme Bass, distorção de seis modelos, filtro SVF, banco de formantes, pan por fonte, analisador de doze bandas, gravação WAV, feedback controlado, cut-up com 0-smoothing e hard panning 100 % L / 100 % R.",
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

@Composable
private fun PresetBar(controller: AudioController, state: EngineUiState) {
    Row(
        Modifier
            .fillMaxWidth()
            .height(34.dp)
            .background(Color(0xFF0D0F0D))
            .padding(horizontal = 10.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(6.dp),
    ) {
        Text(
            "PRESETS ARTÍSTICOS",
            style = LabelStyle.copy(fontSize = 7.sp, letterSpacing = 1.0.sp),
            color = Ecunl.TextFaint,
        )
        Spacer(Modifier.weight(1f))
        Presets.all.forEach { preset ->
            val active = state.cutUpEnabled && preset.cutUpEnabled && preset.cutUpDensity > 0.5f
            Box(
                Modifier
                    .height(26.dp)
                    .clip(RoundedCornerShape(3.dp))
                    .background(if (active) Ecunl.Lime.copy(alpha = 0.18f) else Color(0xFF121412))
                    .border(
                        1.dp,
                        if (active) Ecunl.Lime else Ecunl.MetalLine,
                        RoundedCornerShape(3.dp),
                    )
                    .padding(horizontal = 8.dp)
                    .androidxClickable { controller.applyPreset(preset) },
                contentAlignment = Alignment.Center,
            ) {
                Text(
                    preset.name,
                    style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.8.sp),
                    color = if (active) Ecunl.Lime else Ecunl.TextDim,
                    maxLines = 1,
                )
            }
        }
    }
}

@Composable
private fun CutUpPanel(
    state: EngineUiState,
    controller: AudioController,
    modifier: Modifier = Modifier,
) {
    ModulePanel(
        title = "CUT-UP & HARD PAN",
        model = "DENSIDADE / SILÊNCIO / INSTABILIDADE",
        accent = Ecunl.Violet,
        active = state.running && state.cutUpEnabled,
        modifier = modifier,
    ) {
        PanelBody {
            Row(
                Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.spacedBy(6.dp),
            ) {
                Text(
                    "MODO HARD PAN",
                    style = LabelStyle.copy(fontSize = 8.sp),
                    color = Ecunl.TextDim,
                )
                Spacer(Modifier.weight(1f))
            }
            Row(
                Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.spacedBy(4.dp),
            ) {
                val labels = listOf("DUAL-MONO", "ALTERNADO", "INVERSÃO")
                labels.forEachIndexed { index, label ->
                    Box(
                        Modifier
                            .weight(1f)
                            .height(24.dp)
                            .clip(RoundedCornerShape(3.dp))
                            .background(
                                if (state.hardPanMode == index) Ecunl.Violet.copy(alpha = 0.18f)
                                else Color(0xFF121412),
                            )
                            .border(
                                1.dp,
                                if (state.hardPanMode == index) Ecunl.Violet else Ecunl.MetalLine,
                                RoundedCornerShape(3.dp),
                            )
                            .androidxClickable { controller.setHardPanMode(index) },
                        contentAlignment = Alignment.Center,
                    ) {
                        Text(
                            label,
                            style = LabelStyle.copy(fontSize = 7.sp, letterSpacing = 0.8.sp),
                            color = if (state.hardPanMode == index) Ecunl.Violet else Ecunl.TextDim,
                            maxLines = 1,
                        )
                    }
                }
            }

            Row(
                Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceEvenly,
            ) {
                Knob(
                    label = "Densidade Cut-Up",
                    value = state.cutUpDensity,
                    range = 0f..1f,
                    valueText = "${(state.cutUpDensity * 100).roundToInt()} %",
                    accent = Ecunl.Violet,
                    onChange = controller::setCutUpDensity,
                )
                Knob(
                    label = "Silêncio",
                    value = state.cutUpProbability,
                    range = 0f..1f,
                    valueText = "${(state.cutUpProbability * 100).roundToInt()} %",
                    accent = Ecunl.Violet,
                    onChange = controller::setCutUpProbability,
                )
            }
            Knob(
                label = "Instabilidade",
                value = state.instability,
                range = 0f..1f,
                valueText = "${(state.instability * 100).roundToInt()} %",
                accent = Ecunl.Violet,
                onChange = controller::setInstability,
            )
            Row(
                Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(6.dp),
            ) {
                Text(
                    "CUT-UP",
                    style = LabelStyle.copy(fontSize = 8.sp),
                    color = Ecunl.TextDim,
                )
                Spacer(Modifier.weight(1f))
                Box(
                    Modifier
                        .size(width = 52.dp, height = 24.dp)
                        .clip(RoundedCornerShape(3.dp))
                        .background(
                            if (state.cutUpEnabled) Ecunl.Violet.copy(alpha = 0.22f)
                            else Color(0xFF151815),
                        )
                        .border(
                            1.dp,
                            if (state.cutUpEnabled) Ecunl.Violet else Ecunl.MetalLine,
                            RoundedCornerShape(3.dp),
                        )
                        .androidxClickable { controller.setCutUpEnabled(!state.cutUpEnabled) },
                    contentAlignment = Alignment.Center,
                ) {
                    Text(
                        if (state.cutUpEnabled) "ON" else "OFF",
                        style = ValueStyle.copy(fontSize = 10.sp),
                        color = if (state.cutUpEnabled) Ecunl.Violet else Ecunl.TextDim,
                    )
                }
            }
            Text(
                "Instabilidade = S&H Wow & Flutter. Hard Pan alterna 100 % L / 100 % R por burst (Alternado) ou inverte a fase (Inversão).",
                style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.4.sp),
                color = Ecunl.TextFaint,
                lineHeight = 11.sp,
            )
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

private fun vowelLabel(morph: Float): String = when {
    morph < 0.125f -> "A"
    morph < 0.375f -> "E"
    morph < 0.625f -> "I"
    morph < 0.875f -> "O"
    else -> "U"
}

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
