package com.au12.manifold.ui

import android.content.ClipData
import android.content.ClipboardManager
import android.content.Context
import android.content.Intent
import android.net.Uri
import androidx.activity.compose.BackHandler
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.selection.toggleable
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.outlined.*
import androidx.compose.material.icons.automirrored.outlined.*
import androidx.compose.material3.DropdownMenu
import androidx.compose.material3.DropdownMenuItem
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Icon
import androidx.compose.material3.Text
import androidx.compose.runtime.*
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.au12.manifold.BuildConfig
import com.au12.manifold.Core
import com.au12.manifold.Crash
import com.au12.manifold.Finding
import com.au12.manifold.Machine
import com.au12.manifold.Page
import com.au12.manifold.Report
import com.au12.manifold.S
import com.au12.manifold.Trace
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.io.File
import java.text.DateFormat
import java.util.Date

private enum class Sub(val title: String) { HOME("Settings"), SOUND("Sound"), PICTURE("Picture"), DRIVING("Driving"), BUILDS("Your builds"), HELP("Help and support"), ACTIVITY("Activity"), ABOUT("About") }
const val REPO = "https://github.com/au12/Manifold"

@Composable fun SettingsScreen(m: Machine, onShare: (File) -> Unit) {
    var at by rememberSaveable { mutableStateOf(Sub.HOME) }; val back = { if (at == Sub.HOME) m.page = Page.DRIVE else at = Sub.HOME }; BackHandler { back() }
    Column(Modifier.fillMaxSize().background(C.floor).windowInsetsPadding(WindowInsets.safeDrawing.only(WindowInsetsSides.Top + WindowInsetsSides.Horizontal)), horizontalAlignment = Alignment.CenterHorizontally) {
        Row(Modifier.widthIn(max = 640.dp).fillMaxWidth().padding(horizontal = 14.dp, vertical = 10.dp), Arrangement.spacedBy(12.dp), Alignment.CenterVertically) { IconPress(if (at == Sub.HOME) Icons.Outlined.Close else Icons.Outlined.ArrowBackIosNew, if (at == Sub.HOME) "Back to the engine" else "Settings", back); Text(at.title, style = T.title) }
        key(at) { Column(Modifier.widthIn(max = 640.dp).fillMaxWidth().weight(1f).verticalScroll(rememberScrollState()).padding(horizontal = 16.dp).windowInsetsPadding(WindowInsets.navigationBars).padding(bottom = 20.dp), Arrangement.spacedBy(12.dp)) { m.settings
            when (at) { Sub.HOME -> Home(m) { m.buzz.click(); at = it }; Sub.SOUND -> Sound(m); Sub.PICTURE -> Picture(m); Sub.DRIVING -> Driving(m); Sub.BUILDS -> Builds(m); Sub.HELP -> Help(m, onShare); Sub.ACTIVITY -> Activity(m); Sub.ABOUT -> About(m) }
        } }
    }
}

