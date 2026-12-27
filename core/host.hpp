// SPDX-License-Identifier: MIT
// One engine being played: the pedals, the parts, the tune, the driver and the microphones around it.
// Every app runs the simulation through this class: the web, Windows and Mac apps through bridge.cpp, the
// iPhone and Android apps through apps/phone. The numbers below must match web/public/js/audio.js.
#pragma once
#include <memory>
#include <new>
#include "garage.hpp"
#include "studio.hpp"
#include "driver.hpp"

enum Param { P_THROTTLE, P_BRAKE, P_CLUTCH, P_VOLUME, P_MIC, P_PACE, P_TUNNEL, P_AUTOMATIC, P_TRACTION, P_DRIVER,
             P_HOLD = 16, P_WATCH, P_ALONE,                            // for the walk through the simulation: a dyno holds this many rpm, the scope runs, and only the turbo or the supercharger is heard
             // parts, applied by fit
             P_MANIFOLD = 20, P_CAT, P_MID, P_MUFFLER, P_EXIT, P_VALVE, P_METAL, P_PIPE, P_TIP, P_INTAKE,
             // tune, applied by retune
             P_IDLE = 40, P_REDLINE, P_BOOST, P_SPOOL, P_WHISTLE, P_CRACKLE, P_POPLOUD, P_POPSHARP, P_POPWINDOW, P_POPFROM, P_BRAP,
             P_LAUNCH, P_LOPE, P_FLYWHEEL, P_FINAL, P_BOV, P_ANTILAG, P_SOFTLIMIT, P_FUELCUT, P_WATER };

[[maybe_unused]] static const std::vector<EngineSpec>& garage() { static const std::vector<EngineSpec> g = makeEngines(); return g; }

class Host {
public:
    static constexpr int SNAP = 1404, BLOCK = 1024;          // floats in a snapshot, frames in one render at most
    std::unique_ptr<Engine> engine;
    Studio studio;
    Parts  parts;
    Tune   tune;

    void select(int i, double ex, double in, double mech, double power) {
        if (engine && level > 0.01) { studio.render(*engine, tail, TAIL, level, 0); left = broken(tail, TAIL) ? 0 : TAIL; }      // the engine that goes away fades out under the new one, instead of being cut off with a crack
        engine = std::make_unique<Engine>(garage()[i], ex <= 0);
        if (ex > 0) engine->setLevels(ex, in, mech, power);
        engine->shuffle(chosen++);
        parts = Parts(); tune = Tune::of(garage()[i]); driver.reset(); level = 0; quiet = 0; refit = false; throttle = brake = clutch = 0; engine->watched = watch; engine->alone = solo; picked = i;
    }
    int  shift(int dir) { quiet = 0; const auto r = engine->userShift(dir); if (r == Engine::Shift::TooFast) tooFast = true; return static_cast<int>(r); }
    void fit() { quiet = 0; if (same(parts, engine->fitted())) { refit = false; return; } if (watch && level > 0.1) { refit = true; return; } engine->fit(parts); level = std::min(level, 0.25); }      // in the walk through the sound it fades out for a moment first, because there you listen to nothing but the change
    void retune() { quiet = 0; engine->retune(tune); }

    void set(int id, double v) {
        const int i = static_cast<int>(v); const bool on = v > 0.5;
        switch (id) {
            case P_THROTTLE: throttle = v; break;   case P_BRAKE: brake = v; break;       case P_CLUTCH: clutch = v; break;
            case P_VOLUME: studio.volume = v; break; case P_MIC: studio.mic = i; break; case P_PACE: studio.pace = v; break;
            case P_TUNNEL: studio.tunnel = on; break; case P_AUTOMATIC: automatic = on; break; case P_TRACTION: traction = on; break;
            case P_DRIVER: {                                                                                    // 3: the person takes the wheel and the car stays in the gear it is in
                const int m = i == 3 ? 0 : i; if (mode == m) break;
                mode = m; driver.reset(); throttle = brake = 0; if (m != 2) studio.carX = -160; if (!i && engine) engine->neutral(); break;
            }
            case P_HOLD: held = v; if (!on && engine) engine->hold(0); break; case P_WATCH: watch = on; if (engine) engine->watched = on; break; case P_ALONE: solo = on; if (engine) engine->alone = on; break;
            case P_MANIFOLD: parts.manifold = i; break; case P_CAT: parts.cat = i; break; case P_MID: parts.mid = i; break;
            case P_MUFFLER: parts.muffler = i; break; case P_EXIT: parts.exit = i; break; case P_VALVE: parts.valve = i; break;
            case P_METAL: parts.metal = i; break; case P_INTAKE: parts.intake = on; break; case P_PIPE: parts.pipe = clampd(v, 0.6, 1.6); break; case P_TIP: parts.tip = clampd(v, 0.5, 2); break;
            case P_IDLE: tune.idle = v; break; case P_REDLINE: tune.redline = v; break; case P_BOOST: tune.boost = v; break;
            case P_SPOOL: tune.spool = v; break; case P_WHISTLE: tune.whistle = v; break; case P_CRACKLE: tune.crackle = v; break;
            case P_POPLOUD: tune.popLoud = v; break; case P_POPSHARP: tune.popSharp = v; break; case P_POPWINDOW: tune.popWindow = v; break;
            case P_POPFROM: tune.popFrom = v; break; case P_BRAP: tune.brap = v; break; case P_LAUNCH: tune.launch = v; break;
            case P_LOPE: tune.lope = v; break; case P_FLYWHEEL: tune.flywheel = v; break; case P_FINAL: tune.finalDrive = v; break;
            case P_BOV: tune.bov = i; break; case P_ANTILAG: tune.antiLag = on; break; case P_SOFTLIMIT: tune.softLimit = on; break;
            case P_FUELCUT: tune.fuelCut = on; break; case P_WATER: tune.water = on; break;
            default: break;
        }
    }

