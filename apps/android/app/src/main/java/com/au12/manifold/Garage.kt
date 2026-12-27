package com.au12.manifold

import org.json.JSONArray
import org.json.JSONObject

/** The engines and everything the garage can change, read from `phone.json`, which is made from `core/garage.hpp`. */
class Option(val v: Double, val name: String, val text: String)

/** One row of the garage. It changes the build's number [id]. */
class Tweak(val kind: String, val id: Int, val label: String, val hint: String, val min: Double, val max: Double, val step: Double, val on: Double, val options: List<Option>, val hide: List<Pair<Int, List<Double>>>) {
    fun shown(b: DoubleArray) = hide.none { (id, values) -> b[id] in values }
}

/** [point] says which pipes to outline in the drawing while this section is being used, as bits. */
class Section(val title: String, val rows: List<Tweak>, val point: Int, val hide: List<Pair<Int, List<Double>>>) {
    fun shown(b: DoubleArray) = hide.none { (id, values) -> b[id] in values } && rows.any { it.shown(b) }
}

class Kit(val name: String, val text: String, val set: List<Pair<Int, Double>>) {
    fun fits(b: DoubleArray) = set.all { (id, v) -> kotlin.math.abs(b[id] - v) < 1e-6 }
    fun onto(b: DoubleArray) = b.copyOf().also { n -> set.forEach { (id, v) -> n[id] = v } }
}

class Car(
    val index: Int, val id: String, val name: String, val short: String, val code: String, val years: String, val blurb: String, val note: String, val family: String, val layout: String,
    val words: String, val order: String, val hp: Int, val liters: Double, val redline: Int, val gears: Int, val turbo: Boolean, val modded: Boolean, val stock: DoubleArray, /** How it comes in the list: stock, unless it is [modded]. */ val own: DoubleArray, val presets: List<Kit>, val maps: List<Kit>, val exhaust: List<Section>, val tune: List<Section>,
) {
    /** How many settings of [b] aren't stock: the exhaust's, or the engine's. */
    fun changes(b: DoubleArray, ids: IntRange = 20..59) = ids.count { kotlin.math.abs(b[it] - stock[it]) > 1e-6 }
    val facts: String get() = listOfNotNull(if (liters > 0) "%.1f L".format(java.util.Locale.US, liters) else null, layout, if (hp > 0) "%,d hp".format(java.util.Locale.US, hp) else null).joinToString(" · ") { it.replace(' ', '\u00a0') }
}

class Garage(json: String) {
    val cars: List<Car>
    /** How many there are, and from the smallest to the largest: that is the order they stand in. */
    fun range(own: List<Car>): String { val sizes = own.filter { it.liters > 0 }.map { "%.1f".format(java.util.Locale.US, it.liters) }; return (if (own.size == 1) "1 engine" else "${own.size} engines") + when { sizes.isEmpty() -> ""; sizes.first() == sizes.last() -> " · ${sizes[0]} L"; else -> " · ${sizes.first()} to ${sizes.last()} L" } }
    val families: List<String>

    init {
        val all = JSONObject(json).getJSONArray("engines")
        cars = all.objects().mapIndexed { i, o -> car(i, o) }
        families = cars.map { it.family }.distinct()
    }

    operator fun get(id: String?): Car? = cars.firstOrNull { it.id == id }

    /** Every word typed has to be somewhere in the engine's name, code, maker, layout or years. */
    fun find(text: String): List<Car> {
        val words = text.lowercase().split(' ', ',').filter { it.isNotBlank() }
        return cars.filter { c -> words.all { it in c.words } }
    }

    private fun car(i: Int, o: JSONObject): Car {
        fun build(k: String) = DoubleArray(Core.BUILD).also { b -> pairs(o.getJSONArray(k)).forEach { (id, v) -> b[id] = v } }
        val stock = build("stock"); val modded = o.optBoolean("modded")
        fun kits(k: String) = o.getJSONArray(k).objects().map { Kit(it.getString("name"), it.optString("text"), pairs(it.getJSONArray("set"))) }
        return Car(i, o.getString("id"), o.getString("name"), o.getString("short"), o.optString("code"), o.optString("years"), o.optString("blurb"), o.optString("note"), o.getString("family"), o.getString("layout"),
            o.getString("words"), o.optString("order"), o.optInt("hp"), o.optDouble("liters", 0.0), o.optInt("redline"), o.optInt("gears"), o.optBoolean("turbo"), modded, stock, if (modded) build("own") else stock, kits("presets"), kits("maps"),
            o.getJSONArray("exhaust").objects().map(::section), o.getJSONArray("tune").objects().map(::section))
    }

    private fun section(o: JSONObject) = Section(o.getString("title"), o.getJSONArray("rows").objects().map { r ->
        Tweak(r.getString("kind"), r.getInt("id"), r.optString("label"), r.optString("hint"), r.optDouble("min", 0.0), r.optDouble("max", 1.0), r.optDouble("step", 0.0), r.optDouble("on", 1.0),
            r.optJSONArray("options")?.objects().orEmpty().map { Option(it.getDouble("v"), it.getString("name"), it.optString("text")) }, hides(r))
    }, o.optInt("point"), hides(o))

    private fun hides(o: JSONObject): List<Pair<Int, List<Double>>> = o.optJSONArray("hide")?.let { a -> (0 until a.length()).map { a.getJSONArray(it) }.map { h -> h.getInt(0) to h.getJSONArray(1).let { v -> (0 until v.length()).map(v::getDouble) } } }.orEmpty()
    private fun pairs(a: JSONArray): List<Pair<Int, Double>> = (0 until a.length()).map { a.getJSONArray(it) }.map { it.getInt(0) to it.getDouble(1) }
    private fun JSONArray.objects(): List<JSONObject> = (0 until length()).map(::getJSONObject)
}
