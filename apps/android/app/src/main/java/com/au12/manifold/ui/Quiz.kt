package com.au12.manifold.ui

import android.content.Intent
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.outlined.*
import androidx.compose.material.icons.automirrored.outlined.*
import androidx.compose.material3.Icon
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import com.au12.manifold.Core
import com.au12.manifold.Machine
import com.au12.manifold.Q

private val MODES = listOf(Triple(Icons.Outlined.Today, "Today's five", "The same five for everyone, new every day"), Triple(Icons.Outlined.MusicNote, "Easy ten", "Engines that sound nothing alike"), Triple(Icons.Outlined.GraphicEq, "Hard ten", "Close relatives"), Triple(Icons.Outlined.AllInclusive, "Endless", "Until you miss one"))

/** Guess the engine by ear: a fingerprint of its sound, six names, and a bar to rev it. */
@Composable fun QuizScreen(m: Machine, stage: Stage) = Box(Modifier.fillMaxSize()) {
    when (m.asked) { 0 -> Menu(m); 1, 2 -> AtMost(1.3f) { Question(m, stage) }; else -> Result(m) }
}

@Composable private fun Top(m: Machine, title: String, back: () -> Unit, modifier: Modifier = Modifier, end: @Composable RowScope.() -> Unit = {}) = Row(modifier.fillMaxWidth().windowInsetsPadding(WindowInsets.safeDrawing.only(WindowInsetsSides.Top + WindowInsetsSides.Horizontal)).padding(horizontal = 14.dp, vertical = 10.dp), Arrangement.spacedBy(12.dp), Alignment.CenterVertically) {
    IconPress(if (m.asked == 0) Icons.Outlined.Close else Icons.Outlined.ArrowBackIosNew, if (m.asked == 0) "Back to the engine" else "Leave this round", back); Text(title, Modifier.weight(1f), style = T.head); end()
}

@Composable private fun Menu(m: Machine) = BoxWithConstraints(Modifier.fillMaxSize().background(C.floor)) { val flat = flat(maxWidth, maxHeight); Column(Modifier.fillMaxSize(), horizontalAlignment = Alignment.CenterHorizontally) {
    Top(m, "Guess the engine", { m.quizLeave(true) })
    Column(Modifier.widthIn(max = if (flat) 760.dp else 520.dp).verticalScroll(rememberScrollState()).windowInsetsPadding(WindowInsets.safeDrawing.only(WindowInsetsSides.Bottom + WindowInsetsSides.Horizontal)).padding(horizontal = 16.dp, vertical = if (flat) 0.dp else 8.dp), Arrangement.spacedBy(if (flat) 8.dp else 12.dp)) {
        Text("You hear an engine and see the shape of its sound. Rev it, listen to how evenly it fires, and pick one of six. Headphones help.", Modifier.padding(bottom = if (flat) 2.dp else 6.dp), style = T.body)
        // On its side a phone has them two by two, or the last would be out of sight.
        MODES.indices.chunked(if (flat) 2 else 1).forEach { pair -> Row(Modifier.height(IntrinsicSize.Min), Arrangement.spacedBy(8.dp)) { pair.forEach { i -> val (icon, name, text) = MODES[i]; val played = if (i == 0) m.store.daily?.takeIf { it.first == m.today() } else null; val best = m.store.best(i)
            ModeCard(icon, name, played?.let { "Played today: ${dots(it.second)}" } ?: text, if (best > 0) "Best $best" else null, Modifier.weight(1f).fillMaxHeight(), flat) { if (i == 0 && m.store.daily?.first == m.today()) m.say("You have played today's five. A new set comes tomorrow") else m.quizBegin(i) } } } }      // whoever knows the answers can't play them again
    }
} }
private fun dots(marks: String) = marks.count { it != 'n' }.let { "$it of ${marks.length}" }
@Composable private fun ModeCard(icon: ImageVector, name: String, text: String, best: String?, modifier: Modifier, flat: Boolean, onClick: () -> Unit) = Press(onClick, modifier, shape = Round) {
    Row(Modifier.fillMaxWidth().padding(16.dp, if (flat) 11.dp else 16.dp), verticalAlignment = Alignment.CenterVertically) { Icon(icon, null, Modifier.size(28.dp), C.chalk); Spacer(Modifier.width(16.dp)); Column(Modifier.weight(1f)) { Text(name, style = T.head); Text(text, style = T.small, color = C.soft) }; if (best != null) Text(best, Modifier.padding(start = 10.dp), style = T.label) }
}

