package com.au12.manifold

import android.app.ActivityManager
import android.app.ApplicationExitInfo
import android.content.Context
import android.media.AudioManager
import android.os.Build
import java.io.File
import java.util.Locale
import java.util.zip.ZipEntry
import java.util.zip.ZipOutputStream

/** One step of the app's job and how it stands. */
class Finding(val title: String, val good: Boolean?, val text: String, val fix: String? = null)

/** "Check everything", and the report: one file that already says what is wrong. */
object Report {
    /** What the checks look at, as plain numbers, so the verdicts can be tested without a phone. */
    class Facts(val on: Boolean, val speaker: Int, val rate: Int, val underruns: Int, val reopened: Int, val lastError: Int, val moving: Boolean, val load: Double, val volume: Double, val media: Double, val fps: Double, val picture: String, val quality: Double, val vibrates: Boolean, val haptics: Boolean, val free: Long, val level: Double)

    fun facts(c: Context, m: Machine): Facts {
        val a = Core.speakerFacts(); val am = c.getSystemService(AudioManager::class.java); Thread.sleep(260); val b = Core.speakerFacts()
        return Facts(m.on, b[0], b[1], b[4], b[5], b[7], b[6] != a[6], m[S.LOAD].toDouble(), m.store.volume.toDouble(), am.getStreamVolume(AudioManager.STREAM_MUSIC).toDouble() / am.getStreamMaxVolume(AudioManager.STREAM_MUSIC).coerceAtLeast(1), m[S.FPS].toDouble(), Core.pictureName(), m[S.QUALITY].toDouble(), m.buzz.works, m.buzz.on, c.cacheDir.usableSpace, m[S.LEVEL].toDouble())
    }

    fun check(f: Facts): List<Finding> = listOf(
        when {
            f.speaker == 2 -> Finding("Sound", false, "This phone gave the app no loudspeaker, so the engine runs in silence. Close other apps that play or record sound, then open Manifold again." + if (f.lastError != 0) " The system said ${f.lastError}." else "")
            f.speaker == 0 || !f.moving -> Finding("Sound", false, "The sound has stopped. Leave the app and come back to start it again.")
            f.volume < 0.02 -> Finding("Sound", false, "Manifold's own volume is all the way down.", "Turn it up")
            f.media < 0.01 -> Finding("Sound", false, "The phone's media volume is off. Press volume up while the app is open.")
            f.underruns > 40 -> Finding("Sound", null, "It plays, but it has stuttered ${f.underruns} times. Other apps may be busy, or battery saver may be on.")
            else -> Finding("Sound", true, "Playing at ${f.rate / 1000} kHz" + if (f.underruns > 0) ", with ${f.underruns} short gaps so far." else ", no gaps.")
        },
        when {
            f.load > 0.85 -> Finding("Simulation", false, "This engine is almost too much for the phone: ${pct(f.load)} of the time there is. Slow motion and smaller engines are lighter.")
            f.load > 0.55 -> Finding("Simulation", null, "Keeping up, using ${pct(f.load)} of the time there is.")
            else -> Finding("Simulation", true, "Keeping up easily, using ${pct(f.load)} of the time there is.")
        },
        when {
            "failed" in f.picture || f.picture.isEmpty() -> Finding("Picture", false, "The graphics chip refused the drawing. " + f.picture.take(200))
            f.fps in 0.1..24.0 && f.quality <= 0.61 -> Finding("Picture", null, "Drawing ${f.fps.toInt()} times a second, at the lowest detail. The phone may be hot or saving its battery.")
            f.fps in 0.1..24.0 -> Finding("Picture", null, "Drawing ${f.fps.toInt()} times a second. Choosing low detail makes it smoother.", "Use low detail")
            else -> Finding("Picture", true, "Drawing ${f.fps.toInt()} times a second at ${pct(f.quality)} detail.")
        },
        if (!f.vibrates) Finding("Vibration", null, "This device can't vibrate.") else if (!f.haptics) Finding("Vibration", null, "Switched off in the app.", "Switch it on") else Finding("Vibration", true, "On. Hold a pedal to feel the engine."),
        if (f.free < 60L * 1024 * 1024) Finding("Storage", false, "The phone is nearly full, so a recording may stop early.") else Finding("Storage", true, "Room for ${(f.free / 192_000 / 60).coerceAtMost(9999)} minutes of recording."),
    )

    /** The page at the front of the report. */
    fun summary(findings: List<Finding>, facts: Map<String, String>, crash: String?, exits: List<String>, troubles: List<String>, newest: List<String>): String = buildString {
        val bad = findings.filter { it.good == false }; val meh = findings.filter { it.good == null }
        appendLine("# Manifold report\n"); appendLine(when { crash != null -> "The app crashed. The cause is below."; bad.isNotEmpty() -> bad.joinToString(" ") { "${it.title}: ${it.text}" }; meh.isNotEmpty() -> "Everything works, with something to note: " + meh.joinToString(" ") { "${it.title}: ${it.text}" }; else -> "Everything checked is working." }); appendLine()
        appendLine("## Step by step\n"); findings.forEach { appendLine("- ${when (it.good) { true -> "Good"; false -> "PROBLEM"; null -> "Note" }}: ${it.title}. ${it.text}") }
        appendLine("\n## This phone and this moment\n"); facts.forEach { (k, v) -> appendLine("- $k: $v") }
        appendLine("\n## Last crash\n"); appendLine(crash?.let { "```\n${it.trim()}\n```" } ?: "None on record.")
        if (exits.isNotEmpty()) { appendLine("\n## How the app last ended\n"); exits.forEach { appendLine("- $it") } }
        appendLine("\n## Lines that look like trouble\n"); val t = (troubles + newest.filter { l -> listOf("fail", "error", "lost", "refused", "could not").any { it in l.lowercase() } }).distinct().takeLast(40); if (t.isEmpty()) appendLine("None.") else { appendLine("```"); t.forEach { appendLine(it) }; appendLine("```") }
        appendLine("\n## Left out\n"); appendLine("Email addresses, network and device addresses, links, folders, keys and serial numbers are removed as each line is written. The report has no recording in it, and nobody gets it unless you send it.")
    }

