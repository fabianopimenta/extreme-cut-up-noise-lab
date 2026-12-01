package com.extremecutupnoise.lab.ui.components

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.gestures.detectVerticalDragGestures
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.extremecutupnoise.lab.ui.Ecunl
import com.extremecutupnoise.lab.ui.LabelStyle
import com.extremecutupnoise.lab.ui.ValueStyle
import kotlin.math.cos
import kotlin.math.sin

@Composable
fun Screw(modifier: Modifier = Modifier, size: Dp = 7.dp) {
    Canvas(modifier.size(size)) {
        val radius = this.size.minDimension / 2f
        drawCircle(
            brush = Brush.radialGradient(
                colors = listOf(Color(0xFF6A7068), Color(0xFF2A2E29)),
                center = Offset(radius * 0.7f, radius * 0.7f),
                radius = radius * 1.4f,
            ),
            radius = radius,
        )
        drawLine(
            color = Color(0xFF151714),
            start = Offset(radius * 0.35f, radius * 0.35f),
            end = Offset(radius * 1.65f, radius * 1.65f),
            strokeWidth = radius * 0.28f,
            cap = StrokeCap.Round,
        )
    }
}

@Composable
fun Led(active: Boolean, color: Color = Ecunl.Lime, size: Dp = 7.dp) {
    Canvas(Modifier.size(size)) {
        val r = this.size.minDimension / 2f
        if (active) {
            drawCircle(color.copy(alpha = 0.28f), radius = r * 1.9f)
            drawCircle(color.copy(alpha = 0.55f), radius = r * 1.3f)
            drawCircle(color, radius = r)
        } else {
            drawCircle(Color(0xFF1B1E1A), radius = r)
        }
    }
}

@Composable
fun ModulePanel(
    title: String,
    model: String,
    accent: Color = Ecunl.Lime,
    active: Boolean = true,
    modifier: Modifier = Modifier,
    content: @Composable ColumnScope.() -> Unit,
) {
    Box(modifier) {
        Column(
            Modifier
                .fillMaxSize()
                .background(
                    Brush.verticalGradient(
                        listOf(Ecunl.PanelTop, Ecunl.PanelBottom),
                    ),
                )
                .border(1.dp, Ecunl.PanelEdge)
                .padding(horizontal = 14.dp, vertical = 12.dp),
        ) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Column(Modifier.weight(1f)) {
                    Text(
                        text = title,
                        style = LabelStyle.copy(fontSize = 12.sp, letterSpacing = 2.sp),
                        color = Ecunl.TextPrimary,
                    )
                    Text(
                        text = model,
                        style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 1.6.sp),
                        color = Ecunl.TextFaint,
                    )
                }
                Led(active = active, color = if (active) accent else Ecunl.TextFaint)
            }
            Spacer(Modifier.height(10.dp))
            Box(
                Modifier
                    .fillMaxWidth()
                    .height(1.dp)
                    .background(Brush.horizontalGradient(listOf(Color.Transparent, Ecunl.MetalLine, Color.Transparent))),
            )
            Spacer(Modifier.height(12.dp))
            content()
        }
        Screw(Modifier.align(Alignment.TopEnd).padding(5.dp))
        Screw(Modifier.align(Alignment.BottomEnd).padding(5.dp))
        Screw(Modifier.align(Alignment.BottomStart).padding(5.dp))
    }
}

