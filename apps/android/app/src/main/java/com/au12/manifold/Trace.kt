package com.au12.manifold

import java.io.File
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale
import java.util.TimeZone
import java.util.concurrent.Executors
import java.util.concurrent.TimeUnit

/**
 * Debug mode's record: one line per event, with the time in UTC to the millisecond, a category and what happened. Off,
 * the normal state, it costs one check of [on]. The newest warnings are kept whatever the switch says. Plain Kotlin,
 * no Android; the same in the iPhone app (`Trace.swift`).
 */
object Trace {
    private const val MOST = 2L * 1024 * 1024          // per file, and there are two
    @Volatile var on = false; private set
    private var dir: File? = null
    private val lock = Any(); private val waiting = ArrayList<String>(); private val newest = ArrayDeque<String>(); private val troubles = ArrayDeque<String>()
    private val writer = Executors.newSingleThreadScheduledExecutor { r -> Thread(r, "trace").apply { isDaemon = true } }
    private var scheduled = false
    private val stamp = object : ThreadLocal<SimpleDateFormat>() { override fun initialValue() = SimpleDateFormat("yyyy-MM-dd'T'HH:mm:ss.SSS'Z'", Locale.US).apply { timeZone = TimeZone.getTimeZone("UTC") } }

    fun open(folder: File, enabled: Boolean) { dir = folder; on = enabled }
    fun set(enabled: Boolean) { if (enabled) { on = true; write("debug", "switched on") } else if (on) { write("debug", "switched off"); on = false; flush() } }

    /** Notes an event. The text is only put together while debug mode is on. */
    inline fun log(category: String, text: () -> String) { if (on) write(category, text()) }
    /** Something went wrong. Kept even while debug mode is off. */
    fun trouble(category: String, text: String) { val line = "${time()} $category ${clean(text)}"; synchronized(lock) { troubles.addLast(line); while (troubles.size > 40) troubles.removeFirst() }; if (on) put(line) }
    fun write(category: String, text: String) = put("${time()} $category ${clean(text)}")
    fun time(ms: Long = System.currentTimeMillis()): String = stamp.get()!!.format(Date(ms))

    private fun put(line: String) = synchronized(lock) {
        waiting += line; newest.addLast(line); while (newest.size > 400) newest.removeFirst()
        if (!scheduled) { scheduled = true; writer.schedule({ flush() }, 400, TimeUnit.MILLISECONDS) }
    }
    fun flush() {
        val batch = synchronized(lock) { scheduled = false; waiting.toList().also { waiting.clear() } }; val d = dir ?: return; if (batch.isEmpty()) return
        runCatching { synchronized(writer) { d.mkdirs(); val f = File(d, "phone.log"); if (f.length() > MOST) { File(d, "phone.log.1").delete(); f.renameTo(File(d, "phone.log.1")) }; File(d, "phone.log").appendText(batch.joinToString("\n", postfix = "\n")) } }
    }
    /** The record, oldest first. */
    fun files(): List<File> = listOfNotNull(dir?.let { File(it, "phone.log.1") }, dir?.let { File(it, "phone.log") }).filter { it.exists() }
    fun bytes() = files().sumOf { it.length() }
    fun recent(): List<String> = synchronized(lock) { newest.toList() }
    fun troubles(): List<String> = synchronized(lock) { troubles.toList() }
    fun clear() { synchronized(lock) { waiting.clear(); newest.clear(); troubles.clear() }; files().forEach { it.delete() } }

    private val RULES = listOf(
        Regex("[\\w.+-]+@[\\w-]+(\\.[\\w-]+)+") to "<email>",
        Regex("\\b(?:[0-9A-Fa-f]{2}[:-]){5}[0-9A-Fa-f]{2}\\b") to "<device address>",
        Regex("\\b\\d{1,3}(?:\\.\\d{1,3}){3}\\b") to "<address>",
        Regex("(?i)\\b(?:https?|file|content)://\\S+") to "<link>",
        Regex("(?i)\\b(password|passcode|token|secret|serial|key)\\b\\s*[=:]\\s*\\S+") to "$1=<left out>",
        Regex("(/storage/emulated/\\d+|/sdcard|/data/(?:user|data)/[^\\s/]+(?:/[^\\s/]+)?)(/\\S*)?") to "<folder>",
    )
    /** Takes out what could say who or where someone is. The app has none of it; an error message from the system might. */
    fun clean(text: String): String = RULES.fold(text.replace('\n', ' ').take(2000)) { t, (r, by) -> r.replace(t, by) }
}
