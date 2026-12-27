// SPDX-License-Identifier: MIT
// The simulation as a WebAssembly module: a handful of C functions the audio worklet calls.
// web/public/js/worklet.js is the other side; the numbers are in host.hpp and must match the ones there.
#include "host.hpp"
#include "show.hpp"

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

static Host& host() { static Host h; return h; }
static float snap[Host::SNAP];
static std::string text;

EXPORT(fo_count) int fo_count() { return static_cast<int>(garage().size()); }

// The four numbers are what fo_levels gives: loudness of exhaust, intake and engine, and the power factor. Zeros measure them afresh.
EXPORT(fo_select) void fo_select(int i, double ex, double in, double mech, double power) { host().select(i, ex, in, mech, power); }
EXPORT(fo_levels) const float* fo_levels() { const auto l = host().engine->levels(); for (int i = 0; i < 4; ++i) snap[i] = static_cast<float>(l[i]); return snap; }
EXPORT(fo_start)  void fo_start(int warm) { if (warm) host().engine->warmStart(); else host().engine->start(); }
EXPORT(fo_ignition) void fo_ignition() { host().engine->toggleIgnition(); }
EXPORT(fo_shift)  int fo_shift(int dir) { return host().shift(dir); }
EXPORT(fo_neutral) void fo_neutral() { host().engine->neutral(); }
EXPORT(fo_fit)    void fo_fit() { host().fit(); }
EXPORT(fo_retune) void fo_retune() { host().retune(); }
EXPORT(fo_set)    void fo_set(int id, double v) { host().set(id, v); }
EXPORT(fo_render) float* fo_render(int frames) { return host().render(frames); }

// The dyno sheet: one point at a time, on whatever fo_select, fo_set and fo_fit have built.
EXPORT(fo_dyno) const float* fo_dyno(double rpm) {
    double loud = 0; const double nm = host().engine->dyno(rpm, loud);
    snap[0] = static_cast<float>(nm); snap[1] = static_cast<float>(loud); return snap;
}

EXPORT(fo_snapshot) float* fo_snapshot() { host().snapshot(snap); return snap; }

// The walk through the simulation, see show.hpp. fo_inside is for the engine that is heard, the rest for the copy that draws.
static float insides[Host::INSIDE];
static Show& show() { static Show s; return s; }
EXPORT(fo_inside) float* fo_inside() { host().inside(insides); return insides; }
EXPORT(fo_show_offers) int fo_show_offers(int engine, int page) { return Show::offers(engine, page); }        // can that page be about this engine?
EXPORT(fo_show_pick) void fo_show_pick(int engine, int page) { Show::pick(engine, page); }                    // somebody chose it there
EXPORT(fo_show_shows) int fo_show_shows(int page) { return Show::shows(page); }                              // the engine a page is about
EXPORT(fo_show_open) void fo_show_open(int engine, double ex, double in, double mech, double power, int page) { const double l[4] = {ex, in, mech, power}; show().open(engine, l, page); }
EXPORT(fo_show_close) void fo_show_close() { show().close(); }
EXPORT(fo_show_news) float* fo_show_news() { return insides; }                       // fill it, then feed
EXPORT(fo_show_feed) void fo_show_feed() { show().feed(insides); }
// The gas pedal, whether the page's switch is on, where a finger has its slider (below 0: nowhere yet), and whether time is held still.
EXPORT(fo_show_press) void fo_show_press(double gas, int on, double slide, int still) { show().press(gas, on != 0, slide, still != 0); }
EXPORT(fo_show_units) void fo_show_units(int us) { Show::us = us != 0; }
// Moves the walk on. Returns the numbers of Show::Step.
EXPORT(fo_show_step) const double* fo_show_step(int page, double dt, double w, double h) { Show& s = show(); s.step(page, dt, w, h); return s.told; }
// What the camera and the parts do now (Shot in shots.hpp), and the place to tell where on the sheet the page's tags and ways are (Show::places).
EXPORT(fo_show_film) const double* fo_show_film() { return show().film.v; }
EXPORT(fo_show_places) float* fo_show_places() { return show().places; }
// Is the engine of the walk's own drawn, because the one that is heard doesn't run yet? Then this is its snapshot.
EXPORT(fo_show_quiet) int fo_show_quiet() { return show().quiet(); }
EXPORT(fo_show_snapshot) float* fo_show_snapshot() { show().snapshot(snap); return snap; }
// What lies over the picture. Returns how many numbers the orders take, and where they are.
EXPORT(fo_show_draw) const double* fo_show_draw() { static double r[2]; Show& s = show(); s.draw(); r[0] = static_cast<double>(s.v.size()); r[1] = static_cast<double>(reinterpret_cast<uintptr_t>(s.v.data())); return r; }
// The chapter of a page and the first page of a chapter; what its slider moves (Show::Slide); can it be held still? Such a page turns by itself, too.
EXPORT(fo_show_chapter) int fo_show_chapter(int page) { return Show::chapter(page); }
EXPORT(fo_show_first) int fo_show_first(int chapter) { return Show::first(chapter); }
EXPORT(fo_show_slides) int fo_show_slides(int page) { return Show::slides(page); }
EXPORT(fo_show_pauses) int fo_show_pauses(int page) { return Show::pauses(page); }
// What a page's switch changes (Show::Switch), and with it on or off: is only the boost heard, and which blow-off valve is fitted. fo_show_mic: where that page listens. fo_show_pedal: has it a gas pedal?
EXPORT(fo_show_switch) int fo_show_switch(int engine, int page) { return Show::switches(engine, page); }
EXPORT(fo_show_alone) int fo_show_alone(int page, int on) { return Show::alone(page, on != 0); }
EXPORT(fo_show_valve) int fo_show_valve(int engine, int on) { return static_cast<int>(Show::valve(engine, on != 0)); }
EXPORT(fo_show_mic) int fo_show_mic(int page) { return Show::mic(page); }
EXPORT(fo_show_pedal) int fo_show_pedal(int page) { return Show::pedal(page); }
EXPORT(fo_show_say) const char* fo_show_say(int engine, int page, int what) { text = Show::say(engine, page, what); return text.c_str(); }