@Composable private fun ColumnScope.Home(m: Machine, open: (Sub) -> Unit) { val c = LocalContext.current; val s = m.store; val built = s.builds(m.garage.cars).size; val crash = remember { Crash.name(c) }
    if (crash != null && crash != s.crashSeen) Notice("Manifold closed by itself last time", "Make a report so it can be fixed.") { s.crashSeen = crash; open(Sub.HELP) }
    if (s.volume < 0.02f) Notice("The volume is all the way down", "Turn it up under Sound.") { open(Sub.SOUND) }
    Group("Hear and see") { NavRow(Icons.AutoMirrored.Outlined.VolumeUp, "Sound", "Volume ${(s.volume * 100).toInt()}%, vibration ${if (s.haptics) "on" else "off"}") { open(Sub.SOUND) }; Rule(); NavRow(Icons.Outlined.ViewInAr, "Picture", listOf("Detail adjusts itself", "High detail", "Low detail")[s.detail]) { open(Sub.PICTURE) } }
    Group("Drive") { NavRow(Icons.Outlined.Speed, "Driving", "${if (s.mph) "Miles" else "Kilometers"}, gas on the ${if (s.lefty) "left" else "right"}") { open(Sub.DRIVING) }; Rule(); NavRow(Icons.Outlined.Build, "Your builds", if (built == 0) "Every engine is stock" else if (built == 1) "One engine changed from stock" else "$built engines changed from stock") { open(Sub.BUILDS) } }
    Group("Help") { NavRow(Icons.Outlined.GraphicEq, "How the sound is made", if (m.store.tourAt > 1) "Go on where you left, or start over" else "From the four strokes to the note you hear") { m.openTour() }; Rule(); NavRow(Icons.Outlined.Cyclone, "Turbos and superchargers", "How boost is made, and what you hear") { m.openTour(Machine.BOOST) }; Rule(); NavRow(Icons.AutoMirrored.Outlined.HelpOutline, "Help and support", if (Trace.on) "Debug mode is on" else "Check everything, send a report", if (Trace.on) C.warn else null) { open(Sub.HELP) }; Rule(); NavRow(Icons.Outlined.History, "Activity", "What the app has been doing") { open(Sub.ACTIVITY) }; Rule(); NavRow(Icons.Outlined.Info, "About", "Version ${BuildConfig.VERSION_NAME}") { open(Sub.ABOUT) } }
    Text("Manifold ${BuildConfig.VERSION_NAME} · github.com/au12/Manifold", Modifier.align(Alignment.CenterHorizontally).clip(Small).clickable { browse(c, REPO) }.padding(12.dp), style = T.small)
}

