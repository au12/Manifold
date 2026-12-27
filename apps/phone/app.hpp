// SPDX-License-Identifier: MIT
// The app behind manifold.h: one Host on the audio thread, one Stage on the screen, and what passes between them.
#pragma once
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include "../../core/host.hpp"
#include "../../core/show.hpp"
#include "film.hpp"
#include "levels.hpp"
#include "manifold.h"
#include "quiz.hpp"
#include "sheet.hpp"
#include "stage.hpp"
#include "voice.hpp"

using Build = std::array<double, MF_BUILD>;
inline Build buildOf(const Own& o) {
    const Parts& p = o.parts; const Tune& t = o.tune; Build b{}; b[P_MANIFOLD] = p.manifold; b[P_CAT] = p.cat; b[P_MID] = p.mid; b[P_MUFFLER] = p.muffler; b[P_EXIT] = p.exit; b[P_VALVE] = p.valve; b[P_METAL] = p.metal; b[P_PIPE] = p.pipe; b[P_TIP] = p.tip; b[P_INTAKE] = p.intake;
    b[P_IDLE] = t.idle; b[P_REDLINE] = t.redline; b[P_BOOST] = t.boost; b[P_SPOOL] = t.spool; b[P_WHISTLE] = t.whistle; b[P_CRACKLE] = t.crackle; b[P_POPLOUD] = t.popLoud; b[P_POPSHARP] = t.popSharp; b[P_POPWINDOW] = t.popWindow; b[P_POPFROM] = t.popFrom;
    b[P_BRAP] = t.brap; b[P_LAUNCH] = t.launch; b[P_LOPE] = t.lope; b[P_FLYWHEEL] = t.flywheel; b[P_FINAL] = t.finalDrive; b[P_BOV] = t.bov; b[P_ANTILAG] = t.antiLag; b[P_SOFTLIMIT] = t.softLimit; b[P_FUELCUT] = t.fuelCut; b[P_WATER] = t.water;
    return b;
}
inline Build stockBuild(const EngineSpec& s) { return buildOf({Parts(), Tune::of(s)}); }
inline Parts partsOf(const Build& b) { const auto i = [&](int k) { return static_cast<int>(b[k]); }; Parts p; p.manifold = i(P_MANIFOLD); p.cat = i(P_CAT); p.mid = i(P_MID); p.muffler = i(P_MUFFLER); p.exit = i(P_EXIT); p.valve = i(P_VALVE); p.metal = i(P_METAL); p.intake = i(P_INTAKE); p.pipe = b[P_PIPE]; p.tip = b[P_TIP]; return p; }
inline void apply(Host& h, const Build& b) { for (int k = P_MANIFOLD; k <= P_INTAKE; ++k) h.set(k, b[k]); for (int k = P_IDLE; k <= P_WATER; ++k) h.set(k, b[k]); h.fit(); h.retune(); }

// Rounded for reading: 6,800.
inline std::string commas(double v) { char t[32]; std::snprintf(t, sizeof t, "%lld", std::llabs(std::llround(v))); std::string s = t; for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) s.insert(i, ","); return std::llround(v) < 0 ? "-" + s : s; }
inline std::string fixed(double v, int d) { char t[32]; std::snprintf(t, sizeof t, "%.*f", d, v); return t; }

// Measures builds on a dyno of its own, in the background, one speed after another.
class Dyno {
public:
    struct Point { double rpm, nm, db; }; using Sheet = std::array<Point, 9>;
    ~Dyno() { { std::lock_guard<std::mutex> l(m); quit = true; } wake.notify_all(); if (worker.joinable()) worker.join(); }
    void ask(int engine, const Build& b) { std::lock_guard<std::mutex> l(m); want = engine; build = b; fresh = true; if (!worker.joinable()) worker = std::thread([this] { work(); }); wake.notify_all(); }
    bool result(int engine, Sheet& a, Sheet& b) { std::lock_guard<std::mutex> l(m); if (done != engine) return false; a = stock; b = now; return true; }
    int runs() { std::lock_guard<std::mutex> l(m); return count; }
private:
    std::thread worker; std::mutex m; std::condition_variable wake; bool quit = false, fresh = false; int want = -1, done = -1, count = 0; Build build{}; Sheet stock{}, now{}; std::map<int, Sheet> known;
    static Sheet run(int e, const Build& b) { auto h = std::make_unique<Host>(); h->select(e, LEVELS[e][0], LEVELS[e][1], LEVELS[e][2], LEVELS[e][3]); apply(*h, b); Sheet s; for (int k = 0; k < 9; ++k) { const double r = b[P_REDLINE] * (0.24 + 0.76 * k / 8); double db = 0; const double nm = h->engine->dyno(r, db); s[k] = {r, nm, db}; } return s; }
    void work() {
        std::unique_lock<std::mutex> l(m);
        while (!quit) {
            wake.wait(l, [&] { return quit || fresh; }); if (quit) return;
            fresh = false; const int e = want; const Build b = build; l.unlock();
            if (!known.count(e)) known[e] = run(e, stockBuild(garage()[e]));
            const Sheet mine = run(e, b); l.lock(); if (!fresh) { stock = known[e]; now = mine; done = e; ++count; }
        }
    }
};

