package com.au12.manifold

import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableDoubleStateOf
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import java.io.File
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

enum class Page { DRIVE, GARAGE, QUIZ, SETTINGS, TOUR }
enum class Panel { NONE, BUILD, LISTEN, SLOW }

/** Everything the screens show and every button does. The work itself happens in [Core]. */
class Machine(val garage: Garage, val store: Store, private val files: File, val buzz: Buzz) {
    var car by mutableStateOf(garage[store.last] ?: garage["vw-cc"] ?: garage.cars[0]); private set
    var build by mutableStateOf(store.build(car)); private set
    var page by mutableStateOf(Page.DRIVE)
    var panel by mutableStateOf(Panel.NONE); private set
    var view by mutableIntStateOf(0); private set
    var mic by mutableIntStateOf(0); private set
    var tunnel by mutableStateOf(false); private set
    var pace by mutableDoubleStateOf(1.0); private set
    var stock by mutableStateOf(false); private set
    /** The first start: until then there is one button on the screen. */
    var awake by mutableStateOf(false); private set
    var favorites by mutableStateOf(store.favorites); private set
    var toast by mutableStateOf<String?>(null)
    /** Counts up whenever a setting is changed, for screens that show settings. */
    var settings by mutableIntStateOf(0); private set
    var quiz by mutableStateOf(Core.quiz()); private set

    /** What the simulation is doing, copied once a frame. [beat] changes with it. */
    val now = FloatArray(S.entries.size)
    var beat by mutableIntStateOf(0); private set
    var hint by mutableStateOf(""); private set
    var note by mutableStateOf(""); private set
    var on by mutableStateOf(false); private set
    var lever by mutableIntStateOf(0); private set
    var demo by mutableStateOf(false); private set
    var recording by mutableStateOf(false); private set
    /** Another app took the sound, or the headphones came out: the engine waits, frozen, until you tap. If the sound is only [borrowed], it goes on by itself. */
    var paused by mutableStateOf(false); var borrowed = false
    /** A recording that ended because you left, until it has been offered. */
    var kept by mutableStateOf<File?>(null)
    private var frame = 0; private var pops = -1; private var tooFast = -1; private var gear = 0

    operator fun get(s: S) = now[s.ordinal]
    fun flag(bit: Int) = this[S.FLAGS].toInt() and bit != 0

    /** The sound comes out of the phone itself, not out of headphones, a car or another speaker. */
    var ownSpeaker = true; set(v) { if (field == v) return; field = v; Trace.log("sound") { if (v) "through the phone's own speaker" else "through headphones or another speaker" }; applySettings() }

    init { applySettings(); Core.choose(car.index, build, 0); Trace.log("engine") { "${car.id}, ${car.changes(build)} changes from stock" } }

    /** Once a frame: reads the simulation and passes on what the hands should feel. [at] is the screen's own time in seconds: the instruments move by it. */
    private var under = 0; private var covered = false; private var calm = 0; private val was = FloatArray(S.entries.size)
    fun frame(at: Double = System.nanoTime() / 1e9) {
        now.copyInto(was); Core.state(at, now); frame++
        // With the engine off nothing on the instruments moves. A second later they are drawn only six times a second.
        calm = if (page == Page.TOUR || now.indices.any { now[it] != was[it] && it != S.FPS.ordinal && it != S.LOAD.ordinal }) 0 else calm + 1; if (calm < 60 || frame % 10 == 0) beat++
        if (on != this[S.ON] > 0.5f) { on = this[S.ON] > 0.5f; Trace.log("engine") { if (on) "running" else "off" } }
        lever = this[S.LEVER_NOW].toInt(); demo = this[S.DEMO_NOW] > 0.5f; if (mic != this[S.MIC_NOW].toInt()) mic = this[S.MIC_NOW].toInt()
        // Under the garage and the settings the engine isn't drawn, once they have faded in. That saves the battery.
        under = if (page == Page.GARAGE || page == Page.SETTINGS) under + 1 else 0; if (under > 24 != covered) { covered = !covered; Core.set(Core.COVERED, if (covered) 1.0 else 0.0) }
        if (frame % 6 == 0) { hint = Core.text(Core.HINT, 0.0); note = Core.text(Core.NOTE, 0.0) }
        val p = this[S.POPS].toInt(); val fast = this[S.TOO_FAST].toInt(); val g = this[S.GEAR].toInt()
        val feel = page != Page.TOUR; if (feel && pops in 0 until p) buzz.pop(p - pops); pops = p
        if (feel && tooFast in 0 until fast) { buzz.no(); say("Too fast for that gear") }; tooFast = fast
        if (feel && g != gear && g > 0 && on) { buzz.click(); Trace.log("gear") { "$gear to $g at ${this[S.RPM].toInt()} rpm" } }; gear = g
        if (feel || Core.showPedal(tour) == 1) buzz.feel(this); if (!feel) ripen()
    }

