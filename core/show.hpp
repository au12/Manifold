// SPDX-License-Identifier: MIT
// "From air to sound": the walk through the simulation that every app opens with. It follows one cylinder from the air
// that falls in to the note you hear. Nothing in it is an animation made beforehand: the piston, the valves, the flame,
// the numbers, the waves in the pipe and the curves are read from the engine that is being heard (Host::inside).
// Until an app has sound, an engine of its own runs in silence. The words are here too, so all apps say the same.
//
// It draws in the orders of apps/phone/sheet.hpp, and adds two:  5 glow [5, x,y, r, r,g,b,a]  6 disc [6, x,y, r, r,g,b,a]
// Colour means temperature, here as everywhere: pale blue air, and red to white for hot.
#pragma once
#include "host.hpp"

class Show {
public:
    static constexpr int PAGES = 8;
    enum Page { Title, Intake, Squeeze, Fire, Open, Pipe, Note, Live };
    struct Rgb { double r, g, b; };
    std::vector<float> v;                                             // the orders of the last draw()

    // Follows this engine, or Adam's CC where the drawing has no cylinder to show: a rotor, a two-stroke, a diesel.
    static int follows(int engine) { const EngineSpec& s = garage()[engine]; if (s.kind == Kind::FourStroke && !s.diesel && !s.flap && s.layout != Layout::Radial && s.cyl.size() > 1) return engine; for (size_t i = 0; i < garage().size(); ++i) if (garage()[i].id == "vw-cc") return static_cast<int>(i); return 0; }
    void open(int engine, const double* levels) {
        which = engine; const EngineSpec& s = spec(); own = std::make_unique<Host>(); own->select(engine, levels[0], levels[1], levels[2], levels[3]); own->set(P_WATCH, 1); own->engine->warmStart(); own->set(P_HOLD, SLOW); own->set(P_THROTTLE, 1); own->engine->hold(SLOW);
        count = static_cast<int>(s.cyl.size()); news.clear(); bits.clear(); page = -1; time = at = 0; load = 0; fed = warm = 0; for (int i = 0; i < 48; ++i) own->render(1024);     // a second to breathe itself in
        own->set(P_PACE, 0.02);
    }
    void close() { own.reset(); news.clear(); bits.clear(); page = -1; }
    // The latest from the engine that is heard: Host::INSIDE numbers. A new one runs unheard for a moment, until its cylinders breathe as they would, and then takes over the picture.
    void feed(const float* in) { if (fed <= 0) warm = page < Note ? 0.7 : 0; fed = 0.5; if (warm <= 0) push(in); }
    // What that engine should do now: how slow, held at how many rpm (0: it is free), and whether it is to be heard.
    double wantPace() const { return warm > 0 ? 1 : pace; }
    double wantHold() const { return warm > 0 ? SLOW : hold; }
    bool   silent() const { return warm > 0; }

    // Moves on by dt seconds and draws the page on a sheet of w by h.
    void draw(int to, double dt, double w, double h) {
        v.clear(); U = clampd(std::min(w / 560, h / 560), std::min(w, h) < 200 ? 0.85 : 1, 1.6); w /= U; h /= U; W = w; H = h; dt = clampd(dt, 0, 0.1); time += dt;
        if (to != page) { if (page >= Note && to < Note && fed > 0) { warm = 0.7; news.clear(); } page = to;      // in slow motion the throttle would take minutes to open again
            since = 0; bits.clear(); }
        since += dt; steer(dt); fed -= dt; if (warm > 0) { warm -= dt; if (warm <= 0) news.clear(); }
        if ((fed <= 0 || warm > 0) && own) { own->set(P_PACE, pace); own->set(P_HOLD, hold); own->set(P_THROTTLE, hold > 0); if (hold <= 0 && since < dt * 1.5) own->engine->warmStart(); for (double left = clampd(dt * RATE + rest, 0, 4800); ;) { const int n = std::min(1024, static_cast<int>(left)); if (n < 1) { rest = left; break; } own->render(n); left -= n; } own->inside(mail); push(mail); }
        if (news.empty()) { if (!own) return; own->inside(mail); push(mail); }
        follow(dt);
        switch (page) {
            case Pipe: wholePipe(dt); break;
            case Note: together(); break;
            case Live: chain(); break;
            default: {
                // The cylinder has the height, and the readings stand beside it, or below it where there is more height than width.
                const bool title = page == Title, wide = w > h * 1.05; const double foot = title ? 0 : wide ? 0 : clampd(h * 0.34, 116, 190), side = title || !wide ? 0 : clampd(w * 0.42, w < 360 ? 160 : 210, 460);
                cylinder(0, 0, w - side, h - foot); if (!title) { if (wide) { const double y = std::max(std::max(22.0, h * 0.08), (h - 330) / 2); readings(w - side + 8, y, side - 16, h - y - 6); } else readings(8, h - foot + 4, w - 16, foot - 8); }
            }
        }
        if (page != Title) speed();
    }