@Composable
fun Knob(
    label: String,
    value: Float,
    range: ClosedFloatingPointRange<Float>,
    valueText: String,
    modifier: Modifier = Modifier,
    enabled: Boolean = true,
    accent: Color = Ecunl.Lime,
    onChange: (Float) -> Unit,
) {
    val currentValue = rememberUpdatedState(value)
    val currentOnChange = rememberUpdatedState(onChange)
    val span = (range.endInclusive - range.start).takeIf { it > 0f } ?: 1f
    val normalized = ((value - range.start) / span).coerceIn(0f, 1f)

    Column(modifier, horizontalAlignment = Alignment.CenterHorizontally) {
        Text(
            text = valueText,
            style = ValueStyle,
            color = if (enabled) Ecunl.TextPrimary else Ecunl.TextFaint,
        )
        Spacer(Modifier.height(2.dp))
        Box(
            Modifier
                .size(62.dp)
                .pointerInput(enabled, range) {
                    if (!enabled) return@pointerInput
                    detectVerticalDragGestures { change, dragAmount ->
                        change.consume()
                        val delta = -dragAmount / 220f * span
                        val next = (currentValue.value + delta).coerceIn(range)
                        currentOnChange.value(next)
                    }
                },
        ) {
            Canvas(Modifier.fillMaxSize()) {
                val stroke = 5.dp.toPx()
                val inset = stroke / 2f + 2.dp.toPx()
                val arcSize = Size(size.width - inset * 2f, size.height - inset * 2f)
                val trackColor = Color(0xFF0C0E0C)

                drawArc(
                    color = trackColor,
                    startAngle = 135f,
                    sweepAngle = 270f,
                    useCenter = false,
                    topLeft = Offset(inset, inset),
                    size = arcSize,
                    style = Stroke(width = stroke, cap = StrokeCap.Round),
                )
                if (enabled && normalized > 0f) {
                    drawArc(
                        color = accent,
                        startAngle = 135f,
                        sweepAngle = 270f * normalized,
                        useCenter = false,
                        topLeft = Offset(inset, inset),
                        size = arcSize,
                        style = Stroke(width = stroke, cap = StrokeCap.Round),
                    )
                }

                val bodyRadius = size.minDimension * 0.30f
                drawCircle(
                    brush = Brush.radialGradient(
                        colors = listOf(Color(0xFF3B403A), Color(0xFF0F110F)),
                        center = Offset(size.width * 0.42f, size.height * 0.38f),
                        radius = bodyRadius * 2.1f,
                    ),
                    radius = bodyRadius,
                    center = center,
                )
                drawCircle(
                    color = if (enabled) Ecunl.MetalLine else Color(0xFF222522),
                    radius = bodyRadius,
                    center = center,
                    style = Stroke(width = 1.dp.toPx()),
                )

                val angle = Math.toRadians((135f + 270f * normalized).toDouble())
                val dirX = cos(angle).toFloat()
                val dirY = sin(angle).toFloat()
                drawLine(
                    color = if (enabled) Ecunl.TextPrimary else Ecunl.TextFaint,
                    start = Offset(center.x + dirX * bodyRadius * 0.35f, center.y + dirY * bodyRadius * 0.35f),
                    end = Offset(center.x + dirX * bodyRadius * 0.92f, center.y + dirY * bodyRadius * 0.92f),
                    strokeWidth = 2.4.dp.toPx(),
                    cap = StrokeCap.Round,
                )
            }
        }
        Spacer(Modifier.height(4.dp))
        Text(
            text = label.uppercase(),
            style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 1.1.sp),
            color = if (enabled) Ecunl.TextDim else Ecunl.TextFaint,
            textAlign = TextAlign.Center,
            maxLines = 1,
        )
    }
}

@Composable
fun LevelMeter(
    level: Float,
    peak: Float,
    modifier: Modifier = Modifier,
    segments: Int = 22,
    showPeak: Boolean = true,
) {
    Canvas(modifier) {
        val gap = 1.5.dp.toPx()
        val segmentWidth = (size.width - gap * (segments - 1)) / segments
        val db = if (level <= 0.000001f) -60f else (20f * kotlin.math.log10(level))
        val normalized = ((db + 60f) / 60f).coerceIn(0f, 1f)
        val lit = (normalized * segments).toInt()

        for (index in 0 until segments) {
            val x = index * (segmentWidth + gap)
            val position = index.toFloat() / (segments - 1).toFloat()
            val base = when {
                position > 0.90f -> Ecunl.Red
                position > 0.74f -> Ecunl.Amber
                else -> Ecunl.Lime
            }
            val color = if (index < lit) base else base.copy(alpha = 0.13f)
            drawRect(
                color = color,
                topLeft = Offset(x, 0f),
                size = Size(segmentWidth, size.height),
            )
        }

        if (showPeak && peak > 0.000001f) {
            val peakDb = 20f * kotlin.math.log10(peak)
            val peakNorm = ((peakDb + 60f) / 60f).coerceIn(0f, 1f)
            val x = (size.width - 2.dp.toPx()) * peakNorm
            drawRect(
                color = Ecunl.TextPrimary.copy(alpha = 0.85f),
                topLeft = Offset(x, 0f),
                size = Size(2.dp.toPx(), size.height),
            )
        }
    }
}

enum class TransportIcon { PLAY, STOP, PANIC }

