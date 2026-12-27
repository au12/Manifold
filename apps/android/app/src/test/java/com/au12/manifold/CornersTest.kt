package com.au12.manifold

import androidx.compose.ui.semantics.SemanticsActions
import androidx.compose.ui.semantics.SemanticsProperties
import androidx.compose.ui.test.SemanticsMatcher
import androidx.compose.ui.test.SemanticsNodeInteraction
import androidx.compose.ui.test.assertIsNotSelected
import androidx.compose.ui.test.assertIsOff
import androidx.compose.ui.test.assertIsOn
import androidx.compose.ui.test.assertIsSelected
import androidx.compose.ui.test.getBoundsInRoot
import androidx.compose.ui.test.hasText
import androidx.compose.ui.test.isSelectable
import androidx.compose.ui.test.isSelected
import androidx.compose.ui.test.onNodeWithContentDescription
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.performSemanticsAction
import androidx.compose.ui.text.TextLayoutResult
import androidx.core.graphics.Insets
import androidx.core.view.ViewCompat
import androidx.core.view.WindowInsetsCompat
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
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
    private fun named(says: String) = rule.onNodeWithContentDescription(says); private fun worded(says: String, substring: Boolean = false) = rule.onNodeWithText(says, substring = substring)
    /** All of it is on the screen, and large enough for a finger. */
    private fun whole(what: String, it: SemanticsNodeInteraction, least: Float = 44f) { val n = it.fetchSemanticsNode(); val d = root.resources.displayMetrics.density; val b = n.boundsInRoot
        assertTrue("$what: ${b.width / d} by ${b.height / d} of ${n.size.width / d} by ${n.size.height / d} to be seen", b.width > n.size.width - 2 && b.height > n.size.height - 2 && b.width / d >= least && b.height / d >= least) }
    private fun apart(a: String, b: String) { val x = named(a).getBoundsInRoot(); val y = named(b).getBoundsInRoot(); assertTrue("$a $x lies over $b $y", x.right <= y.left || y.right <= x.left || x.bottom <= y.top || y.bottom <= x.top) }

    // ---- half a screen ------------------------------------------------------------------------------------------------------
    /** Two apps share the screen: low, and too narrow for what a phone on its side has beside each other. */
    private fun half(size: String) {
        open(); shot("$size-cold"); whole("start", named("Start the engine")); whole("the walk", worded("How the sound is made")); rule.runOnUiThread { m.start() }; go(2.0); shot("$size-drive"); val name = "${m.car.name}. Choose an engine"; val tools = listOf("Exhaust and engine", "View: engine", "Where you listen from", "Slow motion", "Let it drive by itself", "Record the sound")
        for (says in tools + listOf(name, "Settings", "Guess the engine", "Gas", "Brake", "Stop the engine", "ESC")) whole(says, named(says)); for (l in listOf("N", "D", "M")) whole(l, worded(l), 32f); for (t in tools) for (p in listOf("Gas", "Brake", name)) apart(t, p)
        tap("Where you listen from"); shot("$size-listen"); whole("volume", named("Volume"), 30f); sees("Tunnel"); apart("Volume", name); whole("tool", named("Slow motion")); tap("Slow motion"); shot("$size-slow"); sees("Real time"); tap("Slow motion"); m.pace(1.0); whole("gas", named("Gas"))
        tap("Exhaust and engine"); go(1.0); shot("$size-build"); whole("done", named("Done")); whole("rev", named("Hold to rev")); tap("Done")
        rule.runOnUiThread { m.openQuiz(); m.quizBegin(1) }; go(); shot("$size-question"); for (k in 0 until 6) { val c = m.garage.cars[m.quiz[Q.OPTION.ordinal + k]]; whole(c.short, worded(c.short), 0f) }; whole("rev", named("Hold to rev")); rule.runOnUiThread { m.quizAnswer(m.ear(Q.ANSWER)) }; go(); shot("$size-answer"); rule.runOnUiThread { m.quizLeave(true) }; go()
    }
    @Test @Config(qualifiers = "w393dp-h400dp-port-xhdpi") fun halfAScreen() = half("half")
    @Test @Config(qualifiers = "w426dp-h393dp-land-xhdpi") fun halfAScreenSideways() = half("half-sideways")

    // ---- the quiz -----------------------------------------------------------------------------------------------------------
    /** The clock and the swipe line of a real phone, and a camera at its right end. Compose forgets them when every page that asked is gone, so each new page is told again. */
    private fun bars() { val d = root.resources.displayMetrics.density; val b = (24 * d).toInt(); val all = WindowInsetsCompat.Builder().setInsets(WindowInsetsCompat.Type.statusBars(), Insets.of(0, b, 0, 0)).setInsets(WindowInsetsCompat.Type.navigationBars(), Insets.of(0, 0, 0, b)).setInsets(WindowInsetsCompat.Type.displayCutout(), Insets.of(0, 0, (44 * d).toInt(), 0)).build()
        rule.runOnUiThread { ViewCompat.dispatchApplyWindowInsets(root, all) }; turn(); drawn().recycle() }
    /** Nothing has to be scrolled to on a phone on its side. */
    private fun sidewaysQuiz(size: String) {
        open(); rule.runOnUiThread { m.openQuiz() }; go(); bars(); go(); shot("$size-quiz"); for (mode in listOf("Today's five", "Easy ten", "Hard ten", "Endless")) whole(mode, worded(mode))
        tapText("Easy ten"); bars(); go(); shot("$size-question"); for (k in 0 until 6) { val c = m.garage.cars[m.quiz[Q.OPTION.ordinal + k]]; whole(c.short, worded(c.short), 0f) }; whole("rev", named("Hold to rev")); whole("again", named("Play it again")); whole("hint", worded("Hint"))
        rule.runOnUiThread { m.quizAnswer(m.ear(Q.ANSWER)); m.quizNext(); m.quizHint(); m.quizAnswer(m.ear(Q.ANSWER)); repeat(8) { m.quizNext(); m.quizAnswer((0 until 6).map { m.quiz[Q.OPTION.ordinal + it] }.first { it != m.ear(Q.ANSWER) }) }; m.quizNext() }; go(); bars(); go(); shot("$size-result"); whole("marks", named("1 right, 1 with a hint, 8 wrong"), 20f); whole("score", worded("2 of 10"), 20f); for (b in listOf("Share the result", "Play again", "Back to the engine")) whole(b, worded(b))
    }
    @Test @Config(qualifiers = "w800dp-h360dp-land-xhdpi") fun theQuizSideways() = sidewaysQuiz("sideways")
    @Test @Config(qualifiers = "w640dp-h360dp-land-xhdpi") fun theQuizOnASmallPhoneSideways() = sidewaysQuiz("small-sideways")
    @Test fun todaysFiveIsPlayedOnce() { open(); tap("Guess the engine"); tapText("Today's five"); assertEquals(1, m.asked); rule.runOnUiThread { repeat(5) { m.quizAnswer(m.ear(Q.ANSWER)); m.quizNext() }; m.quizLeave(false) }; go()
        sees("Played today: 5 of 5"); tapText("Today's five"); assertEquals("no second round with the answers known", 0, m.asked); sees("A new set comes tomorrow"); shot("phone-quiz-played"); m.toast = null; tapText("Easy ten"); assertEquals(1, m.asked) }

    // ---- large text ---------------------------------------------------------------------------------------------------------
    /** Every word on the screen is whole. Only names and facts of an engine may be shortened. */
    private fun uncut(where: String) { val names = m.garage.cars.flatMap { listOf(it.name, it.short, it.facts, "${it.code} · ${it.layout}", it.layout, it.note, it.blurb) }.toSet(); val cut = mutableListOf<String>()
        for (n in rule.onAllNodes(SemanticsMatcher.keyIsDefined(SemanticsActions.GetTextLayoutResult), useUnmergedTree = true).fetchSemanticsNodes()) { val r = mutableListOf<TextLayoutResult>(); n.config[SemanticsActions.GetTextLayoutResult].action!!(r); for (t in r) { val says = t.layoutInput.text.text; if (says !in names && (t.multiParagraph.didExceedMaxLines || t.size.height < t.multiParagraph.height - 1 || (0 until t.lineCount).any { t.isLineEllipsized(it) || t.getLineRight(it) - t.getLineLeft(it) > t.size.width + 1 })) cut += says } }
        assertTrue("$where cuts $cut", cut.isEmpty()) }
    private fun large(size: String, scale: Float) {
        RuntimeEnvironment.setFontScale(scale); val k = "$size-x$scale"; open(); rule.runOnUiThread { m.openTour() }; go(0.2); shot("$k-tour-0"); uncut("the walk's first page"); for (i in listOf(3, 8, 11, 13)) { rule.runOnUiThread { m.tour(i) }; go(0.2); shot("$k-tour-$i"); uncut("page $i of the walk") }; rule.runOnUiThread { m.leaveTour() }; go()
        shot("$k-drive"); uncut("driving"); rule.runOnUiThread { m.lever(2); m.setting { mph = true }; m.mic(1) }; go(); shot("$k-manual"); uncut("shifting by hand in the engine bay"); rule.runOnUiThread { m.mic(0); m.lever(0); m.setting { mph = false } }
        rule.runOnUiThread { m.choose(m.garage.cars.maxBy { it.redline }) }; go(); rule.runOnUiThread { m.pedals(1.0, 0.0) }; go(2.0); uncut("${m[S.RPM]} rpm"); rule.runOnUiThread { m.pedals(0.0, 0.0); m.choose(m.garage["vw-cc"]!!) }; go()
        for ((panel, what) in listOf(Panel.LISTEN to "listen", Panel.SLOW to "slow", Panel.BUILD to "build")) { rule.runOnUiThread { m.open(panel); if (panel == Panel.SLOW) m.pace(0.001) }; go(1.0); shot("$k-$what"); uncut(what); rule.runOnUiThread { m.open(panel); m.pace(1.0) }; go() }
        rule.runOnUiThread { m.openQuiz() }; go(); shot("$k-quiz"); uncut("the quiz"); rule.runOnUiThread { m.quizBegin(1) }; go(); shot("$k-question"); uncut("a question"); rule.runOnUiThread { repeat(10) { m.quizAnswer(m.ear(Q.ANSWER)); m.quizNext() } }; go(); shot("$k-result"); uncut("the result"); rule.runOnUiThread { m.quizLeave(true); m.page = Page.SETTINGS }; go(); shot("$k-settings"); uncut("the settings"); rule.runOnUiThread { m.page = Page.DRIVE }; go()
    }
    @Test @Config(qualifiers = "w360dp-h640dp-port-xhdpi") fun textAThirdLarger() = large("small", 1.3f)
    @Test @Config(qualifiers = "w360dp-h640dp-port-xhdpi") fun textTwiceAsLarge() = large("small", 2f)
    @Test @Config(qualifiers = "w800dp-h360dp-land-xhdpi") fun textTwiceAsLargeSideways() = large("sideways", 2f)

    // ---- build ---------------------------------------------------------------------------------------------------------------
    private fun change() = m.car.changes(m.build)
    /** Whatever is chosen can be seen: after a tap, on the other tab, opened again, and back to stock. And that can be undone. */
    @Test @Config(qualifiers = "w360dp-h640dp-port-xhdpi") fun whatIsChosenIsInView() {
        open(); tap("Start the engine"); tap("Exhaust and engine"); go(); press("Straight pipe"); go(); whole("tapped", worded("Straight pipe"), 40f); tapText("Engine"); go(); rule.onNode(hasText("Stock") and isSelected()).let { whole("the other tab", it) }; val pipes = m.car.presets.first { it.name == "Straight pipe" }.set.map { it.first }; val last = m.car.maps.last { it.set.none { (i, _) -> i in pipes } }; rule.runOnUiThread { m.fit(last) }; go(1.0); whole(last.name, rule.onNode(hasText(last.name) and isSelected()))
        tap("Done"); tap("Exhaust and engine"); go(); whole("opened again", rule.onNode(hasText("Straight pipe") and isSelected()), 40f); shot("small-chosen"); val left = worded("Straight pipe").getBoundsInRoot().left; worded("Straight pipe").performClick(); go(); assertEquals("a tap on one in view moves nothing", left, worded("Straight pipe").getBoundsInRoot().left)
        val had = change(); assertTrue(had > 1); tap("Back to stock"); go(1.0); assertEquals(0, change()); assertTrue(m.store.builds(m.garage.cars).isEmpty()); whole("stock", rule.onNode(hasText("Stock") and isSelected()), 40f); shot("small-undo"); tap("Bring your build back"); go(1.0); assertEquals(had, change()); assertEquals("kept as well", had, m.car.changes(m.store.build(m.car)))
        tap("Back to stock"); tap("Done"); tap("Exhaust and engine"); rule.onNodeWithContentDescription("Bring your build back").assertDoesNotExist()
        val open = worded("Nothing after the collector", substring = true); rule.mainClock.autoAdvance = true; worded("Material").performScrollTo(); open.performScrollTo(); rule.mainClock.autoAdvance = false; go(); val at = { open.fetchSemanticsNode().positionInRoot.x }; val stood = at(); open.performClick(); step(); assertEquals("nor when it takes the rows above it away", stood, at()); go(); assertEquals(stood, at())
    }

    // ---- what a screen reader is told ---------------------------------------------------------------------------------------
    @Test fun aScreenReaderKnowsWhatIsOn() {
        open(); tap("Start the engine"); go(1.0); rule.onNode(hasText("N") and isSelectable()).assertIsSelected(); worded("D").assertIsNotSelected(); val tool = { says: String -> named(says).fetchSemanticsNode().config[SemanticsProperties.StateDescription] }; assertEquals("Build", tool("Exhaust and engine")); tap("Where you listen from"); assertEquals("Outside, on", tool("Where you listen from")); rule.onNode(hasText("Outside") and isSelectable()).assertIsSelected()
        worded("Tunnel").assertIsOff().performClick(); go(); worded("Tunnel").assertIsOn(); assertTrue(m.tunnel); m.tunnel(false); tap("Where you listen from")
        // It can't hold a pedal, so the pedal holds itself for a moment.
        val idle = m[S.RPM]; named("Gas").performSemanticsAction(SemanticsActions.OnClick); go(1.5); assertTrue("${m[S.RPM]} from $idle", m[S.RPM] > 3000); go(4.0); assertTrue("and lets go: ${m[S.RPM]}", m[S.RPM] < 1500)
        named("Gas").performSemanticsAction(SemanticsActions.OnClick); go(0.5); tap("Settings"); go(3.0); assertEquals("also when the page is left", 0f, m[S.PEDAL]); tapText("Sound"); worded("Vibration", substring = true).assertIsOn()
    }
    @Test fun thePhonesOwnWishForLessMotion() { open(); assertFalse(m.store.calm); m.setting { still = true }; assertTrue("the phone decides", m.store.calm); m.setting { calm = false }; assertFalse("until you do", m.store.calm) }

    // ---- bad days -----------------------------------------------------------------------------------------------------------
    @Test fun aCrashIsToldOnce() { val app = RuntimeEnvironment.getApplication(); File(app.filesDir, "last-crash.txt").writeText(Crash.text("main", IllegalStateException("x"))); val says = "Manifold closed by itself last time"
        open(); tap("Settings"); tapText(says); worded("Report").assertExists(); tap("Settings"); worded(says).assertDoesNotExist(); assertNotNull("the report still has it", Crash.last(app)); File(app.filesDir, "last-crash.txt").writeText("another"); tap("Back to the engine"); tap("Settings"); sees(says) }
    @Test fun aFullPhoneStillHasHelp() { open(); val d = RuntimeEnvironment.getApplication().cacheDir; tap("Settings"); press("Help and support"); go(); d.deleteRecursively(); d.writeText("full")      // nothing can be written there now
        rule.mainClock.autoAdvance = true; worded("Share the report").performScrollTo().performClick(); try { var n = 0; while (m.toast == null && n++ < 40) { Thread.sleep(50); rule.waitForIdle() } } finally { d.delete() }; assertEquals("The report could not be written", m.toast) }
}
