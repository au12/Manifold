// SPDX-License-Identifier: MIT
// Checks the phones' shared C++ on a computer: tests/phone.test.mjs runs it and compares the answers with the web's.
//   check model              every engine with four exhausts at five crank angles, the last three in pictures of several moments, as sums over all corners, and then its gas number by number
//   check order              the firing order of a few engines after the same made-up news, as drawing orders
//   check stand              where the camera stands for every engine, in every view, on four screens
//   check film               flights through the walk: the camera, the parts that leave and the places of the names
//   check quiz 2026-01-31    the five questions of that day
//   check app                starts, revs, records, measures and plays the quiz through manifold.h, faster than real time
//   check sound              the reserve of sound the Android app keeps when the processor is late, and the voice for a phone's own loudspeaker
//   check shot --out x.ppm   draws one picture with OpenGL ES off screen (needs EGL; compiled with -DMANIFOLD_GL). With --walk 10 --from 9 --walked 1.5 that page of the walk, so long after the one before
#include <csignal>
#include <cstring>
#ifndef _WIN32
#include <sys/resource.h>
#endif
#include "app.hpp"
#include "rhythm.hpp"
#ifdef __linux__
#include "../android/app/src/main/cpp/ahead.hpp"
#endif
#ifdef MANIFOLD_GL
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include "gles.hpp"
#endif

static int failed = 0;
#define OK(c, ...) do { if (!(c)) { ++failed; std::printf("FAIL %s:%d %s  ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::puts(""); } } while (0)

// A snapshot made up in the same way as in tests/phone.test.mjs, with a cylinder's gas at its most varied.
static std::vector<float> madeUp(double crank, double cyc) {
    std::vector<float> s(Host::SNAP); const auto u = [](int k) { const double x = k * 0.6180339887; return x - std::floor(x); }; const auto gas = [&](int at, int k) { const double v[6] = {0.2 + 6 * u(k), 300 + 2200 * u(k + 1), u(k + 2), u(k + 3), 1.2 * u(k + 4) - 0.1, 1.5 * u(k + 5) - 0.1}; for (int j = 0; j < 6; ++j) s[at + j] = static_cast<float>(v[j]); };
    s[draw::snap::rpm] = 900; s[draw::snap::cycle] = static_cast<float>(cyc); s[draw::snap::crank] = static_cast<float>(crank); s[draw::snap::spark] = 700; s[draw::snap::propped] = crank > 100; for (int k = 0; k < 128; ++k) s[draw::snap::header + k] = static_cast<float>(u(k * 3) - 0.3); for (int k = 0; k < 96; ++k) s[draw::snap::pipe + k] = static_cast<float>(u(k * 5) - 0.4);
    for (int k = 0; k < 34; ++k) s[draw::snap::bag + k] = static_cast<float>(u(k * 7 + 2));
    for (int i = 0; i < 16; ++i) { gas(draw::snap::gas + i * 7, i * 11); s[draw::snap::gas + i * 7 + 6] = static_cast<float>(i % 3 ? 2.4 * u(i) : -1); } for (int p = 0; p < 90; ++p) gas(draw::snap::notes + p * 6, p * 13 + 5);
    return s;
}

// Every number of the gas, of its light on the parts around it and of the glow in the headers, after steps small and large, in step with the simulation and not, and at every moment of a picture that has several.
static void gasNow(draw::Model& m) {
    struct Step { double deg, ahead; bool slow, calm, on; double by = -1; std::vector<double> at{1}; }; const char* c = "";
    for (const Step& q : std::vector<Step>{{1437, 4, true, false, true}, {1441.5, -40, true, false, true}, {1441.5, -40, true, false, true}, {1456, 0, false, false, true}, {1490, 0, false, false, true}, {1600, 0, false, false, true}, {1700, 0, false, true, true}, {1704, 0, false, false, false}, {1904, 0, false, false, true, 200, {0.3, 0.65, 1}}, {2304, 0, false, true, true, 400, {0.5, 1}}}) {
        const auto s = madeUp(q.deg + q.ahead, m.s.cycle()); const bool many = q.at.size() > 1; draw::Pose st; st.deg = q.deg; st.by = q.by; st.at = q.at; st.fresh = many ? 0.6 : 1; m.gain = many ? 3 : 1; st.load = 0.8; st.fuel = 0.9; st.gas = q.on ? s.data() : nullptr; st.pipe = q.slow ? s.data() + draw::snap::pipe : nullptr; st.calm = q.calm; m.update(st, 0.016);
        std::printf("%s[", c); c = ","; const char* d = ""; for (size_t k = 0; k < q.at.size(); ++k) { m.pose(static_cast<int>(k)); for (auto& it : m.items) if (it->layer == draw::Layer::Gas) { std::printf("%s%d", d, it->hide); d = ","; if (!it->hide) { for (float v : it->g) std::printf(",%.7g", v); for (float v : it->m) std::printf(",%.7g", v); } } else if (it->lamp) for (int j = 0; j < 12; ++j) { std::printf("%s%.7g", d, it->g[j]); d = ","; } }
        for (auto& w : m.pulse) for (float v : w) std::printf(",%.7g", v);
        for (double v : m.flash) std::printf(",%.7g", v);
        std::printf("]");
    }
}

static int model() {
    Parts sport; sport.manifold = 1; sport.muffler = 1; sport.exit = 1; sport.metal = 1; sport.intake = 1; Parts open; open.manifold = 2; open.exit = 2; open.metal = 2; Parts loud; loud.mid = 2; loud.muffler = 3; loud.cat = 2; loud.tip = 1.6; loud.intake = 1;
    for (const EngineSpec& g : garage()) {
        Engine e(g, false); draw::Model m(draw::Look::of(g)); int left = 4;
        for (const Parts& p : {Parts(), sport, open, loud}) {
            e.fit(p); m.crossAt = e.system().crossAfter; m.exhaust(e.system().pipes, p);                             // what is new is still dropping in
            std::printf("{\"id\":\"%s\",\"cross\":%d,\"parts\":{\"manifold\":%d,\"cat\":%d,\"mid\":%d,\"muffler\":%d,\"exit\":%d,\"metal\":%d,\"intake\":%d},\"pipes\":[", g.id.c_str(), m.crossAt, p.manifold, p.cat, p.mid, p.muffler, p.exit, p.metal, p.intake); const char* c = ""; for (auto& q : e.system().pipes) { std::printf("%s{\"len\":%.9g,\"dia\":%.9g,\"part\":%d}", c, q.len, q.dia, static_cast<int>(q.part)); c = ","; }
            std::printf("],\"at\":["); c = ""; std::map<std::string, std::pair<double, size_t>> named;                                       // named: by part, so that a difference can be found
            const auto sum = [&](bool names) {
                double pos = 0, nor = 0, look = 0, corners = 0;
                for (auto* list : {&m.items, &m.exhaustItems}) for (auto& it : *list) if (!it->hide) { const auto& M = it->m; const auto& v = it->mesh->v; const double before = pos; corners += v.size() / 7; for (size_t k = 0; k < v.size(); k += 7) for (int r = 0; r < 3; ++r) { pos += (r + 1) * std::fabs(M[r] * v[k] + M[4 + r] * v[k + 1] + M[8 + r] * v[k + 2] + M[12 + r]); nor += (r + 1) * std::fabs(M[r] * v[k + 3] + M[4 + r] * v[k + 4] + M[8 + r] * v[k + 5]); } look += it->hot0 + it->hot1 + it->color.x + it->color.y + it->color.z; if (it->wave) for (float f : *it->wave) look += f; if (names) { auto& w = named[it->name]; w.first += pos - before; w.second += v.size() / 7; } }
                std::printf("%s[%.8g,%.8g,%.8g,%.0f]", c, pos, nor, look, corners); c = ",";
            };
            struct Way { double deg, by, fresh, gain; std::vector<double> at; }; double spool = 1.1;
            for (const Way& q : std::vector<Way>{{0, -1, 1, 1, {1}}, {37.5, -1, 1, 1, {1}}, {251.25, 130, 1, 2, {0.2, 0.6, 1}}, {500.5, 249.25, 0.6, 3, {0.25, 0.5, 0.75, 1}}, {1433.25, 900, 0.5, 4, {0.4, 0.9}}}) {
                const auto s = madeUp(q.deg, m.s.cycle()); draw::Pose st; st.gas = s.data(); st.deg = q.deg; st.by = q.by; st.fresh = q.fresh; st.at = q.at; m.gain = q.gain; st.heat = 0.7; st.load = 0.8; st.fuel = 0.9; st.late = 0.2; st.spool = spool += 0.4; st.vent = st.blow = q.deg / 1500; st.explode = 0.3; st.open = q.deg / 3000; st.rock = 0.02; for (auto& t : m.tips) { t.life = 1; t.size = 0.5; } m.update(st, 0.016); sum(q.deg == 37.5);
            }
            m.pose(0); sum(false);
            std::printf("],\"named\":{"); c = ""; for (auto& w : named) { std::printf("%s\"%s\":[%.8g,%zu]", c, w.first.c_str(), w.second.first, w.second.second); c = ","; }
            // which group each part belongs to, where it goes when the booster is taken apart, where the middle of each group is, and the ways of the air
            std::printf("},\"groups\":["); c = ""; for (auto* list : {&m.items, &m.exhaustItems}) for (auto& it : *list) { std::printf("%s\"%s %s%s\",%.6g,%.6g,%.6g", c, it->name, draw::GROUPS[static_cast<int>(it->part)], it->opens ? " opens" : "", it->apart.x, it->apart.y, it->apart.z); c = ","; }
            std::printf("],\"ways\":["); c = ""; for (auto* way : {&m.ways.air, &m.ways.gas, &m.ways.pair}) for (draw::V3 p : *way) { std::printf("%s%.6g,%.6g,%.6g", c, p.x, p.y, p.z); c = ","; } for (int k = 0; k <= static_cast<int>(draw::Group::Bypass); ++k) if (const auto p = m.anchor(static_cast<draw::Group>(k))) { std::printf("%s%.6g,%.6g,%.6g", c, p->x, p->y, p->z); c = ","; }
            std::printf("],\"gas\":["); if (!--left) gasNow(m); std::puts("]}");
        }
    }
    return 0;
}

