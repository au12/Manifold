package com.au12.manifold.ui

import android.view.accessibility.AccessibilityManager
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.gestures.awaitEachGesture
import androidx.compose.foundation.gestures.awaitFirstDown
import androidx.compose.foundation.gestures.calculatePan
import androidx.compose.foundation.gestures.calculateZoom
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.outlined.Close
import androidx.compose.material.icons.outlined.KeyboardArrowDown
import androidx.compose.material3.DropdownMenu
import androidx.compose.material3.DropdownMenuItem
import androidx.compose.material3.Icon
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.draw.clipToBounds
import androidx.compose.ui.draw.drawBehind
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.layout.boundsInRoot
import androidx.compose.ui.layout.onGloballyPositioned
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.semantics.LiveRegionMode
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.clearAndSetSemantics
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.liveRegion
import androidx.compose.ui.semantics.selected
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.semantics.stateDescription
import androidx.compose.ui.text.AnnotatedString
import androidx.compose.ui.text.LinkAnnotation
import androidx.compose.ui.text.SpanStyle
import androidx.compose.ui.text.TextLinkStyles
import androidx.compose.ui.text.buildAnnotatedString
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextDecoration
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.text.withLink
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.au12.manifold.Core
import com.au12.manifold.Machine
import com.au12.manifold.S
import kotlin.math.abs
import kotlin.math.roundToInt

/** The walk through the simulation, over the engine itself. `core/show.hpp` has the pages, the words and what is written on the picture. As TourScreen.swift, and as tour.js on the web. Large words may push the picture together only so far. */
@Composable fun TourScreen(m: Machine, stage: Stage) = BoxWithConstraints(Modifier.fillMaxSize()) {
    val reads = LocalContext.current.getSystemService(AccessibilityManager::class.java); LaunchedEffect(m.tour) { m.reader = reads?.isTouchExplorationEnabled == true }
    AtMost(if (maxHeight.flat) 1.1f else 1.3f) { Walk(m, stage) }
}
/** One finger to the side turns the page, wherever nothing else is to be pressed. A tap on the picture holds it still, and two fingers turn the engine. */
private fun Modifier.leafed(m: Machine, stage: Stage) = pointerInput(m) { awaitEachGesture {
    val d = awaitFirstDown(requireUnconsumed = false); m.fingers = true; var free = !d.isConsumed; var many = false; var far = Offset.Zero
    if (free && m.word >= 0) { m.word = -1; free = false }
    do { val e = awaitPointerEvent(); if (e.changes.any { it.isConsumed }) free = false
        if (free && e.changes.count { it.pressed } > 1) { many = true; val pan = e.calculatePan(); val zoom = e.calculateZoom(); Core.drag((pan.x / density).toDouble(), (pan.y / density).toDouble()); if (zoom != 1f) Core.pinch(zoom.toDouble()) }
        e.changes.firstOrNull { it.id == d.id }?.let { far = it.position - d.position } } while (e.changes.any { it.pressed })
    m.fingers = false; if (!free || many) return@awaitEachGesture
    if (abs(far.x) > 48.dp.toPx() && abs(far.x) > abs(far.y) * 1.4f) { if (far.x < 0) m.onward() else if (m.tour > 0) m.backward() } else if (far.getDistance() < 8.dp.toPx() && stage.sheet.contains(d.position)) m.still(!m.still)
} }
/** The floor behind what is to be read, out to the edges of the screen, so that no part of the engine runs through it. */
private fun Modifier.floored(left: Boolean, top: Boolean, bottom: Boolean, fade: Dp = 0.dp) = drawBehind { val o = 3000f; val x = if (left) -o else 0f; val y = if (top) -o else 0f; drawRect(C.floor, Offset(x, y), Size(size.width - x + o, size.height - y + if (bottom) o else 0f)); val f = fade.toPx(); if (f > 0) drawRect(Brush.horizontalGradient(listOf(C.floor.copy(alpha = 0f), C.floor), -f, 0f), Offset(-f, -o), Size(f, size.height + 2 * o)) }

