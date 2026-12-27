// SPDX-License-Identifier: MIT
// The engine while the walk is on: where the camera flies, which parts leave and which come apart. core/shots.hpp says what each page wants; here everything
// only ever glides toward it, from where it is and with the speed it has. So a page can be left in the middle of a flight, in any direction, and nothing jumps.
// The same as web/public/js/film.js. Change both together: tests/phone.test.mjs flies through some pages on both.
#pragma once
#include "../../core/shots.hpp"
#include "stage.hpp"

namespace draw {

using shots::Shot;

// Three equal lags in a row: it starts softly, arrives softly and never overshoots from rest, and place, speed and pull run on when the goal changes. 98% of the way after 7.5 / w seconds.
struct Glide {
    double a = 0, x = 0, v = 0;
    void set(double to) { a = x = to; v = 0; }
    double to(double goal, double w, double dt) { const double e = std::exp(-w * dt); a = goal + (a - goal) * e; const double d = x - a, q = (v + w * d) * dt; x = a + (d + q) * e; v = (v - w * q) * e; return x; }
};

class Film {
public:
    enum { GX, GY, GZ, GYAW, GPITCH, GROLL, GFAR, GSX, GSY, GLOW1, GRADIUS, GOALS }; using Goal = std::array<double, GOALS>;       // what a shot comes to on this engine and this screen
    Shot shot; double shade = 0; bool blink = false, calm = false, on = false;       // shade: how much of the engine shows. blink: somebody who wants no flights sees it fade out here and in there
    bool bare = false;                                                               // the muffler is to come off, or has

    void open(Stage& st) { on = true; had = st.view; hand = st.settling ? Stage::Turn{} : st.turnBy; st.look(View::Engine); st.turnBy = {}; st.settling = false; st.spin = 0; st.reveal = 0; start(); st.film = {}; st.film.on = true; }
    // The engine was changed, or is new here.
    void start() { c = {}; gone = {}; slip = {}; fresh = true; via = since = shade = turned = 0; page = seen = -1; key.clear(); chapter = at = -1; drawn = {0, 0, 1}; model = nullptr; speed = 9; blink = false; wide = tall = 0; }
    // Gives back what was changed on the stage. Where the camera is now is what it goes on from, if the engine stays the same: see home().
    Stage::Stand close(Stage& st, Rect area) {
        on = false; st.view = had; st.area = area; st.film = {}; st.pointed.reset(); st.reveal = st.revealTo = 1; Stage::Stand s = st.now; if (st.model) each(*st.model, [](Item& it) { if (it.off) it.hide = false; it.off = it.sent = false; it.go = {}; });
        s[Stage::YAW] = c[YAW].x + c[TURN_YAW].x - hand.yaw; s[Stage::PITCH] = c[PITCH].x + c[TURN_PITCH].x - hand.pitch; s[Stage::AT_X] = c[X0].x; s[Stage::AT_Y] = c[Y0].x; s[Stage::AT_Z] = c[Z0].x; s[Stage::DIST] = std::exp(c[FAR].x + c[ZOOM].x) / hand.zoom; s[Stage::MID_X] = c[SX].x; s[Stage::MID_Y] = c[SY].x; s[Stage::LOW] = c[LOW].x; s[Stage::RADIUS] = c[RADIUS].x; st.boxes.clear(); st.wanted = {}; return s;
    }
    // The engine is as a person had turned it, and as near. from: where close() left the camera, or nothing when another engine was loaded in between.
    void home(Stage& st, const Stage::Stand* from) const { st.turnBy = hand; if (from) st.resume(*from); }
    void drag(double dx, double dy) { drawn[0] = clamp(drawn[0] - dx * 0.007, -3.1, 3.1); drawn[1] = clamp(drawn[1] + dy * 0.005, -0.7, 0.9); }
    void pinch(double k) { drawn[2] = clamp(drawn[2] / std::max(0.2, k), 0.55, 1.6); }
    void turn(int to, double dt) { if (page != to) { page = to; since = 0; drawn = {0, 0, 1}; } since += dt; }
    void settle(bool up, double dt) { if (calm && shot.v[Shot::EXPLODE] > 0) up = false; if (blink) { up = false; if (shade < 0.02) { blink = false; fresh = true; } } shade = clamp(shade + (up ? dt : -dt) * (calm ? 8 : 4)); }
    bool slid() const { return slip.x > 0.97; }
    void slide(double to) { slip.set(to); }