    static std::string say(int engine, int page, int what) {        // what: 0 the heading, 1 the text, 2 the sum behind it
        const EngineSpec& s = garage()[engine]; const int n = static_cast<int>(s.cyl.size()); const auto num = [](double x, int d) { char t[32]; std::snprintf(t, sizeof t, "%.*f", d, x); return std::string(t); };
        static const char* const small[] = {"no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"}; const std::string many = n <= 12 ? small[n] : std::to_string(n);
        switch (page * 3 + what) {
            case 0: return "No sound files.\nJust physics.";
            case 1: return "Manifold works out the gas in every cylinder and pipe, 96,000 times a second. What leaves the tailpipe is what you hear. Follow one breath of air until it is sound.";
            case 3: return "Air falls in";
            case 4: return "The piston drops, the intake valves open, and cool air rushes into the space it leaves. How much gets in depends on the pressure on both sides and on how far the valves are open, at every step.";
            case 5: return "flow = valve area \xC3\x97 \xE2\x88\x9A(2 \xC3\x97 density \xC3\x97 pressure difference)";
            case 6: return "Squeezed";
            case 7: return "Both valves shut. The same air is pressed into a space " + num(s.compression, s.compression == std::floor(s.compression) ? 0 : 1) + " times smaller, so it gets hot, and the blue fades. The walls take some of that heat away again.";
            case 8: return "pressure \xC3\x97 volume\xC2\xB9\xC2\xB7\xC2\xB3\xC2\xB3 = constant, less what the walls take";
            case 9: return "Spark. Fire.";
            case 10: return "The spark comes just before the top, because a flame needs time to cross. The gas passes 2,000 \xC2\xB0" "C and drives the piston down. No two burns are alike, so no two bangs are.";
            case 11: return "burnt share = 1 \xE2\x88\x92 e^(\xE2\x88\x92" "6 u\xC2\xB3), u = how far through the burn";
            case 12: return "The valve lets go";
            case 13: return "The gas is still at several times the pressure outside when the exhaust valves open. It bursts into the header as fast as sound can travel. This burst is where the noise begins.";
            case 14: return "no gas gets through faster than sound: \xE2\x88\x9A(1.33 \xC3\x97 287 \xC3\x97 temperature)";
            case 15: return "The pipe answers";
            case 16: return "The burst races to the tailpipe. Wherever the pipe gets wider, narrower or ends, part of it turns back and meets the next one. Those echoes give this exhaust its own voice.";
            case 17: return "pressure = wave going out + wave coming back";
            case 18: return "Bangs become a note";
            case 19: return "This is real speed, held at very low revs so you can count the bangs of " + many + " cylinders. Then the revs climb. Past about 20 a second your ear stops counting and hears a note.";
            case 20: return "bangs a second = rpm \xC3\xB7 60 \xC3\x97 " + many + " cylinders \xC3\xB7 2";
            case 21: return "All of it, live";
            case 22: return "Five places, one cycle, from the cylinder to your ear. Each curve makes the next. Hold the gas, and all of them change, because the engine does.";
            case 23: return "96,000 steps a second. 0 recordings.";
            default: return "";
        }
    }

private:
    static constexpr double SLOW = 1500, TOP = 3000; static constexpr int N = Host::INSIDE;
    struct Pt { double x, y; };
    struct Bit { double x, y, vx, vy, warm, life; int where; };      // a speck of gas: in the runner (0), in the cylinder (1) or on its way out (2). In bores, from the middle of the deck
    std::unique_ptr<Host> own; std::vector<std::array<float, N>> news; std::vector<Bit> bits; float mail[N]{}; std::array<float, N> now{};
    int which = 0, page = -1, count = 4; double W = 0, H = 0, U = 1, time = 0, since = 0, fed = 0, rest = 0, at = 0, after = 0, moved = 0, warm = 0, pace = 1, hold = 0, load = 0, shown = 0, front = 9; uint32_t dice = 2463534242u;
    const EngineSpec& spec() const { return garage()[which]; }
    double roll() { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return dice / 4294967296.0; }
    static double mix(double a, double b, double t) { return a + (b - a) * t; }
    static double mod(double a, double m) { a = std::fmod(a, m); return a < 0 ? a + m : a; }

    // ---- which engine news is drawn -----------------------------------------------------------------------------------
    void push(const float* in) { news.emplace_back(); std::copy(in, in + N, news.back().begin()); if (news.size() > 14) news.erase(news.begin()); }
    // News comes about 64 times a second and not evenly. The picture runs a little behind it on a clock of its own, so the motion is even.
    void follow(double dt) {
        const auto gap = [](double a, double b) { double d = std::fmod(a - b, 8.0); return d > 4 ? d - 8 : d < -4 ? d + 8 : d; };      // seconds of the engine's own time, which starts again after eight
        const std::array<float, N>& z = news.back(); const double p = z[24], lag = 0.028 * p; at += dt * p; const double off = gap(z[0] - lag, at); if (std::fabs(off) > 0.12 * std::max(p, 0.02)) at += off; else at += off * (1 - std::exp(-dt * 5)); at = mod(at, 8);
        size_t k = news.size() - 1; while (k > 0 && gap(news[k - 1][0], at) >= 0) --k; const auto& b = news[k]; const auto& a = news[k ? k - 1 : 0]; const double span = gap(b[0], a[0]), t = span > 1e-9 ? clampd(gap(at, a[0]) / span, 0, 1) : 1;
        for (int i = 0; i < N; ++i) now[i] = static_cast<float>(mix(a[i], b[i], t));
        // The angle goes round, more than once between two pieces of news when the engine is fast.
        const double speed = (a[2] + b[2]) * 3, turns = std::round((speed * span - (b[4] - a[4])) / 720), was = after; after = mod(a[4] + (b[4] - a[4] + turns * 720) * t, 720); moved = mod(after - was, 720); if (moved > 700) moved = 0;
        if (t < 1 && b[10] < a[10]) for (int i : {9, 10, 11, 12, 13, 14}) now[i] = t < 0.5 ? a[i] : b[i];                         // a new charge: nothing in between
        load += (now[22] - load) * (1 - std::exp(-dt * 6));
    }
    double scope(int row, double a) const { const double f = mod(a, 720) / 720 * Engine::SCOPE - 0.5; const int i = static_cast<int>(std::floor(f)); const auto g = [&](int k) { return static_cast<double>(now[Host::SCOPE_AT + row * Engine::SCOPE + (k + Engine::SCOPE) % Engine::SCOPE]); }; return mix(g(i), g(i + 1), f - i); }

    // How slow, and how fast it turns. Each page takes its time over its own part of the cycle, and hurries through the rest.
    void steer(double dt) {
        double from = 0, to = 0, slow = 60, quick = 620;                  // degrees of the crank a second, on the screen
        switch (page) {
            case Title: from = 340; to = 1000; slow = 120; quick = 190; break; case Intake: from = 335; to = 575; slow = 70; break; case Squeeze: from = 560; to = 705; slow = 46; break;
            case Fire: from = 685; to = 800; slow = 36; break; case Open: from = 112; to = 330; slow = 48; break; case Pipe: from = 100; to = 420; slow = 36; break;
            case Note: pace = 1; hold = since < 3.5 ? 150 : 150 * std::pow(TOP / 150, clampd((since - 3.5) / 9, 0, 1)); return;
            default: pace = 1; hold = 0; return;
        }
        const double x = mod(after - from, 720), len = to - from, in = x < len ? 1 : std::max(clampd(1 - (720 - x) / 40, 0, 1), clampd(1 - (x - len) / 40, 0, 1)); hold = SLOW;
        const double want = clampd(mix(quick, slow, in) / (6 * SLOW), 0.004, 1); if (pace > 0.2) pace = want; pace += (want - pace) * (1 - std::exp(-dt * 14));
    }