// A minute on a phone with this display, where a picture takes so many seconds to draw: how many are shown in the last ten seconds, how many
// of those a start late, and when it was first told to make them lighter. That helps by a tenth. An iPhone's clock waits for the drawing, and
// the drawing while three pictures are on their way.
struct Minute { int shown = 0, late = 0; double told = 60; };
static Minute minute(double hz, double needs, bool iphone, bool lively = true) {
    draw::Rhythm r; Minute m; std::vector<double> steps; std::array<double, 3> ends{}; double from = -1; int k = 0;
    const auto draws = [&](double at) { bool heavy; const double dt = r.since(heavy); if (heavy) { needs *= 0.9; m.told = std::min(m.told, at); } if (at > 50) steps.push_back(dt); };
    for (double at = 1 / hz; at < 60;) {
        if (iphone) {
            double now = at; if (r.beat(at, 1 / hz, lively)) { draws(at); now = std::max(at + 0.002, ends[k % 3]); ends[k % 3] = std::max(now, ends[(k + 2) % 3]) + needs; ++k; r.held(now - at); }
            at += std::ceil((now - at) * hz + 1e-6) / hz;
        } else { if (from >= 0 && ends[0] < at) { draws(at); ends[0] = std::max(ends[0], from) + needs; from = -1; } if (r.beat(at, 0, lively)) from = at; at += 1 / hz; }
    }
    m.shown = static_cast<int>(steps.size()); auto s = steps; std::sort(s.begin(), s.end()); for (double d : steps) m.late += d > s[s.size() / 2] * 1.4; return m;
}
static void rhythm() {
    for (const bool iphone : {false, true}) for (const auto& [hz, needs, least, most, told] : {std::tuple{120.0, 0.004, 1190, 1205, 60.0}, std::tuple{120.0, 0.010, 590, 605, 60.0}, std::tuple{60.0, 0.010, 590, 605, 60.0}, std::tuple{60.0, 0.024, 560, 605, 1.7}, std::tuple{90.0, 0.014, 850, 905, 1.7}, std::tuple{144.0, 0.009, 710, 725, 60.0}, std::tuple{60.0, 0.15, 590, 605, 0.6}, std::tuple{60.0, 0.3, 590, 605, 1.1}}) {
        const Minute m = minute(hz, needs, iphone); OK(m.shown >= least && m.shown <= most && m.late * 20 <= m.shown && m.told <= told, "%s, %g Hz, %g ms: %d in ten seconds, %d late, told after %g s", iphone ? "iPhone" : "Android", hz, needs * 1000, m.shown, m.late, m.told);
    }
    // While the engine only runs about 60 a second are enough, and every second one of 120 is no reason to make it lighter.
    for (const bool iphone : {false, true}) for (const auto& [hz, least, most] : {std::tuple{60.0, 590, 605}, std::tuple{90.0, 890, 905}, std::tuple{120.0, 590, 605}, std::tuple{144.0, 710, 725}}) { const Minute m = minute(hz, 0.005, iphone, false); OK(m.shown >= least && m.shown <= most && m.late < 5 && m.told > 59, "%g Hz at rest: %d in ten seconds, %d late, told after %g s", hz, m.shown, m.late, m.told); }
}

// A phone is turned. Whatever the size of the picture, and whether the screen has said its new size before or after it, circles stay round and the engine
// starts from the size and the place it had. Only on a picture that is smaller than the old screen is it nearer to the middle, or it would be cut off.
struct Seat { double x, y, w, h, round; };                                           // the engine on the screen, in points, from the middle of the screen to the middle of its box; and how much wider than high a circle is that faces you
static Seat seat(draw::Stage& t, double dt = 1e-4) {
    static draw::Still s; t.frame(dt, nullptr, 1, 0); s.take(t); const auto r = s.reach(); const auto& m = t.cam.vp; const auto along = [&](int k, draw::V3 a) { return m[k] * a.x + m[k + 4] * a.y + m[k + 8] * a.z; };
    return {(r[0] + r[2]) * t.W / 4, -(r[1] + r[3]) * t.H / 4, (r[2] - r[0]) * t.W / 2, (r[3] - r[1]) * t.H / 2, along(0, t.cam.right) * t.W / (along(1, t.cam.up) * t.H)};
}
// Once the engine has stopped and cooled, one picture is the same as the last, until something moves. While it runs, each part that can move is in every moment of a picture or once in what stands still.
static void resting() {
    mf* a = mf_new(); double b[MF_BUILD]; std::vector<float> out(1600); size_t cc = 0; while (garage()[cc].id != "vw-cc") ++cc; mf_layout(a, 390, 844, 3, 0, 90, 390, 420); mf_stock(a, static_cast<int>(cc), b); mf_choose(a, static_cast<int>(cc), b, 2); draw::Still now, last; int same = 0;
    const auto run = [&](double secs) { same = 0; for (int k = 0; k < secs * 60; ++k) { mf_audio(a, out.data(), 800); mf_tick(a, 1 / 60.0); now.take(a->stage); same += now.same(last); now.drawn(last); } }; const auto& m = *a->stage.model;
    run(3); OK(!same && a->stage.lively <= 0, "it runs: %d pictures alike, lively %g", same, a->stage.lively); size_t quick = 0, solid = 0; for (const auto* l : {&m.items, &m.exhaustItems}) for (const auto& it : *l) if (!it->hide && it->layer == draw::Layer::Solid) { ++solid; quick += it->quick; }
    const auto count = [](const std::vector<draw::Item>& l) { return static_cast<size_t>(std::count_if(l.begin(), l.end(), [](const draw::Item& it) { return it.layer == draw::Layer::Solid; })); };
    const size_t once = count(last.items), often = count(last.quick[0]); OK(last.moments > 1 && once + often == solid && once > solid - quick && often > 8, "%d moments: %zu parts once and %zu each time, of %zu, %zu can move", last.moments, once, often, solid, quick); for (int k = 0; k < last.moments; ++k) OK(count(last.quick[k]) == often, "moment %d", k);
    mf_ignition(a); run(90); run(1); OK(same == 60, "stopped: %d of 60 pictures alike", same); mf_drag(a, 30, 0); run(0.1); OK(same < 6 && a->stage.lively > 0, "turned: %d alike", same); mf_fling(a); run(20); run(1); OK(same == 60, "and still again: %d", same); mf_ignition(a); run(0.5); OK(same < 3, "cranked: %d alike", same); mf_free(a);
}
static void turning() {
    const EngineSpec& g = garage()[0]; Engine e(g, false); const draw::Rect up{0, 90, 400, 450}, flat{170, 60, 500, 210}; struct Way { bool flat; double w, h; draw::Rect r; };
    const Way one{false, 400, 900, up}, other{true, 900, 400, flat}; const auto fresh = [&](draw::Stage& t, const Way& w) { t.load3d(g, e.system().pipes, Parts(), e.system().crossAfter); t.size(w.w, w.h, 2.5, w.r); return seat(t); };
    const auto same = [](const Seat& a, const Seat& b, bool place) { return std::fabs(a.w - b.w) < 1 && std::fabs(a.h - b.h) < 1 && std::fabs(b.round - 1) < 1e-3 && (!place || (std::fabs(a.x - b.x) < 1 && std::fabs(a.y - b.y) < 1)); };
    for (const auto& [from, to] : {std::pair{one, other}, std::pair{other, one}}) for (int how = 0; how < 4; ++how) {                                       // 0: Android; 1: the screen speaks first; 2 and 3: the same on an iPhone
        draw::Stage t, end; const char* name = from.flat ? "upright again" : "on its side"; const Seat was = fresh(t, from), goal = fresh(end, to); t.canvas(from.w, from.h); OK(same(was, seat(t), true), "a picture that fits changes nothing");
        const bool iphone = how > 1; const auto picture = [&] { if (iphone) t.canvas(900, 900); else t.canvas(to.w, to.h); }; const auto screen = [&] { t.size(to.w, to.h, 2.5, to.r); };
        if (how % 2) screen(); else picture(); const Seat first = seat(t); if (how % 2) picture(); else screen(); const Seat second = seat(t);
        OK(same(was, first, how > 0) && same(first, second, true), "%s, %d: %g by %g at %g,%g, then %g by %g at %g,%g and %g by %g at %g,%g", name, how, was.w, was.h, was.x, was.y, first.w, first.h, first.x, first.y, second.w, second.h, second.x, second.y);
        double least = 1e9, most = 0, step = 0; Seat now = second; for (int k = 0; k < 180; ++k) { const Seat n = seat(t, 1 / 60.0); step = std::max(step, std::max(std::fabs(n.w - now.w) / now.w, std::hypot(n.x - now.x, n.y - now.y) / 400)); now = n; least = std::min(least, n.w); most = std::max(most, n.w); if (iphone && k == 40) { const Seat before = seat(t); t.canvas(to.w, to.h); OK(same(before, seat(t), true), "%s: the engine stays where it is when the picture is cut to the screen", name); } }
        OK(same(goal, now, true) && least > std::min(was.w, goal.w) * 0.95 && most < std::max(was.w, goal.w) * 1.05 && step < 0.09, "%s, %d: from %g to %g points wide, on the way %g to %g, at most %g at once; it ends at %g,%g and should at %g,%g", name, how, was.w, goal.w, least, most, step, now.x, now.y, goal.x, goal.y);
    }
    // Zoomed in, the engine fades out behind the instruments. They stand on the screen, so many points from its middle, whatever the size of the picture.
    const auto dark = [](const draw::Stage& t, double y) { const auto& v = t.over.v; const double at = -2 * y / t.H; for (size_t k = 0; k + 5 < v.size(); k += 6) if (at < v[k].y && at >= v[k + 2].y) return draw::mix(v[k].a, v[k + 2].a, (v[k].y - at) / (v[k].y - v[k + 2].y)); return 0.0; };
    for (const Way& w : {one, other}) { draw::Stage fits, wide; for (draw::Stage* t : {&fits, &wide}) { fresh(*t, w); t->pinch(30); if (t == &wide) t->canvas(900, 900); seat(*t); } for (double y = -w.h / 2 + 1; y < w.h / 2; y += 6) OK(std::fabs(dark(fits, y) - dark(wide, y)) < 2, "%g by %g, %g points from the middle: %g, and %g on a larger picture", w.w, w.h, y, dark(fits, y), dark(wide, y)); }
}

