package com.au12.manifold.ui

import androidx.compose.animation.AnimatedVisibility
import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.animation.slideInHorizontally
import androidx.compose.animation.slideInVertically
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.gestures.awaitEachGesture
import androidx.compose.foundation.gestures.awaitFirstDown
import androidx.compose.foundation.gestures.calculatePan
import androidx.compose.foundation.gestures.calculateZoom
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.pager.HorizontalPager
import androidx.compose.foundation.pager.rememberPagerState
import androidx.compose.foundation.selection.toggleable
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.outlined.*
import androidx.compose.material.icons.automirrored.outlined.*
import androidx.compose.material.icons.rounded.KeyboardArrowDown
import androidx.compose.material3.Icon
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.derivedStateOf
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Rect
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.geometry.isSpecified
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.graphics.vector.addPathNodes
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.input.pointer.positionChanged
import androidx.compose.ui.layout.LayoutCoordinates
import androidx.compose.ui.layout.boundsInRoot
import androidx.compose.ui.layout.onGloballyPositioned
import androidx.compose.ui.layout.onPlaced
import androidx.compose.ui.layout.positionInRoot
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.semantics.stateDescription
import androidx.compose.ui.semantics.toggleableState
import androidx.compose.ui.state.ToggleableState
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Density
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.IntSize
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.compose.ui.zIndex
import com.au12.manifold.Core
import com.au12.manifold.Machine
import com.au12.manifold.Page
import com.au12.manifold.Panel
import com.au12.manifold.S
import java.util.Locale
import kotlin.math.abs
import kotlin.math.roundToInt

fun commas(v: Number) = "%,d".format(Locale.US, v.toDouble().let { Math.round(it) })

/** Too low for the upright layout. */
val Dp.flat get() = this < 520.dp
/** A phone on its side. Half of a split screen is low as well, but too narrow for what stands side by side there. */
fun flat(wide: Dp, high: Dp) = high.flat && wide >= 540.dp

/** Keeps the engine out from under the controls: it is drawn in the space between [top] and [bottom], left of [right], or where the [dials] are while Listen is open on a phone on its side. Slow never moves it: you may have zoomed in on something, so it keeps the place it had. */
class Stage { var top by mutableFloatStateOf(0f); var bottom by mutableFloatStateOf(0f); var right by mutableFloatStateOf(0f); var dials by mutableStateOf(Rect.Zero); private var kept = emptyList<Double>()
    /** The walk has a sheet of its own for the engine. What is free of it, core/show.hpp says. */
    var sheet by mutableStateOf(Rect.Zero)
    fun walk(size: IntSize, density: Float): List<Double> { val d = density.toDouble(); return listOf(size.width / d, size.height / d, sheet.left / d, sheet.top / d, sheet.width / d, sheet.height / d) }
    /** The size of the whole screen and the engine's place on it, in dp: width, height, then x, y, width and height. */
    fun room(panel: Panel, size: IntSize, density: Float): List<Double> {
        val d = density.toDouble(); val w = size.width / d; val h = size.height / d
        if (panel == Panel.SLOW && kept.isNotEmpty() && kept[0] == w && kept[1] == h) return kept
        if (flat(w.dp, h.dp) && panel == Panel.LISTEN) return listOf(w, h, dials.left / d, 0.0, dials.width / d, (bottom / d).coerceAtLeast(80.0))
        val low = (if (bottom > top) bottom / d else h) - if (panel == Panel.BUILD) 14 else 0; return listOf(w, h, 0.0, top / d, if (right > 0) right / d else w, (low - top / d).coerceAtLeast(80.0)).also { if (panel == Panel.NONE) kept = it }
    }
}
fun Modifier.above(s: Stage) = onGloballyPositioned { s.bottom = it.boundsInRoot().top; s.right = 0f }
fun Modifier.onRight(s: Stage) = onGloballyPositioned { s.right = it.boundsInRoot().left; s.bottom = 0f }
fun Modifier.below(s: Stage) = onGloballyPositioned { s.top = it.boundsInRoot().bottom }

/** Turning the engine with one finger, and two to come closer. */
fun Modifier.turnable(): Modifier = pointerInput(Unit) {
    awaitEachGesture {
        awaitFirstDown(requireUnconsumed = true)
        do { val e = awaitPointerEvent(); val pan = e.calculatePan(); val zoom = e.calculateZoom(); if (pan != Offset.Zero) Core.drag((pan.x / density).toDouble(), (pan.y / density).toDouble()); if (zoom != 1f) Core.pinch(zoom.toDouble()); e.changes.forEach { if (it.positionChanged()) it.consume() } } while (e.changes.any { it.pressed })
        Core.fling()
    }
}

