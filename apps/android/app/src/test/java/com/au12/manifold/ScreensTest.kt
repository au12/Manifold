package com.au12.manifold

import android.os.Looper
import androidx.compose.runtime.snapshots.Snapshot
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.test.getBoundsInRoot
import androidx.compose.ui.test.onAllNodesWithText
import androidx.compose.ui.test.onNodeWithContentDescription
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.performFirstLinkClick
import androidx.compose.ui.test.performTouchInput
import androidx.compose.ui.test.swipe
import androidx.compose.ui.unit.IntSize
import androidx.compose.ui.unit.dp
import androidx.core.graphics.Insets
import androidx.core.view.ViewCompat
import androidx.core.view.WindowInsetsCompat
import com.au12.manifold.ui.Stage
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.RobolectricTestRunner
import org.robolectric.Shadows.shadowOf
import org.robolectric.annotation.Config
import org.robolectric.annotation.GraphicsMode

/** Opens every screen at the sizes people hold. With -Pshots=<folder> each one is saved as a picture . */
@RunWith(RobolectricTestRunner::class) @GraphicsMode(GraphicsMode.Mode.NATIVE) @Config(sdk = [36])
class ScreensTest : Screens() {
    private fun everything(size: String) {
        open(); rule.runOnUiThread { m.openTour() }; go(0.1); watch(1.2); sees("Just physics"); shot("$size-0-tour-0"); tapText("Skip"); assertFalse("skipped, it stays off", m.on); sees("START"); shot("$size-1-cold"); tapText("How the sound is made")
        val heads = List(Machine.PAGES) { Core.text(Core.SHOW_HEAD, it.toDouble()) }; val turn = { i: Int, wait: Double -> tapText(when (i) { 1 -> "Start the engine"; 2 -> "Slow it down"; Machine.BOOST -> "Next: turbos"; else -> "Next" }); watch(wait); assertEquals("no page turns this soon", i, m.tour); sees(heads[i]); shot("$size-0-tour-$i") }
        for (i in 1..Machine.LIVE) turn(i, if (i == 7) 5.0 else 2.2); assertTrue(size, heads[2] == "Intake" && heads[Machine.BOOST] == "Inside a turbo")
        rule.runOnUiThread { m.pedals(1.0, 0.0) }; watch(1.5); assertTrue("the gas is yours", m[S.RPM] > 3500); tapText("Remove muffler"); watch(0.6); assertTrue(m.flipped); shot("$size-0-tour-8-open"); tapText("Put it back"); assertFalse(m.flipped)
        for (i in Machine.BOOST until Machine.PAGES) turn(i, if (i == 14) 7.0 else 2.5)
        tapText("Supercharger only"); watch(0.5); assertTrue(m.flipped); tapText("Start driving"); go(1.0); assertTrue("it goes on running", m.on && m[S.RPM] < 3500 && m.store.toured); tap("Stop the engine"); go(3.0); assertFalse(m.on)
        tap("Start the engine"); go(2.0); assertTrue(m.on); rule.onNodeWithContentDescription("Brake").assertExists(); shot("$size-2-drive"); rule.runOnUiThread { m.pedals(1.0, 0.0) }; go(2.5); assertTrue(m[S.RPM] > 4000); shot("$size-2-flat-out")
        if (size == "phone" || size == "small") { next("rpm"); sees("torque"); next("torque"); shot("$size-2-order"); next("Firing order"); sees("Fires at"); shot("$size-2-spectrum"); next("Fires at"); sees("bar at the peak"); shot("$size-2-pressure") } else if (size == "sideways") { next("rpm"); next("torque"); rule.onNodeWithContentDescription("Firing order ${m.car.order}").assertExists(); shot("$size-2-order") } else sees("Firing order"); rule.runOnUiThread { m.pedals(0.0, 0.0) }; go(1.0)
        tap("Where you listen from"); sees("Tunnel"); tapText("Cabin"); assertEquals(2, m.mic); shot("$size-3-listen"); rule.runOnUiThread { Core.pinch(2.5) }; tap("Slow motion"); assertTrue("one tap slows it", m.pace < 0.2); go(1.0); assertTrue("it stays as close as you came: ${m.hint}", "glow in the pipes" in m.hint); rule.runOnUiThread { Core.pinch(0.4) }; m.pace(0.02); go(); sees("50 times slower"); shot("$size-4-slow"); tapText("1/1000"); sees("1,000 times slower"); assertEquals(0.001, m.pace, 1e-9); tapText("Real time"); tap("Slow motion"); tap("View: engine"); assertEquals(1, m.view); go(2.0); shot("$size-4-exhaust"); tap("View: exhaust"); go(2.0); shot("$size-4-apart"); tap("View: taken apart"); assertEquals(0, m.view)
        tapText("M"); assertEquals(2, m.lever); tap("Shift up"); shot("$size-5-manual"); sees("ESC on"); tap("ESC"); sees("ESC off"); assertFalse("the tires may spin", m.store.traction); shot("$size-5-esc-off"); tapText("N"); tap("ESC"); sees("ESC on"); assertTrue(m.store.traction)
        tap("Let it drive by itself"); go(1.0); sees("Drives by itself"); tapText("D"); assertFalse("the lever takes over", m.demo); sees("Shifts by itself"); rule.runOnUiThread { m.lever(0) }; go()
        tap("Exhaust and engine"); sees("Muffler"); go(3.0); shot("$size-6-build"); press("Straight pipe"); go(3.0); assertTrue(m.car.changes(m.build) > 0); shot("$size-7-straight"); tapText("Engine"); sees("Power, against stock"); shot("$size-8-tune"); tap("Done")
        tap("${m.car.name}. Choose an engine"); sees("Search"); mine(); shot("$size-9-garage"); for (id in listOf("ferrari-458", "fart")) { rule.runOnUiThread { m.page = Page.DRIVE; m.choose(m.garage[id]!!) }; go(); rule.runOnUiThread { m.page = Page.GARAGE }; go(); mine() }; tap("Surprise me"); assertEquals(Page.DRIVE, m.page)
        tap("Guess the engine"); sees("Today's five"); shot("$size-10-quiz"); tapText("Easy ten"); go(1.5); sees("Which engine is this?"); shot("$size-11-question"); rule.runOnIdle { m.quizAnswer(m.ear(Q.ANSWER)) }; go(); sees("Right"); shot("$size-12-answer"); repeat(9) { rule.runOnIdle { m.quizNext(); m.quizAnswer(m.quiz[Q.OPTION.ordinal]) } }; rule.runOnIdle { m.quizNext() }; go(); sees("of 10"); shot("$size-13-result"); press("Back to the engine"); go()
        tap("Settings"); for (page in listOf("Sound", "Picture", "Driving", "Your builds", "Help and support", "Activity", "About")) { if (page == "Sound") shot("$size-14-settings"); press(page); go(); shot("$size-15-${page.lowercase().replace(' ', '-')}"); tap("Settings") }
        tap("Back to the engine"); assertEquals(Page.DRIVE, m.page)
        car("hellcat", 1, 1.0, 0.0); var lit = 0; var slip = 0f; val from = System.nanoTime() / 1e9; repeat(40) { step(from + it * 0.05); if (m[S.ESC_LIT] > 0.5f && lit++ == 0) shot("$size-5-esc"); slip = maxOf(slip, m[S.SLIP]) }; sees("ESC is easing the throttle"); assertTrue("lit in $lit of 40 frames, slip $slip", lit in 3..37 && slip < 0.2f); rule.runOnUiThread { m.pedals(0.0, 0.0) }
        val speed = if (m.store.mph) "mph" else "km/h"; car("vw-cc", 0, 0.0, 0.5); sees(speed); car("chainsaw", 0, 0.5, 1.0); sees("rpm"); for (no in listOf(speed, "gear", "ESC on")) assertTrue("a chainsaw has no $no", rule.onAllNodesWithText(no).fetchSemanticsNodes().isEmpty()); shot("$size-16-no-gears"); rule.runOnUiThread { m.pedals(0.0, 0.0) }
    }
    /** What the walk does with a finger, a term, the clock and the back key. */
    private fun walk(size: String) {
        open(); val head = { i: Int -> Core.text(Core.SHOW_HEAD, i.toDouble()) }
        rule.runOnUiThread { m.openTour(); m.tour(2) }; watch(1.0); val next = rule.onNodeWithText("Next").getBoundsInRoot(); val text = rule.onNodeWithText("The intake valve opens", substring = true)
        text.performFirstLinkClick(); go(0.2); assertEquals(0, m.word); sees("The air and fuel a cylinder takes in"); assertEquals("nothing moves", next, rule.onNodeWithText("Next").getBoundsInRoot()); shot("$size-18-term"); rule.runOnUiThread { m.backward() }; go(0.2); assertEquals("back shuts what it says first", -1, m.word); assertEquals(2, m.tour); sees("The intake valve opens")
        val light = Bench.picture(root.width, root.height).count { it shr 8 and 255 > 110 }; assertTrue("the engine is drawn, also when the walk opens on this page: $light light pixels", light > 1500)
        assertEquals("golf-gti", m.shown.id); tap("Engine"); go(0.3); sees("Threes"); assertTrue(m.offered.none { it.id == "rx7-fd" || it.id == "fart" }); shot("$size-18-list"); val ktm = m.offered.first { it.id == "ktm-200" }; rule.onNodeWithText(ktm.name).performScrollTo().performClick(); watch(1.0); assertEquals("ktm-200", m.shown.id); assertEquals(2, m.tour); assertTrue("two strokes have ports", rule.onAllNodesWithText("crankcase", substring = true).fetchSemanticsNodes().isNotEmpty()); shot("$size-18-ktm")
        rule.runOnUiThread { m.tour(Machine.BOOST) }; watch(0.5); assertEquals("a turbo of its own", "golf-gti", m.shown.id); assertTrue(m.offered.all { it.id != "mini-r53" && it.id != "ktm-200" }); rule.runOnUiThread { m.tour(2); m.pick(m.garage["golf-gti"]!!) }; watch(1.0); assertEquals("golf-gti", m.shown.id)
        tap("Pause"); assertTrue(m.still); val at = m[S.SHOW_OVER]; watch(1.0); assertEquals("held still", at, m[S.SHOW_OVER], 1e-4f); tap("Go on"); watch(1.0); assertTrue("it goes on", m[S.SHOW_OVER] > at)
        val over = System.nanoTime() + 25e9; while (m.tour == 2 && System.nanoTime() < over) watch(0.5); assertEquals("the page turns by itself", 3, m.tour)
        val swipe = { by: Float -> rule.onNodeWithText(head(m.tour)).performTouchInput { swipe(center, center + Offset(by * density, 0f), 150) }; go(0.2) }
        swipe(-90f); assertEquals(4, m.tour); swipe(90f); assertEquals(3, m.tour); swipe(-20f); assertEquals(3, m.tour)
        tap("Chapter 3, The note"); assertEquals(6, m.tour); tapText("Next"); watch(1.0); assertEquals("no finger on it yet", -1f, m.slide); val slider = rule.onNodeWithContentDescription("Speed of the clock"); slider.performTouchInput { swipe(Offset(width * 0.3f, height / 2f), Offset(width * 0.95f, height / 2f), 200) }; watch(0.5); assertTrue("the clock is yours: ${m.slide}", m.slide > 0.8f && m.tour == 7); assertEquals(m.slide, m[S.SHOW_SLID], 0.05f); shot("$size-18-slid")
        tap("Close"); assertEquals(Page.DRIVE, m.page); assertEquals(7, m.store.tourAt); rule.runOnUiThread { m.openTour() }; go(0.2); sees("From the start"); shot("$size-18-again"); tapText("Go on: ${head(7)}"); assertEquals(7, m.tour); rule.runOnUiThread { m.openTour(Machine.BOOST) }; go(0.2); rule.runOnUiThread { m.backward() }; go(0.2); assertEquals("from Settings, back leads out", Page.DRIVE, m.page)
    }
    @Test @Config(qualifiers = "w393dp-h852dp-port-xhdpi") fun theWalk() = walk("phone")
    @Test @Config(qualifiers = "w800dp-h360dp-land-xhdpi") fun theWalkSideways() = walk("sideways")
    /** The pictures in the README. Retaken with npm run shots:phone. */
    private fun car(id: String, lever: Int, gas: Double, seconds: Double) { rule.runOnUiThread { m.choose(m.garage[id]!!); m.mic(0); m.lever(lever); m.pedals(gas, 0.0) }; go(seconds) }
    @Test @Config(qualifiers = "w393dp-h852dp-port-xhdpi") fun album() {
        open(); tap("Start the engine"); car("ferrari-458", 1, 1.0, 9.0); shot("app-drive")
        car("mazda-787b", 0, 1.0, 3.0); rule.runOnUiThread { m.pedals(0.0, 0.0) }; go(0.35); shot("app-rotary")
        car("bmw-m3-e46".takeIf { m.garage[it] != null } ?: "vw-cc", 0, 0.0, 2.0); rule.runOnUiThread { m.open(Panel.BUILD); m.fit(m.car.presets.first { it.name == "Straight pipe" }) }; go(3.0); rule.runOnUiThread { m.pedals(1.0, 0.0) }; go(2.0); shot("app-build"); rule.runOnUiThread { m.pedals(0.0, 0.0); m.reset(); m.open(Panel.BUILD) }
        car("wright-cyclone", 0, 0.8, 4.0); shot("app-radial"); rule.runOnUiThread { m.pedals(0.0, 0.0); m.page = Page.GARAGE }; go(); shot("app-garage")
        rule.runOnUiThread { m.page = Page.DRIVE; m.choose(m.garage["ferrari-458"]!!); m.openTour(); m.tour(4) }; watch(2.5); shot("app-tour"); rule.runOnUiThread { m.leaveTour() }; go()          // the engine outlives this test
    }
    @Test @Config(qualifiers = "w800dp-h360dp-land-xhdpi") fun albumSideways() { open(); tap("Start the engine"); car("ford-mustang-gt".takeIf { m.garage[it] != null } ?: "ferrari-458", 1, 1.0, 7.0); shot("app-sideways") }
    /** The fart engine has hints and a Build menu of its own. */
    private fun cushion(size: String) {
        open(); tap("Start the engine"); car("fart", 0, 0.0, 2.0); rule.runOnUiThread { m.pedals(0.0, 1.0) }; go(0.4); sees("Holding it in"); go(4.0); sees("This was a mistake. Let go of the brake"); shot("$size-17-holding")
        rule.runOnUiThread { m.pedals(1.0, 0.0) }; go(3.0); shot("$size-17-letting-go"); assertTrue(m[S.RPM] > 4000); rule.runOnUiThread { m.pedals(0.0, 0.0) }; go(1.0)
        tap("Exhaust and engine"); tapText("Engine"); sees("Loose seal"); press("Chili night"); go(1.0); sees("Lunch"); assertTrue(m.car.changes(m.build) > 0); shot("$size-17-build"); rule.runOnUiThread { m.reset() }; tap("Done")
    }
    @Test @Config(qualifiers = "w393dp-h852dp-port-xhdpi") fun theCushion() = cushion("phone")
    @Test @Config(qualifiers = "w800dp-h360dp-land-xhdpi") fun theCushionSideways() = cushion("sideways")
    /** Slow motion, close up: the thin blue front of a flame, which is in no other picture here, and hardly anything of the engine behind the instruments. */
    @Test @Config(qualifiers = "w393dp-h852dp-port-xhdpi") fun theFlameCloseUp() {
        open(); tap("Start the engine"); go(2.0); m.pace(0.005); Core.drag(-150.0, 0.0); Core.pinch(9.0); go(2.0)
        // Not every cylinder that fires is in the picture, so all four have their turn.
        val seen = mutableListOf<Int>(); val w = root.width; val h = root.height; val words = rule.onNodeWithText("rpm").getBoundsInRoot().top.value * root.resources.displayMetrics.density; var under = 0
        repeat(4) {
            val early = { m[S.DEG] % 180 in 6f..14f }; var n = 0; while (early() && n++ < 400) step(); while (!early() && n++ < 400) step(); assertTrue("a cylinder fires, 200 times slower", n < 400); val px = Bench.picture(w, h); var blue = 0
            for (y in 0 until h) for (x in 0 until w) { val c = px[y * w + x]; val r = c shr 16 and 255; val g = c shr 8 and 255; val b = c and 255; if (b > 150 && g * 100 < b * 62 && r * 100 < b * 50) blue++; if (y > words && maxOf(r, g, b) > 80) under++ }
            seen += blue; if (blue == seen.max()) shot("phone-4-fire")
        }
        println("close up: $seen pixels of blue flame, cylinder by cylinder, $under light ones behind the instruments"); assertTrue("the flame has its blue front: $seen pixels", seen.max() > w * h / 500); assertTrue("$under light pixels behind the instruments", under < w * h / 500); m.pace(1.0)
    }
    /** The controls and the Build panel slide in, and the engine makes room for them. It goes straight to its new place, without growing or shrinking too far on the way, also when the panel is shut before it has arrived. */
    private fun straight() {
        val stage = Stage(); open(stage); val room = { Offset(if (stage.right > 0) stage.right else root.width.toFloat(), if (stage.bottom > 0) stage.bottom else root.height.toFloat()) }; val rooms = mutableListOf<Offset>()
        for ((tap, pictures) in listOf("Start the engine" to 60, "Exhaust and engine" to 60, "Done" to 60, "Exhaust and engine" to 6, "Done" to 60)) {
            val a = room(); rule.onNodeWithContentDescription(tap).performClick(); val at = List(pictures) { Snapshot.sendApplyNotifications(); rule.mainClock.advanceTimeBy(16); shadowOf(Looper.getMainLooper()).idle(); room() }; val b = at.last(); rooms += b
            assertTrue("$tap: from $a to $at", at.all { it.x in minOf(a.x, b.x) - 1..maxOf(a.x, b.x) + 1 && it.y in minOf(a.y, b.y) - 1..maxOf(a.y, b.y) + 1 })
        }
        assertEquals("shut again", rooms[0], rooms[2]); assertEquals("shut before it was open", rooms[0], rooms[4]); assertFalse("the panel takes room", rooms[0] == rooms[1])
    }
    /** On a real phone the clock and the swipe line take their share. Held sideways, the controls still begin below the engine's name and the buttons beside it. */
    @Test @Config(qualifiers = "w800dp-h360dp-land-xhdpi") fun nothingCoversTheName() {
        val stage = Stage(); open(stage); val d = root.resources.displayMetrics.density; val bar = (24 * d).toInt()
        val bars = WindowInsetsCompat.Builder().setInsets(WindowInsetsCompat.Type.statusBars(), Insets.of(0, bar, 0, 0)).setInsets(WindowInsetsCompat.Type.navigationBars(), Insets.of(0, 0, 0, bar)).build()
        rule.runOnUiThread { ViewCompat.dispatchApplyWindowInsets(root, bars) }; turn(); drawn(); tap("Start the engine"); go(1.0)
        val name = rule.onNodeWithContentDescription("${m.car.name}. Choose an engine").getBoundsInRoot(); assertTrue("$name is under the clock", name.top >= 24.dp)
        for (under in listOf(rule.onNodeWithText("D"), rule.onNodeWithContentDescription("Stop the engine"))) assertTrue("${under.getBoundsInRoot()} touches $name", under.getBoundsInRoot().top >= name.bottom + 4.dp)
        // Listen opens above the tools and leaves room for the engine too, and doesn't lie over it. Slow leaves the engine where it was.
        val room = { stage.room(m.panel, IntSize(root.width, root.height), d) }; val before = room(); assertTrue("the engine has $before", before[5] > 110)
        tap("Where you listen from"); val up = room(); assertTrue("Listen leaves $up above ${stage.bottom / d}", up[5] > 110 && up[3] + up[5] <= stage.bottom / d + 1 && up[2] > name.right.value - 1)
        tap("Slow motion"); assertEquals("Slow keeps the engine's place", before, room()); tap("Slow motion"); assertEquals("and so does shutting it", before, room())
    }
    @Test @Config(qualifiers = "w393dp-h852dp-port-xhdpi") fun straightOnAPhone() = straight()
    @Test @Config(qualifiers = "w800dp-h360dp-land-xhdpi") fun straightSideways() = straight()
    @Test @Config(qualifiers = "w1280dp-h800dp-land-mdpi") fun straightOnATablet() = straight()
    @Test @Config(qualifiers = "w393dp-h852dp-port-xhdpi") fun phone() = everything("phone")
    @Test @Config(qualifiers = "w360dp-h640dp-port-xhdpi") fun small() = everything("small")
    @Test @Config(qualifiers = "w800dp-h360dp-land-xhdpi") fun sideways() = everything("sideways")
    @Test @Config(qualifiers = "w820dp-h1180dp-port-mdpi") fun tablet() = everything("tablet")
    @Test @Config(qualifiers = "w1280dp-h800dp-land-mdpi") fun tabletSideways() = everything("tablet-sideways")
}