    // Where the camera is for the next picture, and where each part. area: what is free for the engine, on the screen.
    void aim(Stage& st, Rect area, double dt) {
        const double* v = shot.v; Model& m = *st.model; st.area = area;
        // On a screen of another size, as when a phone is turned, it starts from the size and the place it had: see size() in stage.hpp.
        if (wide > 0 && (wide != st.across || tall != st.down) && !fresh) { const double by = std::log(st.down / tall); c[FAR].a += by; c[FAR].x += by; for (const auto& [k, q] : {std::pair<int, double>{SX, wide / st.across}, {SY, tall / st.down}}) { c[k].a *= std::min(1.0, q); c[k].x *= std::min(1.0, q); } }
        wide = st.across; tall = st.down; if (model != &m) { model = &m; key.clear(); }
        // From one chapter to another it draws back over the whole engine first, while that comes together again. Straight there it would fly past nothing.
        if (chapter != static_cast<int>(v[Shot::CHAPTER])) { const bool far = chapter >= 0 && v[Shot::AT] > shots::Pipes && at > shots::Pipes; via = calm || !(far || (fresh && v[Shot::AT] > shots::Pipes)) ? 0 : fresh ? 0.5 : 0.75; if (calm && !fresh) blink = true; chapter = static_cast<int>(v[Shot::CHAPTER]); } else if (calm && !fresh && seen != page) blink = true;
        seen = page; if (!blink) at = v[Shot::AT];
        if (!blink || key.empty()) {
            Shot s = shot; if (via > 0) { via -= dt; double* o = s.v; o[Shot::AT] = shots::Whole; o[Shot::YAW] = mix(v[Shot::YAW] > 2.4 ? v[Shot::YAW] - TURN : v[Shot::YAW], 0.62, 0.5); o[Shot::PITCH] = 0.24; o[Shot::SECS] = 1.7; o[Shot::KEEP] = -1; o[Shot::OPEN] = 0; o[Shot::NEAR] = 1; }
            const std::vector<double> k{s.v[Shot::AT], s.v[Shot::YAW], s.v[Shot::PITCH], s.v[Shot::NEAR], s.v[Shot::WIDE], s.v[Shot::TALL], s.v[Shot::ASIDE], s.v[Shot::FIT], area.x, area.y, area.w, area.h, st.across, st.down, static_cast<double>(m.exhaustItems.size()), st.redline};
            if (k != key) { key = k; g0 = goal(st, s, 0); g1 = s.v[Shot::AT] > shots::Cylinder ? goal(st, s, 1) : g0; const double p = std::cos(g0[GPITCH]); back = {std::sin(g0[GYAW]) * p, std::sin(g0[GPITCH]), std::cos(g0[GYAW]) * p}; turned = 0; }
            const double w = 7.5 / s.v[Shot::SECS], o = s.v[Shot::OPEN]; const bool cut = fresh; const auto to = [&](int i, double x, double q) { if (cut) c[i].set(x); else c[i].to(x, q, dt); }; turned += calm ? 0 : s.v[Shot::ORBIT] * dt;
            const double yaw = g0[GYAW] + turned; to(YAW, yaw + TURN * std::floor((c[YAW].a - yaw) / TURN + 0.5), w); to(DIAL, s.v[Shot::DIAL], w * 1.3); to(OPEN, o, 9); to(EXPLODE, s.v[Shot::EXPLODE], 3.6); glass = s.v[Shot::GLASS];
            for (const auto& [i, g] : {std::pair<int, int>{X0, GX}, {Y0, GY}, {Z0, GZ}, {PITCH, GPITCH}, {ROLL, GROLL}, {FAR, GFAR}, {SX, GSX}, {SY, GSY}}) to(i, mix(g0[g], g1[g], o), w);
            if (s.v[Shot::AT] < shots::Cylinder) { to(LOW, g0[GLOW1], w); to(RADIUS, g0[GRADIUS], w); }
            to(TURN_YAW, drawn[0], 12); to(TURN_PITCH, drawn[1], 12); to(ZOOM, std::log(drawn[2]), 12); if (cut) { if (s.v[Shot::AT] == shots::Whole && page == 0 && !calm) c[EXPLODE].set(1); fresh = calm && s.v[Shot::EXPLODE] > 0; }
            speed = std::fabs(c[FAR].v) + std::fabs(c[YAW].v) + std::fabs(c[PITCH].v) + std::fabs(c[OPEN].v); part(m, s, cut, dt);
        }
        st.now = {c[YAW].x, c[PITCH].x, c[X0].x, c[Y0].x, c[Z0].x, std::exp(c[FAR].x), c[SX].x, c[SY].x, c[LOW].x, c[RADIUS].x, 0, 1}; st.lens = 1; st.aimed = true;
        st.film.cam = rolled({c[X0].x, c[Y0].x, c[Z0].x}, c[YAW].x + c[TURN_YAW].x, clamp(c[PITCH].x + c[TURN_PITCH].x, -1.4, 1.45), std::exp(c[FAR].x + c[ZOOM].x), 2 * std::atan(TAN * st.H / st.down), st.W / st.H, c[SX].x * st.nearer.x * st.across / st.W, c[SY].x * st.nearer.y * st.down / st.H, c[ROLL].x);
        auto& l = st.film; l.on = true; l.busy = speed > 0.1 || std::fabs(slip.v) > 0.05 || std::any_of(gone.begin(), gone.end(), [](const Glide& q) { return std::fabs(q.v) > 0.05; }); l.still = v[Shot::AT] > shots::Pipes; l.explode = clamp(c[EXPLODE].x); l.open = c[OPEN].x; l.glass = glass; l.dial = clamp(c[DIAL].x); l.flap = v[Shot::FLAP]; st.reveal = st.revealTo = shade;
    }