// Writes what you hear to a WAV file without ever making the audio thread wait for the disk.
class Tape {
public:
    ~Tape() { stop(); }
    bool start(const char* path) { stop(); f = std::fopen(path, "wb"); if (!f) return false; std::setvbuf(f, nullptr, _IONBF, 0); if (!head(0)) { std::fclose(f); f = nullptr; return false; } in = out = 0; frames = 0; full = false; on = true; writer = std::thread([this] { while (on) { flush(); std::this_thread::sleep_for(std::chrono::milliseconds(60)); } flush(); }); return true; }
    double stop() { if (!f) return 0; on = false; writer.join(); std::fseek(f, 0, SEEK_SET); head(frames); std::fclose(f); f = nullptr; return frames / 48000.0; }
    void put(const float* a, int n) { if (!on) return; const uint32_t w = in; if (w + n * 2 - out > ROOM) return; for (int i = 0; i < n * 2; ++i) ring[(w + i) % ROOM] = static_cast<int16_t>(std::max(-1.0f, std::min(1.0f, a[i])) * 32767); in = w + n * 2; }
    double seconds() const { return on ? frames / 48000.0 : 0; }
private:
    static constexpr uint32_t ROOM = 1u << 18; std::vector<int16_t> ring = std::vector<int16_t>(ROOM); std::atomic<uint32_t> in{0}, out{0}, frames{0}; std::atomic<bool> on{false}; bool full = false; std::thread writer; FILE* f = nullptr;
    void flush() { while (out != in) { const uint32_t a = out % ROOM, n = std::min(in - out, ROOM - a); if (!full) { const uint32_t wrote = static_cast<uint32_t>(std::fwrite(&ring[a], 2, n, f)); frames += wrote / 2; full = wrote < n; } out += n; } }      // on a full phone what fits is kept, and the clock stops
    bool head(uint32_t n) { const uint32_t h[11] = {0x46464952, 36 + n * 4, 0x45564157, 0x20746d66, 16, 0x00020001, 48000, 192000, 0x00100004, 0x61746164, n * 4}; return std::fwrite(h, 4, 11, f) == 11; }
};

struct mf {
    using Clock = std::chrono::steady_clock;
    std::recursive_timed_mutex m;                                                    // everything but the audio thread
    std::atomic<int> lead{0};                                                        // how many frames still wait to be heard before the ones asked for now
    draw::Stage stage; draw::Film film; draw::Rect room; quiz::Game game; Dyno dyno; Tape tape; draw::Instruments tools;

    mf() { garage(); choose(0, stockBuild(garage()[0]), 0); }

    // ---- which engine, which build --------------------------------------------------------------------------
    // keep: the picture has this engine already, and only its pipes may have changed.
    void choose(int i, const Build& b, int start, bool keep = false) {
        engine = std::max(0, std::min(static_cast<int>(garage().size()) - 1, i)); build = b; const EngineSpec& e = garage()[engine];
        ++gen; Order o; o.what = Order::Choose; o.engine = engine; o.start = start; o.build = b; o.gen = gen; send(o);
        const Fitted f = fitted(e, b); pipes = f.pipes; if (!keep) stage.load3d(e, pipes, partsOf(b), f.crossAfter); else if (!same(b, cast.build)) stage.fit(pipes, partsOf(b), f.crossAfter, stage.calm); tuned(b); revved = heldIn = false; { draw::Instruments t; t.now = tools.now; t.turned = tools.turned; tools = std::move(t); } seen = -1; stage.fuel = stage.late = 0; have = false; driver();
    }
    int chosen() const { return engine; }
    void rebuild(const Build& b) {
        const bool parts = !std::equal(b.begin(), b.begin() + P_IDLE, shown.begin()); Order o; o.what = Order::Fit; o.build = b; send(o);
        if (parts) { const Fitted f = fitted(garage()[engine], b); pipes = f.pipes; stage.fit(pipes, partsOf(b), f.crossAfter, false); } tuned(b);
    }
    void set(int what, double v) {
        const int i = static_cast<int>(v);
        switch (what) {      // the volume: coming back to the app sets it again, and the walk and the end of a quiz keep an engine quiet
            case MF_DEMO: { const bool was = demo; demo = v > 0.5; if (demo && !running) order(Order::Start); driver(); if (was && !demo) engage(); break; }
            case MF_LEVER: if (i == lever && !byItself()) break; lever = i; takeOver(true); param(P_AUTOMATIC, lever == 1); if (!lever) order(Order::Neutral); if (lever == 2 && !gear) order(Order::Shift, 1); break;
            case MF_MPH: mph = v > 0.5; break; case MF_CALM: stage.calm = v > 0.5; break; case MF_DETAIL: stage.fixed = i; break; case MF_POINT: point = static_cast<unsigned>(i); break; case MF_COVERED: stage.covered = v > 0.5; break; case MF_SLOWED: stage.lamp = v > 0.5; break; case MF_SMALL: small = v > 0.5; break;
            case MF_MIC: mic = i; param(P_MIC, quizzing() ? 0 : i); driver(); break; case MF_PACE: pace = v; param(P_PACE, v); break; case MF_VOLUME: volume = v; if (walking < 0 && game.phase != quiz::Over) param(P_VOLUME, v); break; case MF_TUNNEL: tunnel = v > 0.5; param(P_TUNNEL, v); break;
            default: param(what, v);
        }
    }
    void compare(bool stock) { rebuild(stock ? stockBuild(garage()[engine]) : build); }
    void measure() { dyno.ask(engine, build); }
    void ignition() { if (running && demo) { demo = false; driver(); } order(Order::Key); }
    void shift(int d) { if (!lever) lever = 2; takeOver(true); revved = true; order(Order::Shift, d); }

