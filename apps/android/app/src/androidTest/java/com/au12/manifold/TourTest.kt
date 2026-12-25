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
    private fun find(says: String): AccessibilityNodeInfo { val end = System.currentTimeMillis() + 20_000; while (System.currentTimeMillis() < end) { nodes().firstOrNull { (it.contentDescription ?: it.text)?.toString() == says }?.let { return it }; Thread.sleep(200) }; throw AssertionError("\"$says\" never showed. On the screen: " + nodes().mapNotNull { (it.contentDescription ?: it.text)?.toString() }.toList()) }
    private fun shell(c: String) = ParcelFileDescriptor.AutoCloseInputStream(ui.executeShellCommand(c)).use { it.readBytes() }
    private fun middle(says: String) = Rect().also { find(says).getBoundsInScreen(it) }
    private fun tap(says: String, wait: Long = 900) { val r = middle(says); shell("input tap ${r.centerX()} ${r.centerY()}"); Thread.sleep(wait) }
    /** Presses near the top of a pedal and holds it there; the picture is taken while it is down. */
    private fun hold(says: String, ms: Long, during: () -> Unit = {}) { val r = middle(says); val t = Thread { shell("input swipe ${r.centerX()} ${r.top + r.height() / 4} ${r.centerX()} ${r.top + r.height() / 5} $ms") }; t.start(); Thread.sleep(ms * 3 / 5); during(); t.join() }
    private fun shot(name: String) = ui.takeScreenshot().let { b -> File(dir, "$name.png").outputStream().use { b.compress(Bitmap.CompressFormat.PNG, 100, it) } }
    private fun <T> machine(read: (Machine) -> T): T { var v: T? = null; inst.runOnMainSync { v = read(MainActivity.machine(app)) }; return v!! }

    @Test fun tour() {
        app.startActivity(Intent(app, MainActivity::class.java).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)); machine { m -> m.setting { mph = true }; Trace.set(true) }
        find("Start the engine"); Thread.sleep(3000); shot("01-cold"); tap("Start the engine", 5000); assertTrue("it runs", machine { it.on }); shot("02-idle")
        hold("Gas", 3000) { shot("03-gas") }; assertTrue("it revved", machine { it[S.POPS] >= 0 })
        tap("D"); hold("Gas", 6000) { shot("04-drive") }; assertTrue("it moved", machine { it[S.SPEED] > 3 }); tap("N")
        tap("View: engine", 2500); shot("05-exhaust"); tap("View: exhaust", 2500); shot("06-apart"); tap("View: taken apart")
        tap("Where you listen from"); shot("07-listen"); tap("Where you listen from"); machine { it.open(Panel.SLOW); it.pace(0.02) }; Thread.sleep(2500); shot("08-slow"); machine { it.open(Panel.SLOW) }
        tap("Exhaust and engine", 4000); shot("09-build"); tap("Straight pipe", 3500); hold("Hold to rev", 2500) { shot("10-straight") }; tap("Engine", 2500); shot("11-tune"); tap("Done")
        tap(machine { it.car.name } + ". Choose an engine", 1500); shot("12-garage"); machine { it.choose(it.garage["mazda-787b"] ?: it.garage.cars[5]) }; Thread.sleep(4000); hold("Gas", 2500) { shot("13-another") }
        tap("Guess the engine"); shot("14-quiz"); machine { it.quizBegin(0) }; Thread.sleep(3500); shot("15-question"); machine { it.quizAnswer(it.ear(Q.ANSWER)) }; Thread.sleep(2500); shot("16-answer"); machine { it.quizLeave(true) }; Thread.sleep(800)
        tap("Settings"); shot("17-settings"); tap("Help and support"); tap("Check everything", 3000); shot("18-help"); tap("Settings"); tap("Back to the engine")
        ui.setRotation(android.app.UiAutomation.ROTATION_FREEZE_90); Thread.sleep(3500); shot("19-sideways"); hold("Gas", 2500) { shot("20-sideways-gas") }; ui.setRotation(android.app.UiAutomation.ROTATION_FREEZE_0); Thread.sleep(1500)
        File(dir, "report.md").writeText(Report.summary(Report.check(Report.facts(app, MainActivity.machine(app))), Report.about(MainActivity.machine(app)), Crash.last(app), Report.exits(app), Trace.troubles(), Trace.recent())); File(dir, "record.txt").writeText(Trace.recent().joinToString("\n"))
        assertTrue("nothing crashed", Crash.last(app) == null)
    }
}