    // ---- the engine ------------------------------------------------------------------------------------------
    fun choose(c: Car, start: Int = if (awake) 1 else 0) {
        if (stock) compare(false); before = null; if (c.id != car.id) { car = c; build = store.build(c); store.last = c.id }
        page = Page.DRIVE; pops = -1; Core.choose(c.index, build, start); Trace.log("engine") { "${c.id}, ${c.changes(build)} changes from stock" }
    }
    fun surprise() = choose(garage.cars.filter { it.id != car.id }.random())
    fun step(d: Int) = garage.cars.let { choose(it[(car.index + d + it.size) % it.size]) }
    fun favorite(c: Car) { favorites = if (c.id in favorites) favorites - c.id else favorites + c.id; store.favorites = favorites; buzz.click() }
    fun start() { if (!awake) awake = true; if (!on) Core.ignition(); buzz.thump() }
    fun ignition() { buzz.thump(); awake = true; Core.ignition() }
    /** In the demo and at the roadside the car drives and shifts, whatever the lever says. Touching the lever takes over. */
    val byItself get() = demo || mic == 3
    fun lever(v: Int) { if (v == lever && !byItself) return; buzz.click(); Core.set(Core.LEVER, v.toDouble()); lever = v }
    fun shift(d: Int) { buzz.click(); Core.shift(d) }
    fun pedals(gas: Double, brake: Double) = Core.pedals(gas, brake)
    /** ESC eases the throttle so that the tires don't spin. It is on until you want them to. */
    fun esc(v: Boolean) { buzz.click(); setting { traction = v }; say(if (v) "ESC on: the tires keep their grip" else "ESC off: flat out, the tires can spin") }
    fun demo(v: Boolean) { buzz.click(); awake = true; Core.set(Core.DEMO, if (v) 1.0 else 0.0) }

    // ---- what you see and hear ---------------------------------------------------------------------------------
    fun open(p: Panel) {
        if (stock) compare(false); before = null; val was = panel; panel = if (panel == p) Panel.NONE else p; buzz.click()
        if (panel == Panel.BUILD) { Core.view(1); Core.dyno() } else if (was == Panel.BUILD) { Core.view(view); Core.set(Core.POINT, 0.0) }      // only Build has a view of its own. Slow and Listen leave the engine as you turned it
        if (p == Panel.SLOW) { if (panel != Panel.SLOW) { if (pace != 1.0) pace(1.0) } else if (pace == 1.0) pace(if (this[S.RPM] > 2500) 0.02 else 0.1) }      // one tap slows it: to a tenth, and at high revs, where that is still a blur, to a fiftieth
    }
    fun turnView() { view = (view + 1) % 3; Core.view(view); buzz.click() }
    fun mic(v: Int) { mic = v; Core.set(Core.MIC, v.toDouble()); buzz.click(); Trace.log("sound") { "listening from ${MICS[v].first}" } }
    fun tunnel(v: Boolean) { tunnel = v; Core.set(Core.TUNNEL, if (v) 1.0 else 0.0); buzz.click() }
    fun pace(v: Double) { val at = DETENTS.firstOrNull { kotlin.math.abs(kotlin.math.ln(v / it)) < 0.09 } ?: v; if (at != pace && at in DETENTS) buzz.click(); pace = at; Core.set(Core.PACE, at) }

    // ---- the build -----------------------------------------------------------------------------------------------
    fun change(id: Int, v: Double) { if (build[id] == v) return; apply(build.copyOf().also { it[id] = v }) }
    fun fit(k: Kit) { buzz.click(); apply(k.onto(build)) }
    /** The build that Back to stock took away, until you change something else or leave Build. */
    var before by mutableStateOf<DoubleArray?>(null); private set
    fun reset() { buzz.click(); val was = build; apply(car.stock.copyOf()); before = was }
    fun unreset() { val b = before ?: return; buzz.click(); apply(b) }
    private fun apply(b: DoubleArray) { before = null; build = b; Core.build(b); store.keep(car, b) }
    /** After a change has settled: measure it, and write it down. */
    fun settled() { Core.dyno(); Trace.log("build") { "${car.id}: " + (20..59).filter { build[it] != car.stock[it] }.joinToString { "$it=${"%.3g".format(Locale.US, build[it])}" }.ifEmpty { "stock" } } }
    fun compare(v: Boolean) { if (stock == v) return; stock = v; buzz.click(); Core.compare(v) }

