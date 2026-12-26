package com.au12.manifold

import androidx.compose.ui.test.SemanticsNodeInteraction
import androidx.compose.ui.test.getBoundsInRoot
import androidx.compose.ui.test.onNodeWithContentDescription
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.RobolectricTestRunner
import org.robolectric.RuntimeEnvironment
import org.robolectric.annotation.Config
import org.robolectric.annotation.GraphicsMode
import java.io.File

/** What the long way through [ScreensTest] doesn't meet: half a screen, large text, a screen reader, a full phone. */
@RunWith(RobolectricTestRunner::class) @GraphicsMode(GraphicsMode.Mode.NATIVE) @Config(sdk = [36], qualifiers = "w393dp-h852dp-port-xhdpi")
class CornersTest : Screens() {
    private fun named(says: String) = rule.onNodeWithContentDescription(says); private fun worded(says: String) = rule.onNodeWithText(says)
    /** All of it is on the screen, and large enough for a finger. */
    private fun whole(what: String, it: SemanticsNodeInteraction, least: Float = 44f) { val n = it.fetchSemanticsNode(); val d = root.resources.displayMetrics.density; val b = n.boundsInRoot
        assertTrue("$what: ${b.width / d} by ${b.height / d} of ${n.size.width / d} by ${n.size.height / d} to be seen", b.width > n.size.width - 2 && b.height > n.size.height - 2 && b.width / d >= least && b.height / d >= least) }
    private fun apart(a: String, b: String) { val x = named(a).getBoundsInRoot(); val y = named(b).getBoundsInRoot(); assertTrue("$a $x lies over $b $y", x.right <= y.left || y.right <= x.left || x.bottom <= y.top || y.bottom <= x.top) }

    // ---- half a screen ------------------------------------------------------------------------------------------------------
    /** Two apps share the screen: low, and too narrow for what a phone on its side has beside each other. */
    private fun half(size: String) {
        open(); shot("$size-cold"); whole("start", named("Start the engine")); whole("the walk", worded("How the sound is made")); rule.runOnUiThread { m.start() }; go(2.0); shot("$size-drive"); val name = "${m.car.name}. Choose an engine"; val tools = listOf("Exhaust and engine", "View: engine", "Where you listen from", "Slow motion", "Let it drive by itself", "Record the sound")
        for (says in tools + listOf(name, "Settings", "Guess the engine", "Gas", "Brake", "Stop the engine", "ESC")) whole(says, named(says)); for (l in listOf("N", "D", "M")) whole(l, worded(l), 32f); for (t in tools) for (p in listOf("Gas", "Brake", name)) apart(t, p)
        tap("Where you listen from"); shot("$size-listen"); whole("volume", named("Volume"), 30f); sees("Tunnel"); apart("Volume", name); whole("tool", named("Slow motion")); tap("Slow motion"); shot("$size-slow"); sees("Back to real time"); tap("Slow motion"); m.pace(1.0); whole("gas", named("Gas"))
        tap("Exhaust and engine"); go(1.0); shot("$size-build"); whole("done", named("Done")); whole("rev", named("Hold to rev")); tap("Done")
        rule.runOnUiThread { m.openQuiz(); m.quizBegin(1) }; go(); shot("$size-question"); for (k in 0 until 6) { val c = m.garage.cars[m.quiz[Q.OPTION.ordinal + k]]; whole(c.short, worded(c.short), 0f) }; whole("rev", named("Hold to rev")); rule.runOnUiThread { m.quizAnswer(m.ear(Q.ANSWER)) }; go(); shot("$size-answer"); rule.runOnUiThread { m.quizLeave(true) }; go()
    }
    @Test @Config(qualifiers = "w393dp-h400dp-port-xhdpi") fun halfAScreen() = half("half")
    @Test @Config(qualifiers = "w426dp-h393dp-land-xhdpi") fun halfAScreenSideways() = half("half-sideways")

    // ---- bad days -----------------------------------------------------------------------------------------------------------
    @Test fun aCrashIsToldOnce() { val app = RuntimeEnvironment.getApplication(); File(app.filesDir, "last-crash.txt").writeText(Crash.text("main", IllegalStateException("x"))); val says = "Manifold closed by itself last time"
        open(); tap("Settings"); tapText(says); worded("Report").assertExists(); tap("Settings"); worded(says).assertDoesNotExist(); assertNotNull("the report still has it", Crash.last(app)); File(app.filesDir, "last-crash.txt").writeText("another"); tap("Back to the engine"); tap("Settings"); sees(says) }
    @Test fun aFullPhoneStillHasHelp() { open(); val d = RuntimeEnvironment.getApplication().cacheDir; tap("Settings"); press("Help and support"); go(); d.deleteRecursively(); d.writeText("full")      // nothing can be written there now
        rule.mainClock.autoAdvance = true; worded("Share the report").performScrollTo().performClick(); try { var n = 0; while (m.toast == null && n++ < 40) { Thread.sleep(50); rule.waitForIdle() } } finally { d.delete() }; assertEquals("The report could not be written", m.toast) }
}
