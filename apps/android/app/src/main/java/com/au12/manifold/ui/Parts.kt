package com.au12.manifold.ui

import android.graphics.BitmapFactory
import android.graphics.Paint
import android.graphics.Path
import android.graphics.Typeface
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.gestures.awaitEachGesture
import androidx.compose.foundation.gestures.awaitFirstDown
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.collectIsPressedAsState
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.RowScope
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.aspectRatio
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.selection.selectableGroup
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Icon
import androidx.compose.material3.Slider
import androidx.compose.material3.SliderDefaults
import androidx.compose.material3.Switch
import androidx.compose.material3.SwitchDefaults
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.FilterQuality
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.nativeCanvas
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.onClick
import androidx.compose.ui.semantics.role
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.IntSize
import androidx.compose.ui.unit.dp
import androidx.core.content.res.ResourcesCompat
import com.au12.manifold.Car
import com.au12.manifold.Core
import com.au12.manifold.Machine
import com.au12.manifold.R
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch

/** Plays back the drawing orders of `apps/phone/sheet.hpp` and `core/show.hpp`. */
class Pen(private val font: Typeface?, private val narrow: Typeface?) {
    private val p = Paint(Paint.ANTI_ALIAS_FLAG); private val path = Path()
    fun DrawScope.play(v: FloatArray) {
        val c = drawContext.canvas.nativeCanvas; c.save(); c.scale(density, density); var i = 0
        fun color(k: Int) = android.graphics.Color.argb(v[k + 3].coerceIn(0f, 1f), v[k].coerceIn(0f, 1f), v[k + 1].coerceIn(0f, 1f), v[k + 2].coerceIn(0f, 1f))
        while (i < v.size) when (v[i].toInt()) {
            1, 2 -> { val n = v[i + 6].toInt(); path.rewind(); for (k in 0 until n) { val x = v[i + 7 + k * 2]; val y = v[i + 8 + k * 2]; if (k == 0) path.moveTo(x, y) else path.lineTo(x, y) }
                p.color = color(i + 2); if (v[i] < 1.5f) { p.style = Paint.Style.STROKE; p.strokeWidth = v[i + 1]; p.strokeJoin = Paint.Join.ROUND } else p.style = Paint.Style.FILL; c.drawPath(path, p); i += 7 + n * 2 }
            3 -> { p.style = Paint.Style.FILL; p.color = color(i + 5); c.drawRect(v[i + 1], v[i + 2], v[i + 1] + v[i + 3], v[i + 2] + v[i + 4], p); i += 9 }
            4 -> { val n = v[i + 9].toInt(); val t = String(ByteArray(n) { k -> v[i + 10 + k].toInt().toByte() }); p.style = Paint.Style.FILL; p.color = color(i + 5); p.typeface = if (v[i + 4] > 1.5f) narrow else font; p.textSize = v[i + 3]; p.textAlign = when (v[i + 4].toInt()) { -1 -> Paint.Align.LEFT; 1 -> Paint.Align.RIGHT; else -> Paint.Align.CENTER }; c.drawText(t, v[i + 1], v[i + 2], p); i += 10 + n }
            5 -> { p.style = Paint.Style.FILL; p.color = android.graphics.Color.WHITE; p.shader = android.graphics.RadialGradient(v[i + 1], v[i + 2], v[i + 3], color(i + 4), color(i + 4) and 0xFFFFFF, android.graphics.Shader.TileMode.CLAMP); c.drawCircle(v[i + 1], v[i + 2], v[i + 3], p); p.shader = null; i += 8 }
            6 -> { p.style = Paint.Style.FILL; p.color = color(i + 4); c.drawCircle(v[i + 1], v[i + 2], v[i + 3], p); i += 8 }
            7 -> { val n = v[i + 4].toInt(); p.style = Paint.Style.FILL; p.color = android.graphics.Color.WHITE; p.shader = android.graphics.RadialGradient(v[i + 1], v[i + 2], v[i + 3], IntArray(n) { color(i + 6 + it * 5) }, FloatArray(n) { v[i + 5 + it * 5] }, android.graphics.Shader.TileMode.CLAMP); c.drawCircle(v[i + 1], v[i + 2], v[i + 3], p); p.shader = null; i += 5 + n * 5 }
            else -> break
        }
        c.restore()
    }
}
private fun face(c: android.content.Context, id: Int) = runCatching { ResourcesCompat.getFont(c, id) }.getOrNull()
@Composable fun rememberPen(): Pen { val c = LocalContext.current; return remember { Pen(face(c, R.font.barlow_medium), face(c, R.font.barlow_condensed_semibold)) } }