    // ---- recording -----------------------------------------------------------------------------------------------
    private var tape: File? = null
    /** Starts a recording, or ends it and returns the file to share. */
    fun record(): File? {
        if (!recording) {
            val dir = File(files, "recordings").apply { deleteRecursively(); mkdirs() }                 // the last one has been shared or not wanted
            val f = File(dir, "manifold-${car.id}-${SimpleDateFormat("yyyyMMdd-HHmmss", Locale.US).format(Date())}.wav")
            if (Core.record(f.path)) { tape = f; recording = true; buzz.thump() } else say("There is no room to record")
            return null
        }
        recording = false; buzz.thump(); val s = Core.recordStop(); Trace.log("record") { "%.1f s".format(Locale.US, s) }
        return tape?.takeIf { s > 0.3 && it.exists() } ?: run { say("That was too short to keep"); null }
    }

    // ---- quiz --------------------------------------------------------------------------------------------------------
    /** 0 nothing yet, 1 asking, 2 answered, 3 finished. */
    val asked get() = quiz[Q.PHASE.ordinal]
    fun ear(q: Q) = quiz[q.ordinal]
    fun today(): String = SimpleDateFormat("yyyy-MM-dd", Locale.US).format(Date())
    var best by mutableStateOf(false); private set
    fun openQuiz() { if (panel != Panel.NONE) open(panel); if (pace != 1.0) pace(1.0); page = Page.QUIZ; buzz.click() }
    /** Two fingers can press Close and a round in one go: once the quiz is closed, none starts. */
    fun quizBegin(mode: Int) { if (page != Page.QUIZ) return; awake = true; mode.also { quizMode = it }; best = false; day = today(); Core.quizBegin(mode, day); quiz = Core.quiz(); buzz.thump() }
    var quizMode = 0; private set; private var day = ""      // whose five they are, also when midnight comes before the last answer
    fun quizAnswer(e: Int) { Core.quizAnswer(e); quiz = Core.quiz(); if (ear(Q.PICKED) == ear(Q.ANSWER)) buzz.yes() else buzz.no() }
    fun quizHint() { Core.quizHint(); quiz = Core.quiz(); buzz.click() }
    fun quizReplay() { Core.quizReplay(); buzz.click() }
    fun quizRev(down: Boolean) { Core.quizRev(down); if (down) buzz.click() }
    fun quizNext() {
        Core.quizNext(); quiz = Core.quiz(); buzz.click(); if (asked != 3) return
        best = store.score(quizMode, if (quizMode == 3) ear(Q.RIGHT) else ear(Q.SCORE)); if (quizMode == 0) store.daily = day to Core.text(Core.QUIZ_MARKS, 0.0)
        Trace.log("quiz") { "finished, ${ear(Q.RIGHT)} of ${ear(Q.SIZE)}" }
    }
    /** Back to the quiz's first page, or out of it. */
    fun quizLeave(all: Boolean) { if (asked != 0) { Core.quizEnd(car.index, build); quiz = Core.quiz() }; if (all) page = Page.DRIVE; pops = -1 }
    fun takeHome(c: Car) { quizLeave(true); choose(c) }

