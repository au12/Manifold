package com.au12.manifold

import android.content.Intent
import android.hardware.Sensor
import android.hardware.SensorManager
import android.media.AudioManager
import android.os.Looper
import android.os.SystemClock
import android.view.KeyEvent
import android.view.MotionEvent
import android.view.View
import android.view.ViewGroup
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.ErrorCollector
import org.junit.runner.RunWith
import org.robolectric.Robolectric
import org.robolectric.RobolectricTestRunner
import org.robolectric.RuntimeEnvironment
import org.robolectric.Shadows.shadowOf
import org.robolectric.android.controller.ActivityController
import org.robolectric.annotation.Config
import org.robolectric.annotation.GraphicsMode
import org.robolectric.shadows.ShadowChoreographer
import java.io.File
import java.time.Duration

/** The real activity, opened, left and come back to, with calls, headphones and other apps' music. All stories are in one test: Compose holds on to the clock of the first one it sees, and stands still in the next. */
@RunWith(RobolectricTestRunner::class) @GraphicsMode(GraphicsMode.Mode.NATIVE) @Config(sdk = [36], qualifiers = "w393dp-h852dp-port-xhdpi")
class LifeTest {
    private val app get() = RuntimeEnvironment.getApplication(); private val audio get() = shadowOf(app.getSystemService(AudioManager::class.java)); private val playing get() = Core.speakerFacts()[0] != 0
    private lateinit var c: ActivityController<MainActivity>; private val a get() = c.get(); private val m get() = a.machine

    private var visible = false
    @get:Rule val wrong = ErrorCollector()
    /** Each begins as a new process: nothing is kept but what is stored. */
    private fun story(name: String, told: () -> Unit) {
        MainActivity::class.java.getDeclaredField("made").let { it.isAccessible = true; it.set(null, null) }; audio.setNextFocusRequestResponse(AudioManager.AUDIOFOCUS_REQUEST_GRANTED); Core.set(Core.LEVER, 0.0); Core.pedals(0.0, 0.0)
        try { told() } catch (e: Throwable) { wrong.addError(AssertionError("$name: ${e.message}", e)) }; if (visible) away(); c.destroy()
    }
    private fun wait(ms: Int) = repeat(ms / 20) { Thread.sleep(20); Core.tick(0.02); shadowOf(Looper.getMainLooper()).idleFor(Duration.ofMillis(20)) }
    private fun until(what: String, seconds: Int = 8, done: () -> Boolean) { var n = 0; while (!done() && n++ < seconds * 10) wait(100); assertTrue("$what: ${m[S.RPM]} rpm, speaker $playing", done()) }
    private fun make() { c = Robolectric.buildActivity(MainActivity::class.java).create().start().resume().visible(); visible = true }
    private fun open() { make(); m.leaveTour(); wait(200); if (m.on) { m.ignition(); until("it stops") { !m.on } } }
    private fun run() { m.start(); until("it runs") { m.on }; wait(100) }
    private fun away() { c.pause().stop(); visible = false }
    private fun back() { c.restart().start().resume(); visible = true; wait(200) }
    private fun unplug() { app.sendBroadcast(Intent(AudioManager.ACTION_AUDIO_BECOMING_NOISY)); wait(100) }
    private fun sound(what: Int) { audio.lastAudioFocusRequest.listener.onAudioFocusChange(what); wait(60) }
    private fun shared() = shadowOf(a).nextStartedActivity?.action
    private fun hold(code: Int) = a.onKeyDown(code, KeyEvent(KeyEvent.ACTION_DOWN, code)); private fun letGo(code: Int) = a.onKeyUp(code, KeyEvent(KeyEvent.ACTION_UP, code))
    private fun touch(x: Float, y: Float) { val t = SystemClock.uptimeMillis(); val d = a.resources.displayMetrics.density; for ((k, off) in listOf(MotionEvent.ACTION_DOWN to 0f, MotionEvent.ACTION_MOVE to 3f, MotionEvent.ACTION_UP to 4f)) MotionEvent.obtain(t, t, k, x * d + off, y * d + off, 0).let { a.window.decorView.dispatchTouchEvent(it); it.recycle() } }
    /** Presses Go on, with a finger that shakes as real ones do. */
    private fun goOn() { for (y in 440..560 step 20) { touch(196f, y.toFloat()); wait(60); if (!m.paused) break }; assertFalse("Go on works", m.paused); assertTrue(playing) }
    private fun lit(v: View = a.window.decorView): Boolean = v.keepScreenOn || v is ViewGroup && (0 until v.childCount).any { lit(v.getChildAt(it)) }