/** An instrument that moves with the engine: drawn again every time [Machine.beat] counts up. */
@Composable fun Instrument(m: Machine, what: Int, modifier: Modifier) {
    val pen = rememberPen()
    Canvas(modifier) { m.beat; with(pen) { play(Core.ink(what, (size.width / density).toDouble(), (size.height / density).toDouble())) } }
}
private val portraits = android.util.LruCache<String, androidx.compose.ui.graphics.ImageBitmap>(40)           // some 14 MB, so that scrolling back is free
/** The picture that stands for an engine: its own model, drawn once by tools/portraits.mjs when the app is built. */
@Composable fun Portrait(c: Car, modifier: Modifier = Modifier) {
    val assets = LocalContext.current.assets; val picture = remember(c.id) { portraits[c.id] ?: runCatching { assets.open("portraits/${c.id}.png").use { BitmapFactory.decodeStream(it).asImageBitmap() } }.getOrNull()?.also { portraits.put(c.id, it) } }
    Canvas(modifier.aspectRatio(1.5f)) { if (picture != null) drawImage(picture, dstSize = IntSize(size.width.toInt(), size.height.toInt()), filterQuality = FilterQuality.High) }
}

/** The m from icon.svg, small, for the header. */
@Composable fun Mark(side: Dp, modifier: Modifier = Modifier) = Canvas(modifier.size(side)) {
    val k = size.width / 380f; val brush = androidx.compose.ui.graphics.Brush.verticalGradient(0f to Color(0xFFA7260B), .47f to Color(0xFFF5651A), .79f to Color(0xFFFFB74F), 1f to Color(0xFFFFECC2), startY = 57 * k, endY = 296 * k)
    fun arch(x: Float) = androidx.compose.ui.graphics.Path().apply { moveTo(x * k, 298 * k); lineTo(x * k, 148 * k); arcTo(androidx.compose.ui.geometry.Rect(x * k, 86 * k, (x + 124) * k, 210 * k), 180f, 180f, false); lineTo((x + 124) * k, 298 * k) }
    drawPath(arch(190f), brush, style = Stroke(58 * k)); drawPath(arch(66f), C.floor, style = Stroke(78 * k)); drawPath(arch(66f), brush, style = Stroke(58 * k))
    for (x in listOf(20f, 144f, 268f)) drawRoundRect(C.chalk, Offset(x * k, 296 * k), Size(92 * k, 26 * k), CornerRadius(8 * k))
}

// ---- plates and buttons ---------------------------------------------------------------------------------------------
val Round = RoundedCornerShape(16.dp); val Small = RoundedCornerShape(12.dp)
fun Modifier.plate(on: Boolean = false, shape: RoundedCornerShape = Small) = clip(shape).background(if (on) C.chalk else C.iron2).border(1.dp, if (on) C.chalk else C.line, shape)

@Composable fun Press(onClick: () -> Unit, modifier: Modifier = Modifier, on: Boolean = false, enabled: Boolean = true, dim: Boolean = false, shape: RoundedCornerShape = Small, content: @Composable RowScope.() -> Unit) {
    val i = remember { MutableInteractionSource() }; val down by i.collectIsPressedAsState()
    Row(modifier.clip(shape).background(if (on) C.chalk else if (down) C.iron3 else if (dim) C.floor else C.iron2).border(1.dp, if (on) C.chalk else if (down) C.line2 else C.line, shape).clickable(i, null, enabled, role = Role.Button, onClick = onClick), Arrangement.Center, Alignment.CenterVertically, content)
}
@Composable fun Plain(text: String, onClick: () -> Unit, modifier: Modifier = Modifier, on: Boolean = false, icon: ImageVector? = null, pad: Dp = 16.dp) = Press(onClick, modifier.heightIn(min = 48.dp), on) {
    Row(Modifier.padding(horizontal = pad), verticalAlignment = Alignment.CenterVertically) { if (icon != null) { Icon(icon, null, Modifier.size(20.dp), if (on) C.floor else C.chalk); Spacer(Modifier.width(8.dp)) }; Text(text, style = T.button, color = if (on) C.floor else C.chalk, maxLines = 1, overflow = TextOverflow.Ellipsis, autoSize = shrink(16, 0.8f)) }
}
@Composable fun IconPress(icon: ImageVector, name: String, onClick: () -> Unit, modifier: Modifier = Modifier, on: Boolean = false) = Press(onClick, modifier.size(48.dp).semantics { contentDescription = name }, on) { Icon(icon, null, Modifier.size(23.dp), if (on) C.floor else C.chalk) }