    // ---- drawing ----------------------------------------------------------------------------------------------------------
    // U: on a big sheet everything is larger, the words too.
    void add(std::initializer_list<double> l) { for (double d : l) v.push_back(static_cast<float>(d)); }
    void path(int op, const std::vector<Pt>& p, double width, Rgb c, double a) { if (p.size() < 2 || a <= 0.004) return; add({static_cast<double>(op), width * U, c.r, c.g, c.b, a, static_cast<double>(p.size())}); for (const Pt& q : p) { v.push_back(static_cast<float>(q.x * U)); v.push_back(static_cast<float>(q.y * U)); } }
    void line(const std::vector<Pt>& p, double width, Rgb c, double a = 1) { path(1, p, width, c, a); }
    void shape(const std::vector<Pt>& p, Rgb c, double a = 1) { path(2, p, 0, c, a); }
    void box(double x, double y, double w, double h, Rgb c, double a = 1) { if (w > 0 && h > 0 && a > 0.004) add({3, x * U, y * U, w * U, h * U, c.r, c.g, c.b, a}); }
    void glow(double x, double y, double r, Rgb c, double a) { if (r > 0.5 && a > 0.004) add({5, x * U, y * U, r * U, c.r, c.g, c.b, std::min(1.0, a)}); }
    void disc(double x, double y, double r, Rgb c, double a = 1) { if (r > 0.1 && a > 0.004) add({6, x * U, y * U, r * U, c.r, c.g, c.b, std::min(1.0, a)}); }
    void words(const std::string& t, double x, double y, double size, int align, Rgb c, double a = 1) { add({4, x * U, y * U, size * U, static_cast<double>(align), c.r, c.g, c.b, a, static_cast<double>(t.size())}); for (unsigned char q : t) v.push_back(q); }
    static constexpr Rgb CHALK{0.933, 0.922, 0.886}, SOFT{0.70, 0.75, 0.76}, QUIET{0.545, 0.608, 0.627}, RULE{0.29, 0.353, 0.376}, IRON{0.133, 0.169, 0.184}, IRON2{0.212, 0.263, 0.282}, FLOOR{0.059, 0.075, 0.082}, COLD{0.561, 0.765, 0.851};
    static Rgb blend(Rgb a, Rgb b, double t) { return {mix(a.r, b.r, t), mix(a.g, b.g, t), mix(a.b, b.b, t)}; }
    static Rgb hot(double t) { static const Rgb k[] = {{0, 0, 0}, {0.16, 0.02, 0.01}, {0.52, 0.09, 0.03}, {0.86, 0.24, 0.06}, {1, 0.48, 0.13}, {1, 0.74, 0.34}, {1, 0.95, 0.82}}; const double x = clampd(t, 0, 1) * 6; const int i = std::min(5, static_cast<int>(x)); return blend(k[i], k[i + 1], x - i); }
    static std::string fixed(double x, int d) { char t[40]; std::snprintf(t, sizeof t, "%.*f", d, x); std::string s = t; const size_t dot = s.find('.'); for (int i = static_cast<int>(dot == std::string::npos ? s.size() : dot) - 3; i > (x < 0 ? 1 : 0); i -= 3) s.insert(i, ","); return s; }

