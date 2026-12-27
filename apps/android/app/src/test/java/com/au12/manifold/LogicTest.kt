package com.au12.manifold

import androidx.compose.ui.unit.IntSize
import com.au12.manifold.ui.Stage
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotEquals
import org.junit.Assert.assertTrue
import org.junit.Before
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.RobolectricTestRunner
import org.robolectric.RuntimeEnvironment
import org.robolectric.annotation.Config
import kotlin.math.abs

@RunWith(RobolectricTestRunner::class) @Config(sdk = [36])
class LogicTest {
    private val app get() = RuntimeEnvironment.getApplication()
    private lateinit var m: Machine
    @Before fun fresh() { app.getSharedPreferences("t", 0).edit().clear().commit(); m = Machine(Garage(app.assets.open("phone.json").bufferedReader().readText()), Store(app.getSharedPreferences("t", 0)), app.cacheDir, Buzz(null)) }
    private fun run(seconds: Double) { repeat((seconds * 20).toInt()) { Core.pump(2400); Core.tick(0.05); m.frame() } }

    @Test fun `the garage is the simulation's own`() {
        assertEquals(Core.count(), m.garage.cars.size)
        for (c in m.garage.cars) for (i in 20..59) assertTrue("${c.id} $i", abs(Core.stock(c.index)[i] - c.stock[i]) <= abs(c.stock[i]) * 1e-4 + 1e-9)
        assertTrue(m.garage.find("v8").size > 5); assertEquals("vw-cc", m.garage.find("volkswagen cc").first().id); assertTrue(m.garage.find("no such thing").isEmpty())
    }
    @Test fun `it starts, revs, shifts and stops`() {
        m.choose(m.garage["vw-cc"]!!, 0); run(0.3); assertFalse(m.on); m.start(); run(2.5); assertTrue(m.on); assertTrue(m[S.RPM] in 500f..1600f)
        m.pedals(1.0, 0.0); run(1.0); assertTrue("${m[S.RPM]}", m[S.RPM] > 3000); m.pedals(0.0, 0.0); run(0.5); m.lever(1); m.pedals(0.8, 0.0); run(5.0); assertTrue(m[S.SPEED] > 15); assertTrue(m[S.GEAR] >= 1); m.pedals(0.0, 0.0); m.ignition(); run(1.0); assertFalse(m.on)
    }
    @Test fun `slow motion leaves the engine where it is`() {
        for (size in listOf(IntSize(780, 1704), IntSize(1704, 780))) {
            val s = Stage(); s.top = 130f; s.bottom = 900f; val was = s.room(Panel.NONE, size, 2f); s.bottom = 840f
            assertEquals(was, s.room(Panel.SLOW, size, 2f)); assertNotEquals(was, s.room(Panel.LISTEN, size, 2f)); s.bottom = 900f; assertEquals(was, s.room(Panel.NONE, size, 2f))
        }
    }
    /** It is on from the start, and the light on its button shows when it steps in. */
    @Test fun `ESC keeps the tires from spinning`() {
        assertTrue(m.store.traction)
        for (esc in listOf(true, false)) {
            if (!esc) m.esc(false); m.choose(m.garage["hellcat"]!!, 2); run(1.0); m.lever(1); m.pedals(1.0, 0.0); var slip = 0f; var lit = false
            repeat(40) { run(0.05); slip = maxOf(slip, m[S.SLIP]); lit = lit || m[S.ESC_LIT] > 0.5f }; m.pedals(0.0, 0.0); m.lever(0)
            assertEquals(esc, m.store.traction); assertEquals(esc, lit); assertTrue("ESC $esc: slip $slip", if (esc) slip < 0.2f else slip > 0.4f)
        }
    }
    @Test fun `the CC comes modded, and stock is remembered`() {
        val c = m.garage["vw-cc"]!!; val s = m.store; assertTrue(c.modded); assertEquals(420, c.hp); m.choose(c, 0); assertTrue(c.maps.first { it.name == "K04 Extreme" }.fits(m.build)); assertEquals(setOf("vw-cc"), s.builds(m.garage.cars)); assertEquals(1, m.garage.cars.count { it.modded })
        m.reset(); assertEquals(0, c.changes(s.build(c))); assertTrue(s.builds(m.garage.cars).isEmpty()); m.fit(c.maps.first { it.name == "K04 Extreme" }); assertTrue(s.build(c).contentEquals(c.own)); m.forgetBuilds(); assertEquals(0, c.changes(s.build(c)))
    }
    @Test fun `a build is kept, only as far as it differs`() {
        val c = m.garage["vw-cc"]!!; m.choose(c, 0); m.reset(); val k = c.presets.first { it.name == "Straight pipe" }; m.fit(k); assertTrue(k.fits(m.build)); assertEquals(k.set.count { (i, v) -> v != c.stock[i] }, c.changes(m.store.build(c))); assertEquals(setOf("vw-cc"), m.store.builds(m.garage.cars))
        m.reset(); assertTrue(m.store.builds(m.garage.cars).isEmpty()); m.choose(m.garage["ferrari-458"] ?: m.garage.cars[3], 0); assertEquals(0, m.car.changes(m.build))
    }
    @Test fun `a round of the quiz can be played to the end`() {
        m.quizBegin(0); assertEquals("no round behind another screen", 0, m.asked); m.openQuiz(); m.quizBegin(0); assertEquals(1, m.asked); repeat(5) { m.quizAnswer(m.ear(Q.ANSWER)); assertEquals(2, m.asked); m.quizNext() }
        assertEquals(3, m.asked); assertEquals(5, m.ear(Q.RIGHT)); assertEquals("yyyyy", m.store.daily!!.second); assertTrue(Core.text(Core.QUIZ_SHARE, 0.0).contains("\uD83D\uDFE9")); m.quizLeave(true); assertEquals(0, m.asked)
    }
    @Test fun `a recording is a real file`() { m.choose(m.garage.cars[0], 2); assertEquals(null, m.record()); run(1.0); val f = m.record()!!; assertTrue("${f.length()}", f.length() > 48000 * 4 * 0.8); assertEquals("RIFF", String(f.readBytes().copyOf(4))) }