    // ---- the audio thread ------------------------------------------------------------------------------------
    void audio(float* out, int frames) {
        if (post.try_lock()) { doing.swap(orders); post.unlock(); for (const Order& o : doing) obey(o); doing.clear(); }
        if (free) { host.set(P_THROTTLE, gas); host.set(P_BRAKE, brake); }
        const auto t0 = Clock::now(); const int all = frames;
        while (frames > 0) {
            const int n = std::min(frames, 256); const float* a = host.render(n); std::copy(a, a + n * 2, out); voice.run(out, n, small && !(host.engine && host.engine->spec.flap)); out += n * 2; frames -= n; tape.put(a, n);
            uint32_t w = at; float loudest = level * 0.9985f; for (int i = 0; i < n; ++i) { const float y = (a[2 * i] + a[2 * i + 1]) * 0.5f; ring[w++ & (RING - 1)] = y; loudest = std::max(loudest, std::fabs(y)); } at = w; level = loudest;
            if ((since += n) >= 750 && news.try_lock()) {
                since = 0; Post& p = box[++sent % box.size()]; host.snapshot(p.mail.v.data()); p.mail.v[draw::snap::load] = busy; p.mail.gen = playing;
                p.mail.at = Clock::now() + std::chrono::microseconds(static_cast<int64_t>(lead) * 1000 / 48); p.inside = watching; if (watching) host.inside(p.inner.data()); news.unlock();
            }
        }
        spent += std::chrono::duration<double>(Clock::now() - t0).count(); span += all / 48000.0; if (span >= 1) { busy = static_cast<float>(spent / span); spent = span = 0; }
    }

    // ---- once a frame -----------------------------------------------------------------------------------------
    void tick(double dt) {
        namespace S = draw::snap; bool fresh = false;
        { std::lock_guard<std::mutex> l(news); const uint32_t k = due(seenMail); if (k != seenMail && box[k % box.size()].mail.gen == gen) { last = box[k % box.size()].mail; fresh = have = true; } seenMail = k; }
        const float* s = have ? last.v.data() : nullptr; const double age = std::min(0.1, std::chrono::duration<double>(Clock::now() - last.at).count());
        if (fresh && !(film.on && show.quiet())) heard(s);
        if (walking < 0 && (gas > 0.02 || brake > 0.02)) takeOver();      // in the walk it is the page that steps on the gas, and it doesn't take the roadside away from you
        if (s) { const int f = static_cast<int>(s[S::flags]); running = f & draw::flag::running; gear = static_cast<int>(s[S::gear]); if (s[S::throttle] > 0.5) revved = true; if (s[S::brake] > 0.3 && !demo) heldIn = true; }
        if (film.on) filmed(dt, s, age); else stage.frame(dt, s, quizzing() ? 1 : pace, age); ticked = Clock::now();
    }
    // The same while the walk is on. It has the camera, and says how slow the picture is. The screen lends it the sheet the walk is drawn on, as mf_layout().
    void filmed(double dt, const float* s, double age) {
        const double* const o = show.told; film.shot = show.film; film.calm = stage.calm; bool up = true; const Playing w = wanted(); film.bare = static_cast<int>(w.build[P_MUFFLER]) == 3;
        // Another engine flies apart and fades, and the new one comes together. For another exhaust only the pipes change, and a muffler slides off its pipe first.
        if (w.engine != cast.engine) { up = film.shade < 0.02; if (up) { cast = w; const EngineSpec& e = garage()[w.engine]; const Fitted f = fitted(e, w.build); stage.load3d(e, f.pipes, partsOf(w.build), f.crossAfter); tuned(w.build); film.start(); } }
        else if (w.build != cast.build) {
            const bool had = static_cast<int>(cast.build[P_MUFFLER]) != 3; if (film.bare && had && stage.calm) film.slide(1);
            if (!film.bare || !had || film.slid()) { const Fitted f = fitted(garage()[w.engine], w.build); if (!same(w.build, cast.build)) stage.fit(f.pipes, partsOf(w.build), f.crossAfter, stage.calm); if (!film.bare && !had && !stage.calm) { film.slide(1); for (auto& it : stage.model->exhaustItems) if (it->part == draw::Group::Muffler) it->fresh = 0; } tuned(w.build); cast = w; }
        }
        // Only news of the engine that is drawn may move it: its own simulation's, or that of the one you hear.
        const bool own = show.quiet(), mine = cast.engine == walkEngine(); if (own) { show.snapshot(quietly.data()); age = 0; } const float* const n = !mine ? nullptr : own ? quietly.data() : s; const double look = o[Show::Look], after = film.shot.v[draw::Shot::AFTER];
        draw::Rect a{room.x + o[Show::X], room.y + o[Show::Y], std::max(60.0, o[Show::Wide]), std::max(60.0, o[Show::High])}; if (o[Show::Wide] <= 0) a = room; film.turn(walking, dt); film.settle(up, dt);
        auto& l = stage.film; l.loose = look < o[Show::Pace] * 0.5; l.angle = after >= 0 && !l.loose ? garage()[cast.engine].cyl[0].fireDeg + after : -1; l.steady = n && n[draw::snap::rpm] * look > 180; film.aim(stage, a, dt); stage.frame(dt, n, look, age); film.note(stage, room.x, room.y, show.places);
    }
    // The instruments are drawn by another thread than the engine, at frames of its own. They run by their own screen's clock and keep up with the engine's angle, so neither makes the other stutter.
    void beat(double at) {
        const double dt = draw::clamp(at - tools.now, 0, 0.1), speed = stage.speed, off = stage.turned + speed * std::min(0.1, std::chrono::duration<double>(Clock::now() - ticked).count()) - tools.turned; tools.now = at;
        tools.turned += std::fabs(off) > 240 ? off : std::max(0.0, speed * dt + (off - speed * dt) * (1 - std::exp(-dt * 5)));
    }
    void state(double at, float* o) {
        beat(at);
        namespace S = draw::snap; std::fill(o, o + MF_STATE, 0.0f); const float* s = last.v.data(); const EngineSpec& e = garage()[engine]; const auto put = [&](int k, double v) { o[k] = static_cast<float>(v); };
        if (have) {
            const double scale = LEVELS[engine][3]; put(MF_RPM, s[S::rpm]); put(MF_GEAR, s[S::gear]); put(MF_SPEED, s[S::kmh] * (mph ? 0.621371 : 1)); put(MF_FLAGS, s[S::flags]); put(MF_HP, std::max(0.0f, s[S::kw]) * 1.341 * scale); put(MF_NM, s[S::nm] * scale); put(MF_BOOST, s[S::boost]); put(MF_MAP, s[S::map] * 1.013); put(MF_EGT, s[S::egt]);
            put(MF_PEDAL, s[S::pedal]); put(MF_BRAKE, s[S::brake]); put(MF_THROTTLE, s[S::throttle]); put(MF_LOAD, s[S::load]); put(MF_HZ, s[S::rpm] / 60 * draw::perTurn(e) * pace); put(MF_CAR_X, s[S::carX]); put(MF_SLIP, s[S::slip]);
        }
        put(MF_HEAT, stage.heat); put(MF_GLOW, stage.glow); put(MF_STROBE, stage.strobe); put(MF_FPS, stage.fps); put(MF_QUALITY, stage.quality); put(MF_POPS, pops); put(MF_TOO_FAST, tooFast); put(MF_RECORDING, tape.seconds()); put(MF_REDLINE, shown[P_REDLINE]); put(MF_TOP, stage.top);
        put(MF_LEVER_NOW, lever); put(MF_DEMO_NOW, demo); put(MF_MIC_NOW, mic); put(MF_ON, running); put(MF_HUM, !have ? 0 : running ? 0.25 + 0.75 * stage.load : s[S::rpm] > 20 ? 0.45 : 0); put(MF_PEAK, peak); put(MF_LEVEL, level.load()); put(MF_DYNO, dyno.runs()); put(MF_DEG, stage.deg);
        const int f = have ? static_cast<int>(s[S::flags]) : 0; put(MF_ESC_LIT, esc.lit(at, f & draw::flag::tc, running && f & draw::flag::traction, stage.calm)); put(MF_SHOW_SLID, show.told[Show::Slid]); put(MF_SHOW_OVER, walking < 0 ? -1 : show.told[Show::Over]);
    }
    // The light on the ESC button flickers while it holds the throttle back, as in a car. A short step in still shows for a moment. The same as in deck.js.
    struct { double from = -1e9, seen = -1e9; bool lit(double t, bool on, bool busy, bool calm) { if (!on) seen = -1e9; else if (busy) { if (t - seen > 0.35) from = t; seen = t; } return t - seen < 0.35 && (calm || std::fmod(t - from, 0.22) < 0.12); } } esc;