// The camera while a phone is turned and turned back, for tests/phone.test.mjs: the web's has to go the same way.
static int turn() {
    for (const char* id : {"vw-cc", "mazda-787b", "ferrari-812"}) for (const EngineSpec& g : garage()) if (g.id == id) {
        draw::Stage t; Engine e(g, false); t.load3d(g, e.system().pipes, Parts(), e.system().crossAfter); t.redline = Tune::of(g).redline; std::printf("{\"id\":\"%s\",\"redline\":%g,\"cross\":%d,\"pipes\":[", id, t.redline, e.system().crossAfter); const char* c = "";
        for (auto& p : e.system().pipes) { std::printf("%s{\"len\":%.9g,\"dia\":%.9g,\"part\":%d}", c, p.len, p.dia, static_cast<int>(p.part)); c = ","; }
        std::printf("],\"vp\":["); c = ""; for (int k = 0; k < 3; ++k) { if (k % 2) t.size(844, 390, 2, {168, 60, 508, 210}); else t.size(390, 844, 2, {0, 72, 390, 430}); for (double dt : {0.016, 0.1, 0.1, 0.3}) { t.frame(dt, nullptr, 1, 0); std::printf("%s[", c); for (int i = 0; i < 16; ++i) std::printf("%s%.9g", i ? "," : "", t.cam.vp[i]); std::printf("]"); c = ","; } } std::puts("]}");
    }
    return 0;
}

// Flights through the walk, for tests/phone.test.mjs: the web's film.js gets the same shots at the same times, and has to end up in the same places. The last time on a page is short, so that one is left in the middle of its flight,
// and once the phone is turned on the way. Every picture: the camera, how many parts are out of sight, how far they have gone, and where names and ways are.
static int film() {
    struct Leg { int page; double secs, slid; bool bare, flat; }; struct Trip { const char* id; std::vector<Leg> legs; };
    for (const Trip& trip : std::vector<Trip>{{"vw-cc", {{0, 1.5, 0, false, false}, {2, 3, 0, false, false}, {4, 0.4, 0, false, false}, {6, 3, 0, false, false}, {8, 1.2, 0, true, false}, {10, 3, 0.7, false, false}, {11, 0.7, 0, false, true}, {12, 3.4, 0, false, true}}}, {"mini-r53", {{13, 3, 1, false, true}, {14, 0.6, 0, false, true}, {15, 3, 0, false, false}, {3, 3.2, 0, false, false}}}, {"nissan-gtr", {{5, 2.4, 0, false, true}, {9, 1, 0, false, true}, {10, 3, 1, false, false}}}})
        for (const EngineSpec& g : garage()) if (g.id == trip.id) {
            draw::Stage t; draw::Film f; Engine e(g, false); t.load3d(g, e.system().pipes, Parts(), e.system().crossAfter); t.redline = Tune::of(g).redline; f.open(t); std::printf("{\"id\":\"%s\",\"redline\":%g,\"cross\":%d,\"pipes\":[", trip.id, t.redline, e.system().crossAfter); const char* c = "";
            for (auto& p : e.system().pipes) { std::printf("%s{\"len\":%.9g,\"dia\":%.9g,\"part\":%d}", c, p.len, p.dia, static_cast<int>(p.part)); c = ","; } std::printf("],\"at\":["); c = "";
            for (const Leg& leg : trip.legs) {
                const draw::Rect area = leg.flat ? draw::Rect{330, 60, 500, 270} : draw::Rect{12, 90, 366, 380}; if (leg.flat) t.size(844, 390, 2, area); else t.size(390, 844, 2, area);
                for (double shown = 0; shown < leg.secs; shown += 0.05) {
                    const double dt = shown < 0.3 ? 0.016 : 0.05; f.shot = shots::shot(leg.page, shown, leg.slid, false, g); f.shot.v[draw::Shot::FLAP] = 0.4; f.bare = leg.bare; f.turn(leg.page, dt); if (leg.page == 6 && shown < 0.2) f.drag(-30, 10); f.settle(true, dt); f.aim(t, area, dt);
                    draw::Pose st; st.explode = t.film.explode; st.open = t.film.open; st.close = t.film.glass; st.flap = t.film.flap; t.model->update(st, dt); t.model->pose(0); std::array<float, Show::PLACES> to{}; f.note(t, 12, 8, to.data());
                    int off = 0; double gone = 0; for (const auto* l : {&t.model->items, &t.model->exhaustItems}) for (const auto& it : *l) { off += it->off; gone += std::fabs(it->go.x) + 2 * std::fabs(it->go.y) + 3 * std::fabs(it->go.z); }
                    std::printf("%s{\"page\":%d,\"dt\":%g,\"flat\":%d,\"bare\":%d,\"drag\":%d,\"shot\":[", c, leg.page, dt, leg.flat, leg.bare, leg.page == 6 && shown < 0.2); c = ","; for (int k = 0; k < draw::Shot::N; ++k) std::printf("%s%.17g", k ? "," : "", f.shot.v[k]); std::printf("],\"vp\":["); for (int k = 0; k < 16; ++k) std::printf("%s%.9g", k ? "," : "", t.film.cam.vp[k]);
                    std::printf("],\"off\":%d,\"gone\":%.9g,\"to\":[", off, gone); for (size_t k = 0; k < to.size(); ++k) std::printf("%s%.7g", k ? "," : "", to[k]); std::printf("]}");
                }
            }
            std::puts("]}"); f.close(t, {});
        }
    return 0;
}