@Composable private fun ColumnScope.Sound(m: Machine) { val s = m.store
    Says("Every sound is worked out as you listen: there are no recordings in the app.")
    State(if (m.on) C.good else C.quiet, if (m.on) "Playing" else "The engine is off", "Phone speakers can't play the lowest notes, which is where a V8 lives. Headphones or a speaker make the biggest difference of anything here.")
    Card { Labeled("Volume", "On top of the phone's own volume.") { Slide(s.volume, { v -> m.setting { volume = v } }, name = "Volume") } ; Rule()
        SwitchRow("Fuller phone speaker", "Lets you hear the low notes that the phone's own speaker can't play. Headphones, other speakers and recordings stay as they are.", s.fuller) { v -> m.setting { fuller = v } }; Rule()
        SwitchRow("Vibration", if (m.buzz.works) "Feel the engine through the pedal, and every pop, shift and limiter hit." else "This device can't vibrate.", s.haptics) { v -> m.setting { haptics = v }; m.say(if (v) "Vibration on" else "Vibration off"); m.buzz.thump() } }
}
@Composable private fun ColumnScope.Picture(m: Machine) { val s = m.store
    Says("The engine is drawn from the same numbers the sound is made from.")
    State(C.good, "Drawing ${m[S.FPS].toInt()} times a second", "Left on automatic, detail drops when the phone gets warm and comes back when it can.")
    Card { Picker("Detail", listOf("Automatic", "High", "Low"), s.detail) { v -> m.setting { detail = v }; m.say("Saved") }; Rule()
        SwitchRow("Move with the phone", "The engine turns a little as you tilt your hand.", s.tilt) { v -> m.setting { tilt = v } }; Rule()
        SwitchRow("Calm picture", "No shaking, no sparks and no flashing.", s.calm) { v -> m.setting { calm = v } }; Rule()
        SwitchRow("Slowed picture", "Draws a fast engine slower than it turns, so your eye can follow the pistons. The sound stays real.", s.slowed) { v -> m.setting { slowed = v } } }
}
@Composable private fun ColumnScope.Driving(m: Machine) { val s = m.store
    Says("Hold a pedal and slide up to press harder. N revs freely, D drives and shifts by itself, and M leaves the shifting to you. ESC, above the gas, eases the throttle so that the tires don't spin.")
    Card { Picker("Units", listOf("Kilometers, Nm, bar", "Miles, lb-ft, psi"), if (s.mph) 1 else 0) { v -> m.setting { mph = v == 1 }; m.say("Saved") }; Rule(); Picker("Gas pedal", listOf("On the right", "On the left"), if (s.lefty) 1 else 0) { v -> m.setting { lefty = v == 1 }; m.say("Saved") } }
}
@Composable private fun ColumnScope.Builds(m: Machine) { val n = m.store.builds(m.garage.cars)
    Says("What you change on an engine is kept with that engine, on this phone.")
    if (n.isEmpty()) State(C.quiet, "Every engine is stock", "Tap Build under the engine to change its exhaust, its tune or its cam.")
    else { Card { n.mapNotNull { m.garage[it] }.sortedBy { it.index }.forEachIndexed { i, c -> if (i > 0) Rule(); Row(Modifier.fillMaxWidth().clickable { m.choose(c) }.padding(16.dp, 10.dp), verticalAlignment = Alignment.CenterVertically) { Portrait(c, Modifier.width(60.dp)); Spacer(Modifier.width(14.dp)); Column(Modifier.weight(1f)) { Text(c.short, style = T.item); val k = c.changes(m.store.build(c)); Text(if (k == 1) "One change" else "$k changes", style = T.small) } } } }
        Danger("Put every engine back to stock", "This forgets the builds of ${n.size} ${if (n.size == 1) "engine" else "engines"}. Favorites and quiz scores stay.", "Back to stock") { m.forgetBuilds(); m.say("Every engine is stock again") } }
}
@Composable private fun ColumnScope.Help(m: Machine, onShare: (File) -> Unit) { val c = LocalContext.current; val scope = rememberCoroutineScope(); var found by remember { mutableStateOf<List<Finding>?>(null) }; var busy by remember { mutableStateOf(false) }; var debug by remember { mutableStateOf(Trace.on) }; var crash by remember { mutableStateOf(Crash.last(c)) }
    Says("Most problems show up here in a few seconds.")
    Plain(if (busy) "Checking" else "Check everything", { if (!busy) { busy = true; scope.launch { found = withContext(Dispatchers.Default) { Report.check(Report.facts(c, m)) }; busy = false } } }, Modifier.fillMaxWidth(), on = true, icon = Icons.AutoMirrored.Outlined.FactCheck)
    found?.let { list -> Card { list.forEachIndexed { i, f -> if (i > 0) Rule(); Row(Modifier.fillMaxWidth().padding(16.dp, 12.dp)) { Dot(when (f.good) { true -> C.good; false -> C.red; null -> C.warn }, Modifier.padding(top = 7.dp)); Spacer(Modifier.width(12.dp)); Column(Modifier.weight(1f)) { Text(f.title, style = T.item); Text(f.text, style = T.small, color = C.soft)
        if (f.fix != null) Plain(f.fix, { when (f.title) { "Sound" -> m.setting { volume = 0.8f }; "Picture" -> m.setting { detail = 2 }; "Vibration" -> m.setting { haptics = true } }; scope.launch { found = withContext(Dispatchers.Default) { Report.check(Report.facts(c, m)) } } }, Modifier.padding(top = 8.dp)) } } } } }
    Card { Column(Modifier.padding(16.dp), Arrangement.spacedBy(10.dp)) { Text("Report", style = T.strong); Text((if (crash != null) "The last crash is on record and will be in it. " else "") + "One file that says how the app is doing on this phone. It holds no recording and nothing that says who or where you are, and it goes nowhere unless you send it.", style = T.small, color = C.soft)
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) { Plain("Share the report", { scope.launch { val f = withContext(Dispatchers.IO) { runCatching { Report.write(c, m) }.onFailure { Trace.trouble("report", "could not be written: ${it.message}") }.getOrNull() }; if (f != null) onShare(f) else m.say("The report could not be written") } }, Modifier.weight(1f)); Plain("Copy summary", { scope.launch { val t = withContext(Dispatchers.IO) { Report.summary(Report.check(Report.facts(c, m)), Report.about(m), Crash.last(c), Report.exits(c), Trace.troubles(), Trace.recent()) }; c.getSystemService(ClipboardManager::class.java).setPrimaryClip(ClipData.newPlainText("Manifold report", t)); m.say("Copied") } }, Modifier.weight(1f)) }
        if (crash != null) Text("Forget the crash", Modifier.clip(Small).clickable { Crash.forget(c); crash = null }.padding(vertical = 6.dp), style = T.small) } }
    Card { SwitchRow("Debug mode", "Keeps a detailed record on this phone for the report. Switches itself off after a week.", debug) { v -> debug = v; m.store.debugUntil = if (v) System.currentTimeMillis() + 7 * 86_400_000L else 0; Trace.set(v); m.say(if (v) "Debug mode on for a week" else "Debug mode off") }
        if (debug || Trace.bytes() > 0) { Rule(); Row(Modifier.padding(16.dp, 10.dp), Arrangement.spacedBy(8.dp)) { if (debug) Plain("Mark this moment", { Trace.write("mark", "marked by hand, ${m.car.id} at ${m[S.RPM].toInt()} rpm"); m.say("Marked") }, Modifier.weight(1f)); Plain("Delete the record", { Trace.clear(); m.say("Deleted") }, Modifier.weight(1f)) } } }
}
@Composable private fun ColumnScope.Activity(m: Machine) { val lines = remember { Trace.recent().ifEmpty { Trace.troubles() }.takeLast(120).reversed() }
    Says(if (Trace.on) "The newest first, in UTC." else "Only problems are kept while debug mode is off.")
    if (lines.isEmpty()) State(C.good, "Nothing to report", "No problems since the app started.") else Card { Column(Modifier.padding(14.dp), Arrangement.spacedBy(6.dp)) { lines.forEach { Text(it.substring(11, 23) + it.substring(24), style = T.small.copy(fontFamily = FontFamily.Monospace, fontSize = 12.sp), color = C.soft) } } }
}
@Composable private fun ColumnScope.About(m: Machine) { val c = LocalContext.current
    Says("${m.garage.cars.size} engines you can hear, see into, modify and drive. The app works without a connection, and never makes one.")
    Card { val a = c.packageManager.getPackageInfo(c.packageName, 0); Fact("Version", BuildConfig.VERSION_NAME); Rule(); Fact("Installed", DateFormat.getDateInstance(DateFormat.MEDIUM).format(Date(a.lastUpdateTime))); Rule(); Fact("Engines", "${m.garage.cars.size}"); Rule(); Fact("Graphics", Core.pictureName().ifEmpty { "not started" }); Rule(); Fact("Sound", Core.speakerFacts().let { if (it[0] == 1) "${it[1] / 1000} kHz, ${it[3] * 1000 / it[1].coerceAtLeast(1)} ms ahead" else "none" }) }
    Card { NavRow(Icons.Outlined.Code, "Source code", "github.com/au12/Manifold") { browse(c, REPO) }; Rule(); NavRow(Icons.Outlined.NewReleases, "What's new", "Every release, with its notes") { browse(c, "$REPO/releases") }; Rule(); NavRow(Icons.Outlined.BugReport, "Report a problem", "Opens GitHub") { browse(c, "$REPO/issues") } }
    Text("Built on Firing Order by Meenic, MIT license. The typeface is Barlow by The Barlow Project Authors, SIL Open Font License. Car names only say what was modeled; Manifold isn't connected with any maker.", Modifier.padding(4.dp), style = T.small)
}

