package com.au12.manifold

import android.graphics.Bitmap
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.ui.graphics.asAndroidBitmap
import androidx.compose.ui.platform.LocalInspectionMode
import androidx.compose.ui.test.captureToImage
import androidx.compose.ui.test.hasText
import androidx.compose.ui.test.junit4.createComposeRule
import androidx.compose.ui.test.onAllNodesWithText
import androidx.compose.ui.test.onNodeWithContentDescription
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.onRoot
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import com.au12.manifold.ui.ManifoldTheme
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.RobolectricTestRunner
import org.robolectric.RuntimeEnvironment
import org.robolectric.annotation.Config
import org.robolectric.annotation.GraphicsMode
import java.io.File

/** Opens every screen at the sizes people hold. With -Pshots=<folder> each one is saved as a picture (without the engine, which needs a graphics chip). */
@RunWith(RobolectricTestRunner::class) @GraphicsMode(GraphicsMode.Mode.NATIVE) @Config(sdk = [36])
class ScreensTest {
    @get:Rule val rule = createComposeRule()
    private lateinit var m: Machine

    private fun open() {
        val app = RuntimeEnvironment.getApplication(); app.getSharedPreferences("s", 0).edit().clear().commit(); rule.mainClock.autoAdvance = false
        m = Machine(Garage(app.assets.open("phone.json").bufferedReader().readText()), Store(app.getSharedPreferences("s", 0)), app.cacheDir, Buzz(null)); m.choose(m.garage["vw-cc"]!!, 0)
        rule.setContent { CompositionLocalProvider(LocalInspectionMode provides true) { ManifoldTheme { App(m, false, {}, {}, {}) } } }; go()
    }
    /** Half a second of the app's life. */
    private fun go(seconds: Double = 0.5) { repeat((seconds * 20).toInt()) { Core.pump(2400); Core.tick(0.05); rule.mainClock.advanceTimeBy(50) } }
    private fun tap(says: String) { rule.onNodeWithContentDescription(says).performClick(); go() }
    private fun tapText(says: String) { rule.onNodeWithText(says).performClick(); go() }
    private fun sees(text: String) = assertTrue("\"$text\" is on the screen", rule.onAllNodesWithText(text, substring = true).fetchSemanticsNodes().isNotEmpty())
    private fun shot(name: String) { val to = System.getProperty("shots").orEmpty(); if (to.isEmpty()) return; File(to).mkdirs(); File(to, "$name.png").outputStream().use { rule.onRoot().captureToImage().asAndroidBitmap().compress(Bitmap.CompressFormat.PNG, 100, it) } }

    private fun everything(size: String) {
        open(); sees("START"); shot("$size-1-cold"); tap("Start the engine"); go(2.0); assertTrue(m.on); sees("Brake"); shot("$size-2-drive")
        tap("Where you listen from"); sees("Tunnel"); tapText("Cabin"); assertEquals(2, m.mic); shot("$size-3-listen"); tap("Slow motion"); m.pace(0.02); go(); sees("50 times slower"); shot("$size-4-slow"); tapText("Back to real time"); tap("Slow motion")
        tapText("M"); assertEquals(2, m.lever); tap("Shift up"); shot("$size-5-manual"); tapText("N")
        tap("Exhaust and engine"); sees("Muffler"); go(3.0); shot("$size-6-build"); rule.onNodeWithText("Straight pipe").performScrollTo().performClick(); go(3.0); assertTrue(m.car.changes(m.build) > 0); shot("$size-7-straight"); tapText("Engine"); sees("Power, against stock"); shot("$size-8-tune"); tap("Done")
        tap("${m.car.name}. Choose an engine"); sees("Search"); shot("$size-9-garage"); tap("Surprise me"); assertEquals(Page.DRIVE, m.page)
        tap("Guess the engine"); sees("Today's five"); shot("$size-10-quiz"); tapText("Easy ten"); go(1.5); sees("Which engine is this?"); shot("$size-11-question"); rule.runOnIdle { m.quizAnswer(m.ear(Q.ANSWER)) }; go(); sees("Right"); shot("$size-12-answer"); repeat(9) { rule.runOnIdle { m.quizNext(); m.quizAnswer(m.quiz[Q.OPTION.ordinal]) } }; rule.runOnIdle { m.quizNext() }; go(); sees("of 10"); shot("$size-13-result"); rule.onNodeWithText("Back to the engine").performScrollTo().performClick(); go()
        tap("Settings"); for (page in listOf("Sound", "Picture", "Driving", "Your builds", "Help and support", "Activity", "About")) { if (page == "Sound") shot("$size-14-settings"); rule.onNode(hasText(page)).performScrollTo().performClick(); go(); shot("$size-15-${page.lowercase().replace(' ', '-')}"); tap("Settings") }
        tap("Back to the engine"); assertEquals(Page.DRIVE, m.page)
    }
    @Test @Config(qualifiers = "w393dp-h852dp-port-xhdpi") fun phone() = everything("phone")
    @Test @Config(qualifiers = "w360dp-h640dp-port-xhdpi") fun small() = everything("small")
    @Test @Config(qualifiers = "w800dp-h360dp-land-xhdpi") fun sideways() = everything("sideways")
    @Test @Config(qualifiers = "w820dp-h1180dp-port-mdpi") fun tablet() = everything("tablet")
    @Test @Config(qualifiers = "w1280dp-h800dp-land-mdpi") fun tabletSideways() = everything("tablet-sideways")
}