@Composable
fun TransportButton(
    icon: TransportIcon,
    active: Boolean,
    contentDescription: String,
    modifier: Modifier = Modifier,
    accent: Color = Ecunl.Lime,
    onClick: () -> Unit,
) {
    Box(
        modifier
            .size(44.dp)
            .clip(RoundedCornerShape(4.dp))
            .background(if (active) accent.copy(alpha = 0.14f) else Color(0xFF151815))
            .border(1.dp, if (active) accent else Ecunl.MetalLine, RoundedCornerShape(4.dp))
            .semantics { this.contentDescription = contentDescription }
            .pointerInput(onClick) {
                detectTapGestures { onClick() }
            },
        contentAlignment = Alignment.Center,
    ) {
        Canvas(Modifier.size(18.dp)) {
            when (icon) {
                TransportIcon.PLAY -> {
                    val path = androidx.compose.ui.graphics.Path().apply {
                        moveTo(size.width * 0.18f, size.height * 0.08f)
                        lineTo(size.width * 0.92f, size.height * 0.5f)
                        lineTo(size.width * 0.18f, size.height * 0.92f)
                        close()
                    }
                    drawPath(path, color = if (active) accent else Ecunl.TextDim)
                }

                TransportIcon.STOP -> drawRect(
                    color = if (active) accent else Ecunl.TextDim,
                    topLeft = Offset(size.width * 0.14f, size.height * 0.14f),
                    size = Size(size.width * 0.72f, size.height * 0.72f),
                )

                TransportIcon.PANIC -> {
                    drawCircle(color = Ecunl.Red, radius = size.minDimension * 0.34f)
                    drawCircle(
                        color = Ecunl.Red.copy(alpha = 0.45f),
                        radius = size.minDimension * 0.46f,
                        style = Stroke(width = 1.5.dp.toPx()),
                    )
                }
            }
        }
        if (contentDescription.isNotBlank()) {
            // Compose semantics are added by the caller through Modifier.semantics when needed.
        }
    }
}

