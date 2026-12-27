package com.au12.manifold.ui

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.lerp
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.Font
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.sp
import com.au12.manifold.R

/** Iron and chalk. Anything redder than that is hot, and anything blue is cold. */
object C {
    val floor = Color(0xFF0F1315); val iron = Color(0xFF192023); val iron2 = Color(0xFF222B2F); val iron3 = Color(0xFF2C373C); val line = Color(0xFF364348); val line2 = Color(0xFF4A5A60)
    val chalk = Color(0xFFEEEBE2); val soft = Color(0xFFB3BFC2); val quiet = Color(0xFF8B9BA0); val hot = Color(0xFFF0692A); val red = Color(0xFFD64222); val cold = Color(0xFF8FC3D9); val good = Color(0xFF8DBB8A); val warn = Color(0xFFFFB347)
    private val ramp = listOf(Color(0f, 0f, 0f), Color(.16f, .02f, .01f), Color(.52f, .09f, .03f), Color(.86f, .24f, .06f), Color(1f, .48f, .13f), Color(1f, .74f, .34f), Color(1f, .95f, .82f))   // as in apps/phone/shape.hpp
    /** Iron at a temperature from 0, barely red, to 1, white. */
    fun heat(t: Float): Color { val x = t.coerceIn(0f, 1f) * 6; val i = x.toInt().coerceAtMost(5); return lerp(ramp[i], ramp[i + 1], x - i) }
}

val Barlow = FontFamily(Font(R.font.barlow_regular), Font(R.font.barlow_medium, FontWeight.Medium), Font(R.font.barlow_semibold, FontWeight.SemiBold), Font(R.font.barlow_bold, FontWeight.Bold))
val Condensed = FontFamily(Font(R.font.barlow_condensed_semibold, FontWeight.SemiBold))

object T {
    private fun of(size: Int, weight: FontWeight, color: Color, line: Int = (size * 1.35).toInt()) = TextStyle(fontFamily = Barlow, fontSize = size.sp, fontWeight = weight, color = color, lineHeight = line.sp)
    val title = of(26, FontWeight.SemiBold, C.chalk, 32); val group = of(22, FontWeight.SemiBold, C.chalk, 27); val head = of(19, FontWeight.SemiBold, C.chalk); val body = of(15, FontWeight.Normal, C.soft, 21); val strong = of(16, FontWeight.SemiBold, C.chalk); val item = of(16, FontWeight.Medium, C.chalk)
    val small = of(13, FontWeight.Normal, C.quiet, 17); val label = of(12, FontWeight.Medium, C.quiet, 15); val button = of(16, FontWeight.SemiBold, C.chalk)
    fun number(size: Int, color: Color = C.chalk) = TextStyle(fontFamily = Condensed, fontSize = size.sp, fontWeight = FontWeight.SemiBold, color = color, lineHeight = (size * 1.02).sp, fontFeatureSettings = "tnum")
}

/** Words that don't fit get smaller, down to [least] of their size, as `minimumScaleFactor` does on iPhone. */
fun shrink(size: Int, least: Float) = androidx.compose.foundation.text.TextAutoSize.StepBased(((size * least * 4).toInt() / 4f).sp, size.sp, 0.25f.sp)      // in quarters, so that what fits has its own size to the last bit

@Composable fun ManifoldTheme(content: @Composable () -> Unit) = MaterialTheme(
    colorScheme = darkColorScheme(primary = C.chalk, onPrimary = C.floor, secondary = C.soft, background = C.floor, onBackground = C.chalk, surface = C.iron, onSurface = C.chalk, surfaceVariant = C.iron2, onSurfaceVariant = C.soft, outline = C.line2, outlineVariant = C.line, error = C.red),
    content = content,
)