    // Where the named parts and the ways of the gas are on the sheet, whose corner is at x, y on the screen. A name goes when its part has left, is behind another, or is still on its way.
    void note(const Stage& st, double x, double y, float* to) const {
        double apart = 0; for (int i = 0; i < shots::GROUPS; ++i) if (shot.v[Shot::KEEP] < 0 || static_cast<int>(shot.v[Shot::KEEP]) >> i & 1) apart = std::max(apart, gone[i].x);      // names and specks wait until the last part of the page is there. apart: how far that still has to go
        const double* v = shot.v; const Model& m = *st.model; const Rect a = st.area; const bool still = via <= 0 && !blink && speed < 0.3 && apart < 0.012 && shade > 0.9;
        const auto on1 = [&](V3 p, float* at0) { const Seen s = project(st.film.cam.vp, p); at0[0] = static_cast<float>((s.x * 0.5 + 0.5) * st.W - (st.W - st.across) / 2 - x); at0[1] = static_cast<float>((0.5 - s.y * 0.5) * st.H - (st.H - st.down) / 2 - y); return s.w > 0.1; };
        for (int i = 0; i < Shot::TAGS; ++i, to += 3) {
            const auto spot = static_cast<shots::Spot>(static_cast<int>(v[Shot::TAG + i])); if (spot == shots::IntakePort || (spot == shots::ExhaustPort && !m.port.empty())) { const bool front = on1(spot == shots::IntakePort ? m.let0 : m.port[0].p, to); const double u = to[0] + x - a.x, w = to[1] + y - a.y; to[2] = still && front && u > 0 && w > 0 && u < a.w && w < a.h ? 1.0f : 0.0f; continue; }
            const Item* it = find(m, spot); if (!it) { to[0] = to[1] = to[2] = 0; continue; }
            const V3 p = std::string_view(it->name) == "header" && !m.port.empty() ? mad(m.port[0].p, m.port[0].d, m.B * 0.3) : middle(*it); const bool front = on1(p, to); const double u = to[0] + x - a.x, w = to[1] + y - a.y; to[2] = still && front && u > 0 && w > 0 && u < a.w && w < a.h && !behind(m, st.film.cam.eye, p, *it) ? 1.0f : 0.0f;
        }
        const int bits = static_cast<int>(v[Shot::WAYS]); const std::vector<V3> none, *ways[] = {bits & 1 ? &m.ways.air : &none, bits & 4 ? &m.ways.loop : bits & 2 ? &m.ways.gas : bits & 1 ? &m.ways.pair : &none};
        for (int q = 0; q < 2; ++q, to += POINTS * 2 + 1) { to[POINTS * 2] = 0; if (ways[q]->size() < POINTS) continue; bool ok = true; for (int j = 0; j < POINTS; ++j) ok = on1((*ways[q])[j], to + j * 2) && ok; to[POINTS * 2] = static_cast<float>(ok && via <= 0 ? clamp(1.4 - speed) * clamp(1 - c[OPEN].x * 5) * clamp(1.5 - apart * 80) * shade * (q && bits & 4 ? v[Shot::FLAP] : 1) : 0); }
    }
    static constexpr int POINTS = 24;

private:
    enum { X0, Y0, Z0, YAW, PITCH, ROLL, FAR, SX, SY, LOW, RADIUS, DIAL, EXPLODE, OPEN, TURN_YAW, TURN_PITCH, ZOOM, CHANNELS };
    static constexpr double TAN = 0.24007875908011603, AWAY = 20;                    // TAN: of half of what the camera sees, 27 degrees. AWAY: how many bores a part has gone when it need not be drawn any more
    std::array<Glide, CHANNELS> c{}; std::array<Glide, shots::GROUPS> gone{}; Glide slip; bool fresh = true; double via = 0, since = 0, turned = 0, at = -1, speed = 9, glass = 0, wide = 0, tall = 0; int page = -1, seen = -1, chapter = -1; std::array<double, 3> drawn{0, 0, 1}; std::vector<double> key; View had = View::Engine; Stage::Turn hand; Goal g0{}, g1{}; V3 back{0, 0, 1}; const Model* model = nullptr;

