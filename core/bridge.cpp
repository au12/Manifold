// SPDX-License-Identifier: MIT
// The simulation as a WebAssembly module: a handful of C functions the audio worklet calls.
// web/public/js/worklet.js is the other side; the numbers below must match the ones there.
#include <memory>
#include "garage.hpp"
#include "studio.hpp"
#include "driver.hpp"

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

enum Param { P_THROTTLE, P_BRAKE, P_CLUTCH, P_VOLUME, P_MIC, P_PACE, P_TUNNEL, P_AUTOMATIC, P_TRACTION, P_DRIVER,
             // parts, applied by fo_fit
             P_MANIFOLD = 20, P_CAT, P_MID, P_MUFFLER, P_EXIT, P_VALVE, P_METAL, P_PIPE, P_TIP, P_INTAKE,
             // tune, applied by fo_retune
             P_IDLE = 40, P_REDLINE, P_BOOST, P_SPOOL, P_WHISTLE, P_CRACKLE, P_POPLOUD, P_POPSHARP, P_POPWINDOW, P_POPFROM, P_BRAP,
             P_LAUNCH, P_LOPE, P_FLYWHEEL, P_FINAL, P_BOV, P_ANTILAG, P_SOFTLIMIT, P_FUELCUT, P_WATER };

static std::vector<EngineSpec>& garage() { static std::vector<EngineSpec> g = makeEngines(); return g; }
static std::unique_ptr<Engine> engine;
static Studio& studio() { static Studio s; return s; }
static AutoDriver driver;
static Parts parts;
static Tune  tuneNow;
static double throttle = 0, brake = 0, clutch = 0, level = 0;
static bool automatic = false, traction = true, tooFast = false;
static int  mode = 0;                                     // 0 the person drives, 1 the demo, 2 passes the roadside mic
static float audio[2048], snap[700];
static std::string text;

EXPORT(fo_count) int fo_count() { return static_cast<int>(garage().size()); }

EXPORT(fo_select) void fo_select(int i, double ex, double in, double mech) {
    engine = std::make_unique<Engine>(garage()[i], ex <= 0);
    if (ex > 0) engine->setLevels(ex, in, mech);
    parts = Parts(); tuneNow = Tune::of(garage()[i]); driver.reset(); level = 0; throttle = brake = clutch = 0;
}
EXPORT(fo_levels) const float* fo_levels() { const auto l = engine->levels(); for (int i = 0; i < 3; ++i) snap[i] = static_cast<float>(l[i]); return snap; }
EXPORT(fo_start)  void fo_start(int warm) { if (warm) engine->warmStart(); else engine->start(); }
EXPORT(fo_ignition) void fo_ignition() { engine->toggleIgnition(); }
EXPORT(fo_shift)  int fo_shift(int dir) { const auto r = engine->userShift(dir); if (r == Engine::Shift::TooFast) tooFast = true; return static_cast<int>(r); }
EXPORT(fo_neutral) void fo_neutral() { engine->neutral(); }
EXPORT(fo_fit)    void fo_fit() { engine->fit(parts); level = std::min(level, 0.25); }
EXPORT(fo_retune) void fo_retune() { engine->retune(tuneNow); }