/** A few words side by side, one of them chosen. */
@Composable fun <V> Segments(options: List<Pair<V, String>>, chosen: V, modifier: Modifier = Modifier, height: Dp = 44.dp, onPick: (V) -> Unit) = Row(modifier.selectableGroup().height(height).clip(Small).background(C.iron).border(1.dp, C.line, Small).padding(3.dp)) {
    options.forEach { (v, name) -> val on = v == chosen
        Box(Modifier.weight(1f).fillMaxSize().clip(RoundedCornerShape(9.dp)).background(if (on) C.chalk else Color.Transparent).selectable(on, role = Role.RadioButton) { onPick(v) }, Alignment.Center) { Text(name, style = T.button.copy(fontSize = T.small.fontSize), color = if (on) C.floor else C.soft, maxLines = 1, overflow = TextOverflow.Ellipsis, textAlign = TextAlign.Center) } }
}
/** Only the picture of a switch: the row it stands in is what you tap, and what a screen reader reads. */
@Composable fun Flip(on: Boolean) = Switch(on, null, colors = SwitchDefaults.colors(checkedThumbColor = C.floor, checkedTrackColor = C.chalk, checkedBorderColor = C.chalk, uncheckedThumbColor = C.quiet, uncheckedTrackColor = C.iron, uncheckedBorderColor = C.line2))
@Composable fun Slide(value: Float, onChange: (Float) -> Unit, onDone: () -> Unit = {}, modifier: Modifier = Modifier, name: String = "") = Slider(value.coerceIn(0f, 1f), onChange, modifier.height(36.dp).semantics { contentDescription = name }, onValueChangeFinished = onDone, colors = SliderDefaults.colors(thumbColor = C.chalk, activeTrackColor = C.chalk, inactiveTrackColor = C.line))
@Composable fun Chip(text: String, on: Boolean, onClick: () -> Unit) = Box(Modifier.height(40.dp).clip(CircleShape).background(if (on) C.chalk else C.iron2).border(1.dp, if (on) C.chalk else C.line, CircleShape).selectable(on, role = Role.Button, onClick = onClick).padding(horizontal = 15.dp), Alignment.Center) { Text(text, style = T.button.copy(fontSize = T.body.fontSize), color = if (on) C.floor else C.soft, maxLines = 1) }

// ---- pedals ------------------------------------------------------------------------------------------------------------
/** How far down a thumb holds something: nothing, or 0.12 at the bottom edge to 1 a good way up. */
fun Modifier.held(onChange: (Float) -> Unit, across: Boolean = false): Modifier = pointerInput(across) {
    awaitEachGesture {
        val first = awaitFirstDown(requireUnconsumed = false); first.consume()
        fun at(o: Offset) = if (across) (o.x / size.width * 1.12f).coerceIn(0.12f, 1f) else ((size.height - o.y) / size.height * 1.5f + 0.08f).coerceIn(0.12f, 1f)
        onChange(at(first.position))
        try { while (true) { val c = awaitPointerEvent().changes.firstOrNull { it.id == first.id } ?: break; if (!c.pressed) break; c.consume(); onChange(at(c.position)) } } finally { onChange(0f) }
    }
}

/** What a screen reader or a switch can do with something you hold: it holds it for a moment and lets go. */
@Composable fun Modifier.moment(name: String, onChange: (Float) -> Unit): Modifier { val scope = rememberCoroutineScope(); val send by rememberUpdatedState(onChange)
    return semantics { contentDescription = name; role = Role.Button; onClick("hold for two seconds") { scope.launch { try { send(0.9f); delay(2000) } finally { send(0f) } }; true } }
}