    // ---- drawings and words -------------------------------------------------------------------------------------
    void ink(draw::Sheet& x, int what) {
        const float* s = have ? last.v.data() : nullptr; const double rpm = s ? s[draw::snap::rpm] : 0;
        switch (what) {
            case MF_ORDER: tools.order.draw(x, garage()[engine], s, tools.turned, stage.speed, stage.load); break; case MF_PRESSURE: if (s) peak = tools.pressure(x, garage()[engine], s, stage.speed); break;
            case MF_SPECTRUM: tools.spectrum(x, garage()[engine], heardLast(8192), rpm * pace); break;
            case MF_FINGERPRINT: tools.fingerprint(x, garage()[engine], heardLast(8192 + 4096), rpm); break;
            case MF_STRIP: tools.strip(x, garage()[engine], pipes, s, stage, pace < 0.3, point); break;
            case MF_DYNO_SHEET: sheet(x); break; case MF_SHOW: walked(x); break;
            default: break;
        }
    }
    std::string text(int what, double v) {
        const EngineSpec& e = garage()[engine];
        switch (what) {
            case MF_HINT: return hint(); case MF_DYNO_POWER: case MF_DYNO_LOUD: return measured(what == MF_DYNO_LOUD);
            case MF_NOTE: { const double hz = have ? last.v[0] / 60 * draw::perTurn(e) * pace : 0; return hz > 16 ? "Fires at " + commas(hz) + " Hz, " + draw::noteOf(hz) : ""; }
            case MF_QUIZ_HINT: { if (game.phase == quiz::Menu || !game.hinted) return ""; const EngineSpec& a = garage()[game.now().answer]; return quiz::layoutName(a) + ", " + (a.blown == Blown::None ? "no turbo" : a.blown == Blown::Turbo ? "turbocharged" : "supercharged") + (a.diesel ? ", diesel" : "") + ", revs to " + commas(ownBuild(a).tune.redline) + "."; }
            case MF_QUIZ_VERDICT: return game.verdict(); case MF_QUIZ_SHARE: return game.share(); case MF_QUIZ_MARKS: return game.marks;
            case MF_SHOW_ENGINE: return garage()[Show::shows(static_cast<int>(v))].car; case MF_SHOW_HEAD: case MF_SHOW_TEXT: case MF_SHOW_SMALL: case MF_SHOW_BUTTON: case MF_SHOW_OTHER: case MF_SHOW_OFF: case MF_SHOW_ON: case MF_SHOW_LEAVE: case MF_SHOW_TERMS: case MF_SHOW_FROM: case MF_SHOW_TO: case MF_SHOW_CHAPTER: case MF_SHOW_SEEN: return Show::say(Show::shows(static_cast<int>(v)), static_cast<int>(v), what - MF_SHOW_HEAD);
            default: return what >= MF_VALUE ? say(what - MF_VALUE, v) : "";
        }
    }