@Composable private fun Marks(m: Machine) { val marks = remember(m.quiz) { Core.text(Core.QUIZ_MARKS, 0.0) }; val n = m.ear(Q.SIZE); if (n <= 10) Row(Modifier.semantics { contentDescription = told(marks) }, horizontalArrangement = Arrangement.spacedBy(6.dp)) { repeat(n) { i -> Went(marks.getOrNull(i), 9.dp, if (i == m.ear(Q.AT)) C.chalk else C.line2) } } }
/** How an answer went: right is a full dot, with a hint a dot with a hole, wrong only a ring. So it doesn't take colours to read them. */
@Composable private fun Went(mark: Char?, side: Dp, yet: Color, modifier: Modifier = Modifier) = Canvas(modifier.size(side)) { val r = size.minDimension / 2; when (mark) { 'y' -> drawCircle(C.good); 'h' -> drawCircle(C.warn, r * 0.68f, style = Stroke(r * 0.64f)); 'n' -> drawCircle(C.red, r * 0.86f, style = Stroke(r * 0.28f)); else -> drawCircle(yet) } }
private fun told(marks: String) = "${marks.count { it == 'y' }} right, ${marks.count { it == 'h' }} with a hint, ${marks.count { it == 'n' }} wrong"

@Composable private fun Question(m: Machine, stage: Stage) = BoxWithConstraints(Modifier.fillMaxSize()) {
    val flat = flat(maxWidth, maxHeight); val low = maxHeight.flat; val told = m.asked == 2; val a = m.garage.cars[m.ear(Q.ANSWER)]; val right = m.ear(Q.PICKED) == a.index
    Top(m, if (m.ear(Q.SIZE) > 10) "In a row: ${m.ear(Q.RIGHT)}" else "${m.ear(Q.AT) + 1} of ${m.ear(Q.SIZE)}", { m.quizLeave(false) }, Modifier.align(Alignment.TopCenter).below(stage)) { Marks(m); Text(commas(m.ear(Q.SCORE)), style = T.number(26)) }
    val sheet: @Composable (Modifier) -> Unit = { mod -> Column(mod.widthIn(max = 560.dp).windowInsetsPadding(WindowInsets.safeDrawing.only(WindowInsetsSides.Bottom + WindowInsetsSides.Horizontal)).padding(horizontal = 14.dp).padding(bottom = 12.dp), Arrangement.spacedBy(if (low) 8.dp else 10.dp)) {
        if (told) Card { Column(Modifier.padding(16.dp)) {
            Text(if (right) (if (m.ear(Q.POINTS) > 130) "Right, and quick. ${m.ear(Q.POINTS)} points" else "Right. ${m.ear(Q.POINTS)} points") else "Not this time. You said ${m.garage.cars.getOrNull(m.ear(Q.PICKED))?.short ?: "nothing"}", style = T.item, color = if (right) C.good else C.warn)
            Text(a.name, Modifier.padding(top = 6.dp), style = T.title); Text(a.facts, Modifier.padding(top = 2.dp), style = T.small); Text(a.note.ifEmpty { a.blurb }, Modifier.padding(top = 8.dp), style = T.body) } }
        else { Text(remember(m.quiz) { Core.text(Core.QUIZ_HINT, 0.0) }.ifEmpty { "Which engine is this?" }, Modifier.fillMaxWidth(), style = T.item, textAlign = TextAlign.Center); val o = (0 until 6).map { m.garage.cars[m.quiz[Q.OPTION.ordinal + it]] }
            o.chunked(2).forEach { pair -> Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) { pair.forEach { c -> Press({ m.quizAnswer(c.index) }, Modifier.weight(1f).height(if (low) 46.dp else 58.dp)) { Text(c.short, Modifier.padding(horizontal = 8.dp), style = T.item.copy(fontSize = T.body.fontSize, lineHeight = T.small.lineHeight), maxLines = 2, overflow = TextOverflow.Ellipsis, textAlign = TextAlign.Center) } } } } }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) { RevBar("Hold to rev", Modifier.weight(1f)) { m.buzz.touching = it > 0; if (told) m.pedals(it.toDouble(), 0.0) else m.quizRev(it > 0) }
            if (!told) { Press({ m.quizReplay() }, Modifier.height(56.dp).width(56.dp)) { Icon(Icons.Outlined.Replay, "Play it again", Modifier.size(22.dp), C.chalk) }; if (m.ear(Q.HINTED) == 0) Press({ m.quizHint() }, Modifier.height(56.dp).width(76.dp)) { Text("Hint", style = T.button) } }
            else Press({ m.quizNext() }, Modifier.height(56.dp).width(120.dp), on = true) { Text(if (m.ear(Q.LAST) == 1) "Finish" else "Next", style = T.button, color = C.floor) } }
    } }
    if (flat) { Box(Modifier.align(Alignment.CenterStart).fillMaxHeight().fillMaxWidth(0.42f).padding(top = 62.dp, bottom = 14.dp), Alignment.Center) { if (!told) Instrument(m, Core.FINGERPRINT, Modifier.fillMaxHeight().aspectRatio(1f)) }; Box(Modifier.align(Alignment.BottomEnd).fillMaxWidth(0.56f).padding(top = 60.dp).verticalScroll(rememberScrollState()).onRight(stage)) { sheet(Modifier) } }
    else Column(Modifier.fillMaxSize().padding(top = 84.dp), horizontalAlignment = Alignment.CenterHorizontally) { Box(Modifier.weight(1f).fillMaxWidth().padding(16.dp, if (low) 0.dp else 16.dp), Alignment.Center) { if (!told) Instrument(m, Core.FINGERPRINT, Modifier.fillMaxSize()) }; sheet(Modifier.above(stage)) }
}