EXPORT(fo_set) void fo_set(int id, double v) {
    const int i = static_cast<int>(v); const bool on = v > 0.5;
    switch (id) {
        case P_THROTTLE: throttle = v; break;   case P_BRAKE: brake = v; break;       case P_CLUTCH: clutch = v; break;
        case P_VOLUME: studio().volume = v; break; case P_MIC: studio().mic = i; break; case P_PACE: studio().pace = v; break;
        case P_TUNNEL: studio().tunnel = on; break; case P_AUTOMATIC: automatic = on; break; case P_TRACTION: traction = on; break;
        case P_DRIVER: if (mode != i) { mode = i; driver.reset(); throttle = brake = 0; if (i != 2) studio().carX = -160; if (!i && engine) engine->neutral(); } break;
        case P_MANIFOLD: parts.manifold = i; break; case P_CAT: parts.cat = i; break; case P_MID: parts.mid = i; break;
        case P_MUFFLER: parts.muffler = i; break; case P_EXIT: parts.exit = i; break; case P_VALVE: parts.valve = i; break;
        case P_METAL: parts.metal = i; break; case P_INTAKE: parts.intake = on; break; case P_PIPE: parts.pipe = clampd(v, 0.6, 1.6); break; case P_TIP: parts.tip = clampd(v, 0.5, 2); break;
        case P_IDLE: tuneNow.idle = v; break; case P_REDLINE: tuneNow.redline = v; break; case P_BOOST: tuneNow.boost = v; break;
        case P_SPOOL: tuneNow.spool = v; break; case P_WHISTLE: tuneNow.whistle = v; break; case P_CRACKLE: tuneNow.crackle = v; break;
        case P_POPLOUD: tuneNow.popLoud = v; break; case P_POPSHARP: tuneNow.popSharp = v; break; case P_POPWINDOW: tuneNow.popWindow = v; break;
        case P_POPFROM: tuneNow.popFrom = v; break; case P_BRAP: tuneNow.brap = v; break; case P_LAUNCH: tuneNow.launch = v; break;
        case P_LOPE: tuneNow.lope = v; break; case P_FLYWHEEL: tuneNow.flywheel = v; break; case P_FINAL: tuneNow.finalDrive = v; break;
        case P_BOV: tuneNow.bov = i; break; case P_ANTILAG: tuneNow.antiLag = on; break; case P_SOFTLIMIT: tuneNow.softLimit = on; break;
        case P_FUELCUT: tuneNow.fuelCut = on; break; case P_WATER: tuneNow.water = on; break;
        default: break;
    }
}

// Laps past the roadside microphone: flat out until it is behind, then slow for the next pass.
static void passes() {
    const double x = studio().carX, v = engine->speed(), slow = std::min(22.0, engine->spec.vmax / 3.6 * 0.4);
    engine->setAutomatic(true); engine->setClutch(0);
    const bool go = x > -Studio::ROAD * 0.80 && x < 60;
    engine->setThrottle(go || v < slow * 0.8 ? 1.0 : 0.0);
    engine->setBrake(!go && v > slow ? 0.7 : 0.0);
}

EXPORT(fo_render) float* fo_render(int frames) {
    if (!engine) { std::fill(audio, audio + frames * 2, 0.0f); return audio; }
    engine->setTraction(traction);
    if (mode == 1) driver.drive(*engine, frames * studio().pace / RATE);
    else if (mode == 2) passes();
    else { engine->setThrottle(throttle); engine->setBrake(brake); engine->setClutch(clutch); engine->setAutomatic(automatic); }
    const double to = std::min(1.0, level + 0.03);
    studio().render(*engine, audio, frames, level, to); level = to;
    return audio;
}

// The dyno sheet: one point at a time, on whatever fo_select, fo_set and fo_fit have built.
EXPORT(fo_dyno) const float* fo_dyno(double rpm) {
    double loud = 0; const double nm = engine->dyno(rpm, loud);
    snap[0] = static_cast<float>(nm); snap[1] = static_cast<float>(loud); return snap;
}