static int stand() {
    draw::Stage t; for (const EngineSpec& g : garage()) {
        Engine e(g, false); t.load3d(g, e.system().pipes, Parts(), e.system().crossAfter); t.redline = Tune::of(g).redline;
        for (const auto& q : std::vector<std::array<double, 6>>{{390, 844, 0, 72, 390, 430}, {360, 640, 0, 72, 360, 262}, {844, 390, 168, 60, 508, 210}, {1280, 800, 0, 64, 1280, 440}}) for (int v = 0; v < 3; ++v) {
            t.size(q[0], q[1], 1, {q[2], q[3], q[4], q[5]}); t.look(static_cast<draw::View>(v)); t.frame(9, nullptr, 1, 0);
            std::printf("{\"id\":\"%s\",\"view\":%d,\"screen\":[%g,%g,%g,%g,%g,%g],\"redline\":%g,\"cross\":%d,\"pipes\":[", g.id.c_str(), v, q[0], q[1], q[2], q[3], q[4], q[5], t.redline, e.system().crossAfter); const char* c = "";
            for (auto& p : e.system().pipes) { std::printf("%s{\"len\":%.9g,\"dia\":%.9g,\"part\":%d}", c, p.len, p.dia, static_cast<int>(p.part)); c = ","; }
            std::printf("],\"stand\":["); c = ""; for (double x : t.stand()) { std::printf("%s%.9g", c, x); c = ","; }
            t.drag(-300, 40); t.pinch(30); t.frame(0.016, nullptr, 1, 0); std::printf("],\"near\":[%.9g,%.9g,%.9g,%.9g,%.9g,%.9g],\"over\":[", t.cam.eye.x, t.cam.eye.y, t.cam.eye.z, t.cam.back.x, t.cam.back.y, t.cam.back.z);      // turned, and as close as it goes; then what lies over the engine
            c = ""; for (const auto& k : t.over.v) { std::printf("%s[%.7g,%.7g,%d,%d,%d,%d]", c, k.x, k.y, k.r, k.g, k.b, k.a); c = ","; } std::puts("]}");
        }
    }
    return 0;
}

// News that tests/phone.test.mjs makes up in the same way, and what the firing order looks like then: at idle, driving, and at speed.
static int order() {
    for (const char* id : {"ferrari-458", "vw-cc", "wright-cyclone", "mazda-787b", "ktm-200", "cummins", "chainsaw", "subaru-sti"}) for (const EngineSpec& e : garage()) if (e.id == id) for (double rpm : {700.0, 4200.0, 9000.0}) {
        draw::Order t; std::array<float, Host::SNAP> s{}; const int n = static_cast<int>(e.cyl.size()); s[draw::snap::rpm] = static_cast<float>(rpm); s[draw::snap::cycle] = static_cast<float>(draw::cycleOf(e)); s[draw::snap::seconds] = 5; for (int c = 0; c < n; ++c) if (c != 5) t.fired(c, c % 7 == 3 ? 2 : c % 4 == 2 ? 1 : 0, 5 - 0.004f * (c % 4));
        for (double turned : {123.0, 3456.75, 100200.25}) for (const auto& [w, h] : std::vector<std::pair<double, double>>{{366, 84}, {310, 36}, {520, 160}, {300, 56}}) { draw::Sheet x; x.begin(w, h); t.draw(x, e, s.data(), turned, rpm * 6, 0.5); std::printf("{\"id\":\"%s\",\"rpm\":%g,\"turned\":%.9g,\"w\":%g,\"h\":%g,\"v\":[", id, rpm, turned, w, h); for (size_t i = 0; i < x.v.size(); ++i) std::printf("%s%.7g", i ? "," : "", x.v[i]); std::puts("]}"); }
    }
    return 0;
}