    template <class M, class F> static void each(M& m, const F& f) { for (auto& it : m.items) f(*it); for (auto& it : m.exhaustItems) f(*it); }
    // What a shot wants: the middle of what it is about, and how far away that fills the free space, whatever the engine and the screen. open: with the parts it has pulled this far from each other.
    static Goal goal(Stage& st, const Shot& s, double open) {
        const Model& m = *st.model; const double *v = s.v, B = m.B; const Rect a = st.area; Goal g{}; g[GYAW] = v[Shot::YAW]; g[GPITCH] = v[Shot::PITCH]; g[GSX] = (a.x + a.w / 2) / st.across * 2 - 1; g[GSY] = 1 - (a.y + a.h / 2) / st.down * 2;
        if (v[Shot::AT] == shots::Cylinder && !m.place.empty()) {                  // from the end where the exhaust is on the right, with the bore upright, however it stands in the engine
            const auto& p = m.place[0]; const V3 b = cross(p.ex, p.u); const double cp = std::cos(g[GPITCH]); const V3 k = (b * std::cos(g[GYAW]) + p.ex * std::sin(g[GYAW])) * cp + p.u * std::sin(g[GPITCH]), right = norm(cross(Y, k)), up = cross(k, right);
            g[GYAW] = std::atan2(k.x, k.z); g[GPITCH] = std::asin(clamp(k.y, -1, 1)); g[GROLL] = std::atan2(-dot(p.u, right), dot(p.u, up)); const V3 q = mad(mad(p.o, p.u, m.D - B * 0.16), p.ex, B * v[Shot::ASIDE]); g[GX] = q.x; g[GY] = q.y; g[GZ] = q.z; g[GFAR] = std::max(v[Shot::TALL] * B / 2 / (TAN * a.h / st.down), v[Shot::WIDE] * B / 2 / (TAN * a.w / st.down));
        } else {
            const bool parts = v[Shot::AT] > shots::Cylinder; const View view = st.view; std::vector<V3> box; if (parts) box = boxes(m, static_cast<int>(v[Shot::FIT]), open);
            Rect free = a; if (parts) { const double w = std::min(100.0, a.w * 0.13); free.x += w; free.w -= 2 * w; }       // with room at the sides for the names
            st.pointed = Stage::Shot{v[Shot::YAW], v[Shot::PITCH]}; st.view = parts ? View::Apart : v[Shot::AT] == shots::Pipes ? View::Exhaust : View::Engine; if (!box.empty()) { st.boxes = box; st.boxed = st.view; } else st.collect();
            st.solve(free); const Stage::Stand& w = st.want; g[GX] = w[Stage::AT_X]; g[GY] = w[Stage::AT_Y]; g[GZ] = w[Stage::AT_Z]; g[GFAR] = w[Stage::DIST]; g[GSX] = w[Stage::MID_X]; g[GSY] = w[Stage::MID_Y]; g[GLOW1] = w[Stage::LOW]; g[GRADIUS] = w[Stage::RADIUS]; st.pointed.reset(); st.view = view;
        }
        g[GFAR] = std::log(g[GFAR] * v[Shot::NEAR]); return g;
    }
    // The corners of the boxes of some groups. Of two turbos only the one on your side counts, and of four the outer one there.
    static std::vector<V3> boxes(const Model& m, int fit, double open) {
        std::vector<V3> out; each(m, [&](const Item& it) {
            const auto& b = it.mesh->box; if (!(fit >> static_cast<int>(it.part) & 1) || it.layer == Layer::Glow || it.layer == Layer::Gas || (it.bank >= 0 && it.bank != m.near) || it.inner || b[0] > b[3]) return;
            for (int k = 0; k < 8; ++k) out.push_back(put(it.home, {b[k & 1 ? 3 : 0], b[k & 2 ? 4 : 1], b[k & 4 ? 5 : 2]}) + it.apart * open);
        }); return out;
    }
    static V3 put(const M4& h, V3 p) { return {h[0] * p.x + h[4] * p.y + h[8] * p.z + h[12], h[1] * p.x + h[5] * p.y + h[9] * p.z + h[13], h[2] * p.x + h[6] * p.y + h[10] * p.z + h[14]}; }
    static V3 mid(const Item& it) { const auto& b = it.mesh->box; return {(b[0] + b[3]) / 2, (b[1] + b[4]) / 2, (b[2] + b[5]) / 2}; }