/** Text grows with the phone's setting, up to [most] times: what stands on a button of one size has no room for more. */
@Composable fun AtMost(most: Float, content: @Composable () -> Unit) { val d = LocalDensity.current; CompositionLocalProvider(LocalDensity provides if (d.fontScale > most) Density(d.density, most) else d, content = content) }
@Composable fun DriveScreen(m: Machine, stage: Stage, onShare: (java.io.File) -> Unit) { val own = LocalDensity.current; AtMost(1.15f) { Cockpit(m, stage, own, onShare) } }
@Composable private fun Cockpit(m: Machine, stage: Stage, own: Density, onShare: (java.io.File) -> Unit) = BoxWithConstraints(Modifier.fillMaxSize()) {
    val flat = flat(maxWidth, maxHeight); val low = !flat && maxHeight.flat; val wide = !flat && maxWidth >= 700.dp; val short = maxHeight < 720.dp
    val side = !flat && maxWidth >= 1000.dp && maxWidth > maxHeight
    Header(m, Modifier.align(Alignment.TopCenter).below(stage), flat && m.awake, stage)
    if (!m.awake) Starter(m, if (flat) Modifier.align(Alignment.BottomEnd).windowInsetsPadding(WindowInsets.safeDrawing.only(WindowInsetsSides.End)).width(minOf(360.dp, maxWidth * 0.46f)).onRight(stage) else Modifier.align(Alignment.BottomCenter).above(stage), flat, low)
    val build = m.awake && m.panel == Panel.BUILD; val beside = flat || maxWidth >= 1000.dp; val high = maxHeight
    Sliding(build, beside, Modifier.align(if (beside) Alignment.CenterEnd else Alignment.BottomCenter), stage) { mark ->
        CompositionLocalProvider(LocalDensity provides own) { AtMost(1.4f) { BuildPanel(m, if (beside) Modifier.fillMaxHeight().width(if (flat) 400.dp else 460.dp).windowInsetsPadding(WindowInsets.safeDrawing.only(WindowInsetsSides.End + WindowInsetsSides.Vertical)).then(mark) else mark.fillMaxWidth().height(high * if (low) 0.7f else if (short) 0.58f else 0.62f), low) } }
    }
    // On its side a phone has the pedals at the corners and the engine between them: what counts is the top of the tools, and nothing covers the name above.
    val name = with(LocalDensity.current) { stage.top.toDp() }
    Sliding(m.awake && !build, false, Modifier.align(Alignment.BottomCenter), stage) { mark ->
        if (flat) FlatControls(m, Modifier.height(minOf(high * 0.80f, high - name)), mark, onShare) else if (side) SideControls(m, mark, onShare) else TallControls(m, mark, wide, short, low, onShare)
    }
}
/** Something that slides in, from below or from the side. The engine is told where what [content] marks will stand, not where it is on its way there, and so goes straight to its own new place. What leaves is underneath, so a finger never lands on it. */
@Composable private fun Sliding(shown: Boolean, beside: Boolean, place: Modifier, stage: Stage, content: @Composable (mark: Modifier) -> Unit) {
    var rest by remember { mutableStateOf(Offset.Unspecified) }; var inside by remember { mutableStateOf(Offset.Zero) }; val box = remember { arrayOfNulls<LayoutCoordinates>(1) }
    LaunchedEffect(shown, beside, rest, inside) { if (shown && rest.isSpecified) { val at = rest + inside; stage.bottom = if (beside) 0f else at.y; stage.right = if (beside) at.x else 0f } }
    AnimatedVisibility(shown, place.zIndex(if (shown) 1f else 0f).onGloballyPositioned { rest = it.positionInRoot() }, enter = fadeIn() + if (beside) slideInHorizontally { it / 2 } else slideInVertically { it / 2 }, exit = fadeOut()) {
        Box(Modifier.onPlaced { box[0] = it }) { content(Modifier.onGloballyPositioned { m -> box[0]?.let { inside = it.localPositionOf(m, Offset.Zero) } }) }
    }
}