    // Stereo, interleaved, 48 kHz. Valid until the next call.
    float* render(int frames) {
        if (!engine) { std::fill(audio, audio + frames * 2, 0.0f); return audio; }
        engine->setTraction(traction);
        if (mode == 1) driver.drive(*engine, frames * studio.pace / RATE);
        else if (mode == 2) passes();
        else { engine->setThrottle(throttle); engine->setBrake(brake); engine->setClutch(clutch); engine->setAutomatic(automatic); }
        if (held > 0) engine->hold(held);
        engine->haste = 1 / clampd(studio.pace, 0.001, 1.0);
        const bool rests = !mode && !watch && held <= 0 && left <= 0 && engine->resting();
        if (rests && quiet > REST) { std::fill(audio, audio + frames * 2, 0.0f); return audio; }
        const double from = engine->inside(0).after, turn = engine->rpm() * 6 * studio.pace / RATE * (engine->cycleDeg() == 360 ? 2 : engine->cycleDeg() == 1080 ? 2.0 / 3 : 1);
        const double to = refit ? std::max(0.0, level - 0.12) : std::min(1.0, level + 0.03);
        studio.render(*engine, audio, frames, level, to); level = to; if (broken(audio, frames)) mend(); if (refit && level <= 0) { refit = false; engine->fit(parts); }
        if (rests && silent(frames)) { if ((quiet += frames) > REST) engine->rest(); } else quiet = 0;
        for (int i = 0; i < frames && left > 0; ++i, --left) for (int c = 0; c < 2; ++c) audio[2 * i + c] = clampd(audio[2 * i + c] + tail[(TAIL - left) * 2 + c], -0.99, 0.99);
        if (watch) for (int i = 0; i < frames; ++i) {
            const float y = 0.5f * (audio[2 * i] + audio[2 * i + 1]); low = std::min(low, y); high = std::max(high, y);
            if (++part == 96) { const float by = static_cast<float>(1 / std::max(0.05, studio.volume.load())); sent[played % HIST][0] = low * by; sent[played % HIST][1] = high * by; ++played; part = 0; low = 9; high = -9; }      // whatever the volume
            heard[static_cast<int>(std::fmod(from + i * turn, 720.0) * (Engine::SCOPE / 720.0)) % Engine::SCOPE] = y;
        }
        return audio;
    }

