package com.au12.manifold

import android.content.SharedPreferences
import androidx.core.content.edit
import org.json.JSONObject
import java.util.Locale

/** What you chose, kept on this phone: settings, a build for each engine, favorites and quiz scores. */
class Store(private val p: SharedPreferences) {
    var mph by flag("mph", Locale.getDefault().country in setOf("US", "GB", "LR", "MM"))
    var volume by number("volume", 0.8f)
    var traction by flag("traction", true)
    /** Makes the low notes heard on the phone's own loudspeaker, which can't play them. */
    var fuller by flag("fuller", true)
    var haptics by flag("haptics", true)
    var tilt by flag("tilt", true)
    /** The phone asks for less motion. That decides until you do. */
    var still = false
    var calm by Kept({ p.getBoolean("calm", still) }, { v -> p.edit { putBoolean("calm", v) } })
    var slowed by flag("slowed", false)
    var lefty by flag("lefty", false)
    /** Whether the walk through the simulation has opened by itself. */
    var toured by flag("toured", false)
    /** The page of the walk to go on with, 0 for none. */
    var tourAt by whole("tourAt", 0)
    var detail by whole("detail", 0)
    /** The last crash you were told about: the first line of it. */
    var crashSeen: String?
        get() = p.getString("crashSeen", null)
        set(v) = p.edit { putString("crashSeen", v) }
    var debugUntil: Long
        get() = p.getLong("debugUntil", 0)
        set(v) = p.edit { putLong("debugUntil", v) }
    var last: String?
        get() = p.getString("last", null)
        set(v) = p.edit { putString("last", v) }

    var favorites: Set<String>
        get() = p.getString("favourites", "")!!.split(' ').filter { it.isNotEmpty() }.toSet()
        set(v) = p.edit { putString("favourites", v.joinToString(" ")) }

    /** Only what differs from stock is kept, so an engine that improves in an update isn't held back by an old copy. */
    fun build(c: Car): DoubleArray {
        val b = c.stock.copyOf(); val saved = p.getString("build.${c.id}", null) ?: return c.own.copyOf()
        runCatching { val o = JSONObject(saved); for (k in o.keys()) k.toIntOrNull()?.takeIf { it in 20..59 }?.let { b[it] = o.getDouble(k) } }
        return b
    }
    fun keep(c: Car, b: DoubleArray) {
        val o = JSONObject(); for (i in 20..59) if (kotlin.math.abs(b[i] - c.stock[i]) > 1e-6) o.put(i.toString(), b[i])
        p.edit { if ((20..59).all { kotlin.math.abs(b[it] - c.own[it]) <= 1e-6 }) remove("build.${c.id}") else putString("build.${c.id}", o.toString()) }
    }
    fun builds(cars: List<Car>): Set<String> = cars.filter { it.changes(build(it)) > 0 }.map { it.id }.toSet()
    /** Every engine is stock after this, also one that comes modded. */
    fun stockAll(cars: List<Car>) = cars.forEach { keep(it, it.stock) }

    fun best(mode: Int) = p.getInt("best.$mode", 0)
    fun score(mode: Int, points: Int): Boolean = (points > best(mode)).also { if (it) p.edit { putInt("best.$mode", points) } }
    /** Today's five, once played: the day, then how each one went. */
    var daily: Pair<String, String>?
        get() = p.getString("daily", null)?.split(' ')?.takeIf { it.size == 2 }?.let { it[0] to it[1] }
        set(v) = p.edit { putString("daily", v?.let { "${it.first} ${it.second}" }) }

    private fun flag(k: String, d: Boolean) = Kept({ p.getBoolean(k, d) }, { v -> p.edit { putBoolean(k, v) } })
    private fun number(k: String, d: Float) = Kept({ p.getFloat(k, d) }, { v -> p.edit { putFloat(k, v) } })
    private fun whole(k: String, d: Int) = Kept({ p.getInt(k, d) }, { v -> p.edit { putInt(k, v) } })
    class Kept<T>(private val read: () -> T, private val write: (T) -> Unit) {
        operator fun getValue(o: Any?, k: Any?): T = read()
        operator fun setValue(o: Any?, k: Any?, v: T) = write(v)
    }
}