    // ---- the walk through the simulation ------------------------------------------------------------------------------
    // An engine of its own draws until the sound runs, and the one that is heard from then on. Show::shows() says which engine a page has: a Golf GTI and a Mini, or the one somebody chose.
    void walk(int page) {
        const int was = walking; page = std::min(page, Show::PAGES - 1);
        if (page < 0) {
            if (was < 0) return;
            walking = -1; flipped = false; show.close(); gas = 0; if (lever == 2) lever = 0; { const bool keep = cast.engine == engine; const auto at0 = film.close(stage, room); choose(engine, build, page < -1 ? 2 : 0, keep); film.home(stage, keep ? &at0 : nullptr); } param(P_HOLD, 0); param(P_WATCH, 0); param(P_ALONE, 0); param(P_VOLUME, volume); param(P_PACE, pace); param(P_MIC, mic); param(P_TUNNEL, tunnel); param(P_AUTOMATIC, lever == 1); return;
        }
        if (page != was || Show::shows(page) != walkCar) { if (page != was) flip(0); foot = 0; slide = -1; paused = false; }
        const bool opens = was < 0, starts = was == Show::Title && page == Show::Idle; const int q = Show::shows(page), before = opens ? -1 : walkCar; walking = page; walkCar = q;
        if (opens) { cast = {engine, shown}; film.open(stage); demo = false; gas = brake = 0; walkAt = Clock::now(); param(P_VOLUME, 0); param(P_TUNNEL, 0); param(P_AUTOMATIC, 0); param(P_DRIVER, 0); param(P_WATCH, 1); }
        if (starts) { gas = 0; param(P_HOLD, 0); param(P_PACE, 1); param(P_VOLUME, volume); }
        if (q != before) show.open(q, LEVELS[q], page);
        ear();
        if (starts || q != before) joins(starts ? 1 : 2);
        else if ((was >= Show::Turbo) != (page >= Show::Turbo) && walkBuild() != walkWas) { Order o; o.what = Order::Fit; o.build = walkWas = walkBuild(); send(o); }
    }
    // Somebody chose another engine for this page and those like it.
    void pick(int car) { if (walking < 0) return; flip(0); Show::pick(car, walking); walk(walking); }
    // The engine that is heard: started from cold (1) or running already (2).
    int walkEngine() const { return Show::shows(std::max(0, walking.load())); }
    // As the engine comes in the list, or your own build of it. On the pages about boost only your parts, and always the factory's valve: what they say about the boost, the lag and the valve is about that.
    Build walkBuild() const { const int q = walkEngine(); const bool boosted = walking >= Show::Turbo; Build b = buildOf(ownBuild(garage()[q])); if (q == engine) std::copy(build.begin(), boosted ? build.begin() + P_IDLE : build.end(), b.begin()); if (boosted) b[P_BOV] = static_cast<int>(garage()[q].bov); return b; }
    // What the picture is to show: the engine of the page, with what its switch has changed.
    struct Playing { int engine = 0; Build build{}; };
    Playing wanted() const { Playing w{walkEngine(), walkBuild()}; if (flipped) { const auto what = Show::switches(w.engine, walking); if (what == Show::NoMuffler) w.build[P_MUFFLER] = 3; } return w; }
    void joins(int start) { have = false; ++gen; Order o; o.what = Order::Choose; o.engine = walkEngine(); o.start = start; o.build = walkWas = walkBuild(); o.gen = gen; send(o); if (start == 2) { param(P_PACE, 1); param(P_VOLUME, 0); } }      // unheard until the first news of it
    void ear() { param(P_MIC, Show::mic(walking)); param(P_ALONE, Show::alone(walking, flipped)); }
    // The switch of the open page: the muffler comes off, the rest of the engine falls silent, or the blow-off valve flutters (1). And back (0). Says whether there is something to change.
    int flip(int to) {
        if (walking < 0) return 0;
        Build b = walkBuild(); const Parts p = partsOf(b); const Show::Switch what = Show::switches(walkEngine(), walking); if (what == Show::None || (what == Show::NoMuffler && (p.muffler == 3 || p.exit == 2))) return 0;
        if (to < 0 || flipped == (to > 0)) return 1;
        flipped = to > 0;
        if (what == Show::Alone) { ear(); return 1; }
        if (flipped && what == Show::NoMuffler) b[P_MUFFLER] = 3; else if (flipped) b[P_BOV] = static_cast<int>(Show::valve(walkEngine(), true));
        Order o; o.what = Order::Fit; o.build = b; send(o); return 1;
    }
    void slideTo(double at0) { slide = clampd(at0, 0, 1); }
    void pause(bool on) { paused = on; }
    void pedals(double g, double b) { foot = g; if (walking < 0) gas = g; brake = b; }
    void walked(draw::Sheet& x) {
        if (walking < 0) return;
        const auto t = Clock::now(); const double dt = std::chrono::duration<double>(t - walkAt).count(); walkAt = t; bool fresh = false; { std::lock_guard<std::mutex> l(news); const uint32_t k = due(seenInner); const Post& p = box[k % box.size()]; if (k != seenInner && p.inside && p.mail.gen == gen) { fresh = true; feeding = p.inner; } seenInner = k; }
        if (fresh) show.feed(feeding.data());
        Show::us = mph; show.press(foot, flipped, slide, paused); const double* const o = show.told;
        show.step(walking, dt, x.w, x.h); show.draw(); x.v = show.v;
        if (fresh) { param(P_PACE, o[Show::Pace]); param(P_HOLD, o[Show::Hold]); param(P_VOLUME, o[Show::Silent] > 0 ? 0 : volume); gas = o[Show::Throttle]; }
    }

