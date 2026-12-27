package com.au12.manifold.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.grid.GridCells
import androidx.compose.foundation.lazy.grid.GridItemSpan
import androidx.compose.foundation.lazy.grid.LazyVerticalGrid
import androidx.compose.foundation.lazy.grid.items
import androidx.compose.foundation.lazy.grid.rememberLazyGridState
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.selection.selectableGroup
import androidx.compose.foundation.selection.toggleable
import androidx.compose.foundation.text.BasicTextField
import androidx.compose.foundation.text.KeyboardActions
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.outlined.*
import androidx.compose.material.icons.automirrored.outlined.*
import androidx.compose.material.icons.rounded.Star
import androidx.compose.material3.Icon
import androidx.compose.material3.Text
import androidx.compose.runtime.*
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Rect
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.layout.boundsInParent
import androidx.compose.ui.layout.onPlaced
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.platform.LocalFocusManager
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.selected
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.input.ImeAction
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import com.au12.manifold.Car
import com.au12.manifold.Core
import com.au12.manifold.Kit
import com.au12.manifold.Machine
import com.au12.manifold.Page
import com.au12.manifold.Panel
import com.au12.manifold.S
import com.au12.manifold.Section
import com.au12.manifold.Tweak
import kotlinx.coroutines.delay

/** Every engine, to look through or to search. */
@Composable fun GarageScreen(m: Machine) {
    var text by rememberSaveable { mutableStateOf("") }; var family by rememberSaveable { mutableStateOf("") }; val builds = remember { m.store.builds(m.garage.cars) }; val focus = LocalFocusManager.current
    val found = remember(text, family, if (family == STARRED) m.favorites else null) { m.garage.find(text).filter { family.isEmpty() || it.family == family || family == STARRED && it.id in m.favorites } }
    val at = rememberLazyGridState(); LaunchedEffect(text, family) { at.scrollToItem(0) }
    LaunchedEffect(Unit) { if (text.isEmpty() && family.isEmpty()) { var n = 0; for (f in m.garage.families) { n++; val own = m.garage.cars.filter { it.family == f }; val k = own.indexOfFirst { it.id == m.car.id }; if (k >= 0) { val i = n + k; at.scrollToItem(i); val seen = at.layoutInfo; seen.visibleItemsInfo.find { it.index == i }?.let { at.scrollToItem(i, -((seen.viewportSize.height - it.size.height) / 2).coerceAtLeast(0)) }; break }; n += own.size } } }
    Column(Modifier.fillMaxSize().background(C.floor).windowInsetsPadding(WindowInsets.safeDrawing.only(WindowInsetsSides.Top + WindowInsetsSides.Horizontal))) {
        Row(Modifier.padding(horizontal = 14.dp, vertical = 10.dp), Arrangement.spacedBy(8.dp), Alignment.CenterVertically) {
            Row(Modifier.weight(1f).height(48.dp).clip(Small).background(C.iron).border(1.dp, C.line, Small).padding(horizontal = 13.dp), verticalAlignment = Alignment.CenterVertically) {
                Icon(Icons.Outlined.Search, null, Modifier.size(20.dp), C.quiet); Spacer(Modifier.width(9.dp))
                Box(Modifier.weight(1f)) { if (text.isEmpty()) Text("Search ${m.garage.cars.size} engines", style = T.item, color = C.quiet, maxLines = 1); BasicTextField(text, { text = it }, Modifier.fillMaxWidth().semantics { contentDescription = "Search" }, textStyle = T.item, singleLine = true, cursorBrush = SolidColor(C.chalk), keyboardOptions = KeyboardOptions(imeAction = ImeAction.Search, autoCorrectEnabled = false), keyboardActions = KeyboardActions(onSearch = { focus.clearFocus() })) }
                if (text.isNotEmpty()) Icon(Icons.Outlined.Close, "Clear", Modifier.clip(Small).clickable { text = "" }.padding(6.dp).size(20.dp), C.soft)
            }
            IconPress(Icons.Outlined.Shuffle, "Surprise me", { m.surprise() }); IconPress(Icons.Outlined.Close, "Back to the engine", { m.page = Page.DRIVE })
        }
        Row(Modifier.horizontalScroll(rememberScrollState()).padding(horizontal = 14.dp).padding(bottom = 8.dp), Arrangement.spacedBy(8.dp)) { Chip("All", family.isEmpty()) { family = "" }; Chip("Favorites", family == STARRED) { family = STARRED }; m.garage.families.forEach { f -> Chip(f, family == f) { family = f } } }
        if (found.isEmpty()) Column(Modifier.fillMaxWidth().padding(top = 60.dp, start = 30.dp, end = 30.dp), horizontalAlignment = Alignment.CenterHorizontally) { Text(if (family == STARRED && text.isEmpty()) "No favorites yet" else "No engine matches", style = T.head); Text(if (family == STARRED && text.isEmpty()) "Tap the star on an engine to keep it here." else "Try a maker, a layout such as V8, or a code such as 2JZ.", Modifier.padding(top = 6.dp), style = T.body) }
        LazyVerticalGrid(GridCells.Adaptive(148.dp), Modifier.fillMaxSize(), at, PaddingValues(14.dp, 4.dp, 14.dp, 14.dp + WindowInsets.navigationBars.asPaddingValues().calculateBottomPadding()), horizontalArrangement = Arrangement.spacedBy(10.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
            for (f in m.garage.families) { val own = found.filter { it.family == f }; if (own.isEmpty()) continue
                item(span = { GridItemSpan(maxLineSpan) }, key = "f $f") { Column(Modifier.padding(top = 20.dp, bottom = 4.dp).semantics(mergeDescendants = true) { heading() }, Arrangement.spacedBy(2.dp)) { Text(f, style = T.group); Text(m.garage.range(own), style = T.small, color = C.soft) } }
                items(own, key = { it.id }) { c -> CarCard(m, c, c.id in builds) } }
        }
    }
}
private const val STARRED = "*"
@Composable private fun CarCard(m: Machine, c: Car, built: Boolean) { val on = c.id == m.car.id; val starred = c.id in m.favorites
    Box(Modifier.fillMaxWidth().clip(Round).background(if (on) C.iron3 else C.iron).border(if (on) 2.dp else 1.dp, if (on) C.chalk else C.line, Round).clickable(role = Role.Button) { m.buzz.click(); m.choose(c) }.semantics { selected = on; contentDescription = c.name }) {
        Column { Portrait(c, Modifier.fillMaxWidth().padding(start = 18.dp, end = 18.dp, top = 26.dp, bottom = 10.dp))
            Column(Modifier.padding(start = 14.dp, end = 10.dp, bottom = 13.dp)) { Text(c.short, style = T.item, maxLines = 2, overflow = TextOverflow.Ellipsis); Text(c.facts, Modifier.padding(top = 2.dp), style = T.label, color = if (on) C.soft else C.quiet, maxLines = 2, overflow = TextOverflow.Ellipsis) } }
        if (c.modded) Text("Modded", Modifier.padding(10.dp).border(1.dp, C.line, Small).padding(horizontal = 8.dp, vertical = 3.dp), style = T.label, color = C.chalk)
        else if (built) Icon(Icons.Outlined.Build, "Changed from stock", Modifier.padding(12.dp).size(18.dp), C.soft)
        Icon(if (starred) Icons.Rounded.Star else Icons.Outlined.StarBorder, if (starred) "Not a favorite any more" else "Add to favorites", Modifier.align(Alignment.TopEnd).clip(Small).clickable { m.favorite(c) }.padding(12.dp).size(22.dp), if (starred) C.chalk else C.quiet)
    }
}

/** Exhaust and tune. The exhaust side shows the pipes from below while you change them, and the gas stays within reach. */
@Composable fun BuildPanel(m: Machine, modifier: Modifier, low: Boolean = false) {
    var tab by rememberSaveable { mutableIntStateOf(0) }; val c = m.car
    LaunchedEffect(m.build, c) { delay(450); m.settled() }
    LaunchedEffect(tab) { Core.view(if (tab == 0) 1 else 0); Core.set(Core.POINT, 0.0) }
    Column(modifier.clip(androidx.compose.foundation.shape.RoundedCornerShape(topStart = 22.dp, topEnd = 22.dp)).background(C.iron)) {
        Row(Modifier.padding(12.dp, 10.dp, 12.dp, 6.dp), Arrangement.spacedBy(8.dp), Alignment.CenterVertically) { Segments(listOf(0 to "Exhaust", 1 to "Engine"), tab, Modifier.weight(1f), 48.dp) { m.buzz.click(); tab = it }; if (c.changes(m.build) > 0) IconPress(Icons.Outlined.RestartAlt, "Back to stock", { m.reset() }) else if (m.before != null) IconPress(Icons.AutoMirrored.Outlined.Undo, "Bring your build back", { m.unreset() }); IconPress(Icons.Outlined.Close, "Done", { m.open(Panel.BUILD) }) }
        Measured(m)
        if (tab == 0 && !low) Instrument(m, Core.STRIP, Modifier.fillMaxWidth().height(58.dp).padding(horizontal = 12.dp))
        key(tab, c.id) { Column(Modifier.weight(1f).verticalScroll(rememberScrollState()).padding(bottom = 14.dp)) {
            Kits(m, if (tab == 0) c.presets else c.maps, tab == 1)
            if (tab == 1) { Text("Power, against stock (dashed)", Modifier.padding(14.dp, 14.dp, 14.dp, 6.dp), style = T.small); val runs by remember { derivedStateOf { m.beat; m[S.DYNO] } }; val pen = rememberPen()
                androidx.compose.foundation.Canvas(Modifier.fillMaxWidth().height(130.dp).padding(horizontal = 14.dp)) { runs; with(pen) { play(Core.ink(Core.DYNO_SHEET, (size.width / density).toDouble(), (size.height / density).toDouble())) } } }
            (if (tab == 0) c.exhaust else c.tune).filter { it.shown(m.build) }.forEach { s -> key(s.title) { SectionRows(m, s) } }
        } }
        Row(Modifier.background(C.iron).padding(12.dp, 8.dp).windowInsetsPadding(WindowInsets.navigationBars.only(WindowInsetsSides.Bottom)), Arrangement.spacedBy(8.dp)) {
            if (!m.on) Plain("Start the engine", { m.ignition() }, Modifier.weight(1f).height(56.dp)) else RevBar("Hold to rev", Modifier.weight(1f)) { m.buzz.touching = it > 0; m.pedals(it.toDouble(), 0.0) }
            if (c.changes(m.build) > 0) Held(if (m.stock) "Stock" else "Hold for stock", Modifier.width(132.dp)) { m.compare(it) }
        }
    }
}
@Composable private fun Measured(m: Machine) { val runs by remember { derivedStateOf { m.beat; m[S.DYNO] } }; val v = remember(runs, m.car) { Core.text(Core.DYNO_POWER, 0.0) to Core.text(Core.DYNO_LOUD, 0.0) }
    Column(Modifier.padding(horizontal = 14.dp, vertical = 2.dp)) { Text(v.first, style = T.item, maxLines = 1, overflow = TextOverflow.Ellipsis); Text(v.second.ifEmpty { " " }, style = T.small, maxLines = 1, overflow = TextOverflow.Ellipsis) } }

/** A row to swipe through. It opens with the [chosen] one in the middle, and after that moves only when what is chosen isn't wholly in view. */
@Composable private fun Shelf(count: Int, chosen: Int, modifier: Modifier = Modifier, item: @Composable (Int) -> Unit) { val at = rememberScrollState(); val spans = remember { HashMap<Int, Rect>() }; var opened by remember { mutableStateOf(false) }; val edge = with(LocalDensity.current) { 14.dp.toPx() }
    LaunchedEffect(chosen) {
        if (chosen < 0) { opened = true; return@LaunchedEffect }
        while (spans[chosen] == null || at.viewportSize == 0) withFrameNanos { }
        val s = spans[chosen]!!; val wide = at.viewportSize
        if (!opened) at.scrollTo((s.center.x + edge - wide / 2f).toInt()) else if (s.left + edge < at.value) at.animateScrollTo(s.left.toInt()) else if (s.right + edge > at.value + wide) at.animateScrollTo((s.right + 2 * edge - wide).toInt()); opened = true
    }
    Row(Modifier.horizontalScroll(at).height(IntrinsicSize.Min).padding(horizontal = 14.dp).then(modifier).selectableGroup(), Arrangement.spacedBy(8.dp)) { repeat(count) { i -> Box(Modifier.onPlaced { spans[i] = it.boundsInParent() }, propagateMinConstraints = true) { item(i) } } }
}
@Composable private fun Kits(m: Machine, kits: List<Kit>, cards: Boolean) { val chosen = kits.indexOfFirst { it.fits(m.build) }
    Shelf(kits.size, chosen, Modifier.padding(vertical = 6.dp)) { i -> val k = kits[i]; if (!cards) Chip(k.name, i == chosen) { m.fit(k) } else Choice(k.name, k.text, i == chosen) { m.fit(k) } }
}
@Composable private fun Choice(name: String, text: String, on: Boolean, onClick: () -> Unit) = Column(Modifier.width(168.dp).fillMaxHeight().heightIn(min = 74.dp).plate(on).selectable(on, role = Role.RadioButton, onClick = onClick).padding(12.dp, 10.dp)) { Text(name, style = T.item, color = if (on) C.floor else C.chalk); if (text.isNotEmpty()) Text(text, Modifier.padding(top = 2.dp), style = T.small, color = if (on) C.iron3 else C.quiet) }

@Composable private fun SectionRows(m: Machine, s: Section) = Column(Modifier.padding(top = 16.dp)) {
    Text(s.title, Modifier.padding(horizontal = 14.dp).padding(bottom = 6.dp), style = T.strong)
    s.rows.filter { it.shown(m.build) }.forEach { r -> val touch = { Core.set(Core.POINT, s.point.toDouble()) }
        when (r.kind) {
            "pick" -> Shelf(r.options.size, r.options.indexOfFirst { it.v == m.build[r.id] }) { i -> val o = r.options[i]; Choice(o.name, o.text, m.build[r.id] == o.v) { touch(); m.buzz.click(); m.change(r.id, o.v) } }
            "seg" -> Column(Modifier.padding(horizontal = 14.dp, vertical = 4.dp)) { if (r.label != s.title) Text(r.label, Modifier.padding(bottom = 5.dp), style = T.item); Segments(r.options.map { it.v to it.name }, m.build[r.id], Modifier.fillMaxWidth()) { touch(); m.buzz.click(); m.change(r.id, it) }; if (r.hint.isNotEmpty()) Text(r.hint, Modifier.padding(top = 5.dp), style = T.small) }
            "flip" -> Row(Modifier.fillMaxWidth().toggleable(m.build[r.id] > 0, role = Role.Switch) { m.buzz.click(); m.change(r.id, if (it) r.on else 0.0) }.padding(horizontal = 14.dp, vertical = 9.dp), verticalAlignment = Alignment.CenterVertically) { Column(Modifier.weight(1f).padding(end = 12.dp)) { Text(r.label, style = T.item); if (r.hint.isNotEmpty()) Text(r.hint, style = T.small) }; Flip(m.build[r.id] > 0) }
            else -> SlideRow(m, r, touch)
        }
    }
}
@Composable private fun SlideRow(m: Machine, r: Tweak, touch: () -> Unit) { val v = m.build[r.id]; val span = r.max - r.min; val stock = m.car.stock[r.id]
    Column(Modifier.padding(horizontal = 14.dp, vertical = 6.dp)) {
        Row(Modifier.fillMaxWidth()) { Text(r.label, Modifier.weight(1f), style = T.item); Text(Core.text(Core.VALUE + r.id, v), style = T.item, color = if (kotlin.math.abs(v - stock) > 1e-6) C.chalk else C.quiet) }
        // It holds for a moment at the factory's value, so you can always find the way back.
        Slide(((v - r.min) / span).toFloat(), { x -> touch(); var n = r.min + x * span; if (r.step > 0) n = Math.round(n / r.step) * r.step; if (kotlin.math.abs(n - stock) < span * 0.018) { n = stock; if (v != stock) m.buzz.tick() }; m.change(r.id, n) }, name = r.label)
        if (r.hint.isNotEmpty()) Text(r.hint, style = T.small)
    }
}
