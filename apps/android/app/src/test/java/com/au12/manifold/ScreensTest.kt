package com.au12.manifold

import android.graphics.Bitmap
import android.graphics.Canvas
import android.os.Looper
import android.view.View
import androidx.compose.foundation.Image
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.runtime.snapshots.Snapshot
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.platform.LocalView
import androidx.compose.ui.platform.LocalInspectionMode
import androidx.compose.ui.test.getBoundsInRoot
import androidx.compose.ui.test.hasContentDescription
import androidx.compose.ui.test.isSelected
import androidx.compose.ui.test.junit4.createComposeRule
import androidx.compose.ui.test.onAllNodesWithText
import androidx.compose.ui.test.onNodeWithContentDescription
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.performTouchInput
import androidx.compose.ui.test.swipe
import androidx.compose.ui.unit.IntSize
import androidx.compose.ui.unit.dp
import androidx.core.graphics.Insets
import androidx.core.view.ViewCompat
import androidx.core.view.WindowInsetsCompat
import com.au12.manifold.ui.DriveScreen
import com.au12.manifold.ui.ManifoldTheme
import com.au12.manifold.ui.Stage
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.RobolectricTestRunner
import org.robolectric.RuntimeEnvironment
import org.robolectric.Shadows.shadowOf
import org.robolectric.annotation.Config
import org.robolectric.annotation.GraphicsMode
import java.io.File

/** Opens every screen at the sizes people hold. With -Pshots=<folder> each one is saved as a picture . */
@RunWith(RobolectricTestRunner::class) @GraphicsMode(GraphicsMode.Mode.NATIVE) @Config(sdk = [36])
class ScreensTest {
    @get:Rule val rule = createComposeRule()
    private lateinit var m: Machine; private lateinit var root: View; private var engine by mutableStateOf<ImageBitmap?>(null)
    init { System.loadLibrary("manifold") }

    /** The whole app, or with a [stage] only the engine's own screen, which then says where it wants the engine. */
    private fun open(stage: Stage? = null) {
        val app = RuntimeEnvironment.getApplication(); app.getSharedPreferences("s", 0).edit().clear().commit()
        m = Machine(Garage(app.assets.open("phone.json").bufferedReader().readText()), Store(app.getSharedPreferences("s", 0)), app.cacheDir, Buzz(null)); m.choose(m.garage["vw-cc"]!!, 0); m.mic(0); m.lever(0); Core.set(Core.LEVER, 0.0); m.pace(1.0); m.setting { detail = 1 }; m.reset()
        rule.setContent { CompositionLocalProvider(LocalInspectionMode provides true) { ManifoldTheme { root = LocalView.current.rootView; if (stage != null) DriveScreen(m, stage) {} else App(m, false, {}, {}) { engine?.let { Image(it, null, Modifier.fillMaxSize(), contentScale = ContentScale.FillBounds) } } } } }; rule.mainClock.autoAdvance = false; go()
    }
    private fun turn() { Snapshot.sendApplyNotifications(); rule.mainClock.advanceTimeBy(50); shadowOf(Looper.getMainLooper()).idle() }
    /** Half a second of the app's life. */
    private fun go(seconds: Double = 0.5) { repeat((seconds * 20).toInt()) { step() } }
    /** A twentieth of a second of it. What blinks goes by the clock on the wall, so whoever counts blinks says what time it is, or a slow computer sees others than a fast one. */
    private fun step(at: Double = System.nanoTime() / 1e9) { Core.pump(2400); Core.tick(0.05); rule.runOnUiThread { m.frame(at) }; turn() }
    /** The walk through the simulation runs by the clock on the wall, and only while it is drawn. */
    private fun watch(seconds: Double) { val from = System.nanoTime(); var made = 0.0; while (made < seconds) { val now = (System.nanoTime() - from) / 1e9; Core.pump(((now - made) * 48000).toInt()); Core.tick((now - made).coerceAtMost(0.1)); made = now; rule.runOnUiThread { m.frame() }; turn(); drawn().recycle(); Thread.sleep(8) } }
    private fun tap(says: String) { rule.onNodeWithContentDescription(says).performClick(); go() }
    /** Something further down the page. Scrolling needs the clock to run by itself. */
    private fun press(says: String) { rule.mainClock.autoAdvance = true; rule.onNodeWithText(says).performScrollTo(); rule.mainClock.autoAdvance = false; rule.onNodeWithText(says).performClick() }
    private fun tapText(says: String) { rule.onNodeWithText(says).performClick(); go() }
    /** The instruments are pages beside each other. */
    private fun next(on: String) { val far = root.width * 0.3f; rule.onNodeWithText(on, substring = true).performTouchInput { swipe(center, center - Offset(far, 0f), 120) }; go(1.0) }
    private fun sees(text: String) = assertTrue("\"$text\" is on the screen", rule.onAllNodesWithText(text, substring = true).fetchSemanticsNodes().isNotEmpty())
    /** The list of engines opens where the whole card of yours is in view, as far as the screen is high enough for one. */
    private fun mine() { val card = rule.onNode(isSelected() and hasContentDescription(m.car.name)).fetchSemanticsNode(); val seen = card.boundsInRoot.height; assertTrue("${m.car.name}: $seen of ${card.size.height} in view", seen > card.size.height - 2) }
    private fun drawn(): Bitmap = Bitmap.createBitmap(root.width, root.height, Bitmap.Config.ARGB_8888).also { b -> rule.runOnUiThread { root.draw(Canvas(b)) } }
    /** The whole screen as a picture. The engine in it is drawn by the app's own renderer, on the computer's OpenGL. */
    private fun shot(name: String) {
        val to = System.getProperty("shots").orEmpty(); if (to.isEmpty()) return; val w = root.width; val h = root.height; val album = name.startsWith("app-")
        // A phone shows sixty pictures a second, each with a trace of the ones before. The README shows what a phone shows.
        var px = Bench.picture(w, h); if (album) repeat(10) { Core.pump(800); Core.tick(1.0 / 60); rule.runOnUiThread { m.frame() }; px = Bench.picture(w, h) }
        engine = Bitmap.createBitmap(px, w, h, Bitmap.Config.ARGB_8888).asImageBitmap(); turn()
        val b = drawn(); File(to).mkdirs(); File(to, if (album) "$name.jpg" else "$name.png").outputStream().use { b.compress(if (album) Bitmap.CompressFormat.JPEG else Bitmap.CompressFormat.PNG, 86, it) }; b.recycle(); System.gc()        // a computer does not count what the pictures hold outside the heap, as a phone does
    }