@Composable private fun Header(m: Machine, modifier: Modifier, flat: Boolean, stage: Stage) = Row(modifier.fillMaxWidth().windowInsetsPadding(WindowInsets.safeDrawing.only(WindowInsetsSides.Top + WindowInsetsSides.Horizontal)).padding(horizontal = 12.dp, vertical = 8.dp), verticalAlignment = Alignment.CenterVertically) {
    Row(Modifier.weight(1f).clip(Round).clickable(onClickLabel = "Choose an engine", role = Role.Button) { m.buzz.click(); m.page = Page.GARAGE }.semantics { contentDescription = "${m.car.name}. Choose an engine" }.padding(6.dp), verticalAlignment = Alignment.CenterVertically) {
        Mark(34.dp); Spacer(Modifier.width(12.dp))
        Column(Modifier.weight(1f, fill = false)) { Row(verticalAlignment = Alignment.CenterVertically) { Text(m.car.short, Modifier.weight(1f, fill = false), style = T.head, maxLines = 1, overflow = TextOverflow.Ellipsis); Icon(Icons.Rounded.KeyboardArrowDown, null, Modifier.size(24.dp), C.quiet) }; Text(listOf(m.car.code, m.car.layout).filter { it.isNotEmpty() }.joinToString(" · "), style = T.small, maxLines = 1, overflow = TextOverflow.Ellipsis) }
    }
    // A phone on its side has its dials here. Listen opens above the tools and leaves the engine no room below, so it comes up to where they were.
    if (flat) Box(Modifier.size(320.dp, 56.dp).onGloballyPositioned { stage.dials = it.boundsInRoot() }) { if (m.panel == Panel.NONE || m.panel == Panel.SLOW) Cluster(m, 56.dp, small = true) }
    Spacer(Modifier.width(8.dp)); IconPress(Icons.Outlined.Hearing, "Guess the engine", { m.openQuiz() }); Spacer(Modifier.width(8.dp)); IconPress(Icons.Outlined.Settings, "Settings", { m.buzz.click(); m.page = Page.SETTINGS })
}

/** Before anything runs there is one button. The engine behind it is cold and dark until it is pressed. */
@Composable private fun Starter(m: Machine, modifier: Modifier, flat: Boolean, low: Boolean) = Column(modifier.windowInsetsPadding(WindowInsets.safeDrawing.only(WindowInsetsSides.Bottom)).padding(bottom = if (flat || low) 12.dp else 36.dp), horizontalAlignment = Alignment.CenterHorizontally) {
    StartButton(m, if (flat || low) 104.dp else 148.dp) { m.start() }
    Text("${m.garage.cars.size} engines, simulated from the crankshaft out. No recordings: you hear gas leaving cylinders.", Modifier.padding(top = if (flat || low) 12.dp else 22.dp).widthIn(max = 320.dp), style = T.body, textAlign = TextAlign.Center)
    Plain("How the sound is made", { m.openTour() }, Modifier.padding(top = if (flat || low) 10.dp else 16.dp))
}
@Composable fun StartButton(m: Machine, side: Dp, onClick: () -> Unit) {
    val big = side > 90.dp; val name = if (m.on) "Stop" else "Start"
    Box(Modifier.size(side).clip(CircleShape).background(C.iron2).clickable(role = Role.Button, onClick = onClick).semantics { contentDescription = "$name the engine" }, Alignment.Center) {
        Canvas(Modifier.fillMaxSize()) { m.beat; val w = (if (big) 4 else 2.5f.toInt()).dp.toPx(); val r = size.minDimension / 2 - w; drawCircle(C.line2, r, style = Stroke(w)); if (m.on || m[S.RPM] > 20) drawArc(C.chalk, -90f, 360f * (m[S.RPM] / m[S.TOP].coerceAtLeast(1f)).coerceIn(0f, 1f), false, Offset(center.x - r, center.y - r), Size(2 * r, 2 * r), style = Stroke(w, cap = StrokeCap.Round)) }
        Column(horizontalAlignment = Alignment.CenterHorizontally) { if (big) Text("ENGINE", style = T.label); Text(name.uppercase(), style = T.number(if (big) 34 else 17)) }
    }
}