@Composable
fun ModeChip(
    number: String,
    title: String,
    modifier: Modifier = Modifier,
    selected: Boolean = false,
    enabled: Boolean = false,
    tag: String? = null,
) {
    Row(
        modifier
            .height(30.dp)
            .clip(RoundedCornerShape(3.dp))
            .background(if (selected) Ecunl.Lime.copy(alpha = 0.16f) else Color(0xFF141614))
            .border(
                1.dp,
                if (selected) Ecunl.Lime else if (enabled) Ecunl.MetalLine else Color(0xFF232622),
                RoundedCornerShape(3.dp),
            )
            .padding(horizontal = 10.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        Text(number, style = ValueStyle.copy(fontSize = 11.sp), color = if (enabled) Ecunl.Lime else Ecunl.TextFaint)
        Text(
            title,
            style = LabelStyle.copy(fontSize = 9.sp, letterSpacing = 1.2.sp),
            color = if (enabled) Ecunl.TextPrimary else Ecunl.TextFaint,
        )
        if (tag != null) {
            Text(
                tag,
                style = LabelStyle.copy(fontSize = 7.sp),
                color = Ecunl.TextFaint,
            )
        }
    }
}

@Composable
fun NavItem(
    code: String,
    label: String,
    active: Boolean,
    enabled: Boolean,
    badge: String? = null,
    onClick: () -> Unit,
) {
    Column(
        Modifier
            .fillMaxWidth()
            .background(if (active) Color(0xFF171A16) else Color.Transparent)
            .pointerInput(enabled) {
                if (!enabled) return@pointerInput
                detectTapGestures { onClick() }
            }
            .padding(vertical = 9.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
    ) {
        Box(
            Modifier
                .size(28.dp)
                .clip(RoundedCornerShape(3.dp))
                .background(if (active) Ecunl.Lime else Color(0xFF1B1E1A))
                .border(1.dp, if (active) Ecunl.Lime else Ecunl.MetalLine, RoundedCornerShape(3.dp)),
            contentAlignment = Alignment.Center,
        ) {
            Text(
                code,
                style = ValueStyle.copy(fontSize = 10.sp),
                color = if (active) Ecunl.Ink else if (enabled) Ecunl.TextDim else Ecunl.TextFaint,
            )
        }
        Spacer(Modifier.height(4.dp))
        Text(
            label,
            style = LabelStyle.copy(fontSize = 7.sp, letterSpacing = 0.6.sp),
            color = if (active) Ecunl.Lime else if (enabled) Ecunl.TextDim else Ecunl.TextFaint,
            maxLines = 1,
        )
        if (badge != null) {
            Text(badge, style = LabelStyle.copy(fontSize = 6.sp), color = Ecunl.TextFaint)
        }
    }
}

@Composable
fun PanelDivider() {
    Box(
        Modifier
            .fillMaxWidth()
            .height(1.dp)
            .background(Ecunl.MetalLine.copy(alpha = 0.5f)),
    )
}

@Composable
fun VerticalRule() {
    Box(
        Modifier
            .width(1.dp)
            .fillMaxHeight()
            .background(Ecunl.MetalLine.copy(alpha = 0.4f)),
    )
}

/**
 * Seletor horizontal de modos. Cada opção é um botão real: muda o parâmetro
 * no motor, não é apenas decoração.
 */
@Composable
fun ChoiceRow(
    options: List<String>,
    selected: Int,
    modifier: Modifier = Modifier,
    accent: Color = Ecunl.Lime,
    onSelect: (Int) -> Unit,
) {
    Row(
        modifier
            .fillMaxWidth()
            .horizontalScroll(rememberScrollState()),
        horizontalArrangement = Arrangement.spacedBy(4.dp),
    ) {
        options.forEachIndexed { index, label ->
            val active = index == selected
            Box(
                Modifier
                    .height(24.dp)
                    .clip(RoundedCornerShape(3.dp))
                    .background(if (active) accent.copy(alpha = 0.18f) else Color(0xFF121412))
                    .border(
                        1.dp,
                        if (active) accent else Ecunl.MetalLine,
                        RoundedCornerShape(3.dp),
                    )
                    .pointerInput(index, onSelect) {
                        detectTapGestures { onSelect(index) }
                    }
                    .padding(horizontal = 7.dp),
                contentAlignment = Alignment.Center,
            ) {
                Text(
                    label,
                    style = LabelStyle.copy(fontSize = 8.sp, letterSpacing = 0.8.sp),
                    color = if (active) accent else Ecunl.TextDim,
                    maxLines = 1,
                )
            }
        }
    }
}

/** Doze barras logarítmicas alimentadas pelo analisador nativo. */
@Composable
fun SpectrumBars(
    bands: List<Float>,
    modifier: Modifier = Modifier,
    accent: Color = Ecunl.Cyan,
) {
    Canvas(modifier) {
        if (bands.isEmpty()) return@Canvas
        val gap = 2.dp.toPx()
        val barWidth = (size.width - gap * (bands.size - 1)) / bands.size
        bands.forEachIndexed { index, value ->
            // As bandas já vêm como magnitude 0..1; a escala em dB dá mais
            // resolução no fundo, onde o ruído vive.
            val db = if (value <= 0.0001f) -60f else 20f * kotlin.math.log10(value)
            val normalized = ((db + 60f) / 60f).coerceIn(0f, 1f)
            val barHeight = size.height * normalized
            val x = index * (barWidth + gap)
            drawRect(
                color = Color(0xFF0C0E0C),
                topLeft = Offset(x, 0f),
                size = Size(barWidth, size.height),
            )
            drawRect(
                color = accent.copy(alpha = 0.85f),
                topLeft = Offset(x, size.height - barHeight),
                size = Size(barWidth, barHeight),
            )
        }
    }
}

/** Barra bipolar com marca central: pan (−1..1) ou correlação estéreo. */
@Composable
fun BipolarBar(
    value: Float,
    modifier: Modifier = Modifier,
    accent: Color = Ecunl.Amber,
) {
    Canvas(modifier) {
        val clamped = value.coerceIn(-1f, 1f)
        val centerX = size.width * 0.5f
        drawRect(color = Color(0xFF0C0E0C), size = size)
        val half = size.width * 0.5f
        if (clamped >= 0f) {
            drawRect(
                color = accent,
                topLeft = Offset(centerX, 0f),
                size = Size(half * clamped, size.height),
            )
        } else {
            drawRect(
                color = accent,
                topLeft = Offset(centerX + half * clamped, 0f),
                size = Size(half * -clamped, size.height),
            )
        }
        drawRect(
            color = Ecunl.MetalHighlight,
            topLeft = Offset(centerX - 0.5.dp.toPx(), 0f),
            size = Size(1.dp.toPx(), size.height),
        )
    }
}