    fun about(m: Machine): Map<String, String> = linkedMapOf(
        "App" to "${BuildConfig.VERSION_NAME} (${BuildConfig.VERSION_CODE})", "Android" to "${Build.VERSION.RELEASE} (API ${Build.VERSION.SDK_INT})", "Phone" to "${Build.MANUFACTURER} ${Build.MODEL}, ${Build.SUPPORTED_ABIS.firstOrNull()}", "Graphics" to Core.pictureName(),
        "Engine" to "${m.car.id}, ${if (m.on) "running at ${m[S.RPM].toInt()} rpm" else "off"}", "Build" to (20..59).filter { m.build[it] != m.car.stock[it] }.joinToString { "$it=${"%.3g".format(Locale.US, m.build[it])}" }.ifEmpty { "stock" },
        "Sound" to Core.speakerFacts().let { "state ${it[0]}, ${it[1]} Hz, burst ${it[2]}, holding ${it[3]}, underruns ${it[4]}, reopened ${it[5]}, error ${it[7]}, fast core ${if (it[8] == 1) "asked for" else "not asked for"}, ${if (m.ownSpeaker) "own speaker" else "other speaker"}" }, "Simulation load" to pct(m[S.LOAD].toDouble()), "Picture" to "${m[S.FPS].toInt()} a second, detail ${pct(m[S.QUALITY].toDouble())}",
        "Listening from" to Machine.MICS[m.mic].first, "Debug mode" to if (Trace.on) "on" else "off",
    )

    /** Android keeps the last few endings of an app, with the reason, and for a crash in the C++ the stack as well. */
    fun exits(c: Context): List<String> = runCatching {
        c.getSystemService(ActivityManager::class.java).getHistoricalProcessExitReasons(null, 0, 4).map { x ->
            val why = when (x.reason) { ApplicationExitInfo.REASON_CRASH -> "crash"; ApplicationExitInfo.REASON_CRASH_NATIVE -> "crash in the C++"; ApplicationExitInfo.REASON_ANR -> "stopped answering"; ApplicationExitInfo.REASON_LOW_MEMORY -> "the phone needed the memory"; ApplicationExitInfo.REASON_USER_REQUESTED -> "closed by you"; ApplicationExitInfo.REASON_EXIT_SELF -> "closed itself"; else -> "reason ${x.reason}" }
            "${Trace.time(x.timestamp)} $why${x.description?.let { ": " + Trace.clean(it) }.orEmpty()}"
        }
    }.getOrDefault(emptyList())

    fun write(c: Context, m: Machine): File {
        Trace.flush(); val findings = check(facts(c, m)); val crash = Crash.last(c)
        val dir = File(c.cacheDir, "reports").apply { deleteRecursively(); mkdirs() }; val f = File(dir, "manifold-report-${Trace.time().substring(0, 16).replace(":", "").replace("-", "")}.zip")
        ZipOutputStream(f.outputStream()).use { z ->
            fun put(name: String, text: String) { z.putNextEntry(ZipEntry(name)); z.write(text.toByteArray()); z.closeEntry() }
            put("summary.md", summary(findings, about(m), crash, exits(c), Trace.troubles(), Trace.recent())); put("timeline.txt", (Trace.files().flatMap { it.readLines() }.ifEmpty { listOf("Debug mode was off, so there is no record. The newest warnings:") + Trace.troubles() }).joinToString("\n")); put("state.txt", S.entries.joinToString("\n") { "${it.name} ${m[it]}" })
        }
        Trace.log("report") { "made, ${f.length()} bytes" }; return f
    }
    private fun pct(v: Double) = "${Math.round(v * 100)}%"
}

/** Writes the last crash to a file, so the next start can put it in a report. */
object Crash {
    private const val FILE = "last-crash.txt"
    fun watch(c: Context) {
        val dir = c.filesDir; val before = Thread.getDefaultUncaughtExceptionHandler()
        Thread.setDefaultUncaughtExceptionHandler { t, e -> runCatching { File(dir, FILE).writeText(text(t.name, e)); Trace.flush() }; before?.uncaughtException(t, e) }
    }
    fun text(thread: String, e: Throwable) = "${Trace.time()} ${BuildConfig.VERSION_NAME}, thread $thread\n" + e.stackTraceToString().lines().take(60).joinToString("\n") { Trace.clean(it.replace("\t", "  ")) }
    fun last(c: Context): String? = File(c.filesDir, FILE).takeIf { it.exists() }?.readText()
    /** Which crash it is: its time, the version and the thread. */
    fun name(c: Context): String? = last(c)?.lineSequence()?.firstOrNull()
    fun forget(c: Context) { File(c.filesDir, FILE).delete() }
}