// ---- the controls on an upright phone, and on a tablet ----------------------------------------------------------------
@Composable private fun TallControls(m: Machine, mark: Modifier, wide: Boolean, short: Boolean, low: Boolean, onShare: (java.io.File) -> Unit) {
    val tall = if (low) 132.dp else if (short) 148.dp else 190.dp; val leftGas = m.settings.let { m.store.lefty }
    Column(mark.fillMaxWidth().windowInsetsPadding(WindowInsets.safeDrawing.only(WindowInsetsSides.Bottom + WindowInsetsSides.Horizontal)).padding(horizontal = 12.dp).padding(bottom = 10.dp), horizontalAlignment = Alignment.CenterHorizontally) {
        if (!short || m.panel != Panel.SLOW) Hint(m); if (!low) PanelOr(m) { if (wide) WideInstruments(m) else Cluster(m, if (short) 88.dp else 104.dp) }
        Spacer(Modifier.height(8.dp)); Tools(m, Modifier.widthIn(max = 560.dp).fillMaxWidth(), onShare); Spacer(Modifier.height(10.dp))
        if (low && m.panel != Panel.NONE) PanelOr(m, true) {}      // no room for both
        else Row(Modifier.fillMaxWidth().height(tall), verticalAlignment = Alignment.Bottom) {
            val gas: @Composable () -> Unit = { Foot(m, true, Modifier.width(if (wide) 132.dp else 108.dp).fillMaxHeight()) }; val brake: @Composable () -> Unit = { Foot(m, false, Modifier.width(if (wide) 132.dp else 108.dp).fillMaxHeight()) }
            if (leftGas) gas() else brake()
            Column(Modifier.weight(1f).fillMaxHeight().padding(horizontal = 12.dp), Arrangement.SpaceBetween, Alignment.CenterHorizontally) { Lever(m, Modifier.widthIn(max = 260.dp).fillMaxWidth()); StartButton(m, if (low) 60.dp else if (short) 72.dp else 88.dp) { m.ignition() }; if (!short) Text(if (m.on) commas(m.car.redline) + " redline" else "Ignition off", style = T.label, maxLines = 1) }
            if (leftGas) brake() else gas()
        }
    }
}
/** One pedal. Above the brake stand both paddles when you change gear yourself, so that the foot on the gas stays there, and above the gas the ESC button. */
@Composable private fun Foot(m: Machine, gas: Boolean, modifier: Modifier) = Column(modifier, Arrangement.spacedBy(8.dp)) {
    if (gas && m.car.gears > 0) Esc(m, Modifier.fillMaxWidth().height(44.dp))
    if (!gas && m.lever == 2) Row(Modifier.fillMaxWidth().height(56.dp), Arrangement.spacedBy(6.dp)) { Paddle(m, -1, Modifier.weight(1f).fillMaxHeight()); Paddle(m, 1, Modifier.weight(1f).fillMaxHeight()) }
    Pedal(if (gas) "Gas" else "Brake", if (gas) 7 else 5, Modifier.fillMaxWidth().weight(1f), glow = { m.beat; if (gas) m[S.THROTTLE] * (if (m.on) 1f else 0f) * (0.45f + 0.55f * m[S.HEAT]) else m[S.BRAKE] * (m[S.SPEED] / 160f).coerceIn(0f, 0.75f) }) { v -> press(m, gas, v) }
}
@Composable private fun Paddle(m: Machine, by: Int, modifier: Modifier) = Press({ m.shift(by) }, modifier.semantics { contentDescription = if (by > 0) "Shift up" else "Shift down" }) { Text(if (by > 0) "+" else "\u2212", style = T.number(34)) }
/** ESC eases the throttle so that the tires don't spin. Its light flickers while it does, as in a car. */
@Composable private fun Esc(m: Machine, modifier: Modifier) {
    val on = m.settings.let { m.store.traction }; val lit by remember { derivedStateOf { m.beat; m[S.ESC_LIT] > 0.5f } }; val ink = if (lit) C.floor else if (on) C.chalk else C.quiet
    Press({ m.esc(!on) }, modifier.semantics { contentDescription = "ESC"; toggleableState = ToggleableState(on) }, lit, dim = !on) { Icon(EscSign, null, Modifier.size(22.dp), ink); Spacer(Modifier.width(7.dp)); Text(if (on) "ESC on" else "ESC off", style = T.button.copy(fontSize = 14.sp), color = ink, maxLines = 1, softWrap = false, overflow = TextOverflow.Clip) }
}
/** A car that leaves wavy tracks, as on the button in a real one. The same drawing as in ui.js. */
private val EscSign = ImageVector.Builder("ESC", 24.dp, 24.dp, 24f, 24f).addPath(addPathNodes("M4.5 12.4v-3l1.9-4.6C6.8 3.7 7.5 3.2 8.5 3.2h7c1 0 1.7.5 2.1 1.6l1.9 4.6v3a1 1 0 0 1-1 1h-13a1 1 0 0 1-1-1zM5.2 8.2h13.6M8 10.8h.01M16 10.8h.01M9 16.4c-2.9 1.5 1.7 2.8-1.2 4.6M17.4 16.4c-2.9 1.5 1.7 2.8-1.2 4.6"), stroke = SolidColor(C.chalk), strokeLineWidth = 1.8f, strokeLineCap = StrokeCap.Round, strokeLineJoin = StrokeJoin.Round).build()
private val feet = FloatArray(2)
private fun press(m: Machine, gas: Boolean, v: Float) { val i = if (gas) 0 else 1; if (v > 0 && feet[i] == 0f) m.buzz.tick(); feet[i] = v; m.buzz.touching = feet[0] > 0 || feet[1] > 0; m.pedals(feet[0].toDouble(), feet[1].toDouble()) }