static int app() {
    mf* a = mf_new(); double b[MF_BUILD]; float s[MF_STATE]; std::vector<float> out(1024 * 2); const auto id = [](const char* n) { for (size_t i = 0; i < garage().size(); ++i) if (garage()[i].id == n) return static_cast<int>(i); return -1; };
    float peak = 0; double now = 0; const auto run = [&](double secs) { for (int k = 0; k < secs * 60; ++k) { mf_audio(a, out.data(), 800); for (int i = 0; i < 1600; ++i) { OK(std::isfinite(out[i]), "sample"); peak = std::max(peak, std::fabs(out[i])); } mf_tick(a, 1 / 60.0); mf_state(a, now += 1 / 60.0, s, MF_STATE); } };
    mf_layout(a, 390, 844, 3, 0, 90, 390, 420); const int cc = id("vw-cc"); mf_stock(a, cc, b); mf_choose(a, cc, b, 0); run(1); OK(peak < 1e-3 && s[MF_RPM] == 0, "a stopped engine is silent, peak %g", peak);
    const auto says = [&](const char* what) { OK(!std::strcmp(mf_text(a, MF_HINT, 0), what), "'%s' instead of '%s'", mf_text(a, MF_HINT, 0), what); };
    mf_ignition(a); run(0.2); says("Turning it over"); run(4); mf_ignition(a); run(0.1); OK(s[MF_ON] == 0 && s[MF_RPM] > 20, "runs down: %g", s[MF_RPM]); says("Running down"); run(6); says("");
    mf_ignition(a); run(5); OK(s[MF_ON] == 1 && std::fabs(s[MF_RPM] - 800) < 160, "idles at %g", s[MF_RPM]); OK(std::string(mf_text(a, MF_HINT, 0)).find("Hold the gas") == 0, "%s", mf_text(a, MF_HINT, 0));
    OK(mf_record(a, "/tmp/manifold-check.wav"), "record"); mf_pedals(a, 1, 0); run(2); OK(s[MF_RPM] > 5500, "revs to %g", s[MF_RPM]); OK(s[MF_BOOST] > 0.05, "boost %g", s[MF_BOOST]); std::this_thread::sleep_for(std::chrono::milliseconds(150)); const double secs = mf_record_stop(a); OK(std::fabs(secs - 2) < 0.05, "%g s", secs);
    { FILE* f = std::fopen("/tmp/manifold-check.wav", "rb"); char h[44]; OK(f && std::fread(h, 1, 44, f) == 44 && !std::memcmp(h, "RIFF", 4) && !std::memcmp(h + 8, "WAVEfmt ", 8) && !std::memcmp(h + 36, "data", 4), "header"); if (f) { std::fseek(f, 0, SEEK_END); OK(std::ftell(f) == 44 + std::lround(secs * 48000) * 4, "size"); std::fclose(f); std::remove("/tmp/manifold-check.wav"); } }
#ifndef _WIN32
    // A phone with room for a second and a half: that much is kept, and the file says so.
    { rlimit was; getrlimit(RLIMIT_FSIZE, &was); rlimit little = was; little.rlim_cur = 300000; const auto old = std::signal(SIGXFSZ, SIG_IGN); setrlimit(RLIMIT_FSIZE, &little); OK(mf_record(a, "/tmp/manifold-check.wav"), "record"); for (int k = 0; k < 6; ++k) { run(0.5); std::this_thread::sleep_for(std::chrono::milliseconds(100)); }
      const double kept = mf_record_stop(a); setrlimit(RLIMIT_FSIZE, &was); std::signal(SIGXFSZ, old); OK(std::fabs(kept - (300000 - 44) / 192000.0) < 0.001, "%g s kept", kept); uint32_t h[11]{}; FILE* f = std::fopen("/tmp/manifold-check.wav", "rb"); OK(f && std::fread(h, 4, 11, f) == 11 && h[10] + 44 == 300000, "the header claims %u", h[10]); if (f) std::fclose(f); std::remove("/tmp/manifold-check.wav"); }
#endif
    for (int k = MF_ORDER; k <= MF_DYNO_SHEET; ++k) { const float* v; const int n = mf_ink(a, k, 300, 90, &v); OK(n > 0, "drawing %d", k); for (int i = 0; i < n;) { OK(std::isfinite(v[i]), "number"); const int op = static_cast<int>(v[i]); OK(op >= 1 && op <= 7, "order %d in %d", op, k); if (op < 1 || op > 7) break; i += op < 3 ? 7 + 2 * static_cast<int>(v[i + 6]) : op == 3 ? 9 : op == 4 ? 10 + static_cast<int>(v[i + 9]) : op < 7 ? 8 : 5 + 5 * static_cast<int>(v[i + 4]); OK(i <= n, "length of %d", k); } }
    mf_pedals(a, 0, 0); run(2); mf_set(a, MF_LEVER, 1); mf_pedals(a, 1, 0); run(6); OK(s[MF_GEAR] >= 2 && s[MF_SPEED] > 60, "automatic: gear %g at %g", s[MF_GEAR], s[MF_SPEED]); mf_set(a, MF_LEVER, 0); mf_pedals(a, 0, 1); run(8); OK(s[MF_GEAR] == 0 && s[MF_SPEED] < 3, "neutral: gear %g at %g", s[MF_GEAR], s[MF_SPEED]);
    mf_pedals(a, 0, 0); mf_set(a, MF_LEVER, 2); run(1); OK(s[MF_GEAR] == 1, "manual starts in first: %g", s[MF_GEAR]); mf_set(a, MF_LEVER, 0); run(1);
    // ESC is on from the start, and its light flickers while it holds the throttle back. Without it the tires spin.
    const auto pull = [&](bool esc) {
        const int car = id("hellcat"); mf_set(a, MF_TRACTION, esc); mf_stock(a, car, b); mf_choose(a, car, b, 2); run(1); mf_set(a, MF_LEVER, 1); mf_pedals(a, 1, 0); float slip = 0; int blinks = 0; bool was = false, told = false;
        for (int k = 0; k < 200; ++k) { run(1 / 60.0); const bool lit = s[MF_ESC_LIT] > 0.5f; blinks += lit && !was; was = lit; slip = std::max(slip, s[MF_SLIP]); told |= !std::strcmp(mf_text(a, MF_HINT, 0), esc ? "ESC is easing the throttle" : "Wheelspin"); }
        OK(told, "the hint never spoke of it, ESC %d", esc); OK(esc ? slip < 0.2f && blinks >= 3 : slip > 0.4f && !blinks, "ESC %d: slip %g, %d blinks", esc, slip, blinks); mf_pedals(a, 0, 0); mf_set(a, MF_LEVER, 0);
    };
    pull(true); pull(false); mf_set(a, MF_TRACTION, 1); mf_stock(a, cc, b); mf_choose(a, cc, b, 2); run(1);
    mf_set(a, MF_PACE, 0.02); run(1); OK(std::string(mf_text(a, MF_HINT, 0)).find("Pinch to zoom in") == 0, "%s", mf_text(a, MF_HINT, 0)); mf_pinch(a, 3); run(0.1); OK(std::string(mf_text(a, MF_HINT, 0)).find("The glow in the pipes") == 0, "%s", mf_text(a, MF_HINT, 0)); mf_view(a, 0); mf_set(a, MF_PACE, 1);
    mf_set(a, MF_DEMO, 1); run(9); OK(s[MF_DEMO_NOW] == 1, "demo"); mf_pedals(a, 0.5, 0); run(0.2); OK(s[MF_DEMO_NOW] == 0, "a pedal ends the demo"); mf_pedals(a, 0, 0);
    mf_set(a, MF_DEMO, 1); run(1); mf_set(a, MF_LEVER, s[MF_LEVER_NOW]); run(0.2); OK(s[MF_DEMO_NOW] == 0, "the lever ends the demo, also where it already stands"); mf_set(a, MF_MIC, 3); run(1); mf_set(a, MF_LEVER, 1); run(0.2); OK(s[MF_MIC_NOW] == 0 && s[MF_LEVER_NOW] == 1, "the lever takes over at the roadside"); mf_set(a, MF_LEVER, 0); run(0.2);
    mf_set(a, MF_LEVER, 2); mf_set(a, MF_MIC, 3); run(4); mf_pedals(a, 0.5, 0); run(0.5); OK(s[MF_MIC_NOW] == 0 && s[MF_GEAR] > 0 && s[MF_SPEED] > 10, "whoever takes over at speed stays in gear: gear %g at %g", s[MF_GEAR], s[MF_SPEED]); mf_pedals(a, 0, 1); mf_set(a, MF_LEVER, 0); run(6); mf_pedals(a, 0, 0);
    mf_set(a, MF_MIC, 3); run(3); OK(std::string(mf_text(a, MF_HINT, 0)).find("away, pitch") != std::string::npos, "%s", mf_text(a, MF_HINT, 0)); mf_pedals(a, 0.5, 0); run(0.2); OK(s[MF_MIC_NOW] == 0, "a pedal brings the microphone back"); mf_pedals(a, 0, 0);
    const auto dyno = [&](int runs) { mf_build(a, b); mf_dyno(a); for (int k = 0; k < 400 && s[MF_DYNO] < runs; ++k) { std::this_thread::sleep_for(std::chrono::milliseconds(50)); mf_state(a, now, s, MF_STATE); } const std::string power = mf_text(a, MF_DYNO_POWER, 0); return power + ". " + mf_text(a, MF_DYNO_LOUD, 0); };
    const std::string plain = dyno(1); OK(plain.find("than stock") == std::string::npos && plain.find("As it left the factory") != std::string::npos, "%s", plain.c_str()); b[P_CAT] = 2; b[P_MUFFLER] = 3; b[P_BOOST] = 1.0; const std::string tuned = dyno(2); const size_t comma = tuned.find("rpm, ");
    OK(comma != std::string::npos && tuned.find("more than stock") != std::string::npos && tuned.find("louder") != std::string::npos, "%s", tuned.c_str()); if (comma != std::string::npos) OK(std::atoi(tuned.c_str()) - std::atoi(tuned.c_str() + comma + 5) == std::atoi(plain.c_str()), "%s against %s", tuned.c_str(), plain.c_str()); std::printf("dyno: %s\n", tuned.c_str());
    OK(!std::strcmp(mf_text(a, MF_VALUE + P_BOOST, 2.2), "2.20 bar, 32 psi"), "%s", mf_text(a, MF_VALUE + P_BOOST, 2.2)); OK(!std::strcmp(mf_text(a, MF_VALUE + P_PIPE, 1.2), "+20%"), "%s", mf_text(a, MF_VALUE + P_PIPE, 1.2));
    int q[MQ_STATE]; mf_quiz_begin(a, 1, "2026-01-31"); run(2); mf_quiz(a, q); OK(q[MQ_PHASE] == quiz::Ask && q[MQ_SIZE] == 10, "asks"); OK(a->stage.reveal < 0.01, "keeps the engine hidden"); mf_quiz_answer(a, q[MQ_ANSWER]); run(1); mf_quiz(a, q); OK(q[MQ_PHASE] == quiz::Told && q[MQ_POINTS] > 100 && a->stage.reveal > 0.9, "tells: %d points", q[MQ_POINTS]);
    for (int k = 0; k < 9; ++k) { mf_quiz_next(a); mf_quiz_hint(a); OK(std::strlen(mf_text(a, MF_QUIZ_HINT, 0)) > 10, "hint"); mf_quiz(a, q); mf_quiz_answer(a, k % 2 ? q[MQ_ANSWER] : (q[MQ_OPTION] == q[MQ_ANSWER] ? q[MQ_OPTION + 1] : q[MQ_OPTION])); } mf_quiz_next(a); mf_quiz(a, q); OK(q[MQ_PHASE] == quiz::Over && q[MQ_RIGHT] == 5, "ends with %d right", q[MQ_RIGHT]);
    run(1); peak = 0; mf_set(a, MF_VOLUME, 0.8); run(1); OK(peak < 1e-3, "the result is quiet, also after the settings were read again: %g", peak); mf_quiz_end(a, cc, b); run(1); OK(s[MF_ON] == 1, "and gives the car back");
    for (int e = 0; e < mf_count(); ++e) { mf_stock(a, e, b); mf_choose(a, e, b, 2); mf_pedals(a, 1, 0); run(0.5); OK(s[MF_RPM] > 0, "%s", garage()[e].id.c_str()); } OK(peak > 0.2 && peak <= 1, "peak %g", peak);
    // A damaged build: what the simulation can't run with is stock again, and the rest is left alone.
    mf_stock(a, cc, b); for (int k = P_MANIFOLD; k <= P_WATER; ++k) for (double v : {-1.0, 99.0, 0.0, double(NAN), double(INFINITY)}) { double x[MF_BUILD]; std::copy(b, b + MF_BUILD, x); x[k] = v; mf_choose(a, cc, x, 2); mf_pedals(a, 1, 0); run(0.1); OK(std::isfinite(s[MF_RPM]) && std::isfinite(s[MF_HP]) && std::isfinite(peak), "number %d as %g", k, v); OK(a->build[k] == b[k] || a->build[k] == v, "number %d as %g became %g", k, v, a->build[k]); }
    { double x[MF_BUILD]; std::copy(b, b + MF_BUILD, x); x[P_METAL] = 3; x[P_FLYWHEEL] = 0; x[P_REDLINE] = 0; x[P_POPLOUD] = 2.6; mf_choose(a, cc, x, 2); OK(a->build[P_METAL] == b[P_METAL] && a->build[P_FLYWHEEL] == b[P_FLYWHEEL] && a->build[P_REDLINE] == b[P_REDLINE] && a->build[P_POPLOUD] == 2.6, "metal %g, flywheel %g, redline %g, pops %g", a->build[P_METAL], a->build[P_FLYWHEEL], a->build[P_REDLINE], a->build[P_POPLOUD]); } mf_pedals(a, 0, 0);
    // The walk through the simulation: every page draws, the engine that is heard turns slowly for it, and driving goes on afterward as before.
    const int inline6 = id("bmw-435i"), rotary = id("mazda-787b"); for (int e : {rotary, inline6}) { mf_stock(a, e, b); mf_choose(a, e, b, 2); mf_pedals(a, 0, 0); run(1); }
    for (int page = 0; page < MF_PAGES; ++page) {
        mf_show(a, page); for (int what = MF_SHOW_HEAD; what <= MF_SHOW_BUTTON; ++what) OK(std::strlen(mf_text(a, what, page)) > 3, "words %d of page %d", what - MF_SHOW_HEAD, page);
        for (int k = 0; k < 90; ++k) {                                                              // in real time, because the pages run by the clock
            run(1 / 60.0); const float* v; const int n = mf_ink(a, MF_SHOW, 360, 420, &v); std::this_thread::sleep_for(std::chrono::milliseconds(16)); OK(n > 20, "page %d draws %d numbers", page, n);
            for (int i = 0; i < n;) { const int op = static_cast<int>(v[i]); OK(op >= 1 && op <= 6, "order %d on page %d", op, page); if (op < 1 || op > 6) break; const int len = op < 3 ? 7 + 2 * static_cast<int>(v[i + 6]) : op == 3 ? 9 : op == 4 ? 10 + static_cast<int>(v[i + 9]) : 8; OK(i + len <= n, "length on page %d", page); for (int q = i; q < std::min(n, i + len); ++q) OK(std::isfinite(v[q]), "number on page %d", page); i += len; }
        }
        if (page > 1 && page < 7) { OK(std::fabs(s[MF_RPM] - 1500) < 5, "held at %g on page %d", s[MF_RPM], page); OK(s[MF_THROTTLE] > 0.9 && s[MF_MAP] > 0.8, "breathes freely on page %d: %g, %g bar", page, s[MF_THROTTLE], s[MF_MAP]); }
        if (page == 1) OK(s[MF_ON] == 1 && s[MF_RPM] > 400 && s[MF_RPM] < 1300 && s[MF_THROTTLE] < 0.2, "started, it idles: %g", s[MF_RPM]);
        if (page == 7) OK(std::fabs(s[MF_RPM] - 1500) < 5, "only the clock changes: %g", s[MF_RPM]);
        // Boost: the foot on the gas is the page's own, and the supercharger is the Mini's.
        if (page == MF_FORCED || page == 10 || page == 12) OK(s[MF_RPM] > 1800 && s[MF_RPM] < 4500 && s[MF_THROTTLE] > 0.7 && s[MF_BOOST] > 0.2, "boost on page %d: %g bar at %g", page, s[MF_BOOST], s[MF_RPM]);
        OK(garage()[mf_show_engine(page)].id == (page < 13 ? "golf-gti" : "mini-r53"), "page %d is about %s", page, mf_text(a, MF_SHOW_ENGINE, page));
        if (page == 13) OK(s[MF_RPM] > 1500 && s[MF_RPM] < 4300 && s[MF_BOOST] > 0.2, "the supercharger needs no time: %g bar", s[MF_BOOST]);
    }
    const auto wait = [&](int frames) { for (int k = 0; k < frames; ++k) { const float* v; run(1 / 60.0); mf_ink(a, MF_SHOW, 360, 420, &v); std::this_thread::sleep_for(std::chrono::milliseconds(12)); } };
    // Your foot takes over, the revs go with it, and the bypass opens. Every switch has something to change and goes back by itself with the page.
    mf_pedals(a, 1, 0); wait(60); const float pushed = s[MF_BOOST], high = s[MF_RPM]; mf_pedals(a, 0, 0); wait(60); OK(pushed > 0.3 && s[MF_BOOST] < 0.05 && s[MF_THROTTLE] < 0.1 && s[MF_RPM] < high - 300 && s[MF_RPM] > 2300, "lifted: %g then %g bar at %g", pushed, s[MF_BOOST], s[MF_RPM]);
    for (int page : {11, 12, 14, 15}) { mf_show(a, page); wait(20); OK(mf_show_switch(a, -1) == 1 && mf_show_switch(a, 1) == 1 && a->flipped, "page %d has a switch", page); wait(10); mf_show(a, page - 1); OK(!a->flipped, "and it goes back"); }
    mf_show(a, MF_FORCED); OK(mf_show_switch(a, -1) == 0, "nothing to change there"); mf_show(a, MF_LIVE); wait(40); mf_pedals(a, 1, 0); for (int k = 0; k < 90; ++k) { const float* v; run(1 / 60.0); mf_ink(a, MF_SHOW, 360, 420, &v); } OK(s[MF_RPM] > 3500, "the gas is yours: %g", s[MF_RPM]);
    // The muffler comes off while it runs, and goes back on.
    OK(mf_show_switch(a, -1) == 1 && !a->flipped, "this car has a muffler to take off"); OK(mf_show_switch(a, 1) == 1 && a->flipped, "off"); wait(20); OK(s[MF_RPM] > 3500, "and it runs on: %g", s[MF_RPM]); OK(mf_show_switch(a, 0) == 1 && !a->flipped, "and on again"); mf_pedals(a, 0, 0);
    // Another engine from the list: the page is about it, it is heard, and what it can't be about is refused.
    for (const auto& [page, car, other] : {std::tuple{2, "ktm-200", "rx7-fd"}, {4, "golf-tdi", "fart"}, {10, "evo-ix", "hellcat"}, {14, "ninja-h2", "evo-ix"}}) {
        mf_show(a, page); wait(30); mf_show_pick(a, id(car)); OK(mf_show_offers(id(car), page) && !mf_show_offers(id(other), page), "page %d offers %s", page, car); OK(mf_show_engine(page) == id(car), "page %d is now about %s", page, car);
        wait(150); OK(s[MF_RPM] > 900 && a->stage.model->s.cyl.size() == garage()[id(car)].cyl.size(), "%s is heard at %g and drawn", car, s[MF_RPM]); mf_show_pick(a, id(other)); OK(mf_show_engine(page) == id(car), "%s is refused", other);
    }
    std::fill(Show::picks, Show::picks + 3, -1);
    // The slider is yours once you touch it, and time stands still while it is held.
    mf_show(a, 7); mf_show_slide(a, 1); wait(150); OK(s[MF_SHOW_SLID] == 1, "real time: %g", s[MF_SHOW_SLID]); mf_show(a, 3); wait(100); mf_show_pause(a, 1); wait(30); const float over = s[MF_SHOW_OVER]; wait(30); OK(over > 0 && over < 1 && s[MF_SHOW_OVER] == over, "held at %g, %g", over, s[MF_SHOW_OVER]); mf_show_pause(a, 0);
    mf_show(a, 2); for (int k = 0; k < 120; ++k) { const float* v; run(1 / 60.0); mf_ink(a, MF_SHOW, 360, 420, &v); std::this_thread::sleep_for(std::chrono::milliseconds(12)); } OK(s[MF_THROTTLE] > 0.9 && s[MF_MAP] > 0.8, "going back opens the throttle first: %g, %g bar", s[MF_THROTTLE], s[MF_MAP]);
    mf_show(a, -2); run(1.5); OK(s[MF_ON] == 1 && s[MF_RPM] > 400 && s[MF_RPM] < 1500, "and idles again: %g", s[MF_RPM]); mf_pedals(a, 1, 0); run(1.5); OK(s[MF_RPM] > 4500, "and revs: %g", s[MF_RPM]); mf_pedals(a, 0, 0); mf_show(a, 2); for (int k = 0; k < 90; ++k) { const float* v; run(1 / 60.0); mf_ink(a, MF_SHOW, 360, 420, &v); std::this_thread::sleep_for(std::chrono::milliseconds(16)); } OK(s[MF_THROTTLE] > 0.9 && s[MF_MAP] > 0.8, "opened again, it breathes as the first time: %g, %g bar", s[MF_THROTTLE], s[MF_MAP]); mf_show(a, -2); run(0.5);
    mf_show(a, 0); run(0.5); mf_show(a, -1); run(0.5); OK(s[MF_ON] == 0 && s[MF_RPM] < 1, "skipped, it stays off");
    // Left in the middle of a flight, with another engine in the picture, or with the muffler off, the stage has everything back.
    for (const auto& [page, flip] : {std::pair{0, 0}, {2, 0}, {8, 1}, {9, 0}, {13, 0}}) {
        mf_view(a, 1); mf_show(a, page); for (int k = 0; k < 40; ++k) { const float* v; run(1 / 60.0); mf_ink(a, MF_SHOW, 360, 420, &v); std::this_thread::sleep_for(std::chrono::milliseconds(16)); if (k == 20 && flip) mf_show_switch(a, 1); } OK(a->film.on && a->stage.film.on, "page %d flies", page);
        mf_show(a, -2); run(0.1); int off = 0; double gone = 0; for (const auto* l : {&a->stage.model->items, &a->stage.model->exhaustItems}) for (const auto& it : *l) { off += it->off; gone += draw::len(it->go); } bool muffler = false; for (const auto& it : a->stage.model->exhaustItems) muffler |= it->part == draw::Group::Muffler && !it->hide;
        OK(!a->film.on && !a->stage.film.on && !off && gone == 0 && muffler && a->stage.view == draw::View::Exhaust && a->stage.reveal > 0.99 && a->stage.redline == b[P_REDLINE] && a->stage.model->s.cyl.size() == garage()[a->chosen()].cyl.size(), "left on page %d: %d parts away, muffler %d", page, off, muffler); mf_view(a, 0);
    }
    // Whoever had zoomed in finds the engine as near as it was, also when the walk had another engine meanwhile.
    for (int page : {2, 13}) { mf_view(a, 0); run(1); mf_pinch(a, 1.8); mf_show(a, page); for (int k = 0; k < 30; ++k) { const float* v; run(1 / 60.0); mf_ink(a, MF_SHOW, 360, 420, &v); std::this_thread::sleep_for(std::chrono::milliseconds(8)); } mf_show(a, -2); run(0.3); OK(!a->stage.far(), "still near after page %d", page); mf_view(a, 0); run(1); OK(a->stage.far(), "and back again"); }
    mf_show(a, 0); run(0.5); mf_show(a, -1); run(0.5);
    // The page's foot on the gas is not yours: whoever listened from the roadside does so again afterward. And whatever you tuned, the pages about boost have the factory's, and you get your own back.
    mf_stock(a, cc, b); b[P_BOOST] = 0; b[P_BOV] = 0; mf_choose(a, cc, b, 2); mf_set(a, MF_MIC, 3); wait(30); mf_show(a, MF_FORCED); mf_show_pick(a, cc); float boosts = 0; for (int k = 0; k < 50; ++k) { wait(10); boosts = std::max(boosts, s[MF_BOOST]); } OK(s[MF_MIC_NOW] == 3 && boosts > 0.4, "listens from %g, %g bar at most", s[MF_MIC_NOW], boosts);
    mf_show(a, MF_LIVE); mf_show_pick(a, cc); wait(20); mf_show(a, MF_FORCED); wait(150); OK(s[MF_BOOST] > 0.4, "from the page before: %g bar", s[MF_BOOST]); mf_show(a, MF_LIVE); wait(60); mf_pedals(a, 1, 0); wait(90); OK(s[MF_RPM] > 3000 && s[MF_BOOST] < 0.05, "and yours again: %g bar at %g", s[MF_BOOST], s[MF_RPM]); mf_pedals(a, 0, 0);
    mf_show(a, -2); run(0.5); OK(s[MF_MIC_NOW] == 3, "the roadside is still yours: %g", s[MF_MIC_NOW]); mf_set(a, MF_MIC, 0); mf_stock(a, cc, b); mf_choose(a, cc, b, 2); run(0.2);
    // The audio thread and the screen at the same time, while everything is being changed.
    std::atomic<bool> go{true}; std::thread play([&] { std::vector<float> o(512); while (go) mf_audio(a, o.data(), 256); }); std::thread see([&] { while (go) { const float* v; mf_ink(a, MF_SPECTRUM, 300, 90, &v); mf_ink(a, MF_ORDER, 300, 90, &v); mf_state(a, now += 0.001, s, MF_STATE); std::this_thread::sleep_for(std::chrono::milliseconds(1)); } });
    for (int k = 0; k < 200; ++k) { const int e = k * 7 % mf_count(); mf_stock(a, e, b); mf_choose(a, e, b, k % 3); mf_tick(a, 0.016); b[P_MUFFLER] = k % 4; mf_build(a, b); mf_pedals(a, k % 2, 0); mf_view(a, k % 3); mf_tick(a, 0.016); std::this_thread::sleep_for(std::chrono::milliseconds(2)); } go = false; play.join(); see.join();
    mf_free(a); rhythm(); resting(); turning(); std::puts(failed ? "failed" : "ok"); return failed ? 1 : 0;
}