@Composable private fun Result(m: Machine) = BoxWithConstraints(Modifier.fillMaxSize().background(C.floor)) { val c = LocalContext.current; val mode = m.quizMode; val marks = remember(m.quiz) { Core.text(Core.QUIZ_MARKS, 0.0) }; val flat = flat(maxWidth, maxHeight)
    val score: @Composable () -> Unit = { Column(horizontalAlignment = Alignment.CenterHorizontally) {
        Text(MODES[mode].second, style = T.strong, color = C.soft); Text("${m.ear(Q.RIGHT)} of ${marks.length}", Modifier.padding(top = if (flat) 4.dp else 10.dp), style = T.number(if (flat) 66 else 84)); Text("${commas(m.ear(Q.SCORE))} points" + if (m.best) ", your best yet" else "", style = T.head, color = if (m.best) C.good else C.chalk, textAlign = TextAlign.Center)
        Text(remember(m.quiz) { Core.text(Core.QUIZ_VERDICT, 0.0) }, Modifier.padding(top = 6.dp), style = T.body, textAlign = TextAlign.Center)
        if (marks.length <= 10) Row(Modifier.padding(top = if (flat) 14.dp else 24.dp).semantics { contentDescription = told(marks) }, Arrangement.spacedBy(8.dp)) { marks.forEach { Went(it, 22.dp, C.line2, Modifier.weight(1f, fill = false)) } } } }
    val next: @Composable () -> Unit = { Column(Modifier.widthIn(max = 320.dp), Arrangement.spacedBy(10.dp)) {
        Plain("Share the result", { val t = Core.text(Core.QUIZ_SHARE, 0.0); c.startActivity(Intent.createChooser(Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_TEXT, t), null)) }, Modifier.fillMaxWidth(), on = true, icon = Icons.Outlined.Share)
        Plain(if (mode == 0) "Play another round" else "Play again", { m.quizBegin(if (mode == 0) 1 else mode) }, Modifier.fillMaxWidth()); Plain("Back to the engine", { m.quizLeave(true) }, Modifier.fillMaxWidth()) } }
    val inside = Modifier.fillMaxSize().windowInsetsPadding(WindowInsets.safeDrawing).verticalScroll(rememberScrollState())
    if (flat) Row(inside.padding(24.dp, 12.dp), Arrangement.spacedBy(32.dp, Alignment.CenterHorizontally), Alignment.CenterVertically) { Box(Modifier.weight(1f, fill = false).widthIn(max = 360.dp)) { score() }; Box(Modifier.weight(1f, fill = false)) { next() } }
    else Column(inside.padding(24.dp), Arrangement.Center, Alignment.CenterHorizontally) { score(); Spacer(Modifier.height(24.dp)); next() }
}