@Composable private fun Lever(m: Machine, modifier: Modifier) = Column(modifier, horizontalAlignment = Alignment.CenterHorizontally) {
    if (m.car.gears > 0) { Segments(listOf(0 to "N", 1 to "D", 2 to "M"), if (m.byItself) -1 else m.lever, Modifier.fillMaxWidth(), 48.dp) { m.lever(it) }; Text(if (m.byItself) "Drives by itself" else listOf("Neutral, revs freely", "Shifts by itself", "You shift")[m.lever.coerceIn(0, 2)], Modifier.padding(top = 5.dp), style = T.label, maxLines = 1, softWrap = false, autoSize = shrink(12, 0.7f)) }
}
@Composable private fun Hint(m: Machine) = Box(Modifier.heightIn(min = 26.dp).widthIn(max = 520.dp).padding(bottom = 4.dp), Alignment.Center) { Text(m.hint, style = T.body.copy(fontSize = T.small.fontSize), textAlign = TextAlign.Center, maxLines = 2, color = C.soft) }

@Composable private fun Tools(m: Machine, modifier: Modifier, onShare: (java.io.File) -> Unit) = Row(modifier, Arrangement.spacedBy(6.dp)) {
    val changed = m.car.changes(m.build)
    Tool(Icons.Outlined.Build, if (changed > 0) "Build · $changed" else "Build", m.panel == Panel.BUILD, "Exhaust and engine") { m.open(Panel.BUILD) }
    Tool(listOf(Icons.Outlined.ViewInAr, Icons.Outlined.Air, Icons.Outlined.UnfoldMore)[m.view], listOf("Engine", "Exhaust", "Apart")[m.view], m.view != 0, "View: ${listOf("engine", "exhaust", "taken apart")[m.view]}") { m.turnView() }
    Tool(Icons.Outlined.Mic, Machine.MICS[m.mic].first, m.panel == Panel.LISTEN || m.mic != 0 || m.tunnel, "Where you listen from") { m.open(Panel.LISTEN) }
    Tool(Icons.Outlined.SlowMotionVideo, if (m.pace < 1) speed(m.pace) else "Slow", m.panel == Panel.SLOW || m.pace < 1, "Slow motion") { m.open(Panel.SLOW) }
    Tool(Icons.Outlined.AutoMode, "Demo", m.demo, "Let it drive by itself") { m.demo(!m.demo) }
    val secs by remember { derivedStateOf { m.beat; m[S.RECORDING].toInt() } }
    Tool(if (m.recording) Icons.Outlined.StopCircle else Icons.Outlined.FiberManualRecord, if (m.recording) "%d:%02d".format(Locale.US, secs / 60, secs % 60) else "Record", m.recording, if (m.recording) "Stop recording and share it" else "Record the sound") { m.record()?.let(onShare) }
}
fun speed(p: Double) = if (p > 0.45) "Half" else "1/${(1 / p).roundToInt()}"
@Composable private fun RowScope.Tool(icon: ImageVector, name: String, on: Boolean, says: String, onClick: () -> Unit) = Press(onClick, Modifier.weight(1f).height(58.dp).semantics { contentDescription = says; stateDescription = if (on) "$name, on" else name }, on) {
    Column(Modifier.padding(horizontal = 1.dp), horizontalAlignment = Alignment.CenterHorizontally) { Icon(icon, null, Modifier.size(22.dp), if (on) C.floor else C.chalk); Text(name, Modifier.padding(top = 2.dp), style = T.label, color = if (on) C.floor else C.soft, maxLines = 1, softWrap = false, autoSize = shrink(12, 0.7f)) }
}