#ifdef MANIFOLD_GL
static int shot(int n, char** v) {
    std::map<std::string, std::string> o; for (int i = 0; i + 1 < n; i += 2) o[v[i] + 2] = v[i + 1]; const auto num = [&](const char* k, double d) { return o.count(k) ? std::atof(o[k].c_str()) : d; }; const double W = num("w", 390), H = num("h", 844), D = num("d", 2), secs = num("secs", 4), gas = num("gas", 1);
    const auto platform = reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(eglGetProcAddress("eglGetPlatformDisplayEXT")); const EGLDisplay d = platform(EGL_PLATFORM_SURFACELESS_MESA, nullptr, nullptr); if (!eglInitialize(d, nullptr, nullptr)) return 1; eglBindAPI(EGL_OPENGL_ES_API);
    const EGLint want[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_NONE}, three[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_NONE}; EGLConfig c; EGLint k; eglChooseConfig(d, want, &c, 1, &k); if (!eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, eglCreateContext(d, c, EGL_NO_CONTEXT, three))) return 1;
    const int w = static_cast<int>(W * D), h = static_cast<int>(H * D); GLuint t, f; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, w, h); glGenFramebuffers(1, &f); glBindFramebuffer(GL_FRAMEBUFFER, f); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t, 0);
    draw::Gles gl; if (!gl.make()) { std::puts(gl.error.c_str()); return 1; }
    mf* a = mf_new(); int e = 0; for (size_t i = 0; i < garage().size(); ++i) if (garage()[i].id == (o.count("engine") ? o["engine"] : "vw-cc")) e = static_cast<int>(i); double b[MF_BUILD]; mf_stock(a, e, b); for (int i = 20; i < 30; ++i) b[i] = num(("p" + std::to_string(i)).c_str(), b[i]);
    mf_layout(a, W, H, D, num("ax", 0), num("ay", 100), num("aw", W), num("ah", 430)); mf_choose(a, e, b, static_cast<int>(num("start", 2))); mf_view(a, static_cast<int>(num("view", 0))); mf_set(a, MF_LEVER, num("lever", 0)); std::vector<float> s(1600);
    for (double q = 0; q < secs; q += 1 / 60.0) { mf_pedals(a, q > secs - num("push", 1.2) ? gas : 0, 0); mf_set(a, MF_PACE, q > secs - 0.4 ? num("pace", 1) : 1); mf_audio(a, s.data(), 800); mf_tick(a, 1 / 60.0); }
    if (o.count("pop")) { a->stage.pop(0, num("pop", 1)); a->stage.pop(1, num("pop", 1)); for (int q = 0; q < 3; ++q) mf_tick(a, 1 / 60.0); }
    if (o.count("walk")) for (const int page : {static_cast<int>(num("from", num("walk", 0))), static_cast<int>(num("walk", 0))}) {      // the walk goes by the clock, so this takes as long as it does. from: the page before
        mf_show(a, page); if (num("slide", -1) >= 0) mf_show_slide(a, num("slide", 0)); if (num("switch", 0) > 0) mf_show_switch(a, 1); const auto t0 = mf::Clock::now(); double at = 0; const double to = page == static_cast<int>(num("walk", 0)) ? num("walked", 3) : 2;
        while (at < to) { const double was = at; at = std::chrono::duration<double>(mf::Clock::now() - t0).count(); const float* v; mf_audio(a, s.data(), std::min(800, static_cast<int>((at - was) * 48000))); mf_ink(a, MF_SHOW, num("aw", W), num("ah", 430), &v); mf_tick(a, at - was); std::this_thread::sleep_for(std::chrono::milliseconds(12)); }
    }
    draw::Still still; still.take(a->stage); gl.frame(still, w, h, f); glFinish(); OK(glGetError() == GL_NO_ERROR, "OpenGL"); std::vector<uint8_t> px(static_cast<size_t>(w) * h * 4); glBindFramebuffer(GL_FRAMEBUFFER, f); glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px.data()); size_t bright = 0; for (size_t i = 0; i < px.size(); i += 4) bright += px[i] > 120; std::printf("%s: %zu bright pixels of %d\n", gl.name().c_str(), bright, w * h); OK(bright > 2000, "an empty picture");
    if (o.count("out")) { FILE* out = std::fopen(o["out"].c_str(), "wb"); std::fprintf(out, "P6 %d %d 255\n", w, h); for (int y = h - 1; y >= 0; --y) for (int x = 0; x < w; ++x) std::fwrite(&px[(static_cast<size_t>(y) * w + x) * 4], 1, 3, out); std::fclose(out); } mf_free(a); return failed;
}
#endif