    @Test fun theLifeOfTheApp() {
        ShadowChoreographer.setPaused(true); ShadowChoreographer.setFrameDelay(Duration.ofMillis(16))
        story("a recording is offered once you are back") {
            open(); run(); m.record(); assertTrue(m.recording); wait(1200); away(); assertTrue(File(app.cacheDir, "recordings").listFiles()!!.single().length() > 50000); assertNull(shared())
            back(); assertEquals(Intent.ACTION_CHOOSER, shared()); away(); back(); assertNull("only once", shared())
            m.record(); wait(1200); m.openTour(); wait(100); assertNull("not over the walk", shared()); m.leaveTour(); wait(100); assertEquals(Intent.ACTION_CHOOSER, shared())
        }
        story("after a call it goes on, but never aloud after the headphones came out") {
            open(); run(); sound(AudioManager.AUDIOFOCUS_LOSS_TRANSIENT); assertFalse(playing); sound(AudioManager.AUDIOFOCUS_GAIN); assertTrue("goes on by itself", playing)
            unplug(); assertFalse(playing); sound(AudioManager.AUDIOFOCUS_LOSS_TRANSIENT); sound(AudioManager.AUDIOFOCUS_GAIN); assertFalse("a call doesn't undo it", playing)
            goOn(); sound(AudioManager.AUDIOFOCUS_LOSS_TRANSIENT); unplug(); sound(AudioManager.AUDIOFOCUS_GAIN); assertFalse("nor when they came out during the call", playing)
            away(); c.destroy(); make(); wait(100); assertTrue("a new activity remembers it", m.paused); assertFalse(playing)
        }
        story("nothing under Paused can be touched") {
            open(); run(); unplug(); assertTrue(m.paused)
            for (y in 20 until 850 step 24) for (x in 20 until 390 step 24) if (y !in 380..520) touch(x.toFloat(), y.toFloat()); wait(200)
            assertEquals(Page.DRIVE, m.page); assertEquals(0, m.view); assertEquals(Panel.NONE, m.panel); assertFalse(m.recording); assertTrue(m.on); assertFalse(playing)
            hold(KeyEvent.KEYCODE_W); Core.pump(9600); m.frame(); assertEquals(0f, m[S.PEDAL]); letGo(KeyEvent.KEYCODE_W)
            goOn(); m.page = Page.SETTINGS; wait(300); unplug(); a.onBackPressedDispatcher.onBackPressed(); wait(100); assertEquals("Back leaves the app", Page.SETTINGS, m.page)
        }
        story("your music plays on until the engine runs") {
            make(); wait(300); m.leaveTour(); wait(100); if (m.on) { m.ignition(); until("it stops") { !m.on } }; away(); val before = audio.lastAudioFocusRequest; back(); assertTrue("looking takes nothing", audio.lastAudioFocusRequest === before)
            run(); assertTrue("starting does", audio.lastAudioFocusRequest !== before); sound(AudioManager.AUDIOFOCUS_LOSS); assertFalse(playing); val last = audio.lastAudioFocusRequest; away(); back(); assertTrue("nor does looking at Paused", audio.lastAudioFocusRequest === last); assertFalse(playing)
        }
        story("it doesn't play into a call") { open(); audio.setNextFocusRequestResponse(AudioManager.AUDIOFOCUS_REQUEST_FAILED); m.start(); until("it waits") { m.paused }; assertFalse(playing) }
        story("no key sticks") {
            open(); run(); hold(KeyEvent.KEYCODE_W); wait(300); assertTrue(m[S.PEDAL] > 0.9f); m.page = Page.GARAGE; wait(60); letGo(KeyEvent.KEYCODE_W); wait(400); assertEquals("let go behind the garage", 0f, m[S.PEDAL]); m.page = Page.DRIVE
            hold(KeyEvent.KEYCODE_W); away(); back(); hold(KeyEvent.KEYCODE_S); wait(300); assertEquals("the brake brings no gas back", 0f, m[S.PEDAL]); letGo(KeyEvent.KEYCODE_S)
        }
        story("the screen stays on only while something runs") { open(); assertFalse("cold", lit()); run(); assertTrue("running", lit()); unplug(); assertFalse("paused", lit()) }
        story("the sensor sleeps when the engine doesn't move with the phone") {
            val s = app.getSystemService(SensorManager::class.java); shadowOf(s).addSensor(org.robolectric.shadows.ShadowSensor.newInstance(Sensor.TYPE_GAME_ROTATION_VECTOR)); val listens = { shadowOf(s).listeners.size }
            open(); assertEquals(1, listens()); m.setting { tilt = false }; wait(100); assertEquals(0, listens()); away(); back(); assertEquals(0, listens()); m.setting { tilt = true }; wait(100); assertEquals(1, listens()); away(); assertEquals(0, listens()); m.setting { tilt = true }
        }
    }
}