    // ---- the walk through the simulation, core/show.hpp ----------------------------------------------------------------
    var tour by mutableIntStateOf(0); private set
    /** The page whose Back leads out again, and the one you left the last time, 0 for none. */
    private var first = 0; var left by mutableIntStateOf(0); private set
    /** [at]: the page to open, as from Settings. Without it the walk begins at its beginning, and offers to go on where you left it. */
    fun openTour(at: Int = 0) { if (panel != Panel.NONE) open(panel); if (pace != 1.0) pace(1.0); if (stock) compare(false); if (recording) kept = record(); first = at; left = if (at == 0) store.tourAt.takeIf { it in 2 until PAGES } ?: 0 else 0; if (at > 0) awake = true; page = Page.TOUR; keyed = false; fingers = false; begin(at); Trace.log("tour") { "opened" } }
    private fun begin(at: Int) { flipped = false; still = false; word = -1; ripe = 0; slide = -1f; tour = at; Core.show(at); shown = garage.cars[Core.showEngine(at)]; canFlip = Core.showSwitch(-1) == 1 }
    /** Whoever goes past the first page has heard the engine, and finds it running afterward. */
    fun tour(to: Int) { if (page != Page.TOUR || to !in 0 until PAGES) return; pedals(0.0, 0.0); if (to > 0) awake = true; if (to < first) first = 0; begin(to); buzz.click() }
    fun chapter(c: Int) = tour(Core.showFirst(c))
    /** The engine the open page is about, the ones it can be about, and somebody's choice, which counts for this chapter and those like it. */
    var shown by mutableStateOf(car); private set
    val offered get() = garage.cars.filter { Core.showOffers(it.index, tour) == 1 }
    fun pick(c: Car) { if (page != Page.TOUR || c.index == shown.index) return; pedals(0.0, 0.0); Core.showPick(c.index); begin(tour); buzz.click() }
    fun onward() { if (tour < PAGES - 1) tour(tour + 1) else leaveTour(0) }
    fun backward() { if (word >= 0) word = -1 else if (tour == first) leaveTour() else tour(tour - 1) }
    /** The switch of the open page: the muffler off, the turbo with or without the engine, the blow-off valve gone. And back. */
    var canFlip by mutableStateOf(false); private set
    var flipped by mutableStateOf(false); private set
    fun flip(on: Boolean) { Core.showSwitch(if (on) 1 else 0); flipped = on; buzz.click() }
    /** Sound and picture stand still together, on the pages that can. */
    var still by mutableStateOf(false); private set
    fun still(on: Boolean) { if (Core.showPauses(tour) == 0) return; still = on; Core.showPause(on); buzz.click() }
    /** Where a finger has the slider of the page, below 0 while it still goes by itself. */
    var slide by mutableFloatStateOf(-1f); private set
    fun slide(at: Float) { slide = at; Core.showSlide(at.toDouble()) }
    /** The term whose explanation stands in the place of the text, -1 for none. */
    var word by mutableIntStateOf(-1)
    /** Pages turn by themselves, but not for those who asked for less motion or use a screen reader or a keyboard, and not under a finger. */
    var reader by mutableStateOf(false); var keyed by mutableStateOf(false); var fingers = false; private var ripe = 0
    val turns get() = !reader && !keyed && !store.calm && Core.showPauses(tour) == 1
    private fun ripen() { if (turns && !still && !fingers && word < 0 && this[S.SHOW_OVER] >= 1f) { if (++ripe > 24) tour(tour + 1) } }
    /** Keeps the page to go on with. The title and the first sound are no place to come back to, and after the last page there is none. */
    fun leaveTour(at: Int = tour) { pedals(0.0, 0.0); store.toured = true; if (at > 1 || (at == 0 && tour > 0)) store.tourAt = at; Core.show(if (awake) -2 else -1); page = Page.DRIVE; word = -1; still = false; pops = -1; buzz.click() }

    // ---- settings -------------------------------------------------------------------------------------------------------
    fun setting(change: Store.() -> Unit) { store.change(); applySettings(); settings++ }
    private fun applySettings() {
        Core.set(Core.VOLUME, store.volume.toDouble()); Core.set(Core.MPH, if (store.mph) 1.0 else 0.0); Core.set(Core.CALM, if (store.calm) 1.0 else 0.0); Core.set(Core.SLOWED, if (store.slowed) 1.0 else 0.0); Core.set(Core.DETAIL, store.detail.toDouble()); Core.set(Core.TRACTION, if (store.traction) 1.0 else 0.0); Core.set(Core.SMALL, if (store.fuller && ownSpeaker) 1.0 else 0.0)
        if (!store.tilt) Core.tilt(0.0, 0.0); buzz.on = store.haptics
    }
    fun forgetBuilds() { before = null; store.stockAll(garage.cars); build = car.stock.copyOf(); Core.build(build); settings++ }
    fun say(t: String) { toast = t }

    companion object {
        /** The walk: how many pages, the one you can leave from, and the first about turbos and superchargers. */
        const val PAGES = 16; const val LIVE = 8; const val BOOST = 9
        val MICS = listOf("Outside" to "Behind the car, where the exhaust is.", "Engine bay" to "Hood up: valves, gears, belts and the intake.", "Cabin" to "From the driver's seat, through glass and carpet.", "Roadside" to "Beside the road. The car goes past by itself, and the pitch falls as it does.")
        val DETENTS = listOf(1.0, 0.5, 0.1, 0.02, 0.005, 0.001)
    }
}