// How loud one note is in a stretch of the left channel.
static double note(const std::vector<float>& a, double hz) { double c = 0, s = 0; const size_t n = a.size() / 2; for (size_t i = 0; i < n; ++i) { const double p = 2 * PI * hz * static_cast<double>(i) / 48000; c += a[2 * i] * std::cos(p); s += a[2 * i] * std::sin(p); } return 2 * std::hypot(c, s) / static_cast<double>(n); }
static int sound() {
#ifdef __linux__
    {   // The maker is stopped dead for a while, as if its core had been taken away.
        std::atomic<bool> stuck{false}; double ph = 0; Ahead a([&](float* o, int n, int) { while (stuck) std::this_thread::sleep_for(std::chrono::milliseconds(1)); for (int i = 0; i < n; ++i) o[2 * i] = o[2 * i + 1] = static_cast<float>(0.5 * std::sin(ph += 0.02)); });
        float b[384], was = 0, step = 0, loud = 0; const auto hear = [&](int pieces, int ms) { loud = 0; for (int k = 0; k < pieces; ++k) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); a.read(b, 192); for (int i = 0; i < 192; ++i) { step = std::max(step, std::fabs(b[2 * i] - was)); was = b[2 * i]; loud = std::max(loud, std::fabs(was)); } } };
        a.start(192); hear(60, 2); OK(loud > 0.45, "it plays: %.2f", loud); const int before = a.reserve(); OK(a.missed() == 0, "%d gaps while nothing was wrong", a.missed());
        stuck = true; hear(60, 0); OK(a.missed() == 1, "one gap, not %d", a.missed()); hear(10, 0); OK(loud < 0.001, "silence, not a held note: %.3f", loud);
        stuck = false; hear(150, 2); OK(loud > 0.45, "it comes back: %.2f", loud); OK(step < 0.03, "without a click: a step of %.3f", step); OK(a.reserve() > before, "and keeps more from then on: %d after %d frames", a.reserve(), before); a.stop();
        a.start(192); hear(60, 2); OK(loud > 0.45, "and starts again: %.2f", loud); a.stop();
        const int kept = a.reserve(); for (int k = 0; k < 12; ++k) { a.start(192); hear(4, 1); a.stop(); } OK(a.reserve() == kept, "starting isn't a shortage: %d after %d", a.reserve(), kept);
        std::vector<float> big(2 * 6000); a.start(192); loud = 0; for (int k = 0; k < 40; ++k) { std::this_thread::sleep_for(std::chrono::milliseconds(3)); a.read(big.data(), 6000); for (const float y : big) loud = std::max(loud, std::fabs(y)); } OK(loud > 0.45, "a phone that asks for more at once than is kept gets it: %.2f", loud);
    }
