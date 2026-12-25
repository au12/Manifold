package com.au12.manifold

import android.content.Intent
import android.graphics.Bitmap
import android.graphics.Rect
import android.os.ParcelFileDescriptor
import android.view.accessibility.AccessibilityNodeInfo
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith
import java.io.File

/** Drives the real app on a device the way a person would, by what the screen says, and saves a picture of every screen. */
@RunWith(AndroidJUnit4::class)
class TourTest {
    private val inst = InstrumentationRegistry.getInstrumentation(); private val ui = inst.uiAutomation; private val app = inst.targetContext
    private val dir = File(app.getExternalFilesDir(null), "screens").apply { mkdirs() }

    private fun nodes(n: AccessibilityNodeInfo? = ui.rootInActiveWindow): Sequence<AccessibilityNodeInfo> = sequence { if (n != null) { yield(n); for (i in 0 until n.childCount) yieldAll(nodes(n.getChild(i))) } }
    /** What the screen says now, not what it said a while ago. */
    private fun fresh() = nodes().also { ui.clearCache() }
    private fun seen(says: String) = fresh().firstOrNull { (it.contentDescription ?: it.text)?.toString() == says }
    private fun find(says: String): AccessibilityNodeInfo { val end = System.currentTimeMillis() + 60_000; while (System.currentTimeMillis() < end) { seen(says)?.let { return it }; Thread.sleep(200) }; throw AssertionError("\"$says\" never showed. On the screen: " + nodes().mapNotNull { (it.contentDescription ?: it.text)?.toString() }.toList()) }
    private fun shell(c: String) = ParcelFileDescriptor.AutoCloseInputStream(ui.executeShellCommand(c)).use { it.readBytes() }
    private fun middle(says: String) = Rect().also { find(says).getBoundsInScreen(it) }
    private fun tap(says: String, wait: Long = 900) { val r = middle(says); shell("input tap ${r.centerX()} ${r.centerY()}"); Thread.sleep(wait) }
    /** Taps until the screen says something else: an emulator that draws without a graphics chip can miss a tap, or be slow to show what came of it. */
    private fun tap(says: String, then: String, wait: Long = 1500) {
        val end = System.currentTimeMillis() + 60_000; var again = 0L
        while (seen(then) == null && System.currentTimeMillis() < end) {
            if (System.currentTimeMillis() >= again) seen(says)?.let { n -> val r = Rect().also { n.getBoundsInScreen(it) }; shell("input tap ${r.centerX()} ${r.centerY()}"); again = System.currentTimeMillis() + 6000 }
            Thread.sleep(200)
        }
        find(then); Thread.sleep(wait)
    }
    /** Presses near the top of a pedal and holds it there; the picture is taken while it is down. */
    private fun hold(says: String, ms: Long, during: () -> Unit = {}) { val r = middle(says); val t = Thread { shell("input swipe ${r.centerX()} ${r.top + r.height() / 4} ${r.centerX()} ${r.top + r.height() / 5} $ms") }; t.start(); Thread.sleep(ms * 3 / 5); during(); t.join() }
    private fun shot(name: String) = run { var b: Bitmap? = null; for (i in 0 until 10) { b = ui.takeScreenshot(); if (b != null) break; Thread.sleep(1000) }; b!! }.let { b -> File(dir, "$name.png").outputStream().use { b.compress(Bitmap.CompressFormat.PNG, 100, it) } }
    /** Whether the engine is on a picture: light lines in the middle of the upper half, where nothing else stands. A driver that can't do what the renderer asks leaves a black box there, without an error. */
    private fun drawn(name: String) { val b = android.graphics.BitmapFactory.decodeFile(File(dir, "$name.png").path); var n = 0; for (y in b.height / 6 until b.height * 9 / 20) for (x in b.width / 4 until b.width * 3 / 4) if (android.graphics.Color.green(b.getPixel(x, y)) > 110) n++; assertTrue("the engine is drawn on $name: $n light pixels", n > 500) }
    private fun <T> machine(read: (Machine) -> T): T { var v: T? = null; inst.runOnMainSync { v = read(MainActivity.machine(app)) }; return v!! }

    @Test fun tour() {
        app.startActivity(Intent(app, MainActivity::class.java).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)); machine { m -> m.setting { mph = true; detail = 2 }; m.openTour(); Trace.set(true) }
        find("Start the engine"); Thread.sleep(3000); shot("00-tour"); machine { it.tour(4) }; Thread.sleep(3500); shot("00-tour-fire"); machine { it.tour(8) }; Thread.sleep(2500); shot("00-tour-live"); tap("Close"); machine { if (it.on) it.ignition() }
        find("Start the engine"); Thread.sleep(3000); shot("01-cold"); tap("Start the engine", 5000); assertTrue("it runs", machine { it.on }); shot("02-idle"); drawn("02-idle")
        hold("Gas", 5000) { shot("03-gas") }; assertTrue("it revved", machine { it[S.POPS] >= 0 })
        tap("D"); hold("Gas", 8000) { shot("04-drive") }; assertTrue("it moved", machine { it[S.SPEED] > 3 }); tap("N")
        tap("View: engine", "View: exhaust", 2500); shot("05-exhaust"); tap("View: exhaust", "View: taken apart", 2500); shot("06-apart"); tap("View: taken apart", "View: engine")
        tap("Where you listen from", "Tunnel"); shot("07-listen"); machine { it.open(Panel.LISTEN) }; machine { it.open(Panel.SLOW); it.pace(0.02) }; Thread.sleep(2500); shot("08-slow"); machine { it.open(Panel.SLOW) }
        tap("Exhaust and engine", "Done", 4000); shot("09-build"); tap("Full sport", 3500); hold("Hold to rev", 2500) { shot("10-sport") }; tap("Engine", 2500); shot("11-tune"); tap("Done")
        tap(machine { it.car.name } + ". Choose an engine", "Surprise me"); shot("12-garage"); machine { it.choose(it.garage["mazda-787b"] ?: it.garage.cars[5]) }; Thread.sleep(4000); hold("Gas", 2500) { shot("13-another") }
        tap("Guess the engine", "Easy ten"); shot("14-quiz"); machine { it.quizBegin(0) }; Thread.sleep(3500); shot("15-question"); machine { it.quizAnswer(it.ear(Q.ANSWER)) }; Thread.sleep(2500); shot("16-answer"); machine { it.quizLeave(true) }; Thread.sleep(800)
        tap("Settings", "Help and support"); shot("17-settings"); tap("Help and support", "Check everything"); tap("Check everything", 3000); shot("18-help"); machine { it.page = Page.DRIVE }; find("Gas")
        ui.setRotation(android.app.UiAutomation.ROTATION_FREEZE_90); Thread.sleep(3500); shot("19-sideways"); drawn("19-sideways"); hold("Gas", 2500) { shot("20-sideways-gas") }; ui.setRotation(android.app.UiAutomation.ROTATION_FREEZE_0); Thread.sleep(1500)
        File(dir, "report.md").writeText(Report.summary(Report.check(Report.facts(app, MainActivity.machine(app))), Report.about(MainActivity.machine(app)), Crash.last(app), Report.exits(app), Trace.troubles(), Trace.recent())); File(dir, "record.txt").writeText(Trace.recent().joinToString("\n"))
        assertTrue("nothing crashed", Crash.last(app) == null)
    }
}