// The engine list as JSON, read once by tools/build-web.mjs.
static std::string quote(const std::string& s) { std::string o = "\""; for (char c : s) { if (c == '"' || c == '\\') o += '\\'; o += c; } return o + "\""; }
EXPORT(fo_json) const char* fo_json(int i) {
    const EngineSpec& s = garage()[i]; const Engine e(s, false); const int n = static_cast<int>(s.cyl.size());
    char b[512]; std::string& o = text; o = "{";
    auto num = [&](const char* k, double v) { std::snprintf(b, sizeof b, "\"%s\":%.6g,", k, v); o += b; };
    auto str = [&](const char* k, const std::string& v) { o += "\"" + std::string(k) + "\":" + quote(v) + ","; };
    str("id", s.id); str("name", s.car); str("short", s.name); str("code", s.code); str("years", s.years); str("blurb", s.blurb); str("note", s.note); str("family", s.family);
    const char* kinds[] = {"four-stroke", "two-stroke", "rotary"}; const char* lay[] = {"inline", "v", "flat", "radial", "rotary"}; const char* blow[] = {"none", "turbo", "roots"};
    str("kind", kinds[static_cast<int>(s.kind)]); str("layout", lay[static_cast<int>(s.layout)]); str("blown", blow[static_cast<int>(s.blown)]);
    num("diesel", s.diesel); num("flap", s.flap); num("bankAngle", s.bankAngle); num("rear", s.rearEngine); num("valves", s.valves); num("train", static_cast<int>(s.train)); num("finned", s.finned); num("narrow", s.narrow); num("uniflow", s.uniflow); num("hitMiss", s.hitMiss); num("wheels", s.wheels); num("raised", s.raised); num("turbos", s.turbos); num("liters", s.liters); num("hp", s.hp); num("idle", s.idle); num("redline", s.redline);
    const double shown = s.kind == Kind::Rotary ? s.liters * 1e-3 / (n / 3.0) : s.liters * 1e-3 / n, bore = std::cbrt(4 * shown * s.boreStroke / PI);
    num("bore", bore); num("stroke", bore / s.boreStroke); num("rod", bore / s.boreStroke * s.rodRatio); num("compression", s.compression);
    num("evo", s.evo); num("evc", s.evc); num("ivo", s.ivo); num("ivc", s.ivc); num("camRpm", s.camRpm); num("gears", s.propeller ? 0 : s.gears); num("mass", s.mass); num("propeller", s.propeller); num("blades", s.propBlades); num("propGear", s.propGear);
    if (s.vents) num("vents", 1);
    if (s.blown == Blown::Roots) { num("drive", s.rotors.ratio); num("geared", s.geared); num("wheel", s.rotors.type == Rotors::Wheel); num("screw", s.rotors.type == Rotors::Screw); num("pockets", s.rotors.pockets); } num("headerDia", s.headerDia); num("runner", s.runnerLen);
    o += "\"exhaust\":{"; num("fixed", s.line.fixed); num("cats", s.line.cats && !s.line.fixed); num("resonator", s.line.resonator && !s.line.fixed); num("valve", s.line.valve); num("cross", s.line.cross);
    bool muff = !s.line.fixed; for (auto& p : s.exhaust) muff = muff || p.part == Part::Muffler;
    num("muffler", muff); o.back() = '}'; o += ",";
    const Tune t = Tune::of(s);
    o += "\"tune\":{"; num("idle", t.idle); num("redline", t.redline); num("boost", t.boost); num("spool", t.spool); num("whistle", t.whistle); num("crackle", t.crackle); num("popLoud", t.popLoud);
    num("popSharp", t.popSharp); num("popWindow", t.popWindow); num("popFrom", t.popFrom); num("brap", t.brap); num("launch", t.launch); num("lope", 0); num("flywheel", 1); num("finalDrive", 1);
    num("bov", t.bov); num("antiLag", t.antiLag); num("softLimit", t.softLimit); num("fuelCut", t.fuelCut); num("water", 0); o.back() = '}'; o += ",";
    auto dict = [&](const char* k, const std::vector<std::pair<std::string, double>>& d) {
        o += "\"" + std::string(k) + "\":{"; for (auto& [name, v] : d) num(name.c_str(), v);
        if (d.empty()) o += '}'; else o.back() = '}';
    };
    o += "\"kits\":[";
    for (const Kit& kit : s.kits) { o += &kit == s.kits.data() ? "{" : ",{"; str("name", kit.name); str("text", kit.text); if (kit.hp > 0) num("hp", kit.hp); dict("tune", kit.tune); o += ","; dict("parts", kit.parts); o += "}"; }
    o += "],";
    o += "\"cyl\":[";
    for (int k = 0; k < n; ++k) {
        const int number = s.order[k]; const bool rot = s.kind == Kind::Rotary;
        std::snprintf(b, sizeof b, "{\"num\":%d,\"side\":%d,\"slot\":%d,\"fire\":%.6g,\"bank\":%d,\"header\":%.4g},", number, rot ? 0 : sideOf(s, number, n), rot ? number - 1 : slotOf(s, number, n), s.cyl[k].fireDeg, s.cyl[k].bank, s.cyl[k].headerLen);
        o += b;
    }
    o.back() = ']'; o += "}";
    return o.c_str();
}