/** A drilled metal pedal. Hold it, and slide up to press harder. It leans away under your thumb, and the glow in the holes is the heat you are making. */
@Composable fun Pedal(name: String, holes: Int, modifier: Modifier, glow: () -> Float, onChange: (Float) -> Unit) {
    var v by remember { mutableFloatStateOf(0f) }; val send by rememberUpdatedState(onChange)
    Box(modifier.moment(name) { v = it; send(it) }.held({ v = it; send(it) })) {
        Canvas(Modifier.fillMaxSize()) {
            val far = v * size.width * 0.07f; val drop = v * size.height * 0.05f; val r = 16.dp.toPx(); val w = size.width; val h = size.height
            // Seen from above, the top of the pedal goes away from you as it is pressed.
            val body = androidx.compose.ui.graphics.Path().apply { moveTo(far + r, drop); lineTo(w - far - r, drop); quadraticTo(w - far, drop, w - far, drop + r); lineTo(w, h - r); quadraticTo(w, h, w - r, h); lineTo(r, h); quadraticTo(0f, h, 0f, h - r); lineTo(far, drop + r); quadraticTo(far, drop, far + r, drop); close() }
            drawPath(body, androidx.compose.ui.graphics.lerp(C.iron2, C.iron, v)); drawPath(body, if (v > 0) C.line2 else C.line, style = Stroke(1.5.dp.toPx()))
            val cols = if (w > 90.dp.toPx()) 4 else 3; val top = drop + h * 0.12f; val bottom = minOf(h * 0.80f, h - 38.dp.toPx()); val rows = ((bottom - top) / 15.dp.toPx()).toInt().plus(1).coerceIn(3, holes); val g = glow().coerceIn(0f, 1f)      // a short pedal gets fewer rows, clear of its name
            for (row in 0 until rows) { val t = row / (rows - 1f); val y = top + (bottom - top) * t; val inset = far * (1 - y / h); for (c in 0 until cols) { val x = inset + w * 0.07f + (w * 0.86f - 2 * inset) * (c + 0.5f + (if (row % 2 == 1) 0.2f else -0.2f)) / cols; val rad = 5.2.dp.toPx() * (1 - v * 0.12f * (1 - t))
                drawCircle(C.floor, rad, Offset(x, y)); if (g > 0.02f) drawCircle(C.heat(0.25f + g * 0.7f), rad * 0.86f, Offset(x, y), alpha = (g * 1.4f).coerceAtMost(1f)); drawCircle(C.line2, rad, Offset(x, y), style = Stroke(1.dp.toPx()), alpha = 0.7f) } }
        }
        Text(name, Modifier.align(Alignment.BottomCenter).padding(bottom = 9.dp), style = T.small, color = if (v > 0) C.chalk else C.soft)
    }
}
/** A pedal lying on its side, for the pages without the real one. */
@Composable fun RevBar(text: String, modifier: Modifier, onChange: (Float) -> Unit) {
    var v by remember { mutableFloatStateOf(0f) }; val send by rememberUpdatedState(onChange)
    Box(modifier.height(56.dp).clip(Round).background(C.iron2).border(1.dp, if (v > 0) C.line2 else C.line, Round).moment(text) { v = it; send(it) }.held({ v = it; send(it) }, across = true), Alignment.Center) {
        Canvas(Modifier.fillMaxSize()) { val n = (size.width / 13.dp.toPx()).toInt().coerceAtLeast(8); val step = size.width / n; for (i in 0 until n) for (row in 0..2) { val on = (i + 0.5f) / n < v; val x = (i + 0.5f) * step + if (row == 1) step * 0.25f else -step * 0.25f; drawCircle(if (on) C.heat(0.3f + 0.65f * i / n) else C.floor, 3.dp.toPx(), Offset(x, size.height * (0.25f + row * 0.25f)), alpha = if (on) 1f else 0.6f) } }
        Text(text, Modifier.clip(CircleShape).background(C.iron2.copy(alpha = 0.92f)).padding(horizontal = 14.dp, vertical = 5.dp), style = T.button.copy(fontSize = T.body.fontSize))
    }
}
@Composable fun Held(text: String, modifier: Modifier, onChange: (Boolean) -> Unit) { var on by remember { mutableStateOf(false) }; val send by rememberUpdatedState(onChange); val set = { d: Boolean -> if (d != on) { on = d; send(d) } }
    Box(modifier.height(56.dp).plate(on, Round).moment(text) { set(it > 0) }.held({ set(it > 0) }), Alignment.Center) { Text(text, Modifier.padding(horizontal = 14.dp), style = T.button.copy(fontSize = T.body.fontSize), color = if (on) C.floor else C.chalk, textAlign = TextAlign.Center, maxLines = 1, autoSize = shrink(15, 0.8f)) } }

@Composable fun Title(text: String, modifier: Modifier = Modifier) = Text(text, modifier, style = T.title)
@Composable fun Card(modifier: Modifier = Modifier, content: @Composable ColumnScope.() -> Unit) = Column(modifier.fillMaxWidth().clip(Round).background(C.iron).border(1.dp, C.line, Round), content = content)