@Composable private fun Walk(m: Machine, stage: Stage) = BoxWithConstraints(Modifier.fillMaxSize().leafed(m, stage)) {
    val beside = maxWidth > maxHeight; val flat = beside && maxHeight.flat; val wide = maxWidth; val column = (wide * 0.34f).coerceIn(236.dp, 480.dp)
    val sheet: @Composable (Modifier) -> Unit = { at -> val seen = remember(m.tour, m.shown) { Core.text(Core.SHOW_SEEN, m.tour.toDouble()) }; Box(at) { Instrument(m, Core.SHOW, Modifier.fillMaxSize().clipToBounds().onGloballyPositioned { stage.sheet = it.boundsInRoot() }.semantics { contentDescription = seen }); Which(m, Modifier.align(Alignment.TopEnd)) } }
    val inside = Modifier.fillMaxSize().windowInsetsPadding(WindowInsets.safeDrawing).padding(horizontal = if (beside && !flat) 32.dp else 16.dp).padding(top = if (flat) 2.dp else 6.dp, bottom = if (flat) 8.dp else 12.dp)
    if (flat) Row(inside) {
        sheet(Modifier.weight(1f).fillMaxHeight()); Spacer(Modifier.width(16.dp))
        Column(Modifier.width(column).fillMaxHeight().floored(false, true, true, 16.dp)) { Top(m, false); Words(m, true, false); Spacer(Modifier.weight(1f)); Tries(m, true); Spacer(Modifier.height(6.dp)); Buttons(m, true, column) }
    } else if (beside) Column(inside) {
        Top(m, true, Modifier.floored(true, true, false)); Row(Modifier.weight(1f).padding(top = 12.dp)) { sheet(Modifier.weight(1f).fillMaxHeight()); Spacer(Modifier.width(40.dp))
            Column(Modifier.width(column).fillMaxHeight().floored(false, false, true, 40.dp), Arrangement.Center) { Words(m, false, true); Spacer(Modifier.height(20.dp)); Tries(m, false); Spacer(Modifier.height(20.dp)); Buttons(m, false, column) } }
    } else Column(inside, horizontalAlignment = Alignment.CenterHorizontally) {
        Top(m, wide >= 700.dp, Modifier.floored(true, true, false)); sheet(Modifier.weight(1f).fillMaxWidth())
        Column(Modifier.widthIn(max = 620.dp).fillMaxWidth().floored(true, false, true).padding(top = 6.dp)) { Words(m, false, wide >= 700.dp); Spacer(Modifier.height(8.dp)); Tries(m, false); Spacer(Modifier.height(10.dp)); Buttons(m, false, minOf(wide - 32.dp, 620.dp)) }
    }
}
/** The engine the page is about, over the picture. A press opens the list of all it can be about, in the families of the garage. */
@Composable private fun Which(m: Machine, modifier: Modifier) = Box(modifier) { var open by remember(m.tour) { mutableStateOf(false) }
    Row(Modifier.height(44.dp).padding(vertical = 4.dp).widthIn(max = 230.dp).background(C.iron2, RoundedCornerShape(11.dp)).border(1.dp, C.line2, RoundedCornerShape(11.dp)).clickable(role = Role.DropdownList) { open = true }.semantics(true) { contentDescription = "Engine" }.padding(start = 12.dp, end = 6.dp), Arrangement.spacedBy(4.dp), Alignment.CenterVertically) {
        Text(m.shown.short, Modifier.weight(1f, false), style = T.small, color = C.chalk, fontWeight = FontWeight.SemiBold, maxLines = 1, overflow = TextOverflow.Ellipsis); Icon(Icons.Outlined.KeyboardArrowDown, null, Modifier.size(18.dp), C.quiet) }
    DropdownMenu(open, { open = false }, Modifier.heightIn(max = 420.dp), containerColor = C.iron2) { m.offered.groupBy { it.family }.forEach { (family, cars) ->
        Text(family, Modifier.padding(horizontal = 12.dp, vertical = 8.dp).semantics { heading() }, style = T.small)
        cars.forEach { c -> val now = c.index == m.shown.index; DropdownMenuItem({ Text(c.name, color = if (now) C.chalk else C.soft, fontWeight = if (now) FontWeight.SemiBold else FontWeight.Normal) }, { open = false; m.pick(c) }, Modifier.semantics { selected = now }) } } }
}
/** The chapters, each as full as its pages were seen, and the cross. Where five names have no room, the bar says where you are. */
@Composable private fun Top(m: Machine, names: Boolean, modifier: Modifier = Modifier) = Row(modifier.fillMaxWidth().height(44.dp), Arrangement.spacedBy(8.dp)) {
    val now = Core.showChapter(m.tour); Box(Modifier.weight(1f).fillMaxHeight()) {
        Row(Modifier.fillMaxSize(), Arrangement.spacedBy(6.dp)) { for (c in 0..Core.showChapter(Machine.PAGES - 1)) { val from = Core.showFirst(c); val name = remember(c, m.shown) { Core.text(Core.SHOW_CHAPTER, from.toDouble()) }
            Box(Modifier.weight(1f).fillMaxHeight().clickable(remember { MutableInteractionSource() }, null, role = Role.Button) { m.chapter(c) }.semantics { contentDescription = "Chapter ${c + 1}, $name"; selected = c == now }) {
                if (names) Text(name, Modifier.align(Alignment.CenterStart).padding(bottom = 7.dp).clearAndSetSemantics { }, style = T.small, fontWeight = FontWeight.SemiBold, color = if (c == now) C.chalk else C.quiet, maxLines = 1, autoSize = shrink(13, 0.8f))
                Canvas(Modifier.fillMaxWidth().align(Alignment.BottomCenter).padding(bottom = 5.dp).height(4.dp)) { m.beat; val r = CornerRadius(size.height / 2); drawRoundRect(C.iron3, cornerRadius = r); val full = if (c < now) 1f else if (c > now) 0f else (m.tour - from + if (m.turns) m[S.SHOW_OVER].coerceIn(0f, 1f) else 1f) / (Core.showFirst(c + 1) - from); if (full > 0) drawRoundRect(C.chalk, size = Size(size.width * full, size.height), cornerRadius = r) }
            } } }
        if (!names) Text(about(m, m.tour), Modifier.padding(top = 6.dp).clearAndSetSemantics { }, style = T.small, maxLines = 1, overflow = TextOverflow.Ellipsis, autoSize = shrink(13, 0.8f))
    }
    IconPress(Icons.Outlined.Close, "Close", { m.leaveTour() }, Modifier.size(44.dp))
}
@Composable private fun about(m: Machine, i: Int) = remember(m.shown, i) { Core.text(Core.SHOW_SMALL, i.toDouble()) }
/** Every page's words lie on one place, so nothing moves when one follows the other. So do the text and what its terms mean. */
@Composable private fun Words(m: Machine, flat: Boolean, about: Boolean) = Box(Modifier.fillMaxWidth()) { for (i in 0 until Machine.PAGES) {
    val now = i == m.tour; val bare = i == Machine.LIVE && now && !m.canFlip; val said = remember(m.shown, i, bare, m.settings) { listOf(Core.SHOW_HEAD, if (bare) Core.SHOW_OTHER else Core.SHOW_TEXT, Core.SHOW_TERMS).map { Core.text(it, i.toDouble()) } }
    val terms = remember(said) { said[2].split('\n').filter { '|' in it }.map { it.substringBefore('|') to it.substringAfter('|') } }; val open = if (now) m.word else -1; val body = if (flat) T.body.copy(fontSize = 14.sp, lineHeight = 18.5.sp) else T.body
    Column(if (now) Modifier.fillMaxWidth() else Modifier.fillMaxWidth().alpha(0f).clearAndSetSemantics { }) {
        if (about) Text(about(m, i), style = T.small, maxLines = 1, overflow = TextOverflow.Ellipsis)
        Text(said[0], Modifier.padding(top = if (flat) 2.dp else 0.dp, bottom = 4.dp).semantics { heading() }, style = if (flat) T.title.copy(fontSize = 20.sp, lineHeight = 23.sp) else T.title)
        Box { Text(written(said[1], now && open < 0) { m.word = it; m.buzz.click() }, if (open < 0) Modifier else Modifier.alpha(0f).clearAndSetSemantics { }, style = body)
            terms.forEachIndexed { k, (term, means) -> Term(term, means, k == open, body) { m.word = -1; m.buzz.click() } } }
    }
} }
/** The text of a page. Its [terms] are links to what they mean, on the page that is open. */
private fun written(t: String, links: Boolean, open: (Int) -> Unit): AnnotatedString = buildAnnotatedString {
    val look = SpanStyle(C.chalk, fontWeight = FontWeight.SemiBold, textDecoration = TextDecoration.Underline); var k = 0
    t.split('[', ']').forEachIndexed { i, part -> if (i % 2 == 0) append(part) else { val n = k++; if (links) withLink(LinkAnnotation.Clickable("term$n", TextLinkStyles(look)) { open(n) }) { append(part) } else { pushStyle(look); append(part); pop() } } }
}
@Composable private fun Term(term: String, means: String, open: Boolean, body: androidx.compose.ui.text.TextStyle, close: () -> Unit) = Box(if (!open) Modifier.alpha(0f).clearAndSetSemantics { } else Modifier.clickable(remember { MutableInteractionSource() }, null, onClickLabel = "Back to the text", role = Role.Button, onClick = close).semantics(true) { liveRegion = LiveRegionMode.Polite }) {
    Text(buildAnnotatedString { pushStyle(SpanStyle(C.chalk, fontWeight = FontWeight.SemiBold)); append(term.replaceFirstChar { it.uppercase() }); pop(); append("\n$means") }, Modifier.drawBehind { drawRect(C.chalk, Offset(0f, 3.dp.toPx()), Size(2.dp.toPx(), size.height - 6.dp.toPx())) }.padding(start = 12.dp, end = 26.dp), style = body)
    Icon(Icons.Outlined.Close, null, Modifier.align(Alignment.TopEnd).size(20.dp), C.quiet)
}
/** What you can try on this page. It has its place on every page, or the engine would change its size from one to the next. */
@Composable private fun Tries(m: Machine, flat: Boolean) = Row(Modifier.fillMaxWidth().widthIn(max = 460.dp).heightIn(min = 31.dp + 19.dp * LocalDensity.current.fontScale), Arrangement.spacedBy(8.dp), Alignment.CenterVertically) {
    val i = m.tour; val pedal = Core.showPedal(i) == 1; val slides = Core.showSlides(i); val off = remember(i, m.shown) { Core.text(Core.SHOW_OFF, i.toDouble()) }; val high = Modifier.height(if (flat) 46.dp else 48.dp)
    if (pedal) Held("Hold the gas", high.weight(1f)) { m.pedals(if (it) 1.0 else 0.0, 0.0) }
    if (slides > 0) Column(Modifier.weight(1.5f)) { m.beat; val v = if (m.slide >= 0) m.slide else m[S.SHOW_SLID].coerceIn(0f, 1f); val ends = remember(i) { listOf(Core.SHOW_FROM, Core.SHOW_TO).map { Core.text(it, i.toDouble()) } }
        Slide(v, { m.slide(it) }, modifier = Modifier.semantics { stateDescription = if (v < 0.005f) ends[0] else if (v > 0.995f) ends[1] else "${(v * 100).roundToInt()}%" }.height(32.dp), name = if (slides == 1) "Speed of the clock" else "How far the parts are taken apart")
        Row(Modifier.clearAndSetSemantics { }) { Text(ends[0], style = T.small, color = C.soft, maxLines = 1); Spacer(Modifier.weight(1f)); Text(ends[1], style = T.small, color = C.soft, maxLines = 1) } }
    if (off.isNotEmpty() && m.canFlip) Plain(if (m.flipped) Core.text(Core.SHOW_ON, i.toDouble()) else off, { m.flip(!m.flipped) }, high.weight(if (flat) 1.3f else 1f), pad = 8.dp)
    if (i == 0 && m.left > 1) Plain("Go on: " + remember(m.left) { Core.text(Core.SHOW_HEAD, m.left.toDouble()) }, { m.tour(m.left) }, high, pad = 12.dp) else if (pedal && !m.canFlip) Spacer(Modifier.weight(1f))
}
/** Back, Next and what is between them have one place on every page. */
@Composable private fun Buttons(m: Machine, flat: Boolean, room: Dp) = Row(Modifier.fillMaxWidth(), Arrangement.spacedBy(6.dp), Alignment.CenterVertically) { val at = m.tour; val narrow = room < 300.dp; val leave = remember(at) { Core.text(Core.SHOW_LEAVE, at.toDouble()) }
    Plain(if (at > 0) "Back" else if (m.store.toured) "Close" else "Skip", { m.backward() }, Modifier.widthIn(min = if (narrow) 66.dp else 88.dp), pad = 8.dp)
    Box(Modifier.weight(1f), Alignment.Center) { if (Core.showPauses(at) == 1) Hold(m) else if (leave.isNotEmpty() && room >= 385.dp) Plain(leave, { m.leaveTour(if (at == Machine.LIVE) Machine.BOOST else at) }) }      // where it has no room, the cross does the same
    Plain(if (at == 0 && m.left > 1) "From the start" else remember(at) { Core.text(Core.SHOW_BUTTON, at.toDouble()) }, { m.onward() }, Modifier.widthIn(min = if (narrow) 116.dp else 148.dp), on = true, pad = 12.dp)
}
/** Holds sound and picture still, and shows how much of the page is over. */
@Composable private fun Hold(m: Machine) = Canvas(Modifier.size(46.dp).clickable(remember { MutableInteractionSource() }, null, role = Role.Button) { m.still(!m.still) }.semantics { contentDescription = if (m.still) "Go on" else "Pause" }) {
    m.beat; val u = 1.dp.toPx(); val w = Stroke(3 * u, cap = StrokeCap.Butt); val ring = Size(size.width - 3 * u, size.height - 3 * u); val at = Offset(1.5f * u, 1.5f * u); drawArc(C.line2, 0f, 360f, false, at, ring, style = w); drawArc(C.chalk, -90f, 360 * m[S.SHOW_OVER].coerceIn(0f, 1f), false, at, ring, style = w)
    if (m.still) drawPath(Path().apply { moveTo(center.x - 4 * u, center.y - 7.5f * u); lineTo(center.x + 8 * u, center.y); lineTo(center.x - 4 * u, center.y + 7.5f * u); close() }, C.chalk) else for (x in listOf(-4f, 4f)) drawLine(C.chalk, Offset(center.x + x * u, center.y - 7 * u), Offset(center.x + x * u, center.y + 7 * u), 3 * u)
}