    // ---- the report ------------------------------------------------------------------------------------------------------
    private fun facts(speaker: Int = 1, moving: Boolean = true, load: Double = 0.2, volume: Double = 0.8, media: Double = 0.5, fps: Double = 60.0, picture: String = "Adreno", free: Long = 9_000_000_000, under: Int = 0) = Report.Facts(true, speaker, 48000, under, 0, 0, moving, load, volume, media, fps, picture, 1.0, true, true, free, 0.3)
    private fun first(f: Report.Facts) = Report.summary(Report.check(f), emptyMap(), null, emptyList(), emptyList(), emptyList()).lines()[2]
    @Test fun `the report names the cause`() {
        assertEquals("Everything checked is working.", first(facts())); assertTrue(first(facts(speaker = 2)).startsWith("Sound: This phone gave the app no loudspeaker")); assertTrue("stopped" in first(facts(moving = false))); assertTrue("all the way down" in first(facts(volume = 0.0))); assertTrue("media volume" in first(facts(media = 0.0)))
        assertTrue("too much" in first(facts(load = 0.95))); assertTrue(first(facts(picture = "Mali, which failed: 0:3 error")).startsWith("Picture: The graphics chip refused")); assertTrue("nearly full" in first(facts(free = 1000))); assertTrue("stuttered" in first(facts(under = 90)))
        assertTrue(Report.summary(Report.check(facts()), emptyMap(), Crash.text("main", IllegalStateException("no exhaust")), emptyList(), emptyList(), emptyList()).let { "The app crashed" in it && "no exhaust" in it && "LogicTest.kt" in it })
    }
    @Test fun `nothing personal reaches the record`() {
        for ((raw, gone) in listOf("mail to some.one+x@example.org now" to "example", "host 192.168.4.20 refused" to "192.168", "at AA:BB:CC:01:02:03 lost" to "AA:BB", "open https://home.example.net/x?y=1" to "home.example", "password: hunter22" to "hunter22", "serial=R5CT10ABC" to "R5CT10", "open /storage/emulated/0/Music/me.wav" to "Music", "read /data/user/0/com.x/files/a" to "files/a")) assertFalse(raw, gone in Trace.clean(raw))
        assertEquals("gear 2 to 3 at 6200 rpm", Trace.clean("gear 2 to 3 at 6200 rpm"))
    }
}