// ---- rows -----------------------------------------------------------------------------------------------------------------
@Composable private fun Group(name: String, content: @Composable ColumnScope.() -> Unit) = Column { Text(name.uppercase(), Modifier.padding(start = 6.dp, top = 10.dp, bottom = 7.dp), style = T.label.copy(letterSpacing = 0.8.sp)); Card(content = content) }
@Composable private fun Rule() = HorizontalDivider(Modifier.padding(start = 16.dp), 1.dp, C.line)
@Composable private fun Says(text: String) = Text(text, Modifier.padding(horizontal = 4.dp, vertical = 2.dp), style = T.body)
@Composable private fun Dot(color: Color, modifier: Modifier = Modifier) = Box(modifier.size(9.dp).clip(CircleShape).background(color))
@Composable private fun State(color: Color, title: String, text: String) = Card { Row(Modifier.padding(16.dp)) { Dot(color, Modifier.padding(top = 7.dp)); Spacer(Modifier.width(12.dp)); Column { Text(title, style = T.strong); Text(text, Modifier.padding(top = 2.dp), style = T.small, color = C.soft) } } }
@Composable private fun Notice(title: String, text: String, onClick: () -> Unit) = Row(Modifier.fillMaxWidth().clip(Round).background(Color(0xFF3A2E1C)).clickable(role = Role.Button, onClick = onClick).padding(16.dp), verticalAlignment = Alignment.CenterVertically) { Icon(Icons.Outlined.ErrorOutline, null, Modifier.size(22.dp), C.warn); Spacer(Modifier.width(12.dp)); Column(Modifier.weight(1f)) { Text(title, style = T.item); Text(text, style = T.small, color = C.soft) }; Icon(Icons.Outlined.ChevronRight, null, Modifier.size(20.dp), C.quiet) }
@Composable private fun NavRow(icon: ImageVector, title: String, status: String, dot: Color? = null, onClick: () -> Unit) = Row(Modifier.fillMaxWidth().clickable(role = Role.Button, onClick = onClick).heightIn(min = 64.dp).padding(horizontal = 16.dp, vertical = 10.dp), verticalAlignment = Alignment.CenterVertically) {
    Box(Modifier.size(38.dp).clip(RoundedCornerShape(10.dp)).background(C.iron3), Alignment.Center) { Icon(icon, null, Modifier.size(21.dp), C.chalk) }; Spacer(Modifier.width(14.dp))
    Column(Modifier.weight(1f)) { Text(title, style = T.item); Row(verticalAlignment = Alignment.CenterVertically) { if (dot != null) { Dot(dot); Spacer(Modifier.width(7.dp)) }; Text(status, style = T.small) } }; Icon(Icons.Outlined.ChevronRight, null, Modifier.size(20.dp), C.quiet)
}
@Composable private fun SwitchRow(title: String, text: String, on: Boolean, onChange: (Boolean) -> Unit) = Row(Modifier.fillMaxWidth().toggleable(on, role = Role.Switch, onValueChange = onChange).padding(16.dp, 11.dp), verticalAlignment = Alignment.CenterVertically) { Column(Modifier.weight(1f).padding(end = 14.dp)) { Text(title, style = T.item); Text(text, style = T.small) }; Flip(on) }
@Composable private fun Labeled(title: String, text: String, content: @Composable () -> Unit) = Column(Modifier.padding(16.dp, 11.dp)) { Text(title, style = T.item); content(); Text(text, style = T.small) }
@Composable private fun Picker(title: String, options: List<String>, chosen: Int, onPick: (Int) -> Unit) { var open by remember { mutableStateOf(false) }
    Row(Modifier.fillMaxWidth().clickable(role = Role.DropdownList) { open = true }.heightIn(min = 60.dp).padding(horizontal = 16.dp, vertical = 10.dp), verticalAlignment = Alignment.CenterVertically) { Column(Modifier.weight(1f)) { Text(title, style = T.item); Text(options[chosen], style = T.small) }
        Box { Icon(Icons.Outlined.UnfoldMore, null, Modifier.size(20.dp), C.quiet); DropdownMenu(open, { open = false }, containerColor = C.iron2) { options.forEachIndexed { i, o -> DropdownMenuItem({ Text(o, style = T.item) }, { open = false; onPick(i) }, trailingIcon = { if (i == chosen) Icon(Icons.Outlined.Check, null, Modifier.size(18.dp), C.chalk) }) } } } }
}
@Composable private fun Danger(title: String, text: String, action: String, onYes: () -> Unit) { var ask by remember { mutableStateOf(false) }
    Card { if (!ask) Text(title, Modifier.fillMaxWidth().clickable { ask = true }.padding(16.dp), style = T.item, color = Color(0xFFFF8A6B)) else Column(Modifier.padding(16.dp), Arrangement.spacedBy(12.dp)) { Text(text, style = T.body); Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) { Box(Modifier.weight(1f).height(48.dp).clip(Small).background(Color(0xFFB8371B)).clickable(role = Role.Button) { ask = false; onYes() }, Alignment.Center) { Text(action, style = T.button) }; Plain("Keep", { ask = false }, Modifier.weight(1f)) } } }
}
@Composable private fun Fact(k: String, v: String) = Row(Modifier.fillMaxWidth().padding(16.dp, 13.dp)) { Text(k, Modifier.padding(end = 16.dp), style = T.item); Text(v, Modifier.weight(1f), style = T.body, textAlign = androidx.compose.ui.text.style.TextAlign.End) }
private fun browse(c: Context, url: String) = runCatching { c.startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(url))) }.onFailure { Trace.trouble("link", "no browser could open it") }
