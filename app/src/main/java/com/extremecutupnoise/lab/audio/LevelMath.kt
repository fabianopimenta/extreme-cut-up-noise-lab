package com.extremecutupnoise.lab.audio

import kotlin.math.log10

/** Meter math shared by the UI and unit tests. */
object LevelMath {

    const val FLOOR_DB = -60f

    fun linearToDb(linear: Float): Float =
        if (linear <= 1.0e-6f) -120f else 20.0f * log10(linear)

    /** 0 = silence, 1 = 0 dBFS, clamped to the visible meter range. */
    fun meterPosition(linear: Float): Float =
        ((linearToDb(linear) - FLOOR_DB) / -FLOOR_DB).coerceIn(0.0f, 1.0f)

    fun formatDb(linear: Float, decimals: Int = 1): String {
        if (linear <= 1.0e-6f) return "−∞"
        val value = linearToDb(linear)
        return String.format("%.${decimals}f", value)
    }
}
