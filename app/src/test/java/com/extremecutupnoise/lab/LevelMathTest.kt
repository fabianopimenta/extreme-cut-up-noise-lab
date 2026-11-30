package com.extremecutupnoise.lab

import com.extremecutupnoise.lab.audio.LevelMath
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class LevelMathTest {

    @Test
    fun `full scale is zero decibels`() {
        assertEquals(0.0f, LevelMath.linearToDb(1.0f), 0.001f)
    }

    @Test
    fun `half scale is about minus six decibels`() {
        assertEquals(-6.02f, LevelMath.linearToDb(0.5f), 0.02f)
    }

    @Test
    fun `silence maps to the bottom of the meter`() {
        assertEquals(0.0f, LevelMath.meterPosition(0.0f), 0.0001f)
        assertEquals(1.0f, LevelMath.meterPosition(1.0f), 0.0001f)
    }

    @Test
    fun `meter position is clamped`() {
        assertEquals(1.0f, LevelMath.meterPosition(4.0f), 0.0001f)
        assertEquals(0.0f, LevelMath.meterPosition(-1.0f), 0.0001f)
    }

    @Test
    fun `formatted silence uses the infinity symbol`() {
        assertTrue(LevelMath.formatDb(0.0f).contains("∞"))
    }
}