// ---- the instruments --------------------------------------------------------------------------------------------------------
@Composable private fun PanelOr(m: Machine, brief: Boolean = false, row: Boolean = false, cluster: @Composable () -> Unit) = when (m.panel) { Panel.LISTEN -> ListenPanel(m, brief); Panel.SLOW -> if (row) SlowRow(m) else SlowPanel(m); else -> cluster() }

@Composable fun Cluster(m: Machine, height: Dp, modifier: Modifier = Modifier, small: Boolean = false) {
    val pager = rememberPagerState { 5 }
    Column(modifier.widthIn(max = 520.dp).fillMaxWidth(), horizontalAlignment = Alignment.CenterHorizontally) {
        HorizontalPager(pager, Modifier.fillMaxWidth().height(height), pageSpacing = 24.dp) { p -> when (p) {
            0 -> Dials(m, if (small) 33 else if (height < 100.dp) 54 else 68)
            1 -> Numbers(m, if (small) 3 else 6)
            2 -> if (small) Instrument(m, Core.ORDER, Modifier.fillMaxSize().semantics { contentDescription = orderOf(m) }) else Named(orderOf(m)) { Instrument(m, Core.ORDER, Modifier.fillMaxSize()) }      // the cylinders have their numbers on them, so a low one needs no title
            3 -> Named(m.note.ifEmpty { "What you hear, low notes left" }) { Instrument(m, Core.SPECTRUM, Modifier.fillMaxSize()) }
            else -> { val peak by remember { derivedStateOf { m.beat; m[S.PEAK].roundToInt() } }; Named("Cylinder 1, $peak bar at the peak") { Instrument(m, Core.PRESSURE, Modifier.fillMaxSize()) } }
        } }
        if (!small) Row(Modifier.padding(top = 6.dp), Arrangement.spacedBy(6.dp)) { repeat(5) { Box(Modifier.size(6.dp).clip(CircleShape).background(if (it == pager.currentPage) C.chalk else C.line2)) } }
    }
}
private fun orderOf(m: Machine) = if (m.car.order.isEmpty()) "Every firing" else "Firing order ${m.car.order}"
@Composable private fun Named(title: String, content: @Composable () -> Unit) = Column(Modifier.fillMaxSize().padding(horizontal = 6.dp)) { Text(title, Modifier.padding(bottom = 4.dp), style = T.small, color = C.soft, maxLines = 1, overflow = TextOverflow.Ellipsis); Box(Modifier.fillMaxSize()) { content() } }

@Composable private fun Dials(m: Machine, size: Int = 68) = Row(Modifier.fillMaxSize(), Arrangement.SpaceEvenly, Alignment.Bottom) {
    val rpm by remember { derivedStateOf { m.beat; (m[S.RPM] / 10).roundToInt() * 10 } }; val gear by remember { derivedStateOf { m.beat; m[S.GEAR].toInt() } }; val speed by remember { derivedStateOf { m.beat; m[S.SPEED].roundToInt() } }; val over by remember { derivedStateOf { m.beat; m.flag(2) || m[S.RPM] > m[S.REDLINE] * 0.985f } }
    val drives = m.car.gears > 0      // a chainsaw has no gears and goes nowhere
    if (drives) Dial(if (gear == 0) "N" else "$gear", "gear", if (size < 50) 27 else 44, Modifier.width(64.dp)); Dial(commas(rpm), "rpm", size, Modifier.width((size * 2.6f).dp), if (over) C.hot else C.chalk); if (drives) Dial("$speed", if (m.settings.let { m.store.mph }) "mph" else "km/h", if (size < 50) 27 else 44, Modifier.width(76.dp))
}
@Composable private fun Dial(v: String, unit: String, size: Int, modifier: Modifier, color: androidx.compose.ui.graphics.Color = C.chalk) = Column(modifier, horizontalAlignment = Alignment.CenterHorizontally) { Text(v, style = T.number(size, color), maxLines = 1, softWrap = false); Text(unit, style = T.label) }