#endif
    for (const int gear : {0, 1}) {   // One number that isn't one: in the engine, and so in every filter behind it.
        Host h; const double* l = LEVELS[0]; h.select(0, l[0], l[1], l[2], l[3]); h.set(P_VOLUME, 0.6); h.set(P_MIC, 1); h.set(P_MUFFLER, 1); h.fit(); h.retune(); h.engine->warmStart(); if (gear) h.shift(1);
        double loud = 0; const auto hear = [&](int n) { loud = 0; for (int k = 0; k < n; ++k) { const float* a = h.render(480); for (int i = 0; i < 960; ++i) { if (!std::isfinite(a[i])) loud = NAN; loud = std::max(loud, static_cast<double>(std::fabs(a[i]))); } } };
        hear(150); const double before = loud; h.engine->spec.exLevel = NAN; hear(1); hear(150); OK(loud > 0.3 * before && loud < 3 * before, "it sounds again after a broken number: %.3f, before %.3f", loud, before);
        OK(h.engine->telemetry().running && h.engine->telemetry().gear == gear && h.studio.mic == 1 && h.engine->fitted().muffler == 1, "as it was: gear %d", h.engine->telemetry().gear);
    }
    const auto wave = [](std::vector<std::pair<double, double>> notes) { std::vector<float> a(48000); for (size_t i = 0; i < a.size() / 2; ++i) { double y = 0; for (auto [hz, much] : notes) y += much * std::sin(2 * PI * hz * static_cast<double>(i) / 48000); a[2 * i] = a[2 * i + 1] = static_cast<float>(y); } return a; };
    const auto heard = [](std::vector<float> a, bool on) { Voice v; std::vector<float> first = a; v.run(first.data(), static_cast<int>(first.size() / 2), on); v.run(a.data(), static_cast<int>(a.size() / 2), on); return a; };
    for (const double much : {0.02, 0.3}) {
        const auto deep = heard(wave({{80, much}}), true); const double over = note(deep, 320) + note(deep, 400) + note(deep, 480);
        OK(note(deep, 80) < 0.2 * much, "80 Hz are left out: %.4f of %.2f", note(deep, 80), much); OK(over > 0.1 * much, "and heard by their overtones: %.4f of %.2f", over, much);
    }
    const auto firing = heard(wave({{200, 0.3}}), true); OK(note(firing, 200) > 0.7 * 0.3, "a note at the edge doesn't cancel itself out: %.3f of 0.3", note(firing, 200));
    const auto high = heard(wave({{2500, 0.2}}), true); OK(std::fabs(note(high, 2500) - 0.2) < 0.01, "a turbo's whistle stays as it is: %.3f", note(high, 2500));
    const auto same = wave({{80, 0.3}, {900, 0.2}}); OK(heard(same, false) == same, "with headphones nothing changes");
    for (const float y : heard(wave({{60, 0.6}, {600, 0.6}}), true)) if (std::fabs(y) > 1) { OK(false, "too loud: %.2f", y); break; }
    std::puts(failed ? "failed" : "ok"); return failed != 0;
}

int main(int n, char** v) {
    std::setvbuf(stdout, nullptr, _IOLBF, 1 << 16);
    const std::string what = n > 1 ? v[1] : "";
    if (what == "model") return model();
    if (what == "quiz" && n > 2) { for (auto& q : quiz::makeRound(garage(), 5, false, quiz::dice(quiz::seedOf(std::string("firing-order ") + v[2])))) { std::printf("%s", garage()[q.answer].id.c_str()); for (int e : q.options) std::printf(" %s", garage()[e].id.c_str()); std::puts(""); } return 0; }
    if (what == "app") return app();
    if (what == "sound") return sound();
    if (what == "order") return order();
    if (what == "stand") return stand();
    if (what == "turn") return turn();
    if (what == "film") return film();
    if (what == "sway") { draw::Stage s; for (int k = 0; k < 400; ++k) std::printf("%.9g\n", s.sway(k < 200 ? 0.01 : 0.0001, 0.02, 0.1, k < 100 ? 0 : 0.2)); return 0; }
#ifdef MANIFOLD_GL
    if (what == "shot") return shot(n - 2, v + 2);
#endif
    std::puts("check model | order | stand | turn | film | sway | quiz DATE | app | shot"); return 2;
}