    // Which parts leave: to the side, out of the picture, and away from you. Each has a way of its own, chosen when it sets out, and all of a group go together.
    void part(Model& m, const Shot& s, bool cut, double dt) {
        const double B = m.B, slot = s.v[Shot::KEEP]; const int keep = static_cast<int>(slot); const bool one = s.v[Shot::AT] == shots::Cylinder, single = s.v[Shot::AT] > shots::Cylinder && s.v[Shot::WAYS] == 0; const V3 aim{g0[GX], g0[GY], g0[GZ]}, b = back; slip.to(bare ? 1 : 0, 5.5, dt);
        for (int i = 0; i < shots::GROUPS; ++i) { const double to = slot < 0 || keep >> i & 1 ? 0 : 1; if (cut) gone[i].set(to); else gone[i].to(to, to > 0 ? 4.2 : 5, dt); }
        each(m, [&](Item& it) {
            const std::string_view name = it.name; const bool own = single ? (it.bank >= 0 && it.bank != m.near) || it.inner : one && (it.part == Group::Manifold ? it.cyl != 0 : name == "camshaft" && std::fabs(dot(put(it.home, mid(it)) - m.place[0].o, m.place[0].ex)) > B * 1.3);      // of the cylinder only its own pipe, and not the camshaft of the other row
            const double f = gone[own ? 0 : static_cast<int>(it.part)].x; bool off = false; if (f < 0.0005) it.sent = false;
            else {
                if (!it.sent) { const V3 p = put(it.home, mid(it)) - aim; const double deep = dot(p, b); V3 side = mad(p, b, -deep); double l = len(side); if (l < B * 0.1) { side = mad(it.out, b, -dot(it.out, b)); l = len(side); } it.way = mad(side * (l < 0.01 ? 0 : 26 * B / l), b, deep > B ? 0 : -28 * B); it.sent = true; }
                off = f * len(it.way) > AWAY * B;
            }
            it.go = it.sent ? it.way * f : V3{}; if (it.part == Group::Muffler && slip.x > 0.0005) { it.go = mad(it.go, m.tips.empty() ? X : m.tips[0].y, slip.x * 9 * B); off = off || slid(); }       // a muffler comes off along its tailpipe
            if (it.off && !off) it.hide = false;
            it.off = off;
        });
    }