    private fun everything(size: String) {
        open(); rule.runOnUiThread { m.openTour() }; go(0.1); watch(1.2); sees("Just physics"); shot("$size-0-tour-0"); tapText("Skip"); assertFalse("skipped, it stays off", m.on); sees("START"); shot("$size-1-cold"); tapText("How the sound is made")
        for (i in 1..Machine.LIVE) { tapText(when (i) { 1 -> "Start the engine"; 2 -> "Slow it down"; else -> "Next" }); watch(when (i) { 1 -> 2.5; 7 -> 5.0; else -> 2.2 }); sees(listOf("You are hearing math", "Intake", "Compression", "Combustion", "Exhaust", "Shaped by the exhaust", "Pulses become a note", "Now change the engine")[i - 1]); shot("$size-0-tour-$i") }
        rule.runOnUiThread { m.pedals(1.0, 0.0) }; watch(1.5); assertTrue("the gas is yours", m[S.RPM] > 3500); tapText("Remove muffler"); watch(0.6); assertTrue(m.flipped); shot("$size-0-tour-8-open"); tapText("Put it back"); assertFalse(m.flipped)
        for (i in Machine.BOOST until Machine.PAGES) { tapText(if (i == Machine.BOOST) "Next: turbos" else "Next"); watch(if (i == 13) 7.0 else 2.5); sees(listOf("A turbo runs on exhaust", "Why it whistles", "Lift off the gas", "Driven by a belt", "Why it whines", "Lift, and it hushes")[i - Machine.BOOST]); shot("$size-0-tour-$i") }
        tapText("Supercharger only"); watch(0.5); assertTrue(m.flipped); tapText("Start driving"); go(1.0); assertTrue("it goes on running", m.on && m[S.RPM] < 3500 && m.store.toured); tap("Stop the engine"); go(3.0); assertFalse(m.on)
        tap("Start the engine"); go(2.0); assertTrue(m.on); rule.onNodeWithContentDescription("Brake").assertExists(); shot("$size-2-drive"); rule.runOnUiThread { m.pedals(1.0, 0.0) }; go(2.5); assertTrue(m[S.RPM] > 4000); shot("$size-2-flat-out")
        if (size == "phone" || size == "small") { next("rpm"); sees("torque"); next("torque"); shot("$size-2-order"); next("Firing order"); sees("Fires at"); shot("$size-2-spectrum"); next("Fires at"); sees("bar at the peak"); shot("$size-2-pressure") } else if (size == "sideways") { next("rpm"); next("torque"); rule.onNodeWithContentDescription("Firing order ${m.car.order}").assertExists(); shot("$size-2-order") } else sees("Firing order"); rule.runOnUiThread { m.pedals(0.0, 0.0) }; go(1.0)
        tap("Where you listen from"); sees("Tunnel"); tapText("Cabin"); assertEquals(2, m.mic); shot("$size-3-listen"); tap("Slow motion"); assertTrue("one tap slows it", m.pace < 0.2); m.pace(0.02); go(); sees("50 times slower"); shot("$size-4-slow"); tapText("1/1000"); sees("1,000 times slower"); assertEquals(0.001, m.pace, 1e-9); tapText("Back to real time"); tap("Slow motion"); tap("View: engine"); assertEquals(1, m.view); go(2.0); shot("$size-4-exhaust"); tap("View: exhaust"); go(2.0); shot("$size-4-apart"); tap("View: taken apart"); assertEquals(0, m.view)
        tapText("M"); assertEquals(2, m.lever); tap("Shift up"); shot("$size-5-manual"); sees("ESC on"); tap("ESC"); sees("ESC off"); assertFalse("the tyres may spin", m.store.traction); shot("$size-5-esc-off"); tapText("N"); tap("ESC"); sees("ESC on"); assertTrue(m.store.traction)
        tap("Let it drive by itself"); go(1.0); sees("Drives by itself"); tapText("D"); assertFalse("the lever takes over", m.demo); sees("Shifts by itself"); rule.runOnUiThread { m.lever(0) }; go()
        tap("Exhaust and engine"); sees("Muffler"); go(3.0); shot("$size-6-build"); press("Straight pipe"); go(3.0); assertTrue(m.car.changes(m.build) > 0); shot("$size-7-straight"); tapText("Engine"); sees("Power, against stock"); shot("$size-8-tune"); tap("Done")
        tap("${m.car.name}. Choose an engine"); sees("Search"); mine(); shot("$size-9-garage"); for (id in listOf("ferrari-458", "fart")) { rule.runOnUiThread { m.page = Page.DRIVE; m.choose(m.garage[id]!!) }; go(); rule.runOnUiThread { m.page = Page.GARAGE }; go(); mine() }; tap("Surprise me"); assertEquals(Page.DRIVE, m.page)
        tap("Guess the engine"); sees("Today's five"); shot("$size-10-quiz"); tapText("Easy ten"); go(1.5); sees("Which engine is this?"); shot("$size-11-question"); rule.runOnIdle { m.quizAnswer(m.ear(Q.ANSWER)) }; go(); sees("Right"); shot("$size-12-answer"); repeat(9) { rule.runOnIdle { m.quizNext(); m.quizAnswer(m.quiz[Q.OPTION.ordinal]) } }; rule.runOnIdle { m.quizNext() }; go(); sees("of 10"); shot("$size-13-result"); press("Back to the engine"); go()
        tap("Settings"); for (page in listOf("Sound", "Picture", "Driving", "Your builds", "Help and support", "Activity", "About")) { if (page == "Sound") shot("$size-14-settings"); press(page); go(); shot("$size-15-${page.lowercase().replace(' ', '-')}"); tap("Settings") }
        tap("Back to the engine"); assertEquals(Page.DRIVE, m.page)
        car("hellcat", 1, 1.0, 0.0); var lit = 0; var slip = 0f; val from = System.nanoTime() / 1e9; repeat(40) { step(from + it * 0.05); if (m[S.ESC_LIT] > 0.5f && lit++ == 0) shot("$size-5-esc"); slip = maxOf(slip, m[S.SLIP]) }; sees("ESC is easing the throttle"); assertTrue("lit in $lit of 40 frames, slip $slip", lit in 3..37 && slip < 0.2f); rule.runOnUiThread { m.pedals(0.0, 0.0) }
        val speed = if (m.store.mph) "mph" else "km/h"; car("vw-cc", 0, 0.0, 0.5); sees(speed); car("chainsaw", 0, 0.5, 1.0); sees("rpm"); for (no in listOf(speed, "gear", "ESC on")) assertTrue("a chainsaw has no $no", rule.onAllNodesWithText(no).fetchSemanticsNodes().isEmpty()); shot("$size-16-no-gears"); rule.runOnUiThread { m.pedals(0.0, 0.0) }
    }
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
        // What opens above the tools leaves room for the engine too, and doesn't lie over it.
        for (open in listOf("Where you listen from", "Slow motion")) { tap(open); val room = stage.room(m.panel, IntSize(root.width, root.height), d); assertTrue("$open leaves $room above ${stage.bottom / d}", room[5] > 110 && room[3] + room[5] <= stage.bottom / d + 1 && room[2] > name.right.value - 1) }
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

/** Only in the library that is built for a computer. */
object Bench { external fun picture(w: Int, h: Int): IntArray }