    // ---- the cylinder, cut open ----------------------------------------------------------------------------------------
    // Everything in bores: x from the middle, y down from the edge of the head. The roof is as high as the clearance volume asks for.
    double cx = 0, cy = 0, k = 1;
    Pt P(double x, double y) const { return {cx + x * k, cy + y * k}; }
    std::vector<Pt> all(std::initializer_list<Pt> l) const { std::vector<Pt> o; for (const Pt& q : l) o.push_back(P(q.x, q.y)); return o; }
    double stroke() const { return 1 / spec().boreStroke; }
    double roof() const { return clampd(2 * stroke() / (spec().compression - 1) * 0.92, 0.10, 0.34); }
    double crown(double a) const { const double r = stroke() / 2, l = stroke() * spec().rodRatio, t = a * PI / 180; return r + l - r * std::cos(t) - std::sqrt(l * l - std::pow(r * std::sin(t), 2)) + 0.012; }      // how far down the piston is
    // How far it is from the plug to the wall, the roof or the piston, in this direction.
    double reach(double c, double s, double y0, double py) const {
        double d = 9; const double R = roof(); if (c > 1e-6) d = std::min(d, 0.5 / c); if (c < -1e-6) d = std::min(d, -0.5 / c); if (s > 1e-6) d = std::min(d, (py - y0) / s);
        for (int q : {-1, 1}) { const double den = s - 2 * R * q * c; if (den < -1e-6) d = std::min(d, (-R - y0) / den); }          // the roof: y = -R + 2R|x|
        return std::max(0.0, d);
    }
    static Rgb gasColour(double T, double fresh, double& a) {       // cool air is blue and fades as it is squeezed hot; burnt gas glows
        if (fresh > 0.5) { const double w = smooth01((T - 363) / 210); a = mix(0.34, 0.10, w); return blend(COLD, QUIET, w); }
        const double t = clampd((T - 500) / 2100, 0, 1); a = 0.18 + 0.72 * t; return hot(0.30 + 0.62 * std::pow(t, 0.7));
    }
    void cylinder(double x, double y, double w, double h) {
        const double S = stroke(), R = roof(), r = S / 2, rod = S * spec().rodRatio, up = R + 0.80, down = S + 0.72, tall = up + down; const bool title = page == Title;
        k = std::min(h * 0.97 / tall, w * 0.94 / 2.5); cx = x + w / 2; cy = y + (h - tall * k) / 2 + up * k;
        const double a = after, py = crown(a), T = now[6], xb = now[10], fresh = now[9], ex = now[15], in = now[16], bar = now[5]; const bool fired = a < 340 || now[11] > 0.5, burning = xb > 0.004 && (a > 640 || a < 120) && xb < 0.9995;
        const double tilt = std::atan(2 * R), ct = std::cos(tilt), st = std::sin(tilt), lift = 0.17, wide = 0.30, vx = 0.245, vy = -R + 2 * R * vx;

        // the ways in and out
        const double hotPipe = clampd(0.28 + 0.4 * load, 0, 0.7);
        for (int q : {-1, 1}) {
            const bool out = q > 0; std::vector<Pt> A, B; for (int i = 0; i <= 14; ++i) { const double t = i / 14.0; Pt m; double half, nx, ny; way(q, t, m, half, nx, ny); A.push_back(P(m.x + nx * half, m.y + ny * half)); B.insert(B.begin(), P(m.x - nx * half, m.y - ny * half)); }
            std::vector<Pt> all2 = A; all2.insert(all2.end(), B.begin(), B.end()); shape(all2, FLOOR); double p = out ? (now[Host::OUT_AT] + now[Host::BACK_AT]) / 60 : 0;
            if (out) { shape(all2, hot(hotPipe), 0.28 + 0.4 * clampd(p, 0, 1)); } else shape(all2, COLD, 0.13 + 0.12 * in);
            line(A, 2, SOFT, 0.75); line(B, 2, SOFT, 0.75);
        }
        // block, liner and roof
        for (int q : {-1, 1}) { shape(all({{q * 0.5, 0}, {q * 0.60, 0}, {q * 0.60, S + 0.42}, {q * 0.5, S + 0.42}}), IRON2); line(all({{q * 0.5, 0}, {q * 0.5, S + 0.42}}), 2, CHALK, 0.9); for (int i = 0; i < 4; ++i) shape(all({{q * 0.64, 0.10 + i * S * 0.25}, {q * 0.72, 0.10 + i * S * 0.25}, {q * 0.72, 0.10 + i * S * 0.25 + S * 0.17}, {q * 0.64, 0.10 + i * S * 0.25 + S * 0.17}}), IRON); }

        // the gas
        const std::vector<Pt> room = all({{-0.5, 0}, {0, -R}, {0.5, 0}, {0.5, py}, {-0.5, py}}); shape(room, FLOOR);
        double alpha; Rgb gas = gasColour(T, fired && !burning && xb > 0.5 ? 0 : fresh, alpha);
        if (a > 335 && !burning) { const double old = clampd(1 - now[9], 0, 1); double b; const Rgb burnt = gasColour(std::max(700.0, T), 0, b), cool = gasColour(T, 1, alpha); gas = blend(cool, burnt, old * 0.5 * clampd((640 - a) / 100, 0, 1)); alpha = mix(alpha, 0.3, old * 0.5 * clampd((640 - a) / 100, 0, 1)); }
        if (!burning) { front = 9; shape(room, gas, alpha); }
        else flame(room, py, T, xb);
        specks(py, a, in, ex, burning || (fired && a < 340));
        if (burning) { const double hard = clampd(bar / 45, 0.15, 1) * std::sin(PI * clampd(xb, 0.05, 1)); glow(cx, cy + (py * 0.4 - R * 0.4) * k, k * (0.6 + 0.65 * hard), hot(0.72), 0.34 * hard); }

        // piston, rod and crank
        const double pin = py + 0.36, ang = a * PI / 180, gx = r * std::sin(ang), gy = pin + std::sqrt(rod * rod - gx * gx);
        { const double low = S + 0.72, t = clampd((low - pin) / std::max(0.1, gy - pin), 0, 1), ex2 = gx * t; line({P(0, pin), P(ex2, std::min(low, gy))}, 0.13 * k, IRON2); line({P(0, pin), P(ex2, std::min(low, gy))}, 0.075 * k, QUIET, 0.8); }
        const double heat = page == Title || page >= Fire ? 0.16 * clampd((T - 800) / 1700, 0, 1) : 0;
        shape(all({{-0.485, py}, {0.485, py}, {0.485, py + 0.50}, {0.33, py + 0.50}, {0.27, py + 0.30}, {-0.27, py + 0.30}, {-0.33, py + 0.50}, {-0.485, py + 0.50}}), blend({0.40, 0.46, 0.48}, hot(0.6), heat)); line(all({{-0.485, py}, {0.485, py}}), 2.5, CHALK);
        for (int i = 0; i < 3; ++i) line(all({{-0.485, py + 0.07 + i * 0.055}, {0.485, py + 0.07 + i * 0.055}}), 1.4, FLOOR, 0.8);
        disc(cx, cy + pin * k, 0.075 * k, FLOOR); disc(cx, cy + pin * k, 0.052 * k, SOFT);

        // head: the valves on their slopes, and the plug between them
        line(all({{-0.5, 0}, {-vx - wide / 2 * ct, -R + 2 * R * (vx + wide / 2 * ct)}}), 2, CHALK, 0.9); line(all({{0.5, 0}, {vx + wide / 2 * ct, -R + 2 * R * (vx + wide / 2 * ct)}}), 2, CHALK, 0.9); line(all({{-vx + wide / 2 * ct, -R + 2 * R * (vx - wide / 2 * ct)}, {0, -R}, {vx - wide / 2 * ct, -R + 2 * R * (vx - wide / 2 * ct)}}), 2, CHALK, 0.9);
        for (int q : {-1, 1}) {
            const double o = (q > 0 ? ex : in) * lift, dx = -q * st * o, dy = ct * o, mx = q * vx + dx, my = vy + dy, ax = ct, ay = q * st, ux = q * st, uy = -ct;      // along the face, and up the stem
            const Rgb c = q > 0 ? blend(SOFT, hot(0.62), 0.35 + 0.4 * load) : SOFT; const auto pt = [&](double f, double s) { return P(mx + ax * f + ux * s, my + ay * f + uy * s); };
            shape({pt(-wide / 2, 0), pt(wide / 2, 0), pt(wide / 2 - 0.015, 0.03), pt(0.028, 0.13), pt(0.028, 0.70), pt(-0.028, 0.70), pt(-0.028, 0.13), pt(-wide / 2 + 0.015, 0.03)}, c); line({pt(-0.075, 0.70), pt(0.075, 0.70)}, 0.045 * k, CHALK);
            for (int i = 0; i < 4; ++i) { const double z = 0.42 + 0.25 * (i + 0.5) / 4; line({pt(-0.07, z), pt(0.07, z + 0.035)}, 1.6, QUIET); }
        }
        shape(all({{-0.035, -R - 0.30}, {0.035, -R - 0.30}, {0.035, -R - 0.02}, {-0.035, -R - 0.02}}), IRON2); shape(all({{-0.05, -R - 0.62}, {0.05, -R - 0.62}, {0.05, -R - 0.28}, {-0.05, -R - 0.28}}), CHALK); line(all({{0, -R - 0.03}, {0, -R + 0.025}}), 2, CHALK); line(all({{0.035, -R - 0.02}, {0.035, -R + 0.05}, {0, -R + 0.05}}), 1.6, SOFT);

        // the spark, when this charge is lit
        const double lit = mod(a - now[12] + 360, 720) - 360;
        if (lit > -3 && lit < 11 && fresh + xb > 0.02) {
            const double s = 1 - std::fabs(lit - 1) / 11, X = cx, Y = cy + (-R + 0.035) * k; glow(X, Y, k * 0.42 * s, {0.74, 0.70, 1}, 0.8 * s); glow(X, Y, k * 0.13, {1, 1, 1}, s);
            for (int i = 0; i < 6; ++i) { const double q = roll() * 2 * PI, l = k * (0.05 + 0.13 * roll()) * s; line({{X, Y}, {X + std::cos(q) * l * 0.5 + (roll() - 0.5) * 5, Y + std::sin(q) * l * 0.5 + (roll() - 0.5) * 5}, {X + std::cos(q) * l, Y + std::fabs(std::sin(q)) * l}}, 1.4, {0.86, 0.84, 1}, 0.9); }
        }
        if (title) return;
        const double small = clampd(k * 0.075, 12, 14); Pt m; double half, nx, ny; way(1, 1, m, half, nx, ny); const double Y = P(0, m.y + half).y + small + 5; words("intake", P(-1.20, 0).x, Y, small, -1, COLD); words("exhaust", P(1.20, 0).x, Y, small, 1, hot(0.68));
    }
    // The middle of the intake (-1) or exhaust (1) port, t from the valve outwards.
    void way(int q, double t, Pt& m, double& half, double& nx, double& ny) const {
        const double R = roof(), x0 = 0.245, y0 = -R + 2 * R * x0 - 0.015, tilt = std::atan(2 * R), x1 = x0 + std::sin(tilt) * 0.34, y1 = y0 - std::cos(tilt) * 0.34, x2 = 1.25, y2 = y1 - 0.06, u = 1 - t;
        m = {q * (u * u * x0 + 2 * u * t * x1 + t * t * x2), u * u * y0 + 2 * u * t * y1 + t * t * y2}; double dx = q * (2 * u * (x1 - x0) + 2 * t * (x2 - x1)), dy = 2 * u * (y1 - y0) + 2 * t * (y2 - y1); const double l = std::sqrt(dx * dx + dy * dy); nx = -dy / l; ny = dx / l; half = 0.125 + 0.01 * t;
    }
    // The flame starts at the plug and eats its way out. Burnt gas is about three and a half times thinner than what it has not reached, so a tenth of the charge fills a quarter of the space.
    void flame(const std::vector<Pt>& room, double py, double T, double xb) {
        double al; const Rgb ahead = gasColour(std::min(T, 800.0), 1, al); shape(room, ahead, al); const double y0 = -roof() + 0.04, part = xb / (xb + (1 - xb) / 3.5), seed = std::floor(now[14] * 0.1); constexpr int M = 72;
        double d[M], area = 0; for (int i = 0; i < M; ++i) { const double q = i * 2 * PI / M; d[i] = reach(std::cos(q), std::sin(q), y0, py); area += d[i] * d[i] * PI / M; }
        const auto within = [&](double rad) { double s = 0; for (double x : d) s += std::pow(std::min(rad, x), 2) * PI / M; return s; }; double lo = 0, hi = 3; for (int i = 0; i < 18; ++i) { const double m = (lo + hi) / 2; if (within(m) < part * area) lo = m; else hi = m; } const double rad = front = hi;
        const double t = clampd((T - 700) / 1900, 0, 1); const struct { double size, heat, a; } skins[] = {{1.16, 0, 0.55}, {1.10, 0.50, 0.45}, {1.0, 0.64, 0.85}, {0.80, 0.78, 0.75}, {0.55, 0.92, 0.75}};
        for (const auto& s : skins) {
            std::vector<Pt> o; for (int i = 0; i < M; ++i) {
                const double q = i * 2 * PI / M, w = 1 + 0.13 * std::sin(q * 5 + time * 5.1 + seed) + 0.10 * std::sin(q * 9 - time * 7.3 + seed * 2.1) + 0.07 * std::sin(q * 17 + time * 11 + s.size * 9) + 0.05 * std::sin(q * 29 - time * 13);
                const double l = std::min(rad * s.size * w, d[i] * (s.size > 0.95 ? 1 : 0.30 + 0.70 * s.size * w)); o.push_back(P(std::cos(q) * l, y0 + std::sin(q) * l));
            }
            shape(o, s.heat > 0 ? hot(s.heat * (0.72 + 0.28 * t)) : Rgb{0.10, 0.30, 0.85}, s.heat > 0 ? s.a : s.a * (1 - xb));      // the front itself burns blue, as in the engine's own drawing (GAS in gl.js)
        }
        glow(cx, cy + (y0 + py * 0.25) * k, std::max(0.12, std::min(rad, 0.55)) * k * 0.8, {1, 0.96, 0.86}, 0.75 * t * (1 - 0.6 * xb));
    }
    // Specks carried along by the gas, as many as there is mass. They move by the crank, so in slow motion they are slow too.
    void specks(double py, double a, double in, double ex, bool burnt) {
        const double step = clampd(moved, 0, 60), full = 74; int inside = 0; for (const Bit& b : bits) inside += b.where == 1;
        const double most = std::max(1.0, spec().litres / count * 1e6 * 1.19e-3 * (1 + now[19])), want = clampd(now[8] / most, 0.05, 1.4) * full; if (bits.empty()) { shown = py; for (int i = 0; i < static_cast<int>(want); ++i) bits.push_back({roll() - 0.5, roll() * std::max(0.02, py), 0, 0, burnt ? 1.0 : 0.0, 1, 1}); }
        if (in > 0.01 && a > 330) { double due = step * 0.80 * std::sqrt(in); while (due > roll() && bits.size() < 190) { due -= 1; bits.push_back({0, 0, 0, 0, 0, 1 + roll() * 0.35, 0}); bits.back().vx = roll() * 2 - 1; } }
        const double push = clampd(now[17] / 60, 0, 6); const double drop = shown > 0 ? (py - shown) : 0; const bool jump = std::fabs(drop) > 0.4; const double from = std::max(0.02, shown); shown = py; const double R = roof();
        size_t n = 0;
        for (Bit& b : bits) {
            if (b.where == 0) { b.life -= step * 0.022 * (0.4 + in) * (0.8 + 0.4 * std::fabs(b.vx)); if (b.life <= 0) { const double t = b.vx; b.where = 1; const double e = in * 0.17; const int s = t < 0 ? -1 : 1; b.x = -0.245 + s * 0.16; b.y = -R + 2 * R * std::fabs(b.x) + 0.02 + e * 0.6; b.vx = s * (0.004 + 0.009 * roll()) + 0.004; b.vy = 0.010 + 0.018 * roll(); } }
            else if (b.where == 1) {
                if (!jump && b.y > 0) b.y *= py / from;
                const double shake = 0.0035 * std::sqrt(step) * (burnt ? 1.8 : 1); b.vx += (roll() - 0.5) * shake; b.vy += (roll() - 0.5) * shake; const double calm = std::exp(-step * 0.009); b.vx *= calm; b.vy *= calm; b.x += b.vx * step; b.y += b.vy * step;
                if (burnt && std::hypot(b.x, b.y + R - 0.04) < front) b.warm += (1 - b.warm) * std::min(1.0, step * 0.25);       // lit when the flame gets there
                if (ex > 0.01 && a > 90 && a < 420) { const double dx = 0.245 - b.x, dy = -R * 0.5 - b.y, l = std::sqrt(dx * dx + dy * dy) + 0.05, pull = step * (0.0010 + 0.0028 * push) * std::sqrt(ex) / l; b.x += dx * std::min(1.0, pull * 2.2); b.y += dy * std::min(1.0, pull * 2.2); if (l < 0.20 && b.x > 0.08) { b.where = 2; b.life = 0; b.vx = roll() * 2 - 1; b.warm = 1; } }
                if (std::fabs(b.x) > 0.48) { b.x = clampd(b.x, -0.48, 0.48); b.vx = -b.vx * 0.7; } const double top = -R + 2 * R * std::fabs(b.x) + 0.012; if (b.y < top) { b.y = top; b.vy = std::fabs(b.vy); } if (b.y > py - 0.012) { b.y = std::max(top, py - 0.012); b.vy = -std::fabs(b.vy) * 0.6; }
            } else { b.life += step * (0.0035 + 0.0050 * push); if (b.life > 1) continue; }
            bits[n++] = b;
        }
        bits.resize(n); int over = inside - static_cast<int>(want * 1.25 + 4); for (size_t i = 0; over > 0 && i < bits.size();) if (bits[i].where == 1) { bits[i] = bits.back(); bits.pop_back(); --over; } else ++i;
        if (a > 340 && a < 640) for (Bit& b : bits) if (b.where == 1) b.warm *= std::exp(-step * 0.02);
        const double T = now[6], press = smooth01((T - 363) / 210), size = std::max(1.3, k * 0.0105);
        for (const Bit& b : bits) {
            if (b.where == 1) { const Rgb c = b.warm > 0.5 ? hot(0.42 + 0.5 * clampd((T - 700) / 1800, 0, 1)) : blend(COLD, {0.75, 0.78, 0.78}, press); const Pt p = P(b.x, b.y); disc(p.x, p.y, size, c, b.warm > 0.5 ? 0.85 : mix(0.95, 0.35, press)); }
            else { const int q = b.where ? 1 : -1; const double t = clampd(b.life, 0, 1); Pt m; double half, nx, ny; way(q, t, m, half, nx, ny); const double o = b.vx * half * 0.8, len = 0.05; const Pt p = P(m.x + nx * o, m.y + ny * o), e = P(m.x + nx * o + ny * len, m.y + ny * o - nx * len); line({p, e}, size * 1.5, q > 0 ? hot(0.80 - 0.28 * t) : COLD, q > 0 ? 0.95 : clampd((1.0 - t) * 3 + 0.35, 0, 0.95)); }
        }
    }