    // Where a name stands: the parts that may bear it, the first that this engine has.
    static const Item* find(const Model& m, shots::Spot at) {
        using namespace shots; static const std::array<std::vector<const char*>, SPOTS> names{{{}, {}, {}, {"piston"}, {"rod"}, {"plug"}, {"crank"}, {"header", "log", "stub"}, {"cat"}, {"resonator"}, {"muffler", "can"}, {"compressor", "drum"}, {"wheel"}, {"core"}, {"turbine"}, {"hotwheel"}, {"shaft"}, {"actuator"}, {"diverter", "blowoff"}, {"throttle"}, {"plenum"}, {"charge"}, {"filter", "airbox"}, {"lobe"}, {"gear"}, {"snout"}, {"disc", "bypass"}, {"blower"}, {"belt"}, {"impeller"}, {}, {}, {"chamberpipe"}}};
        if (at <= None || at >= SPOTS) return nullptr;
        if (at == IntakeValve || at == ExhaustValve) { for (const auto& v : m.valves) if (v.e == (at == ExhaustValve) && v.c->i == 0) return v.it->off ? nullptr : v.it; return nullptr; }
        for (const char* n : names[at]) { const Item* o = nullptr; each(m, [&](const Item& it) { if (!o && std::string_view(it.name) == n && !it.off && it.cyl <= 0 && (it.bank < 0 || it.bank == m.near) && !it.inner) o = &it; }); if (o) return o; } return nullptr;
    }
    // The middle of a part where it is now. A belt has nothing there: it is named where it runs round the crankshaft's pulley. And a compressor or a turbine has its wheel there, so they are named at the mouth and at the volute.
    static V3 middle(const Item& it) { V3 p = mid(it); const std::string_view n = it.name; if (n == "belt") { p.x = 0; p.y = it.mesh->box[1]; } else if (n == "shaft") p.x = mix(it.mesh->box[0], it.mesh->box[3], 0.05); else if (n == "core") p.x = mix(it.mesh->box[0], it.mesh->box[3], 0.8); else if (n == "actuator") p.x = mix(it.mesh->box[0], it.mesh->box[3], 0.2); else if (n == "compressor") { p.x = mix(it.mesh->box[0], it.mesh->box[3], 0.6); p.y = mix(p.y, it.mesh->box[4], 0.34); } else if (n == "turbine") p.y = mix(p.y, it.mesh->box[4], 0.75); return put(it.m, p); }
    // The line from the eye to the part, against the boxes of the parts that nobody can see through.
    bool behind(const Model& m, V3 eye, V3 p, const Item& self) const {
        static const std::set<std::string_view> solid{"compressor", "core", "turbine", "blower", "lobe", "muffler", "can", "cat", "resonator", "crank", "piston", "flywheel", "plenum", "airbox", "log"}; const std::string_view named = self.name; const bool into = named == "wheel" && back.x < -0.75; bool hit = false;       // into: you can see a compressor's wheel through its mouth
        each(m, [&](const Item& it) {
            const std::string_view n = it.name; if (hit || !solid.count(n) || (into && n == "compressor") || it.off || it.layer != Layer::Solid || &it == &self || (n == named && it.cyl <= 0 && it.bank == self.bank) || (named == "core" && n == "compressor")) return;
            const M4& h = it.m; const auto& b = it.mesh->box; double t0 = 0, t1 = 0.985; for (int k = 0; k < 3 && t0 < t1; ++k) { const V3 a{h[k * 4], h[k * 4 + 1], h[k * 4 + 2]}, o{h[12], h[13], h[14]}; const double q = dot(a, a), s = dot(eye - o, a) / q, d = dot(p - o, a) / q - s, half = (b[k + 3] - b[k]) * 0.43, middle1 = (b[k] + b[k + 3]) / 2; if (std::fabs(d) < 1e-9) { if (std::fabs(s - middle1) > half) t0 = 2; continue; } const double u = (middle1 - half - s) / d, w = (middle1 + half - s) / d; t0 = std::max(t0, std::min(u, w)); t1 = std::min(t1, std::max(u, w)); }
            hit = t0 < t1;
        }); return hit;
    }
    // The stage's camera with its head to one side, so that a bore that leans stands upright.
    static Camera rolled(V3 p, double yaw, double pitch, double dist, double fov, double aspect, double sx, double sy, double roll) {
        Camera q = camera(p, yaw, pitch, dist, fov, aspect, sx, sy); if (std::fabs(roll) < 1e-6) return q; const double C = std::cos(roll), D = std::sin(roll); const V3 r = q.right, u = q.up;
        for (int k = 0; k < 16; k += 4) { const double w = q.vp[k + 3], x = q.vp[k] - sx * w, y = q.vp[k + 1] - sy * w; q.vp[k] = static_cast<float>(sx * w + x * C + y * D / aspect); q.vp[k + 1] = static_cast<float>(sy * w + y * C - x * D * aspect); }
        q.right = r * C + u * D; q.up = u * C - r * D; q.sun = norm(q.back * 0.5 - q.right * 0.75 + q.up); return q;
    }
};

}  // namespace draw