    // Everything the screen needs, about sixty times a second.
    void snapshot(float* snap) {
        std::fill(snap, snap + SNAP, 0.0f);
        if (!engine) return;
        const Engine& e = *engine; const Telemetry t = e.telemetry(); const Fitted& f = e.system();
        int flags = 0; int bit = 0;
        for (bool b : {t.running, t.limiter, t.shifting, t.clutchSlip, t.traction, t.launch, t.automatic, t.tcOn, t.cam2, tooFast, studio.tunnel.load(), t.cranking}) flags |= b << bit++;
        tooFast = false;
        const int nc = std::min(16, e.cylinders()), nh = std::min(16, e.headerCount()), nb = e.bankCount(), ns = std::min<int>(12, static_cast<int>(f.pipes.size()));
        const double head[] = {t.rpm, t.throttle, t.pedal, t.brake, t.clutch, t.map, t.boost, t.kmh, t.kw, t.nm, t.slip, t.g, static_cast<double>(t.gear), static_cast<double>(flags),
                               t.valve, t.egt, e.crankDeg(), e.cycleDeg(), std::fmod(e.seconds(), 1000.0), studio.carX, studio.distance(), studio.doppler(),
                               static_cast<double>(nc), static_cast<double>(nh), static_cast<double>(nb), static_cast<double>(ns), static_cast<double>(f.crossAfter),
                               static_cast<double>(e.eventCount & 0xFFFFF), 0, e.heatNow(), e.spoolNow(), e.spec.redline};
        for (int i = 0; i < 32; ++i) snap[i] = static_cast<float>(head[i]);
        auto put = [&](int at, double v) { snap[at] = static_cast<float>(v); };
        for (int i = 0; i < nc; ++i) { put(32 + i * 4, e.cylPressure(i) * 1e-5); put(33 + i * 4, e.cylTemp(i)); put(34 + i * 4, e.cylGlow(i)); }
        for (int h = 0; h < nh; ++h) for (int k = 0; k < 8; ++k) put(96 + h * 8 + k, e.headerWave(h, (k + 0.5) / 8) * 1e-5);
        for (int k = 0; k < ns; ++k) { const PipeSpec& p = f.pipes[k]; put(224 + k * 4, p.len); put(225 + k * 4, p.dia); put(226 + k * 4, static_cast<int>(p.part)); put(227 + k * 4, p.valved); }
        for (int b = 0; b < std::min(2, nb); ++b) for (int k = 0; k < ns; ++k) for (int j = 0; j < 4; ++j) put(272 + (b * 12 + k) * 4 + j, e.pipeWave(b, k, (j + 0.5) / 4) * 1e-5);
        for (int i = 0; i < Engine::PV; ++i) snap[368 + i] = e.pv[i];
        for (uint32_t i = 0; i < 32 && i < e.eventCount; ++i) {
            const FireEvent& v = e.events[(e.eventCount - 1 - i) & 255];
            put(548 + i * 3, e.seconds() - v.t); put(549 + i * 3, v.cyl); put(550 + i * 3, v.kind);
        }
        for (int i = 0; i < nc; ++i) for (int k = 0; k < 4; ++k) put(644 + i * 4 + k, e.intakeWave(i, (k + 0.5) / 4) * 1e-5);
        put(708, e.ventNow()); put(709, e.sparkNow());
        put(710, e.bagNow()); put(711, e.lipsNow()); for (int k = 0; k < 32; ++k) put(712 + k, e.lipsAt(k));      // the fart engine's cushion
        put(744, e.wheelNow()); put(745, e.pulleyNow()); put(746, e.proppedNow());
        for (int i = 0; i < nc; ++i) { const auto g = e.cylGas(i); for (int k = 0; k < Engine::GAS; ++k) put(752 + i * 7 + k, g[k]); put(758 + i * 7, e.cylSpark(i)); }
        for (int k = 0; k < Engine::NOTES; ++k) for (int j = 0; j < Engine::GAS; ++j) snap[864 + k * Engine::GAS + j] = e.notes[k][j];
    }