    // ---- what the simulation says about it -----------------------------------------------------------------------------
    // Three numbers, and the pressure through the whole cycle with this page's part of it lit.
    void readings(double x, double y, double w, double h) {
        const double T = now[6]; const std::string C = " \xC2\xB0" "C"; std::string val[3], name[3];
        val[0] = fixed(now[5], now[5] < 9.95 ? 1 : 0) + " bar"; name[0] = "pressure"; val[1] = fixed(std::round((T - 273) / 10) * 10, 0) + C; name[1] = "temperature";
        switch (page) {
            case Intake: val[2] = fixed(now[8] * now[9], 0) + " mg"; name[2] = "fresh air inside"; break; case Squeeze: val[2] = fixed(now[7], 0) + " cc"; name[2] = "space left"; break;
            case Fire: val[2] = fixed(after < 340 || now[11] > 0.5 ? clampd(now[10], 0, 1) * 100 : 0, 0) + "%"; name[2] = "burnt"; break; default: val[2] = fixed(std::max(0.0f, now[17]), 0) + " l/s"; name[2] = "out of the valve"; break;
        }
        const bool slim = w < 250 && h > 150; const double big = clampd(w * 0.062, 17, 26), top = slim ? 3 * big + 26 : big + 20; for (int i = 0; i < 3; ++i) if (slim) { const double Y = y + (big + 5) * i + big * 0.8; words(val[i], x, Y, big, -1, CHALK); words(name[i], x + w, Y, 12, 1, QUIET); } else { const double X = x + w * i / 3; words(val[i], X, y + big * 0.8, big, -1, CHALK); words(name[i], X, y + big * 0.8 + 16, 12, -1, QUIET); }
        static const double part[][2] = {{0, 720}, {360, 588}, {560, 720}, {690, 800}, {120, 360}}; const double from = part[std::min(page, 4)][0], to = part[std::min(page, 4)][1];
        const bool flow = page == Open; words(flow ? (slim ? "flow at the valve" : "flow through the exhaust valve") : "pressure in the cylinder", flow ? x : x + w, y + top + 12, 12, flow ? -1 : 1, QUIET);
        const double under = slim && !flow ? 18 : 0; curve(flow, x, y + top + under, w, std::max(30.0, std::min(h - top, 230.0)) - 18 - under, flow, from, to, true); static const char* const strokes[] = {"in", "squeeze", "burn", "out"}; const double Y = y + top + std::max(30.0, std::min(h - top, 230.0)) - 3;
        for (int i = 0; i < 4; ++i) words(strokes[i], x + w * (i + 0.5) / 4, Y, 12, 0, i == (page == Intake ? 0 : page == Squeeze ? 1 : page == Fire ? 2 : 3) ? CHALK : QUIET);
    }
    // One of the five curves. Left is the start of the intake stroke, so a cycle reads from air to exhaust.
    void curve(int row, double x, double y, double w, double h, double both, double from, double to, bool marks) {
        double top = 1e-6; for (int i = 0; i < Engine::SCOPE; ++i) top = std::max(top, std::fabs(static_cast<double>(now[Host::SCOPE_AT + row * Engine::SCOPE + i]))); double& m = peak[row]; m = m <= 0 || std::fabs(std::log(m / top)) > 3 ? top : m + (top - m) * (top > m ? 0.35 : 0.03); const double M = std::max(m * 1.06, row ? 1e-9 : 8.0);
        const auto Y = [&](double q) { return both > 0 ? y + h / 2 - clampd(q / M, -1, 1) * h / 2 : y + h - std::pow(clampd(q / M, 0, 1), row ? 1 : 0.62) * h; }; const double base = both > 0 ? y + h / 2 : y + h; constexpr int n = 180;
        if (marks) { for (int i = 0; i <= 4; ++i) box(x + w * i / 4 - 0.5, y, 1, h, RULE, 0.5); }
        box(x, base, w, 1, RULE, 0.8);
        std::vector<Pt> lit, line0; const double shift = 360; for (int i = 0; i <= n; ++i) {
            const double a = i * 720.0 / n + shift, X = x + w * i / n, q = Y(scope(row, i == n ? a - 1 : a)); line0.push_back({X, q}); const double b = i == n ? 359.9 : mod(a, 720); if (to - from < 719 && (to <= 720 ? b >= from && b < to : b >= from || b <= to - 720)) lit.push_back({X, q});
        }
        line(line0, to - from < 719 ? 1.6 : 2, to - from < 719 ? QUIET : row == 4 ? CHALK : hot(0.78 - row * 0.07), 0.95);
        if (lit.size() > 2) { std::vector<Pt> s = lit; const bool cold = page == Intake; const Rgb c = cold ? COLD : page == Squeeze ? CHALK : hot(0.70); s.push_back({lit.back().x, base}); s.push_back({lit.front().x, base}); shape(s, c, 0.22); line(lit, 2.8, c); }
        const double here = mod(after - shift, 720) / 720, X = x + w * here, q = Y(row ? scope(row, after) : pace < 0.2 ? now[5] : scope(0, after)); if (pace < 0.2) { box(X - 0.5, y, 1, h, CHALK, 0.25); disc(X, q, 4.5, CHALK); }
    }
    double peak[5]{};