// Everything the screen needs, about sixty times a second.
EXPORT(fo_snapshot) float* fo_snapshot() {
    std::fill(snap, snap + 700, 0.0f);
    if (!engine) return snap;
    const Engine& e = *engine; const Telemetry t = e.telemetry(); const Fitted& f = e.system();
    int flags = 0; int bit = 0;
    for (bool b : {t.running, t.limiter, t.shifting, t.clutchSlip, t.traction, t.launch, t.automatic, t.tcOn, t.cam2, tooFast, studio().tunnel.load()}) flags |= b << bit++;
    tooFast = false;
    const int nc = std::min(12, e.cylinders()), nh = std::min(12, e.headerCount()), nb = e.bankCount(), ns = std::min<int>(12, static_cast<int>(f.pipes.size()));
    const double head[] = {t.rpm, t.throttle, t.pedal, t.brake, t.clutch, t.map, t.boost, t.kmh, t.kw, t.nm, t.slip, t.g, static_cast<double>(t.gear), static_cast<double>(flags),
                           t.valve, t.egt, e.crankDeg(), e.cycleDeg(), std::fmod(e.seconds(), 1000.0), studio().carX, studio().distance(), studio().doppler(),
                           static_cast<double>(nc), static_cast<double>(nh), static_cast<double>(nb), static_cast<double>(ns), static_cast<double>(f.crossAfter),
                           static_cast<double>(e.eventCount & 0xFFFFF), 0, e.heatNow(), e.spoolNow(), e.spec.redline};
    for (int i = 0; i < 32; ++i) snap[i] = static_cast<float>(head[i]);
    auto put = [&](int at, double v) { snap[at] = static_cast<float>(v); };
    for (int i = 0; i < nc; ++i) { put(32 + i * 4, e.cylPressure(i) * 1e-5); put(33 + i * 4, e.cylTemp(i)); put(34 + i * 4, e.cylGlow(i)); }
    for (int h = 0; h < nh; ++h) for (int k = 0; k < 8; ++k) put(80 + h * 8 + k, e.headerWave(h, (k + 0.5) / 8) * 1e-5);
    for (int k = 0; k < ns; ++k) { const PipeSpec& p = f.pipes[k]; put(176 + k * 4, p.len); put(177 + k * 4, p.dia); put(178 + k * 4, static_cast<int>(p.part)); put(179 + k * 4, p.valved); }
    for (int b = 0; b < std::min(2, nb); ++b) for (int k = 0; k < ns; ++k) for (int j = 0; j < 4; ++j) put(224 + (b * 12 + k) * 4 + j, e.pipeWave(b, k, (j + 0.5) / 4) * 1e-5);
    for (int i = 0; i < Engine::PV; ++i) snap[320 + i] = e.pv[i];
    for (uint32_t i = 0; i < 32 && i < e.eventCount; ++i) {
        const FireEvent& v = e.events[(e.eventCount - 1 - i) & 255];
        put(500 + i * 3, e.seconds() - v.t); put(501 + i * 3, v.cyl); put(502 + i * 3, v.kind);
    }
    for (int i = 0; i < nc; ++i) for (int k = 0; k < 4; ++k) put(596 + i * 4 + k, e.intakeWave(i, (k + 0.5) / 4) * 1e-5);
    return snap;
}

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
    num("diesel", s.diesel); num("flap", s.flap); num("bankAngle", s.bankAngle); num("rear", s.rearEngine); num("litres", s.litres); num("hp", s.hp); num("idle", s.idle); num("redline", s.redline);
    const double shown = s.kind == Kind::Rotary ? s.litres * 1e-3 / (n / 3.0) : s.litres * 1e-3 / n, bore = std::cbrt(4 * shown * s.boreStroke / PI);
    num("bore", bore); num("stroke", bore / s.boreStroke); num("rod", bore / s.boreStroke * s.rodRatio); num("compression", s.compression);
    num("evo", s.evo); num("evc", s.evc); num("ivo", s.ivo); num("ivc", s.ivc); num("camRpm", s.camRpm); num("gears", s.propeller ? 0 : s.gears); num("mass", s.mass); num("vmax", s.vmax); num("propeller", s.propeller); num("blades", s.propBlades); num("propGear", s.propGear);
    num("headerDia", s.headerDia); num("runner", s.runnerLen);
    o += "\"exhaust\":{"; num("fixed", s.line.fixed); num("cats", s.line.cats && !s.line.fixed); num("resonator", s.line.resonator && !s.line.fixed); num("valve", s.line.valve); num("cross", s.line.cross);
    bool muff = !s.line.fixed; for (auto& p : s.exhaust) muff = muff || p.part == Part::Muffler;
    num("muffler", muff); o.back() = '}'; o += ",";
    const Tune t = Tune::of(s);
    o += "\"tune\":{"; num("idle", t.idle); num("redline", t.redline); num("boost", t.boost); num("spool", t.spool); num("whistle", t.whistle); num("crackle", t.crackle); num("popLoud", t.popLoud);
    num("popSharp", t.popSharp); num("popWindow", t.popWindow); num("popFrom", t.popFrom); num("brap", t.brap); num("launch", t.launch); num("lope", 0); num("flywheel", 1); num("finalDrive", 1);
    num("bov", t.bov); num("antiLag", t.antiLag); num("softLimit", t.softLimit); num("fuelCut", 1); num("water", 0); o.back() = '}'; o += ",";
    auto dict = [&](const char* k, const std::vector<std::pair<std::string, double>>& d) {
        o += "\"" + std::string(k) + "\":{"; for (auto& [name, v] : d) num(name.c_str(), v);
        if (d.empty()) o += '}'; else o.back() = '}';
    };
    o += "\"kits\":[";
    for (const Kit& kit : s.kits) { o += &kit == s.kits.data() ? "{" : ",{"; str("name", kit.name); str("text", kit.text); dict("tune", kit.tune); o += ","; dict("parts", kit.parts); o += "}"; }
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