    // What the walk through the simulation (show.hpp) draws: everything about cylinder 1, the waves in its pipe all the way to the tip, and one cycle at five places.
    static constexpr int WAVES = 72, HIST = 512, CYL_AT = 32, SEC_AT = 48, OUT_AT = 84, BACK_AT = 156, SCOPE_AT = 228, HIST_AT = SCOPE_AT + 5 * Engine::SCOPE, BOOST_AT = HIST_AT + HIST * 2, INSIDE = BOOST_AT + 16;      // HIST: the last second of what goes to the speakers, the lowest and the highest of every 2 ms
    void inside(float* o) const {
        std::fill(o, o + INSIDE, 0.0f); if (!engine) return;
        const Engine& e = *engine; const Fitted& f = e.system(); const Engine::Inside c = e.inside(0); const Telemetry t = e.telemetry();
        const int nc = std::min(16, e.cylinders()), ns = std::min<int>(12, static_cast<int>(f.pipes.size()));
        const double head[] = {std::fmod(e.seconds(), 8.0), e.crankDeg(), t.rpm, static_cast<double>(nc), c.after, c.P * 1e-5, c.T, c.V * 1e6, c.m * 1e6, c.fresh, c.xb, static_cast<double>(c.burning), c.start, c.dur, c.Q, c.ex, c.in, c.out * 1e3,
                               t.map, t.boost, e.soundSpeed(), static_cast<double>(ns), t.throttle, static_cast<double>(t.running), studio.pace, held, e.spec.cyl[0].headerLen, e.spec.headerDia};
        for (size_t i = 0; i < sizeof head / sizeof *head; ++i) o[i] = static_cast<float>(head[i]);
        o[29] = static_cast<float>(picked);
        { const Engine::Forced q = e.forced(); const double b[] = {q.spin, q.turns, q.phase, q.flow, q.vent, q.shut, q.behind, q.loud, q.ratio}; for (size_t i = 0; i < sizeof b / sizeof *b; ++i) o[BOOST_AT + i] = static_cast<float>(b[i]); }
        for (int i = 0; i < nc; ++i) o[CYL_AT + i] = static_cast<float>(e.cylPressure(i) * 1e-5);
        double whole = 0; for (int k = 0; k < ns; ++k) { const PipeSpec& p = f.pipes[k]; whole += p.len; o[SEC_AT + k * 3] = static_cast<float>(p.len); o[SEC_AT + k * 3 + 1] = static_cast<float>(p.dia); o[SEC_AT + k * 3 + 2] = static_cast<float>(p.part); }
        const double first = e.spec.cyl[0].headerLen; whole += first;                              // evenly along the way from the valve to the open end, in kPa
        for (int i = 0; i < WAVES; ++i) {
            double x = (i + 0.5) / WAVES * whole, a = 0, b = 0;
            if (x < first) e.headerWaves(0, x / first, a, b); else { x -= first; int k = 0; while (k + 1 < ns && x > f.pipes[k].len) x -= f.pipes[k++].len; e.pipeWaves(0, k, std::min(1.0, x / f.pipes[k].len), a, b); }
            o[OUT_AT + i] = static_cast<float>(a * 1e-3); o[BACK_AT + i] = static_cast<float>(b * 1e-3);
        }
        float* s = o + SCOPE_AT; std::copy(e.pv, e.pv + Engine::PV, s); for (int q = 0; q < 3; ++q) std::copy(e.seen[q], e.seen[q] + Engine::SCOPE, s + (q + 1) * Engine::SCOPE); std::copy(heard, heard + Engine::SCOPE, s + 4 * Engine::SCOPE);
        o[28] = static_cast<float>(played % 65536); for (int i = 0; i < HIST; ++i) for (int q = 0; q < 2; ++q) o[HIST_AT + i * 2 + q] = sent[(played + i) % HIST][q];
    }

private:
    // One number that isn't a number would stay in every filter and pipe it meets, and the sound would be gone for good. Then the engine and
    // the microphones are built afresh, as they were set, and what you hear of it is a short gap.
    static bool broken(const float* a, int frames) { float all = 0; for (int i = 0; i < frames * 2; ++i) all += a[i]; return !std::isfinite(all); }
    void mend() {
        const auto l = engine->levels(); const Telemetry t = engine->telemetry(); const int m = studio.mic; const double loud = studio.volume, slow = studio.pace; const bool far = studio.tunnel;
        engine = std::make_unique<Engine>(garage()[picked], false); engine->setLevels(l[0], l[1], l[2], l[3]); engine->fit(parts); engine->retune(tune); engine->watched = watch; engine->alone = solo;
        studio.~Studio(); new (&studio) Studio; studio.mic = m; studio.volume = loud; studio.pace = slow; studio.tunnel = far;
        if (t.running || t.cranking) { engine->warmStart(); if (t.gear > 0 && !automatic && !mode) engine->shift(1); }
        driver.reset(); level = 0; refit = false; std::fill(audio, audio + BLOCK * 2, 0.0f);
    }
    // A standing engine rests when it has been out of earshot for a second, echoes and all.
    static constexpr int REST = 48000; int quiet = 0;
    bool silent(int frames) const { for (int i = 0; i < frames * 2; ++i) if (std::fabs(audio[i]) > 1e-5f) return false; return true; }
    AutoDriver driver;
    double throttle = 0, brake = 0, clutch = 0, level = 0;
    double held = 0; bool watch = false, solo = false, refit = false; int picked = 0; float heard[Engine::SCOPE]{}, sent[HIST][2]{}, low = 9, high = -9; int part = 0; unsigned played = 0;
    bool automatic = false, traction = true, tooFast = false;
    uint32_t chosen = 0;
    int  mode = 0;                                     // 0 the person drives, 1 the demo, 2 passes the roadside mic
    float audio[BLOCK * 2];
    static constexpr int TAIL = 240; float tail[TAIL * 2]{}; int left = 0;      // the last 5 ms of the engine before
    static bool same(const Parts& a, const Parts& b) { return a.manifold == b.manifold && a.cat == b.cat && a.mid == b.mid && a.muffler == b.muffler && a.exit == b.exit && a.valve == b.valve && a.metal == b.metal && a.intake == b.intake && a.pipe == b.pipe && a.tip == b.tip; }

    // Laps past the roadside microphone: flat out until it is behind, then slow for the next pass.
    void passes() {
        const double x = studio.carX, v = engine->speed(), slow = std::min(22.0, engine->topSpeed() * 0.4);
        engine->setAutomatic(true); engine->setClutch(0);
        const bool go = x > -Studio::ROAD * 0.80 && x < 60;
        engine->setThrottle(go || v < slow * 0.8 ? 1.0 : 0.0);
        engine->setBrake(!go && v > slow ? 0.7 : 0.0);
    }
};