    // ---- the pipe from the valve to the open end --------------------------------------------------------------------------
    void wholePipe(double dt) {
        const double x0 = clampd(W * 0.04, 14, 60), x1 = W - clampd(W * 0.05, 18, 70), w = x1 - x0, first = now[26]; const int ns = static_cast<int>(now[21]); double whole = first, widest = first > 0 ? now[27] : 0.04; for (int i = 0; i < ns; ++i) { whole += now[Host::SEC_AT + i * 3]; widest = std::max(widest, static_cast<double>(now[Host::SEC_AT + i * 3 + 1])); }
        if (whole < 0.01) return;
        const double fat = std::min(H * 0.17, 64.0) / widest, y = std::max(std::min(H * 0.32, 78 + widest * fat / 2), 44 + widest * fat / 2);
        double strongest = 1; for (int i = 0; i < Host::WAVES * 2; ++i) strongest = std::max(strongest, std::fabs(static_cast<double>(now[Host::OUT_AT + i]))); most += (std::max(strongest, 8.0) - most) * (strongest > most ? 0.4 : 0.012);
        const auto wave = [&](int at0, double u) { const double f = clampd(u * Host::WAVES - 0.5, 0, Host::WAVES - 1.001); const int i = static_cast<int>(f); const double q = mix(now[at0 + i], now[at0 + i + 1], f - i) / most; return q < 0 ? -std::pow(-q, 0.6) : std::pow(q, 0.6); };      // the faint ones lifted, or only the burst itself would show
        // Each part as wide as it is, its glow the pressure at that place.
        double at0 = 0, named = -1e9; for (int i = -1; i < ns; ++i) {
            const double len = i < 0 ? first : now[Host::SEC_AT + i * 3], dia = i < 0 ? now[27] : now[Host::SEC_AT + i * 3 + 1], X = x0 + at0 / whole * w, L = len / whole * w, half = std::max(5.0, dia * fat / 2); const int part = i < 0 ? 0 : static_cast<int>(now[Host::SEC_AT + i * 3 + 2]);
            box(X, y - half, L, half * 2, IRON); const int cells = std::max(1, static_cast<int>(L / 3.5)); for (int c = 0; c < cells; ++c) { const double u = (at0 + len * (c + 0.5) / cells) / whole, p = wave(Host::OUT_AT, u) + wave(Host::BACK_AT, u); if (p > 0.03) box(X + L * c / cells, y - half, L / cells + 0.6, half * 2, hot(0.34 + 0.56 * std::pow(clampd(p, 0, 1), 0.8)), clampd(0.25 + p, 0, 1)); else if (p < -0.03) box(X + L * c / cells, y - half, L / cells + 0.6, half * 2, COLD, clampd(-p * 0.9, 0, 0.6)); }
            line({{X, y - half}, {X + L, y - half}}, 1.8, SOFT, 0.85); line({{X, y + half}, {X + L, y + half}}, 1.8, SOFT, 0.85);
            double before = half; if (i >= 0) before = std::max(5.0, (i ? now[Host::SEC_AT + i * 3 - 2] : now[27]) * fat / 2); if (std::fabs(before - half) > 0.5) for (int q : {-1, 1}) line({{X, y + q * before}, {X, y + q * half}}, 1.8, SOFT, 0.85);
            if (part == static_cast<int>(Part::Muffler) || part == static_cast<int>(Part::Cat) || part == static_cast<int>(Part::Turbo)) { const double mid = clampd(X + L / 2, x0 + 26, x1 - 26); const bool under = mid - named < 58; if (!under) named = mid; words(part == static_cast<int>(Part::Muffler) ? "muffler" : part == static_cast<int>(Part::Cat) ? "catalyst" : "turbo", mid, under ? y + half + 17 : y - half - 8, 12, 0, QUIET); }
            at0 += len;
        }
        // The valve that lets it go, and what escapes at the other end.
        const double open = now[15]; words("exhaust valve", x0, y - widest * fat / 2 - (H > 300 ? 34 : 24), 12, -1, open > 0.02 ? hot(0.72) : QUIET); box(x0 - 7, y - 14 - open * 10, 4, 28, open > 0.02 ? hot(0.72) : SOFT); const double tip = std::fabs(wave(Host::OUT_AT, 1)); glow(x1 + 4, y, 16 + 44 * clampd(tip, 0, 1), hot(0.6), 0.6 * clampd(tip * 1.5, 0, 1)); if (W * U > 300) words("tailpipe", x1, y - widest * fat / 2 - (H > 300 ? 34 : 24), 12, 1, QUIET);
        ripples(x1 + 6, y, tip, dt);
        // Both waves, one above the other.
        const double gy = y + widest * fat / 2 + H * 0.06, gh = H - gy - 26, half = gh / 2; std::vector<Pt> out, back; for (int i = 0; i <= 120; ++i) { const double u = i / 120.0; out.push_back({x0 + u * w, gy + half - clampd(wave(Host::OUT_AT, u), -1, 1) * half}); back.push_back({x0 + u * w, gy + half - clampd(wave(Host::BACK_AT, u), -1, 1) * half}); }
        box(x0, gy + half, w, 1, RULE); line(back, 2.2, COLD, 0.95); line(out, 2.8, hot(0.70)); words("going out \xE2\x86\x92", x0, H - 6, 13, -1, hot(0.70)); words("\xE2\x86\x90 coming back", x0 + 92, H - 6, 13, -1, COLD); if (W * U > 300) words(fixed(whole, 1) + " m at " + fixed(std::round(now[20] / 10) * 10, 0) + " m/s", x1, H - 6, 13, 1, SOFT);
    }
    double most = 10; struct Ring { double r, a; }; std::vector<Ring> rings; double quiet = 0;
    void ripples(double x, double y, double loud, double dt) { quiet -= dt; if (loud > 0.10 && quiet <= 0) { rings.push_back({6, clampd(loud * 3, 0.3, 0.9)}); quiet = 0.22; } size_t n = 0; for (Ring& q : rings) { q.r += dt * 60; q.a -= dt * 0.8; if (q.a <= 0) continue; std::vector<Pt> p; for (int i = -5; i <= 5; ++i) p.push_back({x + std::cos(i * 0.16) * q.r, y + std::sin(i * 0.16) * q.r}); line(p, 2, CHALK, q.a); rings[n++] = q; } rings.resize(n); }