    // ---- quiz -------------------------------------------------------------------------------------------------------
    bool quizzing() const { return game.phase == quiz::Ask || game.phase == quiz::Told; }
    void begin(int mode, const char* today) { demo = false; gas = brake = 0; pace = 1; param(P_PACE, 1); param(P_MIC, 0); param(P_TUNNEL, 0); param(P_AUTOMATIC, 0); lever = 0; game.begin(garage(), static_cast<quiz::Mode>(mode), today); mystery(); }
    void mystery() { qrev = false; const int a = game.now().answer; choose(a, buildOf(ownBuild(garage()[a])), 2); stage.secret = game.phase == quiz::Ask; stage.revealTo = stage.secret ? 0 : 1; if (stage.secret) stage.reveal = 0; param(P_VOLUME, volume); }
    void answer(int e) { if (game.phase != quiz::Ask) return; game.answer(e); gas = 0; stage.secret = false; stage.revealTo = 1; driver(); }
    void next() { game.next(); if (game.phase == quiz::Ask) mystery(); else hush(); }
    void hush() { stage.revealTo = 0; stage.secret = true; param(P_VOLUME, 0); }
    void rev(bool down) { if (!qrev && down) { qrev = true; driver(); } gas = down ? 1 : 0; }
    void leave(int e, const Build& b) { game.phase = quiz::Menu; stage.secret = false; stage.revealTo = 1; gas = 0; param(P_VOLUME, volume); param(P_MIC, mic); param(P_TUNNEL, tunnel); choose(e, b, 2); }

    std::atomic<double> gas{0}, brake{0}; Build build{}, shown{}; bool flipped = false;
    void tuned(const Build& b) { shown = b; stage.redline = b[P_REDLINE]; stage.boost = b[P_BOOST]; if (stage.model) stage.vents = stage.model->s.vents || static_cast<int>(b[P_BOV]) != stage.model->s.valve; }

private:
    struct Order { enum What { Choose, Fit, Set, Key, Start, Neutral, Shift, Free } what = Set; int engine = 0, start = 0, id = 0, gen = 0; double v = 0; Build build{}; };
    struct Mail { std::array<float, Host::SNAP> v{}; int gen = -1; Clock::time_point at; };
    static constexpr uint32_t RING = 1u << 15;
    // the audio thread's own
    Voice voice; std::atomic<bool> small{false}; Host host; std::vector<Order> doing; int playing = -1, since = 0; bool watching = false; double spent = 0, span = 0; float busy = 0; bool free = true;
    // shared
    std::mutex post, news; std::vector<Order> orders; 
    // The sound may be worked out well before it is heard (lead, in frames). What the picture and the hands get to know waits as long, or a pop would be felt before its bang.
    struct Post { Mail mail; std::array<float, Host::INSIDE> inner{}; bool inside = false; }; std::array<Post, 16> box; uint32_t sent = 0, seenMail = 0, seenInner = 0;
    uint32_t due(uint32_t seen) const { const auto now = Clock::now(); for (uint32_t k = sent; k != seen && sent - k < box.size(); --k) if (box[k % box.size()].mail.at <= now) return k; return seen; }
    std::array<std::atomic<float>, RING> ring{}; std::atomic<uint32_t> at{0}; std::atomic<float> level{0};
    // everyone else's
    Clock::time_point ticked; int engine = 0, gen = 0, lever = 0, mic = 0, gear = 0, pops = 0, tooFast = 0, seen = -1; unsigned point = 0; double pace = 1, volume = 0.8, peak = 0; bool demo = false, mph = false, tunnel = false, running = false, revved = false, heldIn = false, qrev = false, have = false; Mail last; std::vector<PipeSpec> pipes;
    Show show; int walkCar = -1; Build walkWas{}; std::atomic<int> walking{-1}; std::atomic<double> foot{0}, slide{-1}; std::atomic<bool> paused{false}; Clock::time_point walkAt; std::array<float, Host::INSIDE> feeding{}; std::array<float, Host::SNAP> quietly{}; Playing cast;      // cast: the engine that the picture has in the walk

