package com.extremecutupnoise.lab.ui

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Typography
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.sp

/**
 * Visual language: brushed dark metal rack, lime primary accent, amber/cyan/violet
 * reserved for lanes, red only for feedback/panic.
 */
object Ecunl {
    val Ink = Color(0xFF0A0B0A)
    val InkSoft = Color(0xFF111311)
    val PanelTop = Color(0xFF232623)
    val PanelBottom = Color(0xFF141614)
    val PanelEdge = Color(0xFF000000)
    val MetalLine = Color(0xFF3A3F39)
    val MetalHighlight = Color(0xFF4A5048)

    val Lime = Color(0xFFB6FF3B)
    val LimeDim = Color(0xFF6E9E1F)
    val Amber = Color(0xFFF0A23A)
    val Cyan = Color(0xFF4FD6C8)
    val Violet = Color(0xFFA78BFA)
    val Red = Color(0xFFFF4436)

    val TextPrimary = Color(0xFFE7EBE2)
    val TextDim = Color(0xFF8B9288)
    val TextFaint = Color(0xFF5F665C)
}

private val EcunlColors = darkColorScheme(
    primary = Ecunl.Lime,
    onPrimary = Ecunl.Ink,
    secondary = Ecunl.Cyan,
    background = Ecunl.Ink,
    onBackground = Ecunl.TextPrimary,
    surface = Ecunl.InkSoft,
    onSurface = Ecunl.TextPrimary,
    error = Ecunl.Red,
)

val LabelStyle = TextStyle(
    fontFamily = FontFamily.SansSerif,
    fontWeight = FontWeight.Bold,
    fontSize = 10.sp,
    letterSpacing = 1.4.sp,
)

val ValueStyle = TextStyle(
    fontFamily = FontFamily.Monospace,
    fontWeight = FontWeight.Bold,
    fontSize = 14.sp,
    letterSpacing = 0.5.sp,
)

private val EcunlTypography = Typography(
    bodyMedium = TextStyle(fontSize = 13.sp),
    labelSmall = LabelStyle,
    titleMedium = TextStyle(
        fontFamily = FontFamily.SansSerif,
        fontWeight = FontWeight.Black,
        fontSize = 18.sp,
        letterSpacing = 1.0.sp,
    ),
)

@Composable
fun EcunlTheme(content: @Composable () -> Unit) {
    MaterialTheme(
        colorScheme = EcunlColors,
        typography = EcunlTypography,
        content = content,
    )
}
