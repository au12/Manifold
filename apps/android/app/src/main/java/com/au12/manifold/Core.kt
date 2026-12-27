package com.au12.manifold

/** The shared C++ (`apps/phone/manifold.h`) as Kotlin sees it: the simulation, the drawn engine, the instruments, the quiz and the dyno. */
object Core {
    init { System.loadLibrary("manifold") }

    external fun count(): Int
    external fun stock(engine: Int): DoubleArray
    external fun choose(engine: Int, b: DoubleArray, start: Int)
    external fun build(b: DoubleArray)
    external fun compare(stock: Boolean)
    external fun set(what: Int, v: Double)
    external fun pedals(gas: Double, brake: Double)
    external fun ignition()
    external fun shift(dir: Int)
    external fun layout(w: Double, h: Double, d: Double, x: Double, y: Double, aw: Double, ah: Double)
    external fun view(v: Int)
    external fun drag(x: Double, y: Double)
    external fun fling()
    external fun pinch(k: Double)
    external fun tilt(x: Double, y: Double)
    external fun state(at: Double, out: FloatArray)
    external fun ink(what: Int, w: Double, h: Double): FloatArray
    external fun text(what: Int, v: Double): String
    external fun dyno()
    external fun record(path: String): Boolean
    external fun recordStop(): Double
    /** The walk through the simulation: opens it, turns the page, or leaves it, with -1 for an engine that is off and -2 for one that runs. */
    external fun show(page: Int)
    /** The engine a page is about, whether it can be about this one, and somebody's choice on the open page. */
    external fun showEngine(page: Int): Int
    external fun showOffers(engine: Int, page: Int): Int
    external fun showPick(engine: Int)
    external fun showSwitch(on: Int): Int
    external fun showPedal(page: Int): Int
    /** The chapter of a page, the first page of a chapter, what a page's slider moves (0 nothing, 1 the clock, 2 the parts), and whether a page can be held still and turns by itself. */
    external fun showChapter(page: Int): Int
    external fun showFirst(chapter: Int): Int
    external fun showSlides(page: Int): Int
    external fun showPauses(page: Int): Int
    external fun showSlide(at: Double)
    external fun showPause(on: Boolean)
    external fun quizBegin(mode: Int, today: String)
    external fun quizAnswer(engine: Int)
    external fun quizHint()
    external fun quizReplay()
    external fun quizNext()
    external fun quizRev(down: Boolean)
    external fun quizEnd(engine: Int, b: DoubleArray)
    external fun quiz(): IntArray
    external fun speaker(on: Boolean)
    external fun speakerFacts(): IntArray
    external fun pump(frames: Int)
    external fun pictureMake(): String
    /** The display starts a new picture. True if the engine should be drawn for it (`apps/phone/rhythm.hpp`). */
    external fun beat(nanos: Long): Boolean
    external fun pictureDraw(w: Int, h: Int)
    external fun tick(dt: Double)
    external fun pictureName(): String

    /** What [set] changes. The first ones are the simulation's own numbers. */
    const val VOLUME = 3; const val MIC = 4; const val PACE = 5; const val TUNNEL = 6; const val TRACTION = 8
    const val DEMO = 100; const val LEVER = 101; const val MPH = 102; const val CALM = 103; const val DETAIL = 104; const val POINT = 105; const val COVERED = 106; const val SLOWED = 107; const val SMALL = 108

    /** Drawings for [ink]. */
    const val ORDER = 0; const val PRESSURE = 1; const val SPECTRUM = 2; const val FINGERPRINT = 3; const val STRIP = 4; const val DYNO_SHEET = 5; const val SHOW = 6

    /** Words for [text]. */
    const val HINT = 0; const val NOTE = 1; const val DYNO_POWER = 2; const val DYNO_LOUD = 3; const val QUIZ_HINT = 4; const val QUIZ_VERDICT = 5; const val QUIZ_SHARE = 6; const val QUIZ_MARKS = 7; const val SHOW_ENGINE = 8; const val SHOW_HEAD = 9; const val SHOW_TEXT = 10; const val SHOW_SMALL = 11; const val SHOW_BUTTON = 12; const val SHOW_OTHER = 13; const val SHOW_OFF = 14; const val SHOW_ON = 15; const val SHOW_LEAVE = 16; const val SHOW_TERMS = 17; const val SHOW_FROM = 18; const val SHOW_TO = 19; const val SHOW_CHAPTER = 20; const val SHOW_SEEN = 21; const val VALUE = 1000

    const val BUILD = 60
}

/** What [Core.state] fills in, in the order of `manifold.h`. */
enum class S { RPM, GEAR, SPEED, FLAGS, HP, NM, BOOST, MAP, EGT, PEDAL, BRAKE, THROTTLE, HEAT, GLOW, STROBE, FPS, QUALITY, LOAD, HZ,
    POPS, TOO_FAST, RECORDING, REDLINE, TOP, CAR_X, LEVER_NOW, DEMO_NOW, MIC_NOW, HUM, ON, PEAK, LEVEL, DYNO, DEG, SLIP, ESC_LIT, SHOW_SLID, SHOW_OVER }

/** What [Core.quiz] fills in. */
enum class Q { PHASE, AT, SIZE, SCORE, POINTS, HINTED, ANSWER, PICKED, RIGHT, LAST, OPTION }