    void send(const Order& o) { std::lock_guard<std::mutex> l(post); orders.push_back(o); }
    void param(int id, double v) { Order o; o.what = Order::Set; o.id = id; o.v = v; send(o); }
    void order(Order::What w, int id = 0) { Order o; o.what = w; o.id = id; send(o); }
    void obey(const Order& o) {
        switch (o.what) {
            case Order::Choose: host.select(o.engine, LEVELS[o.engine][0], LEVELS[o.engine][1], LEVELS[o.engine][2], LEVELS[o.engine][3]); apply(host, o.build); if (o.start == 2) host.engine->warmStart(); else if (o.start == 1) host.engine->start(); playing = o.gen; since = 750; break;
            case Order::Fit: apply(host, o.build); break; case Order::Key: if (host.engine) host.engine->toggleIgnition(); break; case Order::Start: if (host.engine) host.engine->start(); break;
            case Order::Neutral: if (host.engine) host.engine->neutral(); break; case Order::Shift: if (host.engine) host.shift(o.id); break;
            case Order::Set: if (o.id == P_DRIVER) free = o.v < 0.5 || o.v > 2.5; if (o.id == P_WATCH) watching = o.v > 0.5; host.set(o.id, o.v); break; default: break;
        }
    }
    int driverNow() const { return game.phase == quiz::Ask ? !qrev : quizzing() ? 0 : mic == 3 ? 2 : demo ? 1 : lever ? 3 : 0; }                    // 1 the demo, 2 past the roadside, 0 you in neutral, 3 you in the gear it is in
    void driver() { param(P_DRIVER, driverNow()); }
    bool byItself() const { return demo || mic == 3; }                                                                  // the car drives and shifts, whatever the lever says
    void engage() { if (lever == 2 && !gear) order(Order::Shift, 1); }
    void takeOver(bool hand = false) { if (quizzing()) return; if (demo) { demo = false; driver(); if (!hand) engage(); } if (mic == 3) { mic = 0; param(P_MIC, 0); driver(); } }
    static bool same(const Build& a, const Build& b) { return std::equal(a.begin(), a.begin() + P_IDLE, b.begin()); }
    static Fitted fitted(const EngineSpec& e, const Build& b) { std::set<int> banks; for (auto& c : e.cyl) banks.insert(c.bank); return fitExhaust(e.line, e.exhaust, static_cast<int>(banks.size()), e.blown == Blown::Turbo, partsOf(b)); }
    std::vector<float> heardLast(uint32_t n) const { std::vector<float> v(n); const uint32_t w = at; for (uint32_t i = 0; i < n; ++i) v[i] = ring[(w - n + i) & (RING - 1)]; return v; }