    // ---- all cylinders, and the wave you hear --------------------------------------------------------------------------------
    // Where each piston is now, whatever the speed. A cylinder lights up as it fires.
    void together() {
        const EngineSpec& s = spec(); const double gap = clampd(W * 0.012, 4, 14), room = std::min(W * 0.94, count * H * 0.30), cw = std::min((room - gap * (count - 1)) / count, 74.0), whole = cw * count + gap * (count - 1), x0 = (W - whole) / 2, top = H * 0.05 + 8, ch = std::min(H * 0.38, cw * (stroke() + 0.9) * 1.25), rpm = now[2], hz = rpm / 120 * count;
        std::vector<int> row(count); for (int i = 0; i < count; ++i) row[i] = i; std::sort(row.begin(), row.end(), [&](int a, int b) { return s.order.empty() ? a < b : s.order[a] < s.order[b]; });
        const double meet = top + ch + H * 0.12; for (int j = 0; j < count; ++j) {
            const int i = row[j]; const double a = mod(after - (s.cyl[i].fireDeg - s.cyl[0].fireDeg), 720), x = x0 + j * (cw + gap), lid = top + ch * 0.12, travel = ch * 0.52, py = lid + ch * 0.05 + crown(a) / stroke() * travel; const double fire = a < 150 ? std::exp(-a / 55) : 0, seen = fire * clampd(std::pow(hz / 12, -0.12), 0.6, 1);
            const double go = a > 125 && a < 380 ? std::sin(PI * std::pow((a - 125) / 255, 0.6)) : 0;
            line({{x + cw / 2, top + ch}, {x + cw / 2, meet - H * 0.05}, {W / 2, meet}}, 7, IRON2); line({{x + cw / 2, top + ch}, {x + cw / 2, meet - H * 0.05}, {W / 2, meet}}, 4.5, hot(0.36 + 0.42 * go), 0.35 + 0.65 * go);
            box(x, lid, cw, ch * 0.88, IRON); double al; const Rgb air = gasColour(a > 360 && a < 560 ? 320 : 700, 1, al); if (a > 360) box(x, lid, cw, py - lid, air, al * 1.4); else box(x, lid, cw, py - lid, hot(0.40 + 0.5 * seen), 0.25 + 0.75 * seen);
            if (seen > 0.05) glow(x + cw / 2, (lid + py) / 2, cw * (0.5 + 0.6 * seen), hot(0.8), 0.75 * seen);
            box(x + 2, py, cw - 4, ch * 0.20, {0.45, 0.51, 0.53}); box(x + 2, py, cw - 4, 2, CHALK); line({{x, lid + ch * 0.88}, {x, lid}, {x + cw, lid}, {x + cw, lid + ch * 0.88}}, 1.8, SOFT); words(std::to_string(s.order.empty() ? i + 1 : s.order[i]), x + cw / 2, lid - 5, 12, 0, seen > 0.3 ? CHALK : QUIET);
        }
        // How many bangs, and what that is to an ear.
        const double big = clampd(H * 0.13, 30, 62), Y = meet + big * 0.95; words(hz < 9.95 ? fixed(hz, 1) : fixed(hz, 0), W / 2 - 6, Y, big, 1, CHALK); words("bangs a second", W / 2 + 4, Y - 13, 14, -1, SOFT); words(hz < 16 ? "you can count them" : hz < 26 ? "they run together" : "a note", W / 2 + 4, Y + 4, 14, -1, hz < 16 ? QUIET : hot(0.70));
        heardWave(W * 0.03, Y + 12, W * 0.94, std::max(24.0, H - Y - 34)); words("what you hear, " + fixed(std::round(rpm / 10) * 10, 0) + " rpm", W * 0.03, H - 5, 12, -1, QUIET);
    }
    void heardWave(double x, double y, double w, double h) { double top = 1e-4; for (int i = 0; i < Engine::SCOPE; ++i) top = std::max(top, std::fabs(static_cast<double>(now[Host::SCOPE_AT + 4 * Engine::SCOPE + i]))); loudest += (top - loudest) * (top > loudest ? 0.4 : 0.03); std::vector<Pt> p; for (int i = 0; i < 360; ++i) p.push_back({x + w * i / 359, y + h / 2 - clampd(scope(4, i * 720.0 / 180) / loudest, -1, 1) * h / 2}); box(x, y + h / 2, w, 1, RULE); line(p, 2, CHALK); }
    double loudest = 0.01;