@Composable private fun Numbers(m: Machine, count: Int = 6) {
    val v by remember(m.car) { derivedStateOf { m.beat / 6; val boost = m[S.BOOST]; listOf("power" to "${commas(m[S.HP])} hp", "torque" to if (m.store.mph) "${commas(m[S.NM] * 0.7376)} lb-ft" else "${commas(m[S.NM])} Nm", (if (m.car.turbo) "boost" else "manifold") to if (m.car.turbo) (if (m.store.mph) "%.1f psi".format(Locale.US, boost * 14.5) else "%.2f bar".format(Locale.US, boost)) else "%.2f bar".format(Locale.US, m[S.MAP]),
        "exhaust" to if (m.store.mph) "${commas(m[S.EGT] * 1.8 + 32)} °F" else "${commas(m[S.EGT])} °C", "throttle" to "${(m[S.THROTTLE] * 100).roundToInt()}%", "firing" to "${commas(m[S.HZ])} Hz") } }
    Column(Modifier.fillMaxSize(), Arrangement.SpaceEvenly) { v.take(count).chunked(3).forEach { r -> Row { r.forEach { (name, x) -> Column(Modifier.weight(1f), horizontalAlignment = Alignment.CenterHorizontally) { Text(x, style = T.number(23), maxLines = 1, softWrap = false); Text(name, style = T.label) } } } } }
}
@Composable private fun WideInstruments(m: Machine) = Row(Modifier.fillMaxWidth().height(184.dp), Arrangement.spacedBy(22.dp), Alignment.CenterVertically) {
    Box(Modifier.weight(1f)) { Named(orderOf(m)) { Instrument(m, Core.ORDER, Modifier.fillMaxSize()) } }
    Column(Modifier.width(360.dp)) { Box(Modifier.height(82.dp)) { Dials(m) }; Box(Modifier.height(102.dp).padding(top = 8.dp)) { Numbers(m) } }
    Box(Modifier.weight(1f)) { Named(m.note.ifEmpty { "What you hear, low notes left" }) { Instrument(m, Core.SPECTRUM, Modifier.fillMaxSize()) } }
}

// ---- a tablet on its side: the pedals under the thumbs, the instruments between them ---------------------------------------------
@Composable private fun SideControls(m: Machine, mark: Modifier, onShare: (java.io.File) -> Unit) = Row(mark.fillMaxWidth().windowInsetsPadding(WindowInsets.safeDrawing.only(WindowInsetsSides.Bottom + WindowInsetsSides.Horizontal)).padding(horizontal = 14.dp).padding(bottom = 12.dp), verticalAlignment = Alignment.Bottom) {
    val lefty = m.settings.let { m.store.lefty }
    Foot(m, lefty, Modifier.width(140.dp).height(250.dp))
    Column(Modifier.weight(1f).padding(horizontal = 22.dp), horizontalAlignment = Alignment.CenterHorizontally) {
        Hint(m); PanelOr(m) { WideInstruments(m) }; Spacer(Modifier.height(12.dp))
        Row(Modifier.fillMaxWidth(), Arrangement.spacedBy(18.dp, Alignment.CenterHorizontally), Alignment.CenterVertically) { Lever(m, Modifier.width(200.dp)); Tools(m, Modifier.weight(1f, fill = false).widthIn(max = 480.dp), onShare); StartButton(m, 72.dp) { m.ignition() } }
    }
    Foot(m, !lefty, Modifier.width(140.dp).height(250.dp))
}

// ---- a phone on its side: the pedals at the corners, everything else between them -----------------------------------------------
@Composable private fun FlatControls(m: Machine, modifier: Modifier, mark: Modifier, onShare: (java.io.File) -> Unit) = Row(modifier.fillMaxWidth().windowInsetsPadding(WindowInsets.safeDrawing.only(WindowInsetsSides.Bottom + WindowInsetsSides.Horizontal)).padding(horizontal = 10.dp).padding(bottom = 8.dp), verticalAlignment = Alignment.Bottom) {
    val lefty = m.settings.let { m.store.lefty }
    Column(Modifier.width(112.dp).fillMaxHeight(), Arrangement.spacedBy(8.dp, Alignment.Bottom)) { Lever(m, Modifier.fillMaxWidth()); Foot(m, lefty, Modifier.fillMaxWidth().weight(1f)) }
    Column(Modifier.weight(1f).padding(horizontal = 12.dp).then(mark), horizontalAlignment = Alignment.CenterHorizontally) { PanelOr(m, true, row = true) { Hint(m) }; Spacer(Modifier.height(6.dp)); Tools(m, Modifier.widthIn(max = 480.dp).fillMaxWidth(), onShare) }
    Column(Modifier.width(112.dp).fillMaxHeight(), Arrangement.spacedBy(8.dp, Alignment.Bottom), Alignment.CenterHorizontally) { StartButton(m, 64.dp) { m.ignition() }; Foot(m, !lefty, Modifier.fillMaxWidth().weight(1f)) }
}

