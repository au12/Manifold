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
import com.au12.manifold.ui.DriveScreen
import com.au12.manifold.ui.ManifoldTheme
import com.au12.manifold.ui.Stage
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.robolectric.RuntimeEnvironment
import org.robolectric.Shadows.shadowOf
import java.io.File

/** Opens the app's own screens on a computer, taps on them and takes their pictures. */
abstract class Screens {
    @get:Rule val rule = createComposeRule()
    protected lateinit var m: Machine; protected lateinit var root: View; private var engine by mutableStateOf<ImageBitmap?>(null)
    init { System.loadLibrary("manifold") }

    /** The whole app, or with a [stage] only the engine's own screen, which then says where it wants the engine. The simulation outlives a test, so whatever the last one had open is shut. */
    protected fun open(stage: Stage? = null) {
        val app = RuntimeEnvironment.getApplication(); app.getSharedPreferences("s", 0).edit().clear().commit()
        m = Machine(Garage(app.assets.open("phone.json").bufferedReader().readText()), Store(app.getSharedPreferences("s", 0)), app.cacheDir, Buzz(null)); if (m.asked != 0) m.quizLeave(true); Core.show(-1); Core.set(Core.COVERED, 0.0); m.choose(m.garage["vw-cc"]!!, 0); m.mic(0); m.lever(0); Core.set(Core.LEVER, 0.0); m.pace(1.0); m.setting { detail = 1 }; m.reset()
        rule.setContent { CompositionLocalProvider(LocalInspectionMode provides true) { ManifoldTheme { root = LocalView.current.rootView; if (stage != null) DriveScreen(m, stage) {} else App(m, false, {}, {}) { engine?.let { Image(it, null, Modifier.fillMaxSize(), contentScale = ContentScale.FillBounds) } } } } }; rule.mainClock.autoAdvance = false; go()
    }
    protected fun turn() { Snapshot.sendApplyNotifications(); rule.mainClock.advanceTimeBy(50); shadowOf(Looper.getMainLooper()).idle() }
    /** Half a second of the app's life. */
    protected fun go(seconds: Double = 0.5) { repeat((seconds * 20).toInt()) { step() } }
    /** A twentieth of a second of it. What blinks goes by the clock on the wall, so whoever counts blinks says what time it is, or a slow computer sees others than a fast one. */
    protected fun step(at: Double = System.nanoTime() / 1e9) { Core.pump(2400); Core.tick(0.05); rule.runOnUiThread { m.frame(at) }; turn() }
    /** The walk through the simulation runs by the clock on the wall, and only while it is drawn. */
    protected fun watch(seconds: Double) { val from = System.nanoTime(); var made = 0.0; while (made < seconds) { val now = (System.nanoTime() - from) / 1e9; Core.pump(((now - made) * 48000).toInt()); Core.tick((now - made).coerceAtMost(0.1)); made = now; rule.runOnUiThread { m.frame() }; turn(); drawn().recycle(); Thread.sleep(8) } }
    protected fun tap(says: String) { rule.onNodeWithContentDescription(says).performClick(); go() }
    /** Something further down the page. Scrolling needs the clock to run by itself. */
    protected fun press(says: String) { rule.mainClock.autoAdvance = true; rule.onNodeWithText(says).performScrollTo(); rule.mainClock.autoAdvance = false; rule.onNodeWithText(says).performClick() }
    protected fun tapText(says: String) { rule.onNodeWithText(says).performClick(); go() }
    /** The instruments are pages beside each other. */
    protected fun next(on: String) { val far = root.width * 0.3f; rule.onNodeWithText(on, substring = true).performTouchInput { swipe(center, center - Offset(far, 0f), 120) }; go(1.0) }
    protected fun sees(text: String) = assertTrue("\"$text\" is on the screen", rule.onAllNodesWithText(text, substring = true).fetchSemanticsNodes().isNotEmpty())
    /** The list of engines opens where the whole card of yours is in view, as far as the screen is high enough for one. */
    protected fun mine() { val card = rule.onNode(isSelected() and hasContentDescription(m.car.name)).fetchSemanticsNode(); val seen = card.boundsInRoot.height; assertTrue("${m.car.name}: $seen of ${card.size.height} in view", seen > card.size.height - 2) }
    protected fun drawn(): Bitmap = Bitmap.createBitmap(root.width, root.height, Bitmap.Config.ARGB_8888).also { b -> rule.runOnUiThread { root.draw(Canvas(b)) } }
    /** The whole screen as a picture. The engine in it is drawn by the app's own renderer, on the computer's OpenGL. */
    protected fun shot(name: String) {
        val to = System.getProperty("shots").orEmpty(); if (to.isEmpty()) { System.gc(); return }; val w = root.width; val h = root.height; val album = name.startsWith("app-")
        // A phone shows sixty pictures a second, each with a trace of the ones before. The README shows what a phone shows.
        var px = Bench.picture(w, h); if (album) repeat(10) { Core.pump(800); Core.tick(1.0 / 60); rule.runOnUiThread { m.frame() }; px = Bench.picture(w, h) }
        engine = Bitmap.createBitmap(px, w, h, Bitmap.Config.ARGB_8888).asImageBitmap(); turn()
        val b = drawn(); File(to).mkdirs(); File(to, if (album) "$name.jpg" else "$name.png").outputStream().use { b.compress(if (album) Bitmap.CompressFormat.JPEG else Bitmap.CompressFormat.PNG, 86, it) }; b.recycle(); System.gc()        // a computer does not count what the pictures hold outside the heap, as a phone does
    }
}

/** Only in the library that is built for a computer. */
object Bench { external fun picture(w: Int, h: Int): IntArray }