    // What the simulation says happened since the last time.
    void heard(const float* s) {
        namespace S = draw::snap; const int n = static_cast<int>(s[S::events]), fresh = seen < 0 ? 0 : std::min(32, (n - seen) & 0xFFFFF); seen = n; int kinds[4] = {0, 0, 0, 0}, bank = 0;
        for (int i = fresh - 1; i >= 0; --i) { const double ago = s[S::event + i * 3]; const int c = static_cast<int>(s[S::event + i * 3 + 1]), k = static_cast<int>(s[S::event + i * 3 + 2]) & 3; ++kinds[k]; if (k == 3) bank = c; else tools.order.fired(c, k, s[S::seconds] - ago); }
        const int all = kinds[0] + kinds[1] + kinds[2]; if (all) { stage.fuel += ((kinds[0] + kinds[1] * 0.3) / all - stage.fuel) * 0.4; stage.late += (static_cast<double>(kinds[1]) / all - stage.late) * 0.5; } else if (s[S::rpm] < 30) stage.fuel *= 0.9;
        const auto die = [] { static uint32_t x = 88172645u; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x / 4294967296.0; };
        if (kinds[3] || (kinds[1] > 1 && die() < 0.35)) { const EngineSpec& e = garage()[engine]; stage.pop(kinds[3] ? bank : die() < 0.5 ? 0 : 1, (0.5 + die()) * shown[P_POPLOUD] * (kinds[3] ? 1 : 0.5) * (shown[P_CAT] == 0 && e.line.cats && !e.line.fixed ? 0.45 : 1)); if (kinds[3]) ++pops; }
        if (static_cast<int>(s[S::flags]) & draw::flag::tooFast) ++tooFast;
    }
    std::string hint() const {
        namespace S = draw::snap; if (!have) return ""; const float* s = last.v.data(); const int f = static_cast<int>(s[S::flags]); const EngineSpec& e = garage()[engine];
        if (mic == 3) { const double d = s[S::distance], c = (s[S::doppler] - 1) * 100; return std::string(s[S::carX] < 0 ? "Coming" : "Going") + ": " + (mph ? commas(d * 3.281) + " ft" : commas(d) + " m") + " away, pitch " + (c >= 0 ? "+" : "\xE2\x88\x92") + fixed(std::fabs(c), 1) + "%"; }
        if (!running) return f & draw::flag::cranking ? "Turning it over" : s[S::rpm] > 20 ? "Running down" : "";
        if (e.flap && s[S::brake] > 0.3) return s[S::bag] < 0.65 ? "Holding it in" : s[S::bag] < 0.9 ? "Still holding it in" : demo ? "This was a mistake." : "This was a mistake. Let go of the brake";
        if (f & draw::flag::launch) return "Launch control. Let go of the brake";
        if (std::fabs(s[S::slip]) > 0.3 && s[S::kmh] > 1) return s[S::slip] > 0 ? "Wheelspin" : "Wheels locking";
        if (f & draw::flag::traction) return "ESC is easing the throttle";
        if (pace < 0.999) return stage.far() ? e.flap ? "Pinch to zoom in on the cushion" : "Pinch to zoom in on the fire" : "The glow in the pipes is the pressure in them";
        if (!revved && !demo) return "Hold the gas. Higher up is harder";
        if (e.flap && !heldIn && !demo) return "Now hold the brake for a while";
        if (f & draw::flag::cam2 && e.camRpm > 0) return "High-lift cam";
        if (stage.strobe > 1.6 && stage.view != draw::View::Exhaust) return "Drawn " + (stage.strobe < 10 ? fixed(stage.strobe, 1) : commas(stage.strobe)) + " times slower so you can follow it";
        return "";
    }
    std::string say(int k, double v) const {
        const auto pct = [&] { return v < 0.005 ? std::string("Off") : commas(v * 100) + "%"; }; const auto rpm = [](double r) { return commas(std::round(r / 10) * 10) + " rpm"; };
        if (garage()[engine].flap) switch (k) {                              // the fart engine's own words
            case P_POPLOUD: return v < 0.6 ? "Salad" : v < 1.3 ? "Sandwich" : v < 2 ? "Beans" : "Buffet"; case P_POPSHARP: return v < 0.45 ? "Relaxed" : v < 1.15 ? "Normal" : "Clenched"; case P_BRAP: return v < 0.2 ? "Dry" : v < 0.6 ? "Damp" : "Regrettable"; default: break;
        }
        switch (k) {
            case P_PIPE: case P_TIP: return std::fabs(v - 1) < 0.004 ? "Factory" : (v > 1 ? "+" : "") + commas((v - 1) * 100) + "%";
            case P_IDLE: case P_REDLINE: return rpm(v); case P_BOOST: return fixed(v, 2) + " bar, " + commas(v * 14.5) + " psi"; case P_SPOOL: return v < 0.55 ? "Small, quick" : v < 1.1 ? "Medium" : "Big, laggy";
            case P_POPSHARP: return v < 0.75 ? "Thud" : v < 1.35 ? "Natural" : "Crack"; case P_POPWINDOW: return fixed(v, 1) + " s"; case P_POPFROM: return rpm(v * build[P_REDLINE]); case P_LAUNCH: return rpm(build[P_IDLE] + v * (build[P_REDLINE] - build[P_IDLE]));
            case P_LOPE: return v < 0.02 ? "Factory" : v < 0.4 ? "Hot" : v < 0.75 ? "Race" : "Barely idles"; case P_FLYWHEEL: case P_FINAL: return fixed(v, 2) + "x"; default: return pct();
        }
    }
    static double hp(const Dyno::Point& p) { return std::max(0.0, p.nm) * p.rpm / 7127; }
    static double round2(double v) { const double s = std::pow(10, std::max(0.0, std::floor(std::log10(v)) - 1)); return std::floor(v / s) * s; }      // where the dyno's axis starts: 1,600 for 1,632
    std::string measured(bool loud) {
        Dyno::Sheet a, b; if (!dyno.result(engine, a, b)) return loud ? "" : "Measuring"; const double k = LEVELS[engine][3]; const auto best = [](const Dyno::Sheet& s) { return *std::max_element(s.begin(), s.end(), [](auto& p, auto& q) { return hp(p) < hp(q); }); }; const auto A = best(a), B = best(b);
        if (!loud) { const long gain = std::fabs(hp(B) / hp(A) - 1) < 0.006 ? 0 : std::lround(hp(B) * k) - std::lround(hp(A) * k); return commas(hp(B) * k) + " hp at " + commas(std::round(B.rpm / 10) * 10) + " rpm" + (gain ? ", " + commas(std::labs(gain)) + (gain > 0 ? " more" : " less") + " than stock" : ""); }
        const Build s = stockBuild(garage()[engine]); if (std::equal(s.begin() + P_MANIFOLD, s.end(), build.begin() + P_MANIFOLD, [](double p, double q) { return std::fabs(p - q) < 1e-6; })) return "As it left the factory";
        double db = 0; for (int i = 0; i < 9; ++i) db += (b[i].db - a[i].db) / 9; return std::fabs(db) < 0.7 ? "About as loud as stock" : commas(std::fabs(db)) + " dB " + (db > 0 ? "louder" : "quieter") + " than stock" + (db > 5 ? ": " + fixed(std::pow(2, db / 10), 1) + " times as loud to the ear" : "");
    }
    void sheet(draw::Sheet& x) {
        Dyno::Sheet a, b; const double h = x.h - 18; for (int q = 0; q <= 3; ++q) x.box(0, h - q / 3.0 * (h - 6), x.w, 1, draw::RULE); if (!dyno.result(engine, a, b)) return;
        double top = 1; for (auto* s : {&a, &b}) for (auto& p : *s) top = std::max(top, hp(p) * 1.12); const double r0 = round2(std::min(a[0].rpm, b[0].rpm)), r1 = std::max(a[8].rpm, b[8].rpm); x.words(commas(r0) + " rpm", 0, x.h - 3, 12, -1, draw::QUIET); x.words(commas(r1), x.w, x.h - 3, 12, 1, draw::QUIET);
        const auto curve = [&](const Dyno::Sheet& s) { std::vector<draw::P2> p; for (int i = 0; i < 8; ++i) for (int q = i ? 1 : 0; q <= 8; ++q) { const double t = q / 8.0; p.push_back({((s[i].rpm + (s[i + 1].rpm - s[i].rpm) * t) - r0) / (r1 - r0) * x.w, h - draw::mix(hp(s[i]), hp(s[i + 1]), draw::smooth(t)) / top * (h - 6)}); } return p; };
        const auto was = curve(a); for (size_t i = 0; i + 1 < was.size(); i += 2) x.line({was[i], was[i + 1]}, 1.5, draw::rgb(127, 144, 150)); auto now = curve(b); x.line(now, 2.4, draw::CHALK); now.insert(now.begin(), {now[0].x, h}); now.push_back({now.back().x, h}); x.shape(now, draw::CHALK.fade(0.08));
    }
};