// ---- where you listen from, and how fast time goes ----------------------------------------------------------------------------------
@Composable private fun ListenPanel(m: Machine, brief: Boolean) = Card(Modifier.widthIn(max = 520.dp)) {
    Column(Modifier.padding(12.dp), Arrangement.spacedBy(9.dp)) {
        Segments(Machine.MICS.mapIndexed { i, (n, _) -> i to n }, m.mic, Modifier.fillMaxWidth()) { m.mic(it) }
        if (!brief) Text(Machine.MICS[m.mic].second, style = T.small, color = C.soft, maxLines = 2)
        Row(verticalAlignment = Alignment.CenterVertically) { Icon(Icons.AutoMirrored.Outlined.VolumeUp, null, Modifier.size(20.dp), C.quiet); Slide(m.settings.let { m.store.volume }, { v -> m.setting { volume = v } }, modifier = Modifier.weight(1f).padding(horizontal = 6.dp), name = "Volume"); Row(Modifier.clip(Small).toggleable(m.tunnel, role = Role.Switch) { m.tunnel(it) }.heightIn(min = 48.dp), verticalAlignment = Alignment.CenterVertically) { Text("Tunnel", Modifier.padding(horizontal = 8.dp), style = T.item); Flip(m.tunnel) } }
    }
}
/** As high as the dials it stands in for, so that the engine can stay where it is. */
@Composable private fun SlowPanel(m: Machine) = Card(Modifier.widthIn(max = 520.dp)) {
    Column(Modifier.padding(horizontal = 14.dp, vertical = 7.dp)) {
        Row(Modifier.fillMaxWidth().height(34.dp), verticalAlignment = Alignment.CenterVertically) { Text(slowness(m), Modifier.weight(1f), style = T.strong); RealTime(m) }
        SlowSlide(m)
    }
}
/** On a phone on its side: all in one row, just above the tools. */
@Composable private fun SlowRow(m: Machine) = Card(Modifier.widthIn(max = 520.dp)) {
    Row(Modifier.padding(start = 12.dp, end = 6.dp, top = 2.dp), Arrangement.spacedBy(6.dp), Alignment.CenterVertically) { Text(slowness(m), Modifier.width(88.dp), style = T.strong.copy(fontSize = T.small.fontSize), maxLines = 2); Column(Modifier.weight(1f)) { SlowSlide(m) }; RealTime(m) }
}
private fun slowness(m: Machine) = if (m.pace >= 1) "Real time" else if (m.pace > 0.45) "Half speed" else "${commas(1 / m.pace)} times slower"
@Composable private fun RealTime(m: Machine) { if (m.pace < 1) Text("Real time", Modifier.clip(Small).clickable { m.pace(1.0) }.padding(8.dp), style = T.button.copy(fontSize = T.small.fontSize), maxLines = 1) }
@Composable private fun SlowSlide(m: Machine) {
    val least = Machine.DETENTS.last(); Slide((kotlin.math.ln(m.pace) / kotlin.math.ln(least)).toFloat(), { m.pace(Math.pow(least, it.toDouble())) }, name = "How fast time goes")
    Row(Modifier.fillMaxWidth().padding(horizontal = 6.dp)) { Machine.DETENTS.forEachIndexed { i, d -> Text(if (i == 0) "Real" else speed(d), Modifier.clickable { m.pace(d) }.padding(vertical = 4.dp), style = T.label, color = if (abs(m.pace - d) < 1e-6) C.chalk else C.quiet); if (i < Machine.DETENTS.size - 1) Spacer(Modifier.weight((kotlin.math.ln(Machine.DETENTS[i + 1] / d) / kotlin.math.ln(least)).toFloat())) } }
}
