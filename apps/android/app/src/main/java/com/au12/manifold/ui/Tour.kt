package com.au12.manifold.ui

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.gestures.detectHorizontalDragGestures
import androidx.compose.foundation.layout.*
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.outlined.Close
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.draw.clipToBounds
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.semantics.clearAndSetSemantics
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.au12.manifold.Core
import com.au12.manifold.Machine
import kotlin.math.abs

/** The walk through the simulation. `core/show.hpp` draws it and has the words. As TourScreen.swift, and as tour.js on the web. Large words may push the picture together only so far. */
@Composable fun TourScreen(m: Machine) = BoxWithConstraints(Modifier.fillMaxSize()) { AtMost(if (maxHeight.flat) 1.1f else 1.3f) { Walk(m) } }
@Composable private fun Walk(m: Machine) = BoxWithConstraints(Modifier.fillMaxSize().background(C.floor).pointerInput(Unit) { awaitPointerEventScope { while (true) awaitPointerEvent() } }) {
    val beside = maxWidth > maxHeight; val flat = maxHeight.flat; val wide = maxWidth
    val picture: @Composable (Modifier) -> Unit = { at -> Instrument(m, Core.SHOW, at.clipToBounds().pointerInput(Unit) { var far = 0f; detectHorizontalDragGestures({ far = 0f }, { if (abs(far) > 48.dp.toPx()) m.tour(m.tour + if (far < 0) 1 else -1) }) { _, d -> far += d } }) }
    val inside = Modifier.fillMaxSize().windowInsetsPadding(WindowInsets.safeDrawing).padding(horizontal = if (beside && !flat) 32.dp else 16.dp, vertical = if (flat) 8.dp else 14.dp)
    if (beside) Row(inside, Arrangement.spacedBy(if (flat) 14.dp else 40.dp)) {
        picture(Modifier.weight(1f).fillMaxHeight())
        Box(Modifier.width((wide * 0.34f).coerceIn(236.dp, 440.dp)).fillMaxHeight()) {
            Column(Modifier.fillMaxWidth().align(Alignment.Center)) { Words(m, flat); Spacer(Modifier.height(if (flat) 8.dp else 24.dp)); Buttons(m, !flat, (wide * 0.34f).coerceIn(236.dp, 440.dp)) }
            IconPress(Icons.Outlined.Close, "Close", { m.leaveTour() }, Modifier.align(Alignment.TopEnd).size(if (flat) 40.dp else 48.dp))
        }
    } else Column(inside, horizontalAlignment = Alignment.CenterHorizontally) {
        picture(Modifier.weight(1f).fillMaxWidth())
        Box(Modifier.padding(top = 12.dp, bottom = 12.dp).widthIn(max = 620.dp).fillMaxWidth()) { Words(m, false); IconPress(Icons.Outlined.Close, "Close", { m.leaveTour() }, Modifier.align(Alignment.TopEnd).size(40.dp)) }
        Buttons(m, true, wide - 32.dp)
    }
}
/** Every page's words lie on one place, so nothing moves when one follows the other. */
@Composable private fun Words(m: Machine, flat: Boolean) = Box { for (i in 0 until Machine.PAGES) {
    val now = i == m.tour; val pedal = remember(i) { Core.showPedal(i) == 1 }; val has = remember(i) { Core.text(Core.SHOW_OFF, i.toDouble()).isNotEmpty() }; val say = remember(m.car.id, i, now && m.canFlip) { listOf(Core.SHOW_HEAD, if (i == Machine.LIVE && now && !m.canFlip) Core.SHOW_OTHER else Core.SHOW_TEXT, Core.SHOW_SMALL).map { Core.text(it, i.toDouble()) } }
    Column(if (now) Modifier else Modifier.alpha(0f).clearAndSetSemantics { }) {
        Text(say[2].ifEmpty { remember(m.car.id) { Core.text(Core.SHOW_ENGINE, i.toDouble()) } }, Modifier.padding(end = 48.dp), style = T.small, maxLines = 1, overflow = TextOverflow.Ellipsis, autoSize = shrink(13, 0.7f))
        Text(say[0], Modifier.padding(end = if (i == 0 && !flat) 44.dp else 0.dp, bottom = 4.dp).semantics { heading() }, style = if (flat) T.title.copy(fontSize = 21.sp, lineHeight = 25.sp) else T.title); Text(say[1], style = if (flat) T.body.copy(fontSize = 13.5.sp, lineHeight = 17.5.sp) else T.body)
        if (pedal || has) Row(Modifier.padding(top = if (flat) 6.dp else 10.dp).height(if (flat) 44.dp else 52.dp).widthIn(max = 380.dp).fillMaxWidth(), Arrangement.spacedBy(8.dp)) { if (now) {
            if (pedal) Held("Hold the gas", Modifier.weight(1f).fillMaxHeight()) { m.pedals(if (it) 1.0 else 0.0, 0.0) }
            if (has && m.canFlip) Plain(Core.text(if (m.flipped) Core.SHOW_ON else Core.SHOW_OFF, i.toDouble()), { m.flip(!m.flipped) }, Modifier.weight(1.25f).fillMaxHeight()) else Spacer(Modifier.weight(1.25f))
            if (!pedal) Spacer(Modifier.weight(1f))
        } }
    }
} }
@Composable private fun Buttons(m: Machine, dots: Boolean, room: Dp) = Row(Modifier.widthIn(max = 620.dp).fillMaxWidth(), Arrangement.spacedBy(8.dp), Alignment.CenterVertically) { val at = m.tour; val whole = room >= 318.dp * LocalDensity.current.fontScale
    Plain(if (at == 0) "Skip" else "Back", { if (at == 0) m.leaveTour() else m.tour(at - 1) })
    if (at == Machine.LIVE && dots && whole) { Spacer(Modifier.weight(1f)); Plain(remember { Core.text(Core.SHOW_LEAVE, at.toDouble()) }, { m.leaveTour() }); Spacer(Modifier.weight(1f)) }        // the cross does the same
    else Canvas(Modifier.weight(1f).height(7.dp)) { val all = if (at <= Machine.LIVE) 0..Machine.LIVE else Machine.BOOST until Machine.PAGES; val n = all.count(); val r = size.height / 2; val step = minOf(4 * r, (size.width - 2 * r) / (n - 1)); if (dots && step >= 3 * r) all.forEachIndexed { k, i -> drawCircle(if (i == at) C.chalk else C.line2, r, center.copy(x = center.x + (k - (n - 1) / 2f) * step)) } }      // closer together where a phone is narrow, and gone where they would touch
    Plain(remember(at) { Core.text(Core.SHOW_BUTTON, at.toDouble()) }, { if (at == Machine.PAGES - 1) m.leaveTour() else m.tour(at + 1) }, on = true)
}