    // ---- five places in one cycle, from the cylinder to the ear ------------------------------------------------------------------
    void chain() {
        static const char* const name[] = {"Pressure in cylinder 1", "Gas through its exhaust valve", "Pulse at the end of its pipe", "At the tailpipe, all cylinders", "At your ear"}; const double x = clampd(W * 0.03, 8, 30), w = W - 2 * x, head = 46, each = (H - head - 4) / 5, rpm = now[2];
        words(fixed(std::round(rpm / 10) * 10, 0) + " rpm", x, 30, 28, -1, CHALK); words(fixed(rpm / 120 * count, 0) + " bangs a second", x + w, 29, 14, 1, SOFT);
        for (int i = 0; i < 5; ++i) { const double y = head + i * each; words(name[i], x, y + 11, 12, -1, i == 4 ? CHALK : QUIET); curve(i, x, y + 16, w, std::max(8.0, each - 24), i == 0 ? 0 : 1, 0, 720, false); if (i) line({{x + w / 2 - 4, y - 5}, {x + w / 2, y - 1}, {x + w / 2 + 4, y - 5}}, 1.6, QUIET, 0.9); }
    }
    // How slow it is, always in sight, so nobody takes slow motion for the real thing.
    void speed() { if (page >= Note) return; told += (std::log(1 / std::max(now[24], 0.004f)) - told) * 0.12; const double n = std::exp(told), r = n > 100 ? 50 : 10; words(fixed(std::round(n / r) * r, 0) + " times slower", W - 8, 15, 12, 1, QUIET); }
    double told = 4;
};
