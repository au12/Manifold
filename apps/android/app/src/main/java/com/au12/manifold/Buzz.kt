package com.au12.manifold

import android.os.Build
import android.os.VibrationAttributes
import android.os.VibrationEffect
import android.os.Vibrator
import android.os.SystemClock

/** What the hands feel: the engine while a pedal is held, and a knock for every pop, shift and limiter hit. */
class Buzz(private val v: Vibrator?) {
    var on = true
    /** A thumb is on a pedal. The engine is only felt through the pedal, so a phone on a table stays quiet. */
    var touching = false
    val works get() = v?.hasVibrator() == true
    val fine get() = v?.hasAmplitudeControl() == true
    private var hummed = 0L; private var knocked = 0L

    fun click() = play(VibrationEffect.createPredefined(VibrationEffect.EFFECT_CLICK))
    fun tick() = play(VibrationEffect.createPredefined(VibrationEffect.EFFECT_TICK))
    fun thump() = play(VibrationEffect.createPredefined(VibrationEffect.EFFECT_HEAVY_CLICK))
    fun yes() = play(VibrationEffect.createWaveform(longArrayOf(0, 18, 70, 30), intArrayOf(0, 120, 0, 220), -1))
    fun no() = play(VibrationEffect.createWaveform(longArrayOf(0, 60, 50, 60), intArrayOf(0, 160, 0, 160), -1))
    fun pop(n: Int) { knocked = SystemClock.uptimeMillis(); play(VibrationEffect.createOneShot(if (n > 1) 28L else 16L, if (fine) 235 else VibrationEffect.DEFAULT_AMPLITUDE)) }

    fun feel(m: Machine) {
        if (!on || !touching) return
        val t = SystemClock.uptimeMillis(); if (t - knocked < 60) return
        if (m.flag(LIMITER)) { if (t - hummed > 70) { hummed = t; play(VibrationEffect.createOneShot(22, if (fine) 200 else VibrationEffect.DEFAULT_AMPLITUDE)) }; return }
        if (!fine || t - hummed < 80) return
        // Short overlapping pulses as strong as the engine is loaded.
        val h = m[S.HUM]; if (h > 0.02f) { hummed = t; play(VibrationEffect.createOneShot(95, (6 + h * 58).toInt().coerceIn(1, 255))) }
    }
    private fun play(e: VibrationEffect) {
        if (!on) return; val v = v ?: return
        runCatching { if (Build.VERSION.SDK_INT >= 33) v.vibrate(e, VibrationAttributes.createForUsage(VibrationAttributes.USAGE_MEDIA)) else v.vibrate(e) }
    }
    companion object { const val LIMITER = 2 }
}
