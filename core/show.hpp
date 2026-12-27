// SPDX-License-Identifier: MIT
// "How the sound is made": the walk through the simulation that every app opens with. You hear an engine, slow it down, follow
// one cylinder through its four strokes, ride the pressure pulse down the exhaust, speed the same clock up again until the
// pulses are a note, and then change the engine yourself. Nothing in it is an animation made beforehand: the piston, the
// valves, the burn, the numbers, the waves in the pipe and the curves are read from the engine that is being heard (Host::inside).
// Only the shapes of the flames are drawn freely; how far they reach, how hot they are and when is the simulation's.
// Until an app has sound, an engine of its own runs unheard. The words are here too, so all apps say the same.
// After that come six pages on boost: a turbo, how it spools and what happens when you lift, and the same for a supercharger. They
// have an engine that has one, the pages can let you hear it without the rest of the engine, and all of it is read from Engine::forced().
//
// It draws in the orders of apps/phone/sheet.hpp, and adds two:  5 glow [5, x,y, r, r,g,b,a]  6 disc [6, x,y, r, r,g,b,a]
// Color means temperature, here as everywhere: pale blue air, and red to white for hot. Pressure and sound are chalk.
#pragma once
#include "host.hpp"

class Show {
public:
    static constexpr int PAGES = 15;
    enum Page { Title, Idle, Intake, Compression, Combustion, Exhaust, Pipe, Note, Live, Turbo, Spool, Lift, Blower, Whine, Bypass };       // from Turbo on: the part about boost, which can also be opened by itself
    enum Say { Head, Text, Small, Button, Other, Off, On, Leave };  // Other: Live for an engine without a muffler; Off and On: what the page's switch says, before and after; Leave: Live's way out, because its main button goes on
    enum Switch { None, NoMuffler, Alone, OtherValve };             // what that switch changes: the muffler comes off, only the turbo or the supercharger is heard (or the other way round, see alone()), the blow-off valve flutters or stops fluttering
    struct Rgb { double r, g, b; };
    std::vector<float> v;                                             // the orders of the last draw()

    // Follows this engine, or Adam's CC where the drawing has no cylinder to show: a rotor, a two-stroke, a diesel.
    static int follows(int engine) { const EngineSpec& s = garage()[engine]; if (s.kind == Kind::FourStroke && !s.diesel && !s.flap && s.layout != Layout::Radial && s.cyl.size() > 1) return engine; for (size_t i = 0; i < garage().size(); ++i) if (garage()[i].id == "vw-cc") return static_cast<int>(i); return 0; }
    // Has this engine a muffler that can come off?
    static bool muffled(int engine) { const EngineSpec& s = garage()[engine]; if (!s.line.fixed) return true; for (const PipeSpec& p : s.exhaust) if (p.part == Part::Muffler) return true; return false; }
    // The engine a page is about: that one, or for boost one that has it. The supercharger is always the Mini's, because it is one of those whose rotors look as they are drawn here.
    static int shows(int engine, int page) {
        const auto named = [](const char* id) { for (size_t i = 0; i < garage().size(); ++i) if (garage()[i].id == id) return static_cast<int>(i); return 0; };
        if (page >= Blower) return named("mini-r53");
        if (page >= Turbo) { const EngineSpec& s = garage()[engine]; return follows(engine) == engine && s.blown == Blown::Turbo && s.bov != Valve::None ? engine : named("vw-cc"); }
        return follows(engine);
    }
    static Switch switches(int engine, int page) { return page == Live ? muffled(engine) ? NoMuffler : None : page == Spool || page == Whine || page == Bypass ? Alone : page == Lift ? OtherValve : None; }
    // Is only the turbo or the supercharger to be heard? Two pages begin that way.
    static bool alone(int page, bool switched) { return page == Spool || page == Whine ? !switched : page == Bypass && switched; }
    // The valve on the page about lifting off: the factory's, or the other kind.
    static Valve valve(int engine, bool switched) { const Valve v = garage()[engine].bov; return !switched ? v : v == Valve::Flutter ? Valve::BlowOff : Valve::Flutter; }
    static bool pedal(int page) { return page == Live || page == Spool || page == Lift || page == Bypass; }                 // has it a gas pedal for you?
    static int  mic(int page) { return page >= Turbo ? 1 : 0; }                                                          // boost is made under the hood, so that is where you listen
    // Your foot, and whether the page's switch is on.
    void press(double gas, bool on) { if (gas > 0.02) yoursNow = true; foot = gas; if (switched != on) { switched = on; flip(); } }

    void open(int engine, const double* levels, int at0 = Title) {
        which = engine; const EngineSpec& s = spec(); own = std::make_unique<Host>(); own->select(engine, levels[0], levels[1], levels[2], levels[3]); own->set(P_WATCH, 1); own->set(P_MIC, mic(at0)); own->engine->warmStart(); const double turns = at0 >= Turbo ? steadyRpm(at0) : slow(); own->set(P_HOLD, turns); own->set(P_THROTTLE, 1);
        count = static_cast<int>(s.cyl.size()); news.clear(); bits.clear(); past.clear(); page = -1; tall = 0; foot = 0; yoursNow = switched = false; loudest = scaled = 0.3; time = at = 0; load = 0; fed = warm = idle = 0; sized = false; mine = true; wait = heardOnce ? 1 : 0; pace = wait > 0 || at0 >= Turbo ? 1 : 0.02; breath = 48; breathe(8);       // it needs a second to breathe itself in. All at once that was a picture that stood still for up to half a second, so most of it is done while the first pictures are drawn, see draw()
        own->inside(mail); measure(mail);
    }
    // The engine of its own does what the page's switch says, as the one that is heard does.
    void flip() { if (!own || page < Turbo) return; own->set(P_MIC, mic(page)); own->set(P_ALONE, alone(page, switched)); if (page <= Lift) { own->set(P_BOV, static_cast<int>(valve(which, page == Lift && switched))); own->retune(); } }
    void close() { own.reset(); news.clear(); bits.clear(); page = -1; }
    // The latest from the engine that is heard: Host::INSIDE numbers. A new one runs in real time for a moment, until its cylinders breathe as they would, and slows down before your eyes and ears.
    void feed(const float* in) { if (static_cast<int>(in[29]) != which) return; heardOnce = true; wait = 0; if (fed <= 0) { warm = page < 0 || slowly(page) ? 0.7 : 0; news.clear(); } fed = 0.5; push(in); mine = false; if (!sized && warm <= 0) { sized = true; measure(in); } }
    // What that engine should do now: how slow, held at how many rpm (0: it is free), and whether it is to be heard.
    double wantPace() const { return warm > 0 ? 1 : pace; }
    double wantHold() const { return warm > 0 ? page >= Turbo ? steadyRpm(page) : slow() : hold; }
    double wantThrottle() const { return page >= Turbo ? warm > 0 && page != Spool ? 1 : gasNow : wantHold() > 0 || (page == Live && foot > 0.02) ? 1 : 0; }
    bool   silent() const { return page <= Title; }

    // Moves on by dt seconds and draws the page on a sheet of w by h.
    void draw(int to, double dt, double w, double h) {
        v.clear(); U = clampd(std::min(w / 560, h / 560), std::min(w, h) < 200 ? 0.85 : 1, 1.6); w /= U; h /= U; W = w; H = h; dt = clampd(dt, 0, 0.1); time += dt;
        if (to != page) {                                               // from real time into slow motion: the throttle opens first, because slowed down it would take minutes, and then you hear and see the engine slow down
            if (slowly(to) && !slowly(page) && page >= 0 && fed > 0) { warm = 0.7; pace = 1; }
            if (page == Title && !slowly(to)) pace = 1;
            page = to; since = 0; bits.clear(); rings.clear(); note.clear(); top = 0; past.clear(); most2 = topTurns = let = still = 0; yoursNow = switched = false; foot = 0; flip();
        }
        since += dt; steer(dt); fed -= dt; wait -= dt; if (warm > 0) warm -= dt;
        if (fed <= 0 && own) {
            const bool ready = breath <= 0; if (!ready) { own->set(P_PACE, 1); own->set(P_HOLD, hold); own->set(P_THROTTLE, page >= Turbo ? gasNow : hold > 0); breathe(3); } if ((ready && !mine) || (!ready && breath <= 0)) join(); mine = true;
            if (breath <= 0) { own->set(P_PACE, pace); own->set(P_HOLD, hold); own->set(P_THROTTLE, page >= Turbo ? gasNow : hold > 0); if (hold <= 0 && since < dt * 1.5) own->engine->warmStart(); for (double left = clampd(dt * RATE + rest, 0, 4800); ;) { const int n = std::min(1024, static_cast<int>(left)); if (n < 1) { rest = left; break; } own->render(n); left -= n; } own->inside(mail); push(mail); } }
        if (news.empty()) { if (!own) return; own->inside(mail); push(mail); }
        follow(dt); resting(); latch(); if (page >= Turbo) remember(dt);
        zoom += ((page == Combustion ? 1 - 0.85 * smooth01(((after < 500 ? after : 0) - 30) / 80) : 0) - zoom) * (1 - std::exp(-dt * 5));      // close while it burns, then back, so the piston stays in the picture
        switch (page) {
            case Idle: case Note: together(); break;
            case Pipe: wholePipe(dt); break;
            case Live: yours(); break;
            case Turbo: case Spool: case Lift: case Blower: case Whine: case Bypass: boosted(); break;
            case Title: { const double foot = clampd(H * 0.24, 54, 150); cylinder(0, 0, W, H - foot); output(8, H - foot + 6, W - 16, foot - 8, "the sound you will hear"); break; }
            default: stroke(); break;
        }
        if (page != Title && page != Live) { if (page >= Intake && page <= Exhaust) box(0, 0, W, 21, FLOOR); speed(); }
    }

    static std::string say(int engine, int page, int what) {
        const EngineSpec& s = garage()[engine]; const std::string ratio = fixed(s.compression, s.compression == std::floor(s.compression) ? 0 : 1);
        switch (page * 8 + what) {
            case 0: return "No sound files.\nJust physics.";
            case 1: return "There are no recordings in this app. Manifold simulates the gas, the pressure and the moving parts of a running engine, and the sound comes out of that. Start it and listen.";
            case 2: return "";                                          // the app puts the engine's name here
            case 3: return "Start the engine";
            case 8: return "You are hearing math";
            case 9: return "Your device works this sound out as you listen, 96,000 steps for every second. Now slow the engine down and follow one cylinder, to see where the sound comes from.";
            case 10: return "Live";
            case 11: return "Slow it down";
            case 16: return "Intake";
            case 17: return "This is the same engine, slowed down, and the sound is slowed with it. The intake valve opens, the piston moves down, and a fresh charge of air and fuel flows in.";
            case 18: return "Stroke 1 of 4";
            case 24: return "Compression";
            case 25: return "The intake valve closes and the rising piston squeezes the charge into the small space above it. That heats it past 300\xC2\xA0\xC2\xB0" "C before any fire. The compression ratio is " + ratio + " to 1.";
            case 26: return "Stroke 2 of 4";
            case 32: return "Combustion";
            case 33: return "The spark plug fires just before the piston reaches the top. A flame spreads through the charge, the pressure shoots up and drives the piston down. This is the power stroke.";
            case 34: return "Stroke 3 of 4";
            case 40: return "Exhaust";
            case 41: return "The exhaust valve opens while the gas is still well above outside pressure. It rushes out and sends a pressure pulse down the pipe. Sound is changing pressure, so it begins here.";
            case 42: return "Stroke 4 of 4";
            case 48: return "Shaped by the exhaust";
            case 49: return "The pulse runs through the whole exhaust. Wherever the pipe changes width, and at its open end, part of it is reflected. Every exhaust reflects differently, so every car has its own voice.";
            case 50: return "From pulse to sound";
            case 56: return "Pulses become a note";
            case 57: return "Each combustion sends one pulse. Now only the clock speeds up, from slow motion back to real time. The pulses crowd together until your ear stops counting them and hears a note.";
            case 58: return "From pulse to sound";
            case 64: return "Now change the engine";
            case 65: return "Hold the gas. Then take off the muffler while it runs. No sound file is swapped: the pipe in the simulation changes, so the pressure in it changes, and so does what you hear.";
            case 68: return "Hold the gas. More air and fuel burn, the pressure rises, the engine speeds up, and the sound follows. All of it is worked out as you listen.";      // with nothing to take off
            case 66: return "Live";
            case 67: return "Next: turbos"; case 71: return "Start driving";
            case 69: return "Remove muffler"; case 70: return "Put it back";
            case 72: return "A turbo runs on exhaust";
            case 73: return "Exhaust gas spins the turbine. A shaft turns the compressor, which packs more air into the cylinders. Squeezing heats the air, so an intercooler cools it on the way. More air can burn more fuel: more power.";
            case 74: case 82: case 90: return "Turbo " + std::to_string(page - Live) + " of 3 \xC2\xB7 " + s.name;
            case 80: return "Why it whistles";
            case 81: return "Only the turbo now. On the gas, more exhaust spins it up. No wheel is perfectly even, so it whistles once per turn, in a rush of air. The wheel takes time to speed up: turbo lag. At full boost the wastegate opens to hold it.";
            case 85: case 109: return "Add the engine";
            case 86: return "Turbo only";
            case 88: return "Lift off the gas";
            case 89: return "The throttle shuts, but the turbo still pushes. A diverter valve, a blow-off valve that vents into the intake, lets the trapped air out: pshh. If its spring barely holds the pressure, it opens and shuts again and again: the flutter.";
            case 93: return s.bov == Valve::Flutter ? "Clean blow-off" : "Let it flutter"; case 94: return s.bov == Valve::Flutter ? "Let it flutter" : "Clean blow-off";
            case 96: return "Driven by a belt";
            case 97: return "The crankshaft drives two rotors by belt. Their lobes carry air around the housing and push in more than the engine can swallow, so pressure builds. No lag, but boost grows with the revs, and turning the rotors costs power.";
            case 98: case 106: case 114: return "Supercharger " + std::to_string(page - Lift) + " of 3 \xC2\xB7 " + s.name;
            case 104: return "Why it whines";
            case 105: return "Roots rotors carry air, they don't squeeze it. As each pocket opens, the boost beyond bursts back in: " + std::to_string(s.rotors.pockets) + " pulses per turn. Slow the clock and you can count them. At full speed they are a whine, and it climbs with the revs.";
            case 110: case 117: return "Supercharger only";
            case 112: return "Lift, and it hushes";
            case 113: return "Off the gas, vacuum opens a bypass valve and the air goes round in a circle. The rotors spin as fast as before, but no pressure bursts back into the pockets, so the whine fades. No recording did that, only math.";
            case 115: return "Start driving";
            case 118: return "Add the engine";
            default: return what == Button ? "Next" : "";
        }
    }

private:
    static constexpr int N = Host::INSIDE;
    struct Pt { double x, y; };
    struct Bit { double x, y, vx, vy, warm, life; int where; };      // a speck of gas: in the runner (0), in the cylinder (1) or on its way out (2). In bores, from the middle of the deck
    std::unique_ptr<Host> own; std::vector<std::array<float, N>> news; std::vector<Bit> bits; float mail[N]{}; std::array<float, N> now{};
    int which = 0, page = -1, count = 4; double W = 0, H = 0, U = 1, time = 0, since = 0, fed = 0, rest = 0, at = 0, after = 0, was = 0, moved = 0, warm = 0, pace = 1, hold = 0, load = 0, shown = 0, front = 9, zoom = 0, near = 1, full = 60; uint32_t dice = 2463534242u;
    const EngineSpec& spec() const { return garage()[which]; }
    static bool slowly(int p) { return p == Title || (p >= Intake && p <= Note); }
    // Boost is heard in motion, as in a car: on these pages the revs climb while there is a foot on the gas and fall when it lifts, between these two. At one speed a whistle and a whine are just a beep.
    double steadyRpm(int p) const { return std::min(p == Turbo ? 1900.0 : p == Spool ? 1900.0 : p == Lift ? 2600.0 : p == Blower ? 1600.0 : p == Whine ? 1500.0 : 2400.0, 0.4 * spec().redline); }
    double highRpm(int p) const { return std::min(p == Turbo ? 4000.0 : p == Spool ? 4200.0 : p == Lift ? 4400.0 : p == Blower ? 4200.0 : p == Whine ? 6000.0 : 5200.0, 0.85 * spec().redline); }
    void drive(double dt, double up) {
        const double low = steadyRpm(page), high = highRpm(page); if (hold <= 0) hold = clampd(now[2], low, high); if (gasNow > 0.05 && hold < high) hold = std::min(high, hold + (high - low) / up * gasNow * dt); else { const double to = gasNow > 0.05 ? high : low; hold += (to - hold) * (1 - std::exp(-dt / 0.9)); }
    }
    double look() const { return page == Turbo ? 1 / 400.0 : page == Blower ? 1 / 300.0 : now[24]; }         // how slow the wheels are drawn: two pages show them as a timing light would, while the sound stays as it is
    double slow() const { return std::min(1500.0, 0.9 * spec().redline); }
    double fast() const { return std::min(3000.0, 0.9 * spec().redline); }
    double roll() { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return dice / 4294967296.0; }
    static double mix(double a, double b, double t) { return a + (b - a) * t; }
    static double mod(double a, double m) { a = std::fmod(a, m); return a < 0 ? a + m : a; }

    // How strong the pressure at the tailpipe is while it idles, for what is compared to it: taken only when it really idles, however soon somebody steps on the gas.
    void resting() {
        if (idle > 0 || (page != Idle && page != Live)) return;
        const double rpm = now[2]; if (since < 0.1) { rested = rpm; still = 0; } rested += (rpm - rested) * 0.06;
        if (foot > 0.02 || now[22] > 0.05 || pace < 1 || rpm < 60 || std::fabs(rpm - rested) > 0.08 * rested || (page == Live && rpm > 1.6 * spec().idle)) still = since;
        if (since - still < 1) return;
        for (int i = 0; i < Engine::SCOPE; ++i) idle = std::max(idle, std::fabs(static_cast<double>(now[Host::SCOPE_AT + 3 * Engine::SCOPE + i])));
    }
    // Out of slow motion the clock speeds up again, in half a second, as it slowed down.
    void quicken(double dt) { pace = pace > 0.98 ? 1 : std::min(1.0, pace * std::exp(dt * 12)); }
    // How high the pressure goes, for the scale of what shows it.
    void measure(const float* m) { full = 10; for (int i = 0; i < Engine::SCOPE; ++i) full = std::max(full, static_cast<double>(m[Host::SCOPE_AT + i])); full *= 1.12; }
    void breathe(int blocks) { for (; blocks > 0 && breath > 0; --blocks, --breath) own->render(1024); }
    // The engine of its own takes over the picture. It turns on until its piston is where the one in the picture is, or that would jump.
    void join() {
        own->set(P_PACE, 1); own->set(P_HOLD, hold); own->set(P_THROTTLE, page >= Turbo ? gasNow : hold > 0); if (hold > 0 && breath <= 0 && !mine) for (int i = 0; i < 5; ++i) own->render(1024);
        for (int i = 0; i < 3000 && mod(own->engine->inside(0).after - after, 720) > 6; ++i) own->render(8);
        own->inside(mail); if (!sized) measure(mail); news.clear(); push(mail);
    }
    double wait = 0; int breath = 0; bool mine = true, sized = false, heardOnce = false;      // for how long the engine that is heard may take to come, how much the own one has yet to breathe, whether it is the own one that is drawn

    // ---- which engine news is drawn -----------------------------------------------------------------------------------
    void push(const float* in) { news.emplace_back(); std::copy(in, in + N, news.back().begin()); if (news.size() > 14) news.erase(news.begin()); }
    // News comes about 64 times a second and not evenly. The picture runs a little behind it on a clock of its own, so the motion is even.
    void follow(double dt) {
        const auto gap = [](double a, double b) { double d = std::fmod(a - b, 8.0); return d > 4 ? d - 8 : d < -4 ? d + 8 : d; };      // seconds of the engine's own time, which starts again after eight
        const std::array<float, N>& z = news.back(); const double p = z[24], lag = 0.028 * p; at += dt * p; const double off = gap(z[0] - lag, at); if (std::fabs(off) > 0.12 * std::max(p, 0.02)) at += off; else at += off * (1 - std::exp(-dt * 5)); at = mod(at, 8);
        size_t k = news.size() - 1; while (k > 0 && gap(news[k - 1][0], at) >= 0) --k; const auto& b = news[k]; const auto& a = news[k ? k - 1 : 0]; const double span = gap(b[0], a[0]), t = span > 1e-9 ? clampd(gap(at, a[0]) / span, 0, 1) : 1;
        for (int i = 0; i < Host::HIST_AT; ++i) now[i] = static_cast<float>(mix(a[i], b[i], t));
        // The angle goes round, more than once between two pieces of news when the engine is fast.
        const double speed = (a[2] + b[2]) * 3, turns = std::round((speed * span - (b[4] - a[4])) / 720); was = after; after = mod(a[4] + (b[4] - a[4] + turns * 720) * t, 720); moved = mod(after - was, 720); if (moved > 700) moved = 0;
        if (t < 1 && b[10] < a[10]) for (int i : {9, 10, 11, 12, 13, 14}) now[i] = t < 0.5 ? a[i] : b[i];                         // a new charge: nothing in between
        // What was played runs on evenly, a little behind the news.
        std::copy(z.begin() + Host::HIST_AT, z.end(), now.begin() + Host::HIST_AT); now[28] = z[28]; { const auto off2 = [&](double x) { double d = std::fmod(z[28] - x, 65536); return d < -32768 ? d + 65536 : d > 32768 ? d - 65536 : d; }; heardTo += dt * 500; const double d = off2(heardTo) - 14; if (std::fabs(d) > 60) heardTo += d; else heardTo += d * (1 - std::exp(-dt * 3)); }
        load += (now[22] - load) * (1 - std::exp(-dt * 6));
    }
    double heardTo = 0;
    double scope(int row, double a) const { const double f = mod(a, 720) / 720 * Engine::SCOPE - 0.5; const int i = static_cast<int>(std::floor(f)); const auto g = [&](int k) { return static_cast<double>(now[Host::SCOPE_AT + row * Engine::SCOPE + (k + Engine::SCOPE) % Engine::SCOPE]); }; return mix(g(i), g(i + 1), f - i); }

    // How slow, and how fast it turns. Each page takes its time over its own part of the cycle, and hurries through the rest.
    void steer(double dt) {
        const EngineSpec& s = spec(); double from = 0, to = 0, rate = 60, quick = 620; near = 1;                  // degrees of the crank a second, on the screen
        switch (page) {
            case Title: from = 340; to = 1000; rate = 100; quick = 170; break; case Intake: from = s.ivo - 6; to = s.ivc + 4; rate = 74; break; case Compression: from = s.ivc - 12; to = 700; rate = 46; break;
            case Combustion: from = mod(now[12], 720) - 10; to = 720 + s.evo; rate = after > 640 || after < 42 ? 18 : 18 + 40 * smooth01((after - 42) / 40); break; case Exhaust: from = s.evo - 10; to = s.evc; rate = 48; break; case Pipe: from = s.evo - 16; to = 420; rate = 36; break;
            case Note: if (warm > 0 || wait > 0) { since = 0; hold = slow(); pace = 1; return; } hold = since < 13 ? slow() : slow() * std::pow(fast() / slow(), clampd((since - 13) / 3, 0, 1)); { const double want = std::exp(std::log(1 / 25.0) * (1 - clampd((since - 3.5) / 7, 0, 1))); pace = since < 0.6 ? pace + (want - pace) * (1 - std::exp(-dt * 8)) : want; } return;
            // Boost. The two that show how it is built run slowly, the others in real time, with a foot on the gas that comes and goes until yours takes over.
            // First the whine as it is, then the clock slows down until the pockets can be counted, comes back, and the revs climb.
            case Whine: { gasNow = 1; if (warm > 0 || wait > 0) since = 0; const double t = since - 10, low = steadyRpm(page), high = highRpm(page), slowest = std::log(1 / 16.0), to = t < 0 ? low : low * std::pow(high / low, 0.5 - 0.5 * std::cos(PI * std::min(t / 4.0, 1 + mod(t - 4, 9) / 4.5))); if (hold <= 0) hold = low; hold += (to - hold) * (1 - std::exp(-dt / 0.15)); if (since < 1) quicken(dt); else pace = std::exp(slowest * (smooth01((since - 1.0) / 1.8) - smooth01((since - 4.2) / 5.0))); return; }
            case Turbo: case Blower: case Spool: case Lift: case Bypass: { quicken(dt); const bool calm = page == Turbo || page == Blower; const double on = calm ? 5.0 : page == Spool ? 4.0 : 2.6, off = calm || page == Spool ? 2.4 : 2.6, before = page == Spool ? 0.8 : 0.3, t = mod(since - before, on + off); gasNow = yoursNow ? foot : since < before || t > on ? 0 : calm ? 0.8 : 1; drive(dt, on); return; }
            default: quicken(dt); hold = 0; return;
        }
        const double x = mod(after - from, 720), len = to - from, in = x < len ? 1 : std::max(clampd(1 - (720 - x) / 130, 0, 1), clampd(1 - (x - len) / 40, 0, 1)); hold = slow(); near = page == Title ? 1 : smooth01((in - 0.55) / 0.35);      // brakes early: the news is a little late
        const double want = clampd(mix(quick, rate, in) / (6 * hold), 0.002, 1); if (warm > 0 || wait > 0) { pace = 1; return; } if (pace > 0.1) pace = std::max(want, pace * std::exp(-dt * 4)); else pace += (want - pace) * (1 - std::exp(-dt * 14));
    }

    // ---- the sum behind it, with the engine's own numbers ---------------------------------------------------------------------
    // Taken at one moment of the cycle, and left standing until that moment comes again, so it can be read.
    std::string note; double P1 = 1, V1 = 1, sparkP = 20, sparkT = 700, most1 = 0, noted = 0; int latched = -1;
    bool passed(double a) const { return moved > 0 && moved < 200 && mod(a - was, 720) < moved; }
    static double area(const EngineSpec& s) { const double one = s.liters * 1000 / static_cast<double>(s.cyl.size()), bore = std::cbrt(4 * one * s.boreStroke / PI); return PI / 4 * bore * bore; }      // of a piston, in cm2
    void latch() {
        const EngineSpec& s = spec(); const double P = now[5], V = now[7], start = mod(now[12], 720); if (page != latched) { latched = page; V1 = 0; most1 = 0; } if (slowly(page) && page < Pipe && (warm > 0 || pace > 0.12 || since < 0.3)) return;      // only what is slow enough to be read off
        if (passed(s.ivc)) { P1 = P; V1 = V; } if (now[11] > 0.5 && passed(start)) { sparkP = P; sparkT = now[6]; }
        const auto tidy = [](double x) { return fixed(x, x < 9.95 ? 1 : 0); }; const auto said = [&](double x) { return std::stod(tidy(x)); };
        if (page == Intake && passed(s.ivc)) note = fixed(now[8] * now[9], 0) + " mg of fresh charge, in " + fixed((s.ivc - s.ivo) * 96000 / (6 * hold), 0) + " steps of math";
        if (page == Compression && V1 > 0 && passed(start - 1)) note = "volume \xC3\xB7 " + tidy(V1 / V) + ": pressure from " + tidy(P1) + " to " + tidy(P) + " bar";
        if (page == Combustion) { if (after > 60 && after < 700) most1 = 0; else { if (most1 > 0 && P < most1 * 0.985 && after < 60) { const double a = std::round(area(s)); note = tidy(most1) + " bar \xC3\x97 " + fixed(a, 0) + " cm\xC2\xB2 of piston = " + fixed(said(most1) * a * 1.0197e-3, 1) + " metric tons of force"; } most1 = std::max(most1, P); } }
        if (page == Exhaust && passed(s.evo)) note = tidy(P) + " bar in the cylinder, 1 bar outside";
        const double rpm = std::round(now[2] / 10) * 10; const bool real = page == Idle || (page == Note && pace > 0.999); if (page == Note && !real) note = "still " + fixed(std::round(hold), 0) + " rpm: only the clock changes";
        if (time - noted > 0.25 || time < noted) { noted = time; if (real) note = fixed(rpm, 0) + " rpm \xC3\xB7 60 \xC3\x97 " + std::to_string(count) + " cylinders \xC3\xB7 2 = " + fixed(rpm / 120 * count, rpm / 120 * count < 9.95 ? 1 : 0) + " a second"; if (page == Live) note = fixed(rpm, 0) + " rpm. 96,000 steps a second. 0 recordings."; }
    }
    bool oneLine(double w) const { return static_cast<double>(std::count_if(note.begin(), note.end(), [](char c) { return (c & 0xC0) != 0x80; })) * 6.75 <= w; }
    // In one line where it fits, else in two. Says how high it is.
    double sum(double x, double y, double w, int align = -1) {
        const double size = 13.5, X = align < 0 ? x : align ? x + w : x + w / 2;
        if (oneLine(w)) { words(note, X, y, size, align, CHALK); return 18; }
        size_t cut = note.find(' ', note.size() / 2 - 2); if (cut == std::string::npos) cut = note.size(); const double s = std::min(size, w / (std::max(cut, note.size() - cut) * 0.5)); words(note.substr(0, cut), X, y, s, align, CHALK); if (cut < note.size()) words(note.substr(cut + 1), X, y + 16, s, align, CHALK); return 34;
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
    static constexpr Rgb CHALK{0.933, 0.922, 0.886}, SOFT{0.70, 0.75, 0.76}, QUIET{0.545, 0.608, 0.627}, RULE{0.29, 0.353, 0.376}, IRON{0.133, 0.169, 0.184}, IRON2{0.212, 0.263, 0.282}, FLOOR{0.059, 0.075, 0.082}, COLD{0.561, 0.765, 0.851}, VIOLET{0.74, 0.70, 1};
    static Rgb blend(Rgb a, Rgb b, double t) { return {mix(a.r, b.r, t), mix(a.g, b.g, t), mix(a.b, b.b, t)}; }
    static Rgb hot(double t) { static const Rgb k[] = {{0, 0, 0}, {0.16, 0.02, 0.01}, {0.52, 0.09, 0.03}, {0.86, 0.24, 0.06}, {1, 0.48, 0.13}, {1, 0.74, 0.34}, {1, 0.95, 0.82}}; const double x = clampd(t, 0, 1) * 6; const int i = std::min(5, static_cast<int>(x)); return blend(k[i], k[i + 1], x - i); }
    // What a fire of heat t (0 to 1) looks like, as in the engine's own drawing (GAS in gl.js).
    static Rgb fire(double t) { Rgb c{0.34 * smooth01(t / 0.3), 0.07 * smooth01(t / 0.3), 0.03 * smooth01(t / 0.3)}; c = blend(c, {0.86, 0.30, 0.11}, smooth01((t - 0.24) / 0.30)); c = blend(c, {1, 0.62, 0.24}, smooth01((t - 0.50) / 0.30)); return blend(c, {1, 0.90, 0.64}, smooth01((t - 0.76) / 0.24)); }
    static std::string fixed(double x, int d) { char t[40]; std::snprintf(t, sizeof t, "%.*f", d, x); std::string s = t; const size_t dot = s.find('.'); for (int i = static_cast<int>(dot == std::string::npos ? s.size() : dot) - 3; i > (x < 0 ? 1 : 0); i -= 3) s.insert(i, ","); return s; }

    // ---- the cylinder, cut open ----------------------------------------------------------------------------------------
    // Everything in bores: x from the middle, y down from the edge of the head. The roof is as high as the clearance volume asks for.
    double cx = 0, cy = 0, k = 1;
    Pt P(double x, double y) const { return {cx + x * k, cy + y * k}; }
    std::vector<Pt> all(std::initializer_list<Pt> l) const { std::vector<Pt> o; for (const Pt& q : l) o.push_back(P(q.x, q.y)); return o; }
    double bored() const { return 1 / spec().boreStroke; }      // the stroke, in bores
    double roof() const { return clampd(2 * bored() / (spec().compression - 1) * 0.92, 0.10, 0.34); }
    double crown(double a) const { const double r = bored() / 2, l = bored() * spec().rodRatio, t = a * PI / 180; return r + l - r * std::cos(t) - std::sqrt(l * l - std::pow(r * std::sin(t), 2)) + 0.012; }      // how far down the piston is
    // How far it is from the plug to the wall, the roof or the piston, in this direction.
    double reach(double c, double s, double y0, double py) const {
        double d = 9; const double R = roof(); if (c > 1e-6) d = std::min(d, 0.5 / c); if (c < -1e-6) d = std::min(d, -0.5 / c); if (s > 1e-6) d = std::min(d, (py - y0) / s);
        for (int q : {-1, 1}) { const double den = s - 2 * R * q * c; if (den < -1e-6) d = std::min(d, (-R - y0) / den); }          // the roof: y = -R + 2R|x|
        return std::max(0.0, d);
    }
    static Rgb gasColor(double T, double fresh, double& a) {       // cool air is blue and fades as it is squeezed hot; burned gas glows
        if (fresh > 0.5) { const double w = smooth01((T - 363) / 210); a = mix(0.34, 0.10, w); return blend(COLD, QUIET, w); }
        const double t = clampd((T - 500) / 2100, 0, 1); a = 0.18 + 0.72 * t; return hot(0.30 + 0.62 * std::pow(t, 0.7));
    }
    // From the roof (0) to the piston (1), so what is drawn in there stretches with it and stays inside.
    Pt in(double u, double t, double py) const { const double R = roof(), top = -R + 2 * R * std::fabs(u) + 0.01; return {u, top + t * std::max(0.01, py - 0.01 - top)}; }
    void cylinder(double x, double y, double w, double h) {
        const double S = bored(), R = roof(), r = S / 2, rod = S * spec().rodRatio, up = R + 0.80, down = S + 0.72, tall = up + down; const bool title = page == Title;
        const double k0 = std::min(h * 0.97 / tall, w * 0.94 / 2.5), k1 = std::min(w * 0.60, h / 1.30), z = title ? 0 : zoom; k = k0 * std::pow(k1 / k0, z); cx = x + w / 2; cy = mix(y + (h - tall * k0) / 2 + up * k0, y + (R + 0.42) * k1, z);
        const double a = after, py = crown(a), T = now[6], xb = now[10], fresh = now[9], ex = now[15], inn = now[16], ph = a > 400 ? a - 720 : a, evo = spec().evo; const bool lit = xb > 0.0005 && ph > -60 && ph < 330;
        const double tilt = std::atan(2 * R), ct = std::cos(tilt), st = std::sin(tilt), lift = 0.17, wide = 0.30, vx = 0.245, vy = -R + 2 * R * vx;
        // What has burned and what has not have a heat each: squeezed together, but only one of them is on fire. Both follow from the pressure, the mean temperature and the burned share.
        const double b = std::max(xb, 0.03), Tu = std::min(T, sparkT * std::pow(std::max(0.1, now[5] / sparkP), 0.248)), Tb = clampd((T - (1 - b) * Tu) / b, T, 3000), heat = std::pow(clampd(((lit ? Tb : T) - 450) / 2150, 0, 1), 0.6), bright = lit ? smooth01((heat - 0.12) / 0.5) * (1 - 0.75 * smooth01((ph - 70) / 70)) : 0;

        // the gas
        const std::vector<Pt> room = all({{-0.5, 0}, {0, -R}, {0.5, 0}, {0.5, py}, {-0.5, py}}); shape(room, FLOOR); double alpha; const Rgb cool = gasColor(T, 1, alpha); front = 9;
        if (lit) { shape(room, cool, alpha * (1 - xb)); flame(room, py, ph, xb, clampd(xb * Tb / T, 0, 1), heat, bright); }
        else if (ph < 0 || a > 330) { const double old = clampd(1 - fresh, 0, 1) * clampd((640 - a) / 100, 0, 1); shape(room, cool, alpha); shape(room, fire(heat), old * 0.4); }
        else shape(room, fire(heat), 0.55);
        const double spark = spec().diesel ? 0 : mod(ph - now[12] + 360, 720) - 360, sp = spark > -0.5 && spark < 6 && (now[11] > 0.5 || xb > 0) ? 1 - std::max(0.0, spark) / 6 : 0;
        specks(py, a, inn, ex, lit, ph, false);

        // the head and the ways in and out
        shape(all({{-0.60, 0}, {-0.5, 0}, {0, -R}, {0.5, 0}, {0.60, 0}, {0.60, -R - 0.10}, {0.40, -R - 0.36}, {-0.40, -R - 0.36}, {-0.60, -R - 0.10}}), IRON);
        const double hotPipe = clampd(0.28 + 0.4 * load, 0, 0.7);
        for (int q : {-1, 1}) {
            const bool out = q > 0; std::vector<Pt> A, B; for (int i = 0; i <= 14; ++i) { const double t = i / 14.0; Pt m; double half, nx, ny; way(q, t, m, half, nx, ny); A.push_back(P(m.x + nx * half, m.y + ny * half)); B.insert(B.begin(), P(m.x - nx * half, m.y - ny * half)); }
            std::vector<Pt> all2 = A; all2.insert(all2.end(), B.begin(), B.end()); shape(all2, FLOOR); const double p = out ? (now[Host::OUT_AT] + now[Host::BACK_AT]) / 60 : 0;
            if (out) shape(all2, hot(hotPipe), 0.28 + 0.4 * clampd(p, 0, 1)); else shape(all2, COLD, 0.13 + 0.12 * inn);
            line(A, 2, SOFT, 0.75); line(B, 2, SOFT, 0.75);
        }
        specks(py, a, inn, ex, lit, ph, true);
        // block and liner
        const Rgb glowing = fire(std::min(1.0, heat)); const double shine = bright * 0.9 * smooth01((xb - 0.04) / 0.4);
        for (int q : {-1, 1}) { shape(all({{q * 0.5, 0}, {q * 0.60, 0}, {q * 0.60, S + 0.42}, {q * 0.5, S + 0.42}}), IRON2); line(all({{q * 0.5, 0}, {q * 0.5, S + 0.42}}), 2, CHALK, 0.9); if (shine > 0) line(all({{q * 0.5, 0}, {q * 0.5, py}}), 3, glowing, shine); for (int i = 0; i < 4; ++i) shape(all({{q * 0.64, 0.10 + i * S * 0.25}, {q * 0.72, 0.10 + i * S * 0.25}, {q * 0.72, 0.10 + i * S * 0.25 + S * 0.17}, {q * 0.64, 0.10 + i * S * 0.25 + S * 0.17}}), IRON); }

        // piston, rod and crank
        const double pin = py + 0.36, ang = a * PI / 180, gx = r * std::sin(ang), gy = pin + std::sqrt(rod * rod - gx * gx);
        { const double low = S + 0.72, t = clampd((low - pin) / std::max(0.1, gy - pin), 0, 1), ex2 = gx * t; line({P(0, pin), P(ex2, std::min(low, gy))}, 0.13 * k, IRON2); line({P(0, pin), P(ex2, std::min(low, gy))}, 0.075 * k, QUIET, 0.8); }
        shape(all({{-0.485, py}, {0.485, py}, {0.485, py + 0.50}, {0.33, py + 0.50}, {0.27, py + 0.30}, {-0.27, py + 0.30}, {-0.33, py + 0.50}, {-0.485, py + 0.50}}), blend({0.36, 0.42, 0.44}, glowing, 0.16 * bright)); line(all({{-0.485, py}, {0.485, py}}), 2.5, CHALK); if (shine > 0) line(all({{-0.485, py}, {0.485, py}}), 3.5, glowing, shine); if (sp > 0) line(all({{-0.25, py}, {0.25, py}}), 3, VIOLET, 0.7 * sp);
        for (int i = 0; i < 3; ++i) line(all({{-0.485, py + 0.07 + i * 0.055}, {0.485, py + 0.07 + i * 0.055}}), 1.4, FLOOR, 0.8);
        disc(cx, cy + pin * k, 0.075 * k, FLOOR); disc(cx, cy + pin * k, 0.052 * k, SOFT);
        if (page == Combustion && ph > -20 && ph < evo) { const double l = 0.40 * now[5] / full; if (l > 0.03) for (double q : {-0.30, 0.30}) { const double y0 = py + 0.03, y1 = y0 + l; line(all({{q, y0}, {q, y1}}), 3, CHALK, 0.95); shape(all({{q - 0.035, y1 - 0.02}, {q + 0.035, y1 - 0.02}, {q, y1 + 0.04}}), CHALK, 0.95); } }      // the push on it: as long as the pressure is high

        // the roof, the valves on their slopes, and the plug between them
        const auto edge = [&](Rgb c, double wd, double al) { line(all({{-0.5, 0}, {-vx - wide / 2 * ct, -R + 2 * R * (vx + wide / 2 * ct)}}), wd, c, al); line(all({{0.5, 0}, {vx + wide / 2 * ct, -R + 2 * R * (vx + wide / 2 * ct)}}), wd, c, al); line(all({{-vx + wide / 2 * ct, -R + 2 * R * (vx - wide / 2 * ct)}, {0, -R}, {vx - wide / 2 * ct, -R + 2 * R * (vx - wide / 2 * ct)}}), wd, c, al); }; edge(CHALK, 2, 0.9); if (shine > 0) edge(glowing, 3, shine);
        for (int q : {-1, 1}) {
            const double o = (q > 0 ? ex : inn) * lift, dx = -q * st * o, dy = ct * o, mx = q * vx + dx, my = vy + dy, ax = ct, ay = q * st, ux = q * st, uy = -ct;      // along the face, and up the stem
            const Rgb c = q > 0 ? blend(SOFT, hot(0.62), 0.30 + 0.3 * load) : SOFT; const auto pt = [&](double f, double s) { return P(mx + ax * f + ux * s, my + ay * f + uy * s); };
            shape({pt(-wide / 2, 0), pt(wide / 2, 0), pt(wide / 2 - 0.015, 0.03), pt(0.028, 0.13), pt(0.028, 0.70), pt(-0.028, 0.70), pt(-0.028, 0.13), pt(-wide / 2 + 0.015, 0.03)}, c); line({pt(-0.075, 0.70), pt(0.075, 0.70)}, 0.045 * k, CHALK);
            if (shine > 0) line({pt(-wide / 2, 0), pt(wide / 2, 0)}, 3, glowing, shine);
            if (sp > 0) line({pt(-wide / 2, 0), pt(wide / 2, 0)}, 3, VIOLET, 0.7 * sp);
            for (int i = 0; i < 4; ++i) { const double z1 = 0.42 + 0.25 * (i + 0.5) / 4; line({pt(-0.07, z1), pt(0.07, z1 + 0.035)}, 1.6, QUIET); }
        }
        const double gap = 0.045; shape(all({{-0.035, -R - 0.30}, {0.035, -R - 0.30}, {0.035, -R - 0.02}, {-0.035, -R - 0.02}}), IRON2); shape(all({{-0.05, -R - 0.62}, {0.05, -R - 0.62}, {0.05, -R - 0.28}, {-0.05, -R - 0.28}}), CHALK); line(all({{0, -R - 0.03}, {0, -R + 0.015}}), std::max(2.0, 0.012 * k), CHALK); line(all({{0.035, -R - 0.02}, {0.035, -R + 0.015 + gap}, {-0.008, -R + 0.015 + gap}}), std::max(1.6, 0.010 * k), SOFT);
        // The spark jumps the gap, white in the middle and violet around it.
        if (sp > 0) { const Pt m = P(0, -R + 0.015 + gap / 2); glow(m.x, m.y, k * 0.26 * (0.6 + 0.4 * sp), VIOLET, 0.75 * sp); glow(m.x, m.y, k * 0.07, {1, 1, 1}, sp); for (int i = 0; i < 2; ++i) { std::vector<Pt> bolt; for (int j = 0; j <= 4; ++j) bolt.push_back(P((j % 4 ? (hash(i * 7 + j + static_cast<int>(ph * 2)) - 0.5) * 0.035 : 0), -R + 0.015 + gap * j / 4)); line(bolt, std::max(1.6, 0.009 * k), i ? Rgb{1, 1, 1} : VIOLET, sp); } }
        if (title) return;
        // Skipping to the next time round: the other strokes are not what this page is about.
        const double dim = 0.6 * (1 - near) * (warm > 0 || pace > 0.12 ? 0 : 1); if (dim > 0.01) box(x, y, w, h + 2, FLOOR, dim);
        const double small = clampd(k0 * 0.075, 12, 14), names = 1 - z;
        if (page == Intake && k0 > 75 && w / 2 - 0.70 * k0 > 78 && cy - (R + 0.56) * k0 > 34) { const auto name = [&](const char* t, double px, double pyy, int al, Rgb c) { const Pt p = P(px, pyy); words(t, p.x, p.y, small, al, c); }; name("intake valve", -0.70, -R - 0.56, 1, SOFT); name("exhaust valve", 0.70, -R - 0.56, -1, SOFT); name("spark plug", 0, -R - 0.68, 0, SOFT); name("piston", 0, py + 0.27, 0, FLOOR); }
        else if (names > 0.02 && k0 > 72) { Pt m; double half, nx, ny; way(1, 1, m, half, nx, ny); const double Y = P(0, m.y + half).y + small + 5; words("intake", P(-1.20, 0).x, Y, small, -1, COLD, names); words("exhaust", P(1.20, 0).x, Y, small, 1, hot(0.68), names); }
        if (page == Combustion && z > 0.8) { const char* t = sp > 0 ? "spark" : lit && xb > 0.01 && xb < 0.55 ? "flame front" : "";
            // A key to the color, on a strip of its own: standing on the piston, the bare words named the piston.
            if (*t && k > 150) { const Pt p = P(0, py + 0.265); const double wide = sp > 0 ? 61 : 96, from = p.x - wide / 2; box(from, p.y - 15, wide, 22, FLOOR, 0.9); line({Pt{from + 6, p.y - 4}, Pt{from + 18, p.y - 4}}, 3, sp > 0 ? VIOLET : Rgb{0.42, 0.62, 1}); words(t, from + 23, p.y, 14, -1, CHALK); }
        }
    }
    // The middle of the intake (-1) or exhaust (1) port, t from the valve outward.
    void way(int q, double t, Pt& m, double& half, double& nx, double& ny) const {
        const double R = roof(), x0 = 0.245, y0 = -R + 2 * R * x0 - 0.015, tilt = std::atan(2 * R), x1 = x0 + std::sin(tilt) * 0.34, y1 = y0 - std::cos(tilt) * 0.34, x2 = 1.25, y2 = y1 - 0.06, u = 1 - t;
        m = {q * (u * u * x0 + 2 * u * t * x1 + t * t * x2), u * u * y0 + 2 * u * t * y1 + t * t * y2}; double dx = q * (2 * u * (x1 - x0) + 2 * t * (x2 - x1)), dy = 2 * u * (y1 - y0) + 2 * t * (y2 - y1); const double l = std::sqrt(dx * dx + dy * dy); nx = -dy / l; ny = dx / l; half = 0.125 + 0.01 * t;
    }
    static double hash(int i) { uint32_t x = static_cast<uint32_t>(i) * 2654435761u + 0x9E3779B9u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; x *= 3266489917u; x ^= x >> 16; return x / 4294967296.0; }
    // The flame. A thin, folded blue sheet grows from the plug; behind it golden tongues come up, curled by the turning charge, with dark between them.
    // Its reach is the burned share of the room, its color the heat of what has burned. All of it moves by the crank, so it is as slow as the engine.
    void flame(const std::vector<Pt>& room, double py, double ph, double xb, double part, double heat, double bright) {
        const double y0 = -roof() + 0.05, turn = ph * 0.017; const int seed = static_cast<int>(std::floor(now[14] * 0.1)) * 97; constexpr int M = 96;
        double d[M], area1 = 0; for (int i = 0; i < M; ++i) { const double q = i * 2 * PI / M; d[i] = reach(std::cos(q), std::sin(q), y0, py); area1 += d[i] * d[i] * PI / M; }
        const auto within = [&](double rad) { double s = 0; for (double x : d) s += std::pow(std::min(rad, x), 2) * PI / M; return s; }; double lo = 0, hi = 3; for (int i = 0; i < 18; ++i) { const double m = (lo + hi) / 2; if (within(m) < part * area1) lo = m; else hi = m; } const double rad = front = xb > 0.995 ? 9 : hi;
        const auto lobes = [&](double q, double p) { return 1 + 0.10 * std::sin(3 * q + turn * 2 + p) + 0.08 * std::sin(5 * q - turn * 3 + p * 1.7 + seed) + 0.06 * std::sin(8 * q + turn * 4 + p * 2.3) + 0.035 * std::sin(13 * q - turn * 5 + p); };
        const auto sheet = [&](double size, double p) { std::vector<Pt> o; for (int i = 0; i <= M; ++i) { const double q = i * 2 * PI / M, l = std::min(rad * size * lobes(q, p), d[i % M] * 0.985); o.push_back(P(std::cos(q) * l, y0 + std::sin(q) * l)); } return o; };
        // what has burned, seen through: faint while the tongues are bright, an even haze once they fade
        const double haze = smooth01((ph - 45) / 90); if (rad < 8) { shape(sheet(1, 0), fire(heat * 0.62), 0.16 + 0.40 * haze); } else shape(room, fire(heat * mix(0.62, 1, haze)), 0.16 + 0.40 * haze);
        { const Pt m = P(0, y0 + (py - y0) * 0.45); glow(m.x, m.y, k * std::min(0.62, 0.20 + rad * 0.55), fire(heat * 0.8), 0.34 * bright * smooth01(xb / 0.3)); }

        // the tongues
        constexpr int COUNT = 84, STEPS = 12; const double grow = smooth01((xb - 0.03) / 0.5), away = 0.9 * bright * (1 - 0.6 * haze);
        if (away > 0.01) for (int i = 0; i < COUNT; ++i) {
            const double h1 = hash(i * 5 + seed), h2 = hash(i * 5 + 1 + seed), h3 = hash(i * 5 + 2 + seed), h4 = hash(i * 5 + 3 + seed), h5 = hash(i * 5 + 4 + seed);
            double u = clampd((h1 - 0.5) * 0.94 + 0.07 * std::sin(turn * 1.3 + h3 * 6.28), -0.47, 0.47), t = clampd(h2 + 0.22 * std::sin(turn + h4 * 6.28), 0.03, 0.97), dir; const Pt c0 = in(u, t, py); const double far = std::hypot(c0.x, c0.y - y0), on = rad > 8 ? 1 : smooth01((rad * 0.94 - far) / 0.10); if (on < 0.02) continue;
            const double len = (0.09 + 0.42 * h3 * h3 * h3) * (0.45 + 0.55 * grow), ds = len / STEPS, deep = std::max(0.12, py + roof()), side = h5 < 0.5 ? -1 : 1; Pt p[STEPS + 1]; int n = 0;
            // They lie along the eddies the charge has at that spot, so neighbors bend alike, and each one curls up at its end.
            const auto eddy = [&](double x, double y) { return 2.3 * std::sin(x * 6.1 + turn * 0.9 + seed) + 1.7 * std::sin(y * 4.3 - turn * 1.2 + x * 3) + 0.9 * std::sin(x * 14 - y * 9 + turn * 1.7); }; dir = eddy(u, t * deep) + (h4 - 0.5) * 0.9;
            for (int j = 0; j <= STEPS; ++j) { const Pt q = in(u, t, py); if (rad < 8 && std::hypot(q.x, q.y - y0) > rad * 0.97) break; if (std::fabs(u) > 0.485 || t < 0.01 || t > 0.99) break; p[n++] = q; const double s1 = j / static_cast<double>(STEPS), want = eddy(u, t * deep) + (h4 - 0.5) * 0.9; dir += std::sin(want - dir) * 0.45 + side * 0.75 * s1 * s1 * s1; u += std::cos(dir) * ds; t += std::sin(dir) * ds / deep; }
            if (n < 4) continue;
            const double wd = (0.004 + 0.013 * h5 * h5 + 0.012 * h3 * h3) * (0.6 + 0.4 * grow), al = away * on * (0.3 + 0.7 * h2 * h2), flick = 0.80 + 0.20 * std::sin(turn * 5 + h1 * 40);
            const auto ribbon = [&](double by, Rgb c, double a) { std::vector<Pt> L, Rr; for (int j = 0; j < n; ++j) { const Pt& a0 = p[std::max(0, j - 1)]; const Pt& a1 = p[std::min(n - 1, j + 1)]; const double ex = a1.x - a0.x, ey = a1.y - a0.y, l = std::max(1e-6, std::hypot(ex, ey)), s = j / static_cast<double>(n - 1), half = wd * by * std::sin(PI * std::pow(s, 0.55)) + 0.0006; L.push_back(P(p[j].x - ey / l * half, std::min(py, p[j].y + ex / l * half))); Rr.push_back(P(p[j].x + ey / l * half, std::min(py, p[j].y - ex / l * half))); } L.insert(L.end(), Rr.rbegin(), Rr.rend()); shape(L, c, a); };
            ribbon(3.4, fire(heat * 0.60), al * 0.20); ribbon(1.7, fire(heat * 0.80), al * 0.55 * flick); ribbon(0.7, fire(std::min(1.0, heat * 1.06)), al * flick);
        }

        // the front: blue, only where it still has something to burn, and folded sheets of it behind
        const double blue = 1 - smooth01((xb - 0.35) / 0.5); if (blue < 0.01 || rad > 8) return; const Rgb pale{0.42, 0.62, 1}, deepBlue{0.12, 0.34, 0.95};
        shape(sheet(1, 0), deepBlue, 0.20 * blue * (1 - smooth01(xb / 0.5)));
        for (int s = 0; s < 3; ++s) { const double size = s == 0 ? 1 : s == 1 ? 0.74 : 0.48, a0 = s ? 0.34 : 1; const std::vector<Pt> o = sheet(size, s * 2.1); std::vector<Pt> run; const auto put = [&] { if (run.size() > 1) { line(run, 0.055 * k, deepBlue, 0.12 * blue * a0); line(run, 0.022 * k, deepBlue, 0.32 * blue * a0); line(run, std::max(1.2, 0.008 * k), pale, 0.85 * blue * a0); } run.clear(); };
            for (int i = 0; i <= M; ++i) { const double q = i * 2 * PI / M; if (rad * size * lobes(q, s * 2.1) < d[i % M] * 0.97) run.push_back(o[i]); else put(); } put(); }
    }
    // Specks carried along by the gas, as many as there is mass. They move by the crank, so in slow motion they are slow too.
    void specks(double py, double a, double in, double ex, bool burned, double ph, bool outside) {
        if (outside) { paint(ph, true); return; }
        const double step = clampd(moved, 0, 60), full = 74; int inside = 0; for (const Bit& b : bits) inside += b.where == 1;
        const double most = std::max(1.0, spec().liters / count * 1e6 * 1.19e-3 * (1 + now[19])), want = clampd(now[8] / most, 0.05, 1.4) * full; if (bits.empty()) { shown = py; for (int i = 0; i < static_cast<int>(want); ++i) bits.push_back({roll() - 0.5, roll() * std::max(0.02, py), 0, 0, burned ? 1.0 : 0.0, 1, 1}); }
        if (in > 0.01 && a > 330) { double due = step * 0.80 * std::sqrt(in); while (due > roll() && bits.size() < 190) { due -= 1; bits.push_back({0, 0, 0, 0, 0, 1 + roll() * 0.35, 0}); bits.back().vx = roll() * 2 - 1; } }
        const double push = clampd(now[17] / 60, 0, 6); const double drop = shown > 0 ? (py - shown) : 0; const bool jump = std::fabs(drop) > 0.4; const double from = std::max(0.02, shown); shown = py; const double R = roof();
        size_t n = 0;
        for (Bit& b : bits) {
            if (b.where == 0) { b.life -= step * 0.022 * (0.4 + in) * (0.8 + 0.4 * std::fabs(b.vx)); if (b.life <= 0) { const double t = b.vx; b.where = 1; const double e = in * 0.17; const int s = t < 0 ? -1 : 1; b.x = -0.245 + s * 0.16; b.y = -R + 2 * R * std::fabs(b.x) + 0.02 + e * 0.6; b.vx = s * (0.004 + 0.009 * roll()) + 0.004; b.vy = 0.010 + 0.018 * roll(); } }
            else if (b.where == 1) {
                if (!jump && b.y > 0) b.y *= py / from;
                const double shake = 0.0035 * std::sqrt(step) * (burned ? 1.8 : 1); b.vx += (roll() - 0.5) * shake; b.vy += (roll() - 0.5) * shake; const double calm = std::exp(-step * 0.009); b.vx *= calm; b.vy *= calm; b.x += b.vx * step; b.y += b.vy * step;
                if (burned && std::hypot(b.x, b.y + R - 0.04) < front) b.warm += (1 - b.warm) * std::min(1.0, step * 0.25);       // lit when the flame gets there
                if (ex > 0.01 && a > 90 && a < 420) { const double dx = 0.245 - b.x, dy = -R * 0.5 - b.y, l = std::sqrt(dx * dx + dy * dy) + 0.05, pull = step * (0.0010 + 0.0028 * push) * std::sqrt(ex) / l; b.x += dx * std::min(1.0, pull * 2.2); b.y += dy * std::min(1.0, pull * 2.2); if (l < 0.20 && b.x > 0.08) { b.where = 2; b.life = 0; b.vx = roll() * 2 - 1; b.warm = 1; } }
                if (std::fabs(b.x) > 0.48) { b.x = clampd(b.x, -0.48, 0.48); b.vx = -b.vx * 0.7; } const double top = -R + 2 * R * std::fabs(b.x) + 0.012; if (b.y < top) { b.y = top; b.vy = std::fabs(b.vy); } if (b.y > py - 0.012) { b.y = std::max(top, py - 0.012); b.vy = -std::fabs(b.vy) * 0.6; }
            } else { b.life += step * (0.0035 + 0.0050 * push); if (b.life > 1) continue; }
            bits[n++] = b;
        }
        bits.resize(n); int over = inside - static_cast<int>(want * 1.25 + 4); for (size_t i = 0; over > 0 && i < bits.size();) if (bits[i].where == 1) { bits[i] = bits.back(); bits.pop_back(); --over; } else ++i;
        if (a > 340 && a < 640) for (Bit& b : bits) if (b.where == 1) b.warm *= std::exp(-step * 0.02);
        paint(ph, false);
    }
    void paint(double ph, bool outside) {
        const double T = now[6], press = smooth01((T - 363) / 210), size = std::max(1.3, k * 0.0105), seenHot = ph > -60 && ph < 330 ? 0.75 * smooth01((ph - 60) / 70) : 0.85;       // while it burns the flame is drawn, not specks
        for (const Bit& b : bits) if ((b.where != 1) == outside) {
            if (b.where == 1) { const bool warm1 = b.warm > 0.5; const Rgb c = warm1 ? hot(0.42 + 0.5 * clampd((T - 700) / 1800, 0, 1)) : blend(COLD, {0.75, 0.78, 0.78}, press); const Pt p = P(b.x, b.y); disc(p.x, p.y, std::min(size, 3.2), c, warm1 ? seenHot : mix(0.95, 0.45, press)); }
            else { const int q = b.where ? 1 : -1; const double t = clampd(b.life, 0, 1); Pt m; double half, nx, ny; way(q, t, m, half, nx, ny); const double o = b.vx * half * 0.8, len = 0.05; const Pt p = P(m.x + nx * o, m.y + ny * o), e = P(m.x + nx * o + ny * len, m.y + ny * o - nx * len); line({p, e}, size * 1.5, q > 0 ? hot(0.80 - 0.28 * t) : COLD, q > 0 ? 0.95 : clampd((1.0 - t) * 3 + 0.35, 0, 0.95)); }
        }
    }

    // ---- one of the four strokes ---------------------------------------------------------------------------------------------
    // The cylinder has the height, and the readings stand beside it, or below it where there is more height than width. Below all of it runs what goes to the speakers.
    void stroke() {
        const double strip = H > 420 ? 40 : 0, h = H - strip; const bool wide = W > h * 1.05;
        if (wide) { const double side = clampd(W * 0.42, W < 360 ? 160 : 210, 460), x = W - side; cylinder(0, 20, x, h - 20); box(x, 0, side, h, FLOOR); fade(x, 20, h); const double y = std::max(std::max(24.0, h * 0.08), (h - 340) / 2); readings(x + 8, y, side - 16, h - y - 6); }
        else { const double foot = clampd(h * 0.38, 72, 212); cylinder(0, 20, W, h - foot - 20); box(0, h - foot, W, H - h + foot, FLOOR); readings(8, h - foot + 6, W - 16, foot - 10); }
        if (strip > 0) box(0, H - strip, W, strip + 4, FLOOR), output(8, H - strip + 2, W - 16, strip - 4, "the sound, slowed as much");
    }
    void fade(double x, double y, double h) { for (int i = 0; i < 6; ++i) box(x - 6 * (i + 1), y, 6, h - y, FLOOR, (1 - i / 6.0) * 0.7 * zoom); }
    // Three numbers, the sum, and the curve through the whole cycle with this stroke's part of it lit.
    void readings(double x, double y, double w, double h) {
        const EngineSpec& s = spec(); const double T = now[6]; std::string val[3], name[3]; const bool tight = w / 3 < 112;
        val[0] = fixed(now[5], now[5] < 9.95 ? 1 : 0) + " bar"; name[0] = "pressure"; val[1] = fixed(std::round((T - 273) / 10) * 10, 0) + " \xC2\xB0" "C"; name[1] = tight ? "gas temp." : "gas temperature";
        switch (page) {
            case Intake: val[2] = fixed(now[8] * now[9], 0) + " mg"; name[2] = "fresh charge"; break; case Compression: val[2] = fixed(now[7], 0) + " cc"; name[2] = "volume"; break;
            case Combustion: val[2] = fixed(after < 340 || now[11] > 0.5 ? clampd(now[10], 0, 1) * 100 : 0, 0) + "%"; name[2] = "charge burned"; break; default: val[2] = fixed(std::max(0.0f, now[17]), 0) + " l/s"; name[2] = "exhaust flow"; break;
        }
        const bool slim = w < 250 && h > 150; const double big = clampd(w * 0.062, 17, 26); double Y = y + (slim ? 3 * big + 34 : big + 38);
        for (int i = 0; i < 3; ++i) if (slim) { const double q = y + (big + 5) * i + big * 0.8; words(val[i], x, q, big, -1, CHALK); words(name[i], x + w, q, 12, 1, QUIET); } else { const double X = x + w * i / 3; words(val[i], X, y + big * 0.8, big, -1, CHALK); words(name[i], X, y + big * 0.8 + 16, 12, -1, QUIET); }
        const double line1 = note.empty() ? (slim ? 34 : 18) : sum(x, Y, w); Y += std::max(slim ? 34.0 : 18.0, line1) - 6; const double left = std::min(y + h - Y, 215.0); if (left < 62) return;
        const bool flow = page == Exhaust; const double start = mod(now[12], 720), from = page == Intake ? s.ivo : page == Compression ? s.ivc : page == Combustion ? start : s.evo, to = page == Intake ? s.ivc : page == Compression ? start : page == Combustion ? 720 + s.evo : s.evc;
        words(flow ? w < 190 ? "exhaust valve flow" : "flow through the exhaust valve" : "pressure in the cylinder", x, Y + 12, 12, -1, QUIET); const double cy0 = Y + 17, ch = left - 17 - 18; curve(flow, x, cy0, w, ch, flow ? 0.12 : 0, from, to, true);
        if (flow && w > 230) { const double X = x + w * (s.evo + 360 + 30) / 720; words("blowdown", X - 26, cy0 + ch * 0.30, 12, 1, SOFT); if (w > 300) words("pushed out", x + w - 2, cy0 + ch * 0.52, 12, 1, QUIET); }
        if (page == Combustion && !note.empty() && w > 230) words("peak pressure", x + w * 0.5 + w * 0.07, cy0 + 12, 12, -1, SOFT);
        static const char* const strokes[] = {"Intake", "Compression", "Combustion", "Exhaust"}; const double size = w < 330 ? 11 : 12.5; for (int i = 0; i < 4; ++i) if (w >= 285 || i == page - Intake) words(strokes[i], x + w * (i + 0.5) / 4, cy0 + ch + 15, size, 0, i == page - Intake ? CHALK : QUIET);
    }
    // One of the curves the simulation keeps of a whole cycle. under: how much of its height is for what is below nothing. Left is the start of the intake stroke, so a cycle reads from air to exhaust.
    void curve(int row, double x, double y, double w, double h, double under, double from, double to, bool marks) {
        double top1 = 1e-6; for (int i = 0; i < Engine::SCOPE; ++i) top1 = std::max(top1, std::fabs(static_cast<double>(now[Host::SCOPE_AT + row * Engine::SCOPE + i]))); double& m = peak[row]; m = m <= 0 || std::fabs(std::log(m / top1)) > 3 ? top1 : m + (top1 - m) * (top1 > m ? 0.35 : 0.03); if (!row) tall = std::max(tall, m * 1.08); const double M = row ? std::max(m * 1.06, 1e-9) : std::max(full, tall);
        const double base = y + h * (1 - under); const auto Y = [&](double q) { return base - clampd(q / M, under > 0 ? -under / (1 - under) : 0, 1) * h * (1 - under); }; constexpr int n = 180;
        if (marks) { for (int i = 0; i <= 4; ++i) box(x + w * i / 4 - 0.5, y, 1, h, RULE, 0.5); }
        box(x, base, w, 1, RULE, 0.8);
        std::vector<Pt> lit, line0; const double shift = 360; for (int i = 0; i <= n; ++i) {
            const double a = i * 720.0 / n + shift, X = x + w * i / n, q = Y(scope(row, i == n ? a - 1 : a)); line0.push_back({X, q}); const double b = i == n ? 359.9 : mod(a, 720); if (to - from < 719 && (to <= 720 ? b >= from && b < to : b >= from || b <= to - 720)) lit.push_back({X, q});
        }
        line(line0, to - from < 719 ? 1.6 : 2, to - from < 719 ? QUIET : row == 4 ? CHALK : row ? CHALK : hot(0.72), 0.95);
        if (lit.size() > 2) { std::vector<Pt> s = lit; const bool cold = page == Intake; const Rgb c = cold ? COLD : page == Compression ? CHALK : hot(0.70); s.push_back({lit.back().x, base}); s.push_back({lit.front().x, base}); shape(s, c, 0.22); line(lit, 2.8, c); }
        const double here = mod(after - shift, 720) / 720, X = x + w * here, q = Y(row ? scope(row, after) : pace < 0.2 ? now[5] : scope(0, after)); if (pace < 0.2) { box(X - 0.5, y, 1, h, CHALK, 0.25); disc(X, q, 4.5, CHALK); }
    }
    double peak[5]{};

    // ---- what goes to the speakers: the last second of it, as it was -------------------------------------------------------------------
    // One scale for the whole walk. It only ever grows, so louder always looks louder.
    double loudest = 0.3, scaled = 0.3;
    void output(double x, double y, double w, double h, const std::string& name) {
        const double top1 = h > 28 ? 13 : 0, mid = y + top1 + (h - top1) / 2, half = (h - top1) / 2 - 1; for (int i = 0; i < Host::HIST * 2; ++i) loudest = std::max(loudest, std::fabs(static_cast<double>(now[Host::HIST_AT + i]))); scaled += (loudest * 1.04 - scaled) * 0.08; const double gain = 1 / std::max(scaled, 0.1); words(name, x, y + 9, 12, -1, SOFT); if (page == Title) { line({{x, mid}, {x + w, mid}}, 2, CHALK, 0.8); return; }
        const int n = Host::HIST - 24, first = static_cast<int>(std::floor(heardTo)) - n; const double slip = heardTo - std::floor(heardTo), dx = w / n; const int newest = static_cast<int>(now[28]); std::vector<Pt> up, low; int join = std::max(1, static_cast<int>(std::ceil(1.2 / dx)));
        for (int i = 0; i < n; i += join) {
            float lo = 9, hi = -9; for (int j = 0; j < join; ++j) { int back = newest - (first + i + j); back = ((back % 65536) + 65536) % 65536; if (back > Host::HIST || back < 1) continue; const int q = Host::HIST - back; lo = std::min(lo, now[Host::HIST_AT + q * 2]); hi = std::max(hi, now[Host::HIST_AT + q * 2 + 1]); } if (lo > hi) lo = hi = 0;
            const double X = x + std::max(0.0, (i - slip) * dx), a = clampd(hi * gain, -1, 1) * half, b = clampd(lo * gain, -1, 1) * half; up.push_back({X, mid - a - 0.9}); low.push_back({X, mid - b + 0.9});
        }
        up.insert(up.end(), low.rbegin(), low.rend()); shape(up, CHALK, 0.95);
    }

    // ---- the pipe from the valve to the open end --------------------------------------------------------------------------
    void wholePipe(double dt) {
        const double x0 = clampd(W * 0.04, 14, 60), x1 = W - clampd(W * 0.05, 18, 70), w = x1 - x0, first = now[26]; const int ns = static_cast<int>(now[21]); double whole = first, widest = first > 0 ? now[27] : 0.04; for (int i = 0; i < ns; ++i) { whole += now[Host::SEC_AT + i * 3]; widest = std::max(widest, static_cast<double>(now[Host::SEC_AT + i * 3 + 1])); }
        if (whole < 0.01) return;
        const double fat = std::min(H * 0.14, 64.0) / widest, y = std::max(std::min(H * 0.26, 82 + widest * fat / 2), 62 + widest * fat / 2);
        double strongest = 1; for (int i = 0; i < Host::WAVES * 2; ++i) strongest = std::max(strongest, std::fabs(static_cast<double>(now[Host::OUT_AT + i]))); most += (std::max(strongest, 8.0) - most) * (strongest > most ? 0.4 : 0.012);
        const auto wave = [&](int at0, double u) { const double f = clampd(u * Host::WAVES - 0.5, 0, Host::WAVES - 1.001); const int i = static_cast<int>(f); const double q = mix(now[at0 + i], now[at0 + i + 1], f - i) / most; return q < 0 ? -std::pow(-q, 0.6) : std::pow(q, 0.6); };      // the faint ones lifted, or only the burst itself would show
        // Each part as wide as it is, its glow the pressure at that place.
        double at0 = 0, named = -1e9; for (int i = -1; i < ns; ++i) {
            const double len = i < 0 ? first : now[Host::SEC_AT + i * 3], dia = i < 0 ? now[27] : now[Host::SEC_AT + i * 3 + 1], X = x0 + at0 / whole * w, L = len / whole * w, half = std::max(5.0, dia * fat / 2); const int part = i < 0 ? 0 : static_cast<int>(now[Host::SEC_AT + i * 3 + 2]);
            box(X, y - half, L, half * 2, IRON); const int cells = std::max(1, static_cast<int>(L / 3.5)); for (int c = 0; c < cells; ++c) { const double u = (at0 + len * (c + 0.5) / cells) / whole, p = wave(Host::OUT_AT, u) + wave(Host::BACK_AT, u); if (p > 0.03) box(X + L * c / cells, y - half, L / cells + 0.6, half * 2, CHALK, clampd(0.10 + p * 0.85, 0, 1)); else if (p < -0.03) box(X + L * c / cells, y - half, L / cells + 0.6, half * 2, FLOOR, clampd(-p * 1.2, 0, 0.9)); }
            line({{X, y - half}, {X + L, y - half}}, 1.8, SOFT, 0.85); line({{X, y + half}, {X + L, y + half}}, 1.8, SOFT, 0.85);
            double before = half; if (i >= 0) before = std::max(5.0, (i ? now[Host::SEC_AT + i * 3 - 2] : now[27]) * fat / 2); if (std::fabs(before - half) > 0.5) for (int q : {-1, 1}) line({{X, y + q * before}, {X, y + q * half}}, 1.8, SOFT, 0.85);
            if (part == static_cast<int>(Part::Muffler) || part == static_cast<int>(Part::Cat) || part == static_cast<int>(Part::Turbo) || part == static_cast<int>(Part::Resonator)) { const double mid = clampd(X + L / 2, x0 + 26, x1 - 26); const bool under = mid - named < 88; if (!under) named = mid; words(part == static_cast<int>(Part::Muffler) ? "muffler" : part == static_cast<int>(Part::Cat) ? (W > 420 ? "catalytic converter" : "catalyst") : part == static_cast<int>(Part::Turbo) ? "turbo" : "resonator", mid, under ? y + half + 17 : y - half - 8, 12, 0, QUIET); }
            at0 += len;
        }
        // The valve that lets it go, and what escapes at the other end.
        const double open = now[15]; words("exhaust valve", x0, y - widest * fat / 2 - (H > 300 ? 34 : 24), 12, -1, open > 0.02 ? CHALK : QUIET); box(x0 - 7, y - 14 - open * 10, 4, 28, open > 0.02 ? CHALK : SOFT); const double tip = std::fabs(wave(Host::OUT_AT, 1)); glow(x1 + 4, y, 16 + 44 * clampd(tip, 0, 1), CHALK, 0.4 * clampd(tip * 1.5, 0, 1)); if (W * U > 300) words("tailpipe", x1, y - widest * fat / 2 - (H > 300 ? 34 : 24), 12, 1, QUIET);
        ripples(x1 + 6, y, tip, dt);
        // Both waves on the pipe's own length: what goes out above, what comes back below.
        const double gy = y + widest * fat / 2 + 14, foot = 34, gh = (H - gy - foot) / 2; for (int r = 0; r < 2; ++r) {
            const double top1 = gy + r * gh, base = top1 + 16 + (gh - 18) * 0.62, up = (gh - 18) * 0.62, down = (gh - 18) * 0.36; std::vector<Pt> o; for (int i = 0; i <= 140; ++i) { const double u = i / 140.0, q = clampd(wave(r ? Host::BACK_AT : Host::OUT_AT, u), -1, 1); o.push_back({x0 + u * w, base - (q > 0 ? q * up : q * down)}); }
            double along = 0; for (int i = -1; i < ns - 1; ++i) { along += i < 0 ? first : now[Host::SEC_AT + i * 3]; box(x0 + along / whole * w - 0.5, top1 + 16, 1, gh - 20, RULE, 0.55); }
            box(x0, base, w, 1, RULE); std::vector<Pt> s = o; s.push_back({x1, base}); s.push_back({x0, base}); shape(s, CHALK, r ? 0.12 : 0.22); line(o, 2.4, CHALK, r ? 0.65 : 1); words(r ? "\xE2\x86\x90 reflection coming back" : "pulse going out \xE2\x86\x92", x0, top1 + 11, 13, -1, r ? SOFT : CHALK); if (r && W > 330) words("below the line: suction", x1, top1 + 11, 12, 1, QUIET);
        }
        { const double len = std::round(whole * 10) / 10, c = std::round(now[20] / 10) * 10; note = fixed(len, 1) + " m of pipe \xC3\xB7 " + fixed(c, 0) + " m/s = " + fixed(len / c * 1000, 1) + " thousandths of a second"; } sum(x0, H - (oneLine(w) ? 8 : 24), w);
    }
    double most = 10; struct Ring { double r, a; }; std::vector<Ring> rings; double quiet = 0;
    void ripples(double x, double y, double loud, double dt) { quiet -= dt; if (loud > 0.10 && quiet <= 0) { rings.push_back({6, clampd(loud * 3, 0.3, 0.9)}); quiet = 0.22; } size_t n = 0; for (Ring& q : rings) { q.r += dt * 60; q.a -= dt * 0.8; if (q.a <= 0) continue; std::vector<Pt> p; for (int i = -5; i <= 5; ++i) p.push_back({x + std::cos(i * 0.16) * q.r, y + std::sin(i * 0.16) * q.r}); line(p, 2, CHALK, q.a); rings[n++] = q; } rings.resize(n); }

    // ---- all cylinders, and the wave you hear --------------------------------------------------------------------------------
    // Where each piston is now, whatever the speed. The fire in a cylinder and the pulse in its pipe are what the scope saw in cylinder 1, at this cylinder's own place in the cycle.
    // Quick flashes are not good to look at, and some people must not: above two a second they run together into a steady glow.
    void together() {
        const EngineSpec& s = spec(); const bool small = H < 270; const double my = small ? 10 : 30, pic = H * (small ? 0.46 : 0.40), gap = clampd(W * 0.012, 4, 14), lid = my + (small ? 16 : 34), room = small ? W - 150 : W * 0.86, cw = std::min(std::min((room - gap * (count - 1)) / count, 74.0), (pic - lid) / (bored() + 0.75) * 1.0), whole = cw * count + gap * (count - 1), x0 = small ? std::max(118.0, (W - whole) / 2) : (W - whole) / 2, travel = cw * bored(), ch = travel + cw * 0.62, rpm = now[2], hz = rpm / 120 * count * now[24], each = hz / count, steady = smooth01((each - 1.5) / 2.5), blur = smooth01((moved > 0 ? moved - 25 : 0) / 60) * (each > 4 ? 1 : 0);
        std::vector<int> row(count); for (int i = 0; i < count; ++i) row[i] = i; std::sort(row.begin(), row.end(), [&](int a, int b) { return s.order.empty() ? a < b : s.order[a] < s.order[b]; });
        double flowTop = 1e-9; for (int i = 0; i < Engine::SCOPE; ++i) flowTop = std::max(flowTop, static_cast<double>(now[Host::SCOPE_AT + Engine::SCOPE + i])); const double side = std::min(W - 8, x0 + whole + clampd(W * 0.06, 14, 40)), down = lid + ch + (small ? 2 : H < 420 ? 8 : 26); double through = 0;
        line({{x0 + cw * 0.72, my}, {side, my}, {side, down}}, 8, IRON2);
        for (int j = 0; j < count; ++j) {
            const int i = row[j]; const double a = mod(after - (s.cyl[i].fireDeg - s.cyl[0].fireDeg), 720), x = x0 + j * (cw + gap), go = clampd(scope(1, a) / flowTop, 0, 1); through = std::max(through, go);
            const double g1 = mix(go, 0.35, steady); line({{x + cw * 0.72, lid}, {x + cw * 0.72, my}}, 7, IRON2); line({{x + cw * 0.72, lid}, {x + cw * 0.72, my}}, 4, CHALK, 0.10 + 0.85 * g1);
            const double push = pot(i, x, lid, cw, ch, steady, blur); if (cw > 14) words(std::to_string(s.order.empty() ? i + 1 : s.order[i]), x + cw / 2, lid + ch + 14, 12, 0, push > 0.3 && steady < 0.5 ? CHALK : QUIET);
        }
        const double run1 = mix(through, 0.35, steady); line({{x0 + cw * 0.72, my}, {side, my}, {side, down}}, 4.5, CHALK, 0.10 + 0.85 * run1); shape({{side - 6, down}, {side + 6, down}, {side, down + 8}}, CHALK, 0.4 + 0.6 * run1);
        // How many combustions, and what that is to an ear.
        const double big = clampd(H * 0.10, 26, 52), Y = lid + ch + (small ? 14 : 24) + big; const std::string num = hz < 9.95 ? fixed(hz, 1) : fixed(hz, 0); const double mid = std::min(W * 0.42, x0 + whole * 0.5); words(num, mid - 6, Y, big, 1, CHALK); words("combustions a second", mid + 4, Y - 15, 14, -1, SOFT); words(hz < 12 ? "single pulses" : hz < 24 ? "blending together" : "one note", mid + 4, Y + 3, 14, -1, hz < 12 ? QUIET : CHALK);
        const double h2 = small ? -8 : sum(8, Y + 26, W - 16, 0), oy = Y + 26 + h2 - 4; output(4, oy, W - 8, H - oy - 2, "the sound you hear, last second");
    }

    // ---- yours ----------------------------------------------------------------------------------------------------------------
    // The exhaust as it is now, the pressure where the sound starts and where it leaves, and what you hear.
    double idle = 0, top = 0, tall = 0, rested = 0, still = 0;
    void yours() {
        const double x = 8, w = W - 16; double Y = 14 + sum(x, 14, w) - 4; const int ns = static_cast<int>(now[21]); double whole = now[26], widest = std::max(0.02f, now[27]); for (int i = 0; i < ns; ++i) { whole += now[Host::SEC_AT + i * 3]; widest = std::max(widest, static_cast<double>(now[Host::SEC_AT + i * 3 + 1])); }
        const bool small = H < 300; const double ph = small ? 30 : clampd(H * 0.13, 44, 70), mid = Y + ph / 2 + (small ? 0 : 6), fat = (ph - (small ? 6 : 18)) / std::max(widest, 0.18); double at0 = 0; std::vector<Pt> A, B; double nameAt = -1, half0 = 0;
        for (int i = -1; i < ns; ++i) { const double len = i < 0 ? now[26] : now[Host::SEC_AT + i * 3], dia = i < 0 ? now[27] : now[Host::SEC_AT + i * 3 + 1], X = x + at0 / whole * w, half = std::max(3.5, dia * fat / 2); A.push_back({X, mid - half}); A.push_back({X + len / whole * w, mid - half}); B.push_back({X, mid + half}); B.push_back({X + len / whole * w, mid + half}); if (i >= 0 && static_cast<int>(now[Host::SEC_AT + i * 3 + 2]) == static_cast<int>(Part::Muffler)) { nameAt = X + len / whole * w / 2; half0 = half; } at0 += len; }
        std::vector<Pt> body = A; body.insert(body.end(), B.rbegin(), B.rend()); shape(body, IRON2); line(A, 1.8, SOFT); line(B, 1.8, SOFT); if (nameAt > 0 && half0 > 8 && w > 330) words("muffler", clampd(nameAt, x + 26, x + w - 26), mid + 4, 12, 0, CHALK); if (!small) { words("engine", x, mid - ph / 2 + 2, 12, -1, QUIET); words("tailpipe", x + w, mid - ph / 2 + 2, 12, 1, QUIET); } Y += ph + (small ? 2 : 10);
        const double left = H - Y, each = left * 0.27; top = 1e-9; for (int i = 0; i < Engine::SCOPE; ++i) top = std::max(top, std::fabs(static_cast<double>(now[Host::SCOPE_AT + 3 * Engine::SCOPE + i])));
        words("pressure in cylinder 1", x, Y + 11, 12, -1, SOFT); { double hi = 0; for (int i = 0; i < Engine::SCOPE; ++i) hi = std::max(hi, static_cast<double>(now[Host::SCOPE_AT + i])); words("peak " + fixed(hi, 0) + " bar", x + w, Y + 11, 12, 1, CHALK); } curve(0, x, Y + 16, w, std::max(8.0, each - 22), 0, 0, 720, false); Y += each;
        words(W > 330 ? "pressure at the tailpipe, all cylinders" : "pressure at the tailpipe", x, Y + 11, 12, -1, SOFT); if (idle > 0) { const double n = top / idle; words(n < 1.2 ? "idling" : fixed(n, n < 9.95 ? 1 : 0) + "\xC3\x97 idle", x + w, Y + 11, 12, 1, CHALK); } curve(3, x, Y + 16, w, std::max(8.0, each - 22), 0.5, 0, 720, false); Y += each;
        output(x, Y, w, H - Y - 2, W > 330 ? "the sound you hear, with intake and engine noise" : "the sound you hear");
    }
    // How slow it is, always in sight, so nobody takes slow motion for the real thing.
    void speed() {
        told += (std::log(1 / std::max(now[24], 0.002f)) - told) * 0.12; const double n = std::exp(told), r = n > 100 ? 50 : n > 20 ? 10 : 1; std::string t = n < 1.5 ? "real time" : fixed(std::max(2.0, std::round(n / r) * r), 0) + " times slower"; if (page >= Intake && page <= Exhaust && near < 0.3 && pace < 0.12) t = "skipping ahead";
        if (page >= Intake && page <= Pipe && W > 380) t = fixed(std::round(hold), 0) + " rpm, full throttle, " + t;
        if (page == Turbo || page == Blower) t = "you hear it in real time, the picture is " + fixed(1 / look(), 0) + " times slower";
        if (page > Turbo && pedal(page) && !yoursNow && W > 330 && (W < H * 1.05 || W > 760)) t += ", and the gas works by itself until you press it";
        words(t, 8, 14, 13, -1, SOFT);
    }
    double told = 4;

    // ---- boost ----------------------------------------------------------------------------------------------------------------
    // What pushes the air in: a wheel that the exhaust drives, or rotors on a belt. How fast they turn, how much air and gas moves, how far each valve is open
    // and how loud it all is come from the simulation. The specks only show which way the air goes; there are more of them where it is packed tighter.
    struct Then { double t, gas, boost, turns, loud; }; std::vector<Then> past;      // the last seconds of it
    double foot = 0, gasNow = 0, wheelAt = 0, crankAt = 0, airAt = 0, fireAt = 0, roundAt = 0, ventAt = 0, burns = 1, swell = 0, let = 0; bool yoursNow = false, switched = false;
    double forced(int i) const { return now[Host::BOOST_AT + i]; }
    double share() const { return clampd(forced(3) * 1.8, 0, 1.2); }        // of the most air this engine moves
    void remember(double dt) {
        const double slowed = look(); wheelAt = mod(wheelAt + forced(1) * slowed * dt, 1); crankAt = mod(crankAt + now[2] / 60 * slowed * dt, 1);
        const double go = slowed < 0.5 ? 0.55 : 1.5; airAt += dt * go * share(); fireAt += dt * go * (0.15 + share()) * (slowed < 0.5 ? 0.35 + 1.3 * swell : 1); roundAt += dt * 1.3 * (1 - forced(5));
        let = std::max(forced(4), let * std::exp(-dt / (own && valve(which, page == Lift && switched) == Valve::Flutter ? 0.03 : 0.35)));      // over in a moment, so what is drawn lets go a little later, like the needle of a meter; a flutter has to be seen
        ventAt += dt * 1.6 * clampd(let * 2, 0, 1); burns += (smooth01((scope(0, 15) / std::max(scope(0, 705), 0.5) - 1.05) / 0.3) - burns) * (1 - std::exp(-dt * 8));      // off the gas the fuel is cut, and then a cylinder has no more pressure after its top than before
        swell += (pulse() - swell) * (1 - std::exp(-dt * (now[24] < 0.02 ? 30 : 3)));
        past.push_back({time, now[22], now[19], page == Whine ? forced(1) * slowed : forced(1), forced(7)}); size_t old = 0; while (old < past.size() && past[old].t < time - 7) ++old; past.erase(past.begin(), past.begin() + static_cast<std::ptrdiff_t>(old));
    }
    // The pressure of all cylinders together where the headers meet, just before the turbine.
    double pulse() const { double whole = now[26]; for (int i = 0; i < static_cast<int>(now[21]); ++i) whole += now[Host::SEC_AT + i * 3]; const int i = std::min(Host::WAVES - 1, static_cast<int>(now[26] / std::max(whole, 0.01) * Host::WAVES)); return clampd((now[Host::OUT_AT + i] + now[Host::BACK_AT + i]) / 40, 0, 1); }

    // A way through the drawing, with round corners. on() is the point s units from its start.
    struct Way { std::vector<Pt> p; std::vector<double> d; double len() const { return d.empty() ? 0 : d.back(); } };
    static Way lay(const std::vector<Pt>& c, double r) {
        Way o; const auto put = [&](Pt q) { o.d.push_back(o.p.empty() ? 0 : o.d.back() + std::hypot(q.x - o.p.back().x, q.y - o.p.back().y)); o.p.push_back(q); };
        for (size_t i = 0; i < c.size(); ++i) {
            if (!i || i + 1 == c.size() || r <= 0) { put(c[i]); continue; }
            const Pt a = c[i - 1], b = c[i], e = c[i + 1]; const double la = std::hypot(b.x - a.x, b.y - a.y), le = std::hypot(e.x - b.x, e.y - b.y), t = std::min(r, std::min(la, le) / 2); const Pt A{b.x + (a.x - b.x) / la * t, b.y + (a.y - b.y) / la * t}, E{b.x + (e.x - b.x) / le * t, b.y + (e.y - b.y) / le * t};
            for (int j = 0; j <= 6; ++j) { const double q = j / 6.0; put({(1 - q) * (1 - q) * A.x + 2 * q * (1 - q) * b.x + q * q * E.x, (1 - q) * (1 - q) * A.y + 2 * q * (1 - q) * b.y + q * q * E.y}); }
        }
        return o;
    }
    static Pt on(const Way& o, double s, Pt& across) {
        size_t i = 1; while (i + 1 < o.p.size() && o.d[i] < s) ++i; const Pt a = o.p[i - 1], b = o.p[i]; const double l = std::max(1e-9, o.d[i] - o.d[i - 1]), t = clampd((s - o.d[i - 1]) / l, 0, 1); across = {-(b.y - a.y) / l, (b.x - a.x) / l}; return {mix(a.x, b.x, t), mix(a.y, b.y, t)};
    }
    void tube(const Way& o, double half, Rgb fill, double a) {
        std::vector<Pt> A, B; for (size_t i = 0; i < o.p.size(); ++i) { Pt n; on(o, o.d[i] + (i ? 0 : 1e-6), n); A.push_back(P(o.p[i].x + n.x * half, o.p[i].y + n.y * half)); B.push_back(P(o.p[i].x - n.x * half, o.p[i].y - n.y * half)); }
        std::vector<Pt> b = A; b.insert(b.end(), B.rbegin(), B.rend()); shape(b, FLOOR); shape(b, fill, a); line(A, 2, SOFT, 0.75); line(B, 2, SOFT, 0.75);
    }
    static double scatter(double x) { return 2 * mod(std::sin(x * 12.9898) * 43758.5453, 1) - 1; }      // -1 to 1, the same for the same speck
    // Specks on their way from s0 to s1, about gap apart, where run says how far they have come.
    template <class C> void stream(const Way& o, double s0, double s1, double gap, double run, double half, C color, double a, double seed = 0) {
        const int n = std::max(1, static_cast<int>((s1 - s0) / gap)); const double L = s1 - s0; for (int i = 0; i < n; ++i) {
            const double q = run + i * L / n, lap = std::floor(q / L), s = s0 + q - lap * L, side = scatter((i - lap * n) * 0.7549 + seed) * 0.86; Pt n1; const Pt c = on(o, s, n1); double fade = clampd(std::min(s - s0, s1 - s) / 0.08, 0, 1);
            const Pt p = P(c.x + n1.x * half * side, c.y + n1.y * half * side); disc(p.x, p.y, clampd(k * 0.018, 1.3, 3.4), color(s), a * fade);
        }
    }
    // One cylinder as a pot with its piston. Returns how hard it is pushed. steady: above some two flashes a second they run together. blur: too fast to be seen.
    double pot(int i, double x, double y, double wide, double deep, double steady, double blur) {
        const EngineSpec& s = spec(); const double a = mod(after - (s.cyl[i].fireDeg - s.cyl[0].fireDeg), 720), travel = wide * bored(), py = y + 4 + (crown(a) - 0.012) * wide; const bool power = a < s.evo; const double push = power ? std::pow(clampd(scope(0, a) / full, 0, 1), 0.7) : 0, seen = mix(push, 0.30 * std::pow(clampd(now[18], 0.2, 1), 0.7) * burns, steady);
        box(x, y, wide, deep, IRON); if (seen > 0.01) { box(x, y, wide, std::max(3.0, (steady > 0.5 ? travel * 0.6 : py - y)), fire(0.45 + 0.5 * seen), clampd(std::min(0.15, seen) + 0.9 * seen, 0, 1)); } if (!power && a > 360 && steady < 0.5) box(x, y, wide, py - y, COLD, a < 588 ? 0.28 : 0.16); else if (!power && steady < 0.5) box(x, y, wide, py - y, fire(0.25), 0.7);
        if (blur > 0) { box(x + 2, y + 6, wide - 4, travel + wide * 0.3, {0.45, 0.51, 0.53}, 0.35 * blur); } box(x + 2, py, wide - 4, wide * 0.42, {0.45, 0.51, 0.53}, 1 - 0.75 * blur); box(x + 2, py, wide - 4, 2, CHALK, 1 - 0.75 * blur);
        line({{x, y + deep}, {x, y}, {x + wide, y}, {x + wide, y + deep}}, 1.8, SOFT); return push;
    }
    // The engine, small: its cylinders side by side between x0 and x1.
    void pots(double x0, double y0, double x1, double y1) {
        const int n = std::min(count, 6); const Pt a = P(x0, y0), b = P(x1, y1); const double gap = 4, h = b.y - a.y, w = std::min((b.x - a.x - gap * (n - 1)) / n, h / (bored() + 0.62)), X = (a.x + b.x - w * n - gap * (n - 1)) / 2, each = now[2] / 120 * now[24], steady = smooth01((each - 1.5) / 2.5), blur = smooth01((moved > 0 ? moved - 25 : 0) / 60) * (each > 4 ? 1 : 0);
        std::vector<int> row(count); for (int i = 0; i < count; ++i) row[i] = i; std::sort(row.begin(), row.end(), [&](int p, int q) { return spec().order.empty() ? p < q : spec().order[p] < spec().order[q]; }); for (int j = 0; j < n; ++j) pot(row[j], X + j * (w + gap), a.y, w, std::min(h, w * (bored() + 0.62)), steady, blur);
    }
    double blurred(double perFrame) const { return smooth01((forced(1) * look() / 60 * perFrame - 0.25) / 0.35); }        // of what turns, when a picture spans this many of its parts
    void wheel(double x, double y, double R, int blades, bool split, double bend, Rgb c) {
        const double b = blurred(blades); shape(ring(x, y, R), FLOOR); if (b > 0) for (int i = 0; i < 3; ++i) shape(ring(x, y, R * (1 - 0.22 * i)), c, 0.13 * b);
        if (b < 1) for (int i = 0; i < blades * 2; i += split ? 1 : 2) { const double a0 = 2 * PI * (wheelAt + i / (2.0 * blades)); std::vector<Pt> l; for (int j = 0; j <= 6; ++j) { const double t = j / 6.0, r = R * mix(i % 2 ? 0.50 : 0.26, 0.96, t), a = a0 + bend * t * t; l.push_back(P(x + std::cos(a) * r, y + std::sin(a) * r)); } line(l, std::max(1.5, k * (i % 2 ? 0.014 : 0.022)), c, (i % 2 ? 0.7 : 1) * (1 - b)); }
        shape(ring(x, y, R * 0.24), blend(c, IRON2, 0.45)); line(ring(x, y, R, true), 1.6, SOFT, 0.8);
    }
    std::vector<Pt> ring(double x, double y, double r, bool closed = false) const { std::vector<Pt> o; for (int i = 0; i < 48 + closed; ++i) o.push_back(P(x + std::cos(i * PI / 24) * r, y + std::sin(i * PI / 24) * r)); return o; }
    // The housing that gathers what a wheel throws off, or leads the gas onto it: it is widest at its mouth. Clockwise from angle a0.
    void snail(double x, double y, double r0, double r1, double a0, Rgb c, double a) {
        std::vector<Pt> o; for (int i = 0; i <= 60; ++i) { const double t = i / 60.0, q = a0 + 2 * PI * t, r = mix(r0, r1, t); o.push_back(P(x + std::cos(q) * r, y + std::sin(q) * r)); } shape(o, FLOOR); shape(o, c, a); line(o, 2, SOFT, 0.85);
    }
    void label(const std::string& t, double x, double y, int align = 0, Rgb c = QUIET) { const Pt p = P(x, y); words(t, p.x, p.y, 12, align, c); }

    // The turbo and the engine as the loop they are: exhaust, turbine, shaft, compressor, and back in. On the page about lifting off the pipe has its valve.
    void turboLoop(double x, double y, double w, double h) {
        k = std::min(w / 3.2, h / 2.36); cx = x + (w - 3.2 * k) / 2; cy = y + (h - 2.36 * k) / 2; const bool lift = page == Lift, room = k > 105; const double tight = clampd(now[19] / std::max(0.3, spec().boostBar), 0, 1.3), hot0 = clampd(0.42 + 0.25 * load, 0, 0.8), beat = swell, plate = clampd(now[22], 0, 1), half = 0.085;
        const double cY = 1.50, inX = 0.72, outX = 2.48, R1 = 0.46, R0 = 0.335, W0 = 0.27; const auto cold = [&](double) { return COLD; }; const auto warm1 = [&](double) { return hot(0.62 + 0.2 * beat); };
        const auto spiral = [&](double X, double a0, double a1, double r0, double r1) { std::vector<Pt> o; for (int i = 0; i <= 40; ++i) { const double t = i / 40.0, q = a0 + (a1 - a0) * t, r = mix(r0, r1, t); o.push_back({X + std::cos(q) * r, cY + std::sin(q) * r}); } return o; };
        const double gone = (R0 + R1) / 2; std::vector<Pt> a = {{inX, 2.34}, {inX, cY + 0.12}}, s = spiral(inX, PI / 2, 3 * PI, 0.10, gone); a.insert(a.end(), s.begin(), s.end()); a.push_back({inX - gone, 0.75}); std::vector<Pt> e1 = {{2.20, 0.42}, {outX + gone, 0.42}, {outX + gone, 0.9}, {outX + gone, cY + 0.01}}, s2 = spiral(outX, 0, 2.5 * PI, gone, 0.10);
        // ways to see, and the longer ones the specks take
        const Way inlet = lay({{inX, 2.36}, {inX, cY}}, 0), charge = lay({{inX - gone, cY}, {inX - gone, 0.42}, {1.02, 0.42}}, 0.14), away = lay({{outX, cY}, {outX, 2.36}}, 0), headers1 = lay(e1, 0.14); Way air = lay(a, 0), gas = lay({{2.20, 0.42}, {outX + gone, 0.42}, {outX + gone, 0.9}}, 0.14); { const auto more = [](Way& o, const std::vector<Pt>& l) { for (const Pt& q : l) { o.d.push_back(o.d.back() + std::hypot(q.x - o.p.back().x, q.y - o.p.back().y)); o.p.push_back(q); } }; more(air, lay({{inX - gone, 0.75}, {inX - gone, 0.42}, {1.02, 0.42}}, 0.14).p); more(gas, s2); more(gas, {{outX, 2.34}}); }

        const double open = clampd(let * 2.5, 0, 1), X = inX - gone, Yv = 0.60; const Way vent = lay({{X, Yv}, {0.09, Yv}, {0.09, 2.20}, {inX - half, 2.20}}, 0.08);
        if (lift) tube(vent, 0.045, COLD, 0.10 + 0.25 * open);
        tube(inlet, half, COLD, 0.10); tube(away, half, hot(hot0 * 0.8), 0.35); tube(headers1, half, hot(hot0), 0.35 + 0.45 * beat); tube(charge, half, CHALK, 0.04 + 0.26 * tight);
        snail(inX, cY, R0, R1 + 0.02, PI, CHALK, 0.04 + 0.26 * tight); snail(outX, cY, R1 + 0.02, R0, 0, hot(hot0), 0.35 + 0.45 * beat);        // both turn the same way, because they sit on one shaft
        line({P(inX, cY), P(outX, cY)}, 0.10 * k, blend(IRON2, SOFT, 0.55)); line({P(inX, cY - 0.025), P(outX, cY - 0.025)}, 0.02 * k, CHALK, 0.6); { const std::vector<Pt> o = all({{1.49, cY - 0.10}, {1.71, cY - 0.10}, {1.71, cY + 0.10}, {1.49, cY + 0.10}, {1.49, cY - 0.10}}); shape(o, IRON2); line(o, 1.6, SOFT, 0.7); }
        wheel(inX, cY, W0, 6, true, -0.7, blend(CHALK, COLD, 0.35)); wheel(outX, cY, W0, 10, false, 0.5, blend(SOFT, hot(0.7), 0.55));      // the compressor's blades lean back
        { const std::vector<Pt> o = all({{X - 0.15, 0.80}, {X + 0.15, 0.80}, {X + 0.15, 1.06}, {X - 0.15, 1.06}, {X - 0.15, 0.80}}); shape(o, IRON2); for (int i = 1; i < 5; ++i) line(all({{X - 0.15, 0.80 + 0.052 * i}, {X + 0.15, 0.80 + 0.052 * i}}), 1.2, SOFT, 0.45); line(o, 1.6, SOFT, 0.8); }      // the intercooler
        // specks: outside air to the wheel, then packed tighter by it
        const double joined = air.d[41], end = air.len() - 0.04, stop = lift && open > 0.1 ? end - 0.80 : lift && plate < 0.2 ? end - 0.22 : end; stream(air, 0.02, joined, 0.13, airAt, half * 0.9, cold, 0.9); stream(air, joined, stop, 0.13, airAt, half * 0.9, cold, 0.9, 3); if (tight > 0.02) stream(air, joined, stop, 0.10, airAt, half * 0.9, cold, 0.95 * clampd(tight, 0, 1), 7);
        stream(gas, 0.02, gas.len() - 0.02, 0.12, fireAt, half * 0.9, warm1, 0.95); pots(1.02, 0.06, 2.20, 0.84);
        // the throttle: a plate in the pipe
        { const double t = (1 - plate) * PI / 2 * 0.86, l = half * 1.05, X = 0.86, Y = 0.42; line({P(X - std::cos(t) * l, Y - std::sin(t) * l), P(X + std::cos(t) * l, Y + std::sin(t) * l)}, 3.5, CHALK); }
        if (lift) {
            if (lift) { stream(vent, 0, vent.len(), 0.12, ventAt, 0.036, cold, open); const double t = PI / 2 * (1 - 0.9 * open), l = 0.055; line({P(0.18 - std::cos(t) * l, Yv - std::sin(t) * l), P(0.18 + std::cos(t) * l, Yv + std::sin(t) * l)}, 3.5, open > 0.1 ? CHALK : SOFT); label(k < 85 ? "valve" : "diverter valve", 0, 0.25, -1, open > 0.1 ? CHALK : QUIET); }
            if (room) label(plate < 0.2 ? "throttle shut" : "throttle open", 0.88, 0.64, 0, plate < 0.2 ? CHALK : QUIET);
        } else if (room) label("throttle", 0.84, 0.64);
        if (room) label("intercooler", X + 0.15 + 6 / k, 0.80, -1);
        const bool tiny = k < 85; label("compressor", X + 0.15 + 6 / k, cY - R1 - 0.07, -1, SOFT); label("turbine", tiny ? 2.75 : outX - 0.10, cY - R1 - 0.07, tiny ? 1 : 0, SOFT); if (!tiny) { label("shaft", 1.60, cY + 0.10 + 14 / k); if (spec().turbos == 2 && k > 120) label("one of two turbos", 1.60, cY - 0.10 - 7 / k); label("air in", inX + 0.14, 2.27, -1); label("to the tailpipe", outX - 0.14, 2.27, 1); }
    }

    // Two rotors with three lobes, cut across, and the pockets of air they carry. The lobes are the two curves that roll on each other without a gap: an epicycloid for the tip, a hypocycloid for the root.
    // side: the air goes from left to right and not from top to bottom.
    void rotors(double x, double y, double R, bool side) {
        const auto at1 = [&](double u, double v1) { return side ? P(x + v1, y + u) : P(x + u, y + v1); }; const double tip = R * 4 / 3, hull = tip * 1.03, turn = -2 * PI * wheelAt, bl = blurred(6), mouth = std::acos(clampd(0.12 * R / hull, -1, 1)), in1 = clampd(forced(6), 0, 1), up = clampd(now[19], 0, 1.5), shut1 = forced(5);
        const double low = side ? 0.10 : 0.07 + 0.05 * in1, high = low + 0.34 * std::min(1.0, up) * shut1; const double dutt = R * 0.88, far = R * (side ? 1.62 : 2.0);
        shape({at1(-dutt, -far), at1(dutt, -far), at1(dutt, 0), at1(-dutt, 0)}, FLOOR); shape({at1(-dutt, 0), at1(dutt, 0), at1(dutt, far), at1(-dutt, far)}, FLOOR); shape({at1(-dutt, -far), at1(dutt, -far), at1(dutt, 0), at1(-dutt, 0)}, CHALK, low); shape({at1(-dutt, 0), at1(dutt, 0), at1(dutt, far), at1(-dutt, far)}, CHALK, high);
        for (int q : {-1, 1}) {
            const double X = q * R;
            // left rotor: its outer side moves down. The right one is its mirror picture.
            const auto pt = [&](double a, double r) { return at1(X + q * -1 * std::cos(a) * r, std::sin(a) * r); };          // a: 0 points to the other rotor, a quarter turn is down, half a turn is the outer wall
            std::vector<Pt> room; for (int i = 0; i <= 40; ++i) room.push_back(pt(mix(mouth, 2 * PI - mouth, i / 40.0), hull)); shape(room, FLOOR); if (bl > 0) shape(room, CHALK, bl * (low + 0.4 * (high - low)));
            const double lead = q < 0 ? turn : turn + PI / 3;
            for (int j = 0; j < 3; ++j) {
                const double a = mod(lead + j * 2 * PI / 3, 2 * PI), b = a + 2 * PI / 3;                                       // the pocket between this lobe, which goes ahead, and the next one behind it
                const double from = std::max(a, mouth), to = std::min(b, 2 * PI - mouth); double p = a < mouth ? high : low, burst = 0;
                if (a < mouth || a > 2 * PI - mouth) { const double since1 = mod(mouth - a, 2 * PI) / (PI / 3); burst = since1 < 1 ? (1 - since1) * std::min(1.0, up / 0.4) * shut1 * (1 - smooth01((whine() - 2) / 2)) : 0; p = mix(high, low, burst); }      // just opened: what waits outside bursts back in and fills it. Too often to follow, it runs together
                if (to > from + 0.02 && bl < 0.98) { std::vector<Pt> o = {pt(from == mouth ? std::acos(0.2) : from, R * 0.6)}; for (int i = 0; i <= 14; ++i) o.push_back(pt(mix(from, to, i / 14.0), hull)); o.push_back(pt(to < b ? 2 * PI - std::acos(0.2) : to, R * 0.6)); shape(o, CHALK, p * (1 - bl)); }
                if (bl < 1) for (int i = 0; i < 7; ++i) { const double c = a + 2 * PI / 3 * (0.20 + 0.10 * i), r = R * (0.92 + 0.33 * std::fabs(std::sin(i * 2.4 + j))); if (mod(c, 2 * PI) > mouth * 0.7 && mod(c, 2 * PI) < 2 * PI - mouth * 0.7) { const Pt s = pt(c, r); disc(s.x, s.y, clampd(k * 0.018, 1.3, 3.4), COLD, 0.95 * (1 - bl)); } }
                if (burst > 0.05 && bl < 0.5 && page == Whine) { std::vector<Pt> o; for (int i = 0; i <= 10; ++i) o.push_back(pt(mouth + mix(-0.42, 0.34, i / 10.0), hull * mix(1.10, 0.90, i / 10.0))); line(o, 3, CHALK, burst); shape({pt(mouth + 0.34, hull * 0.81), pt(mouth + 0.34, hull * 0.99), pt(mouth + 0.52, hull * 0.885)}, CHALK, burst); }
            }
            line([&] { std::vector<Pt> o; for (int i = 0; i <= 40; ++i) o.push_back(pt(mix(mouth, 2 * PI - mouth, i / 40.0), hull)); return o; }(), 2.4, SOFT, 0.9);
            std::vector<Pt> body; const double f = R / 6, g = 0.985; for (int i = 0; i < 180; ++i) {                            // the tip's curve for a sixth of a turn, the root's for the next
                const double a = 2 * PI * i / 180 - PI / 6, sixth = PI / 3; const int n = static_cast<int>(std::floor((a + PI / 6) / sixth)); const double m = a - n * sixth + PI / 6, base = n * sixth - PI / 6; double X1, Y1; if (n % 2 == 0) { X1 = (R + f) * std::cos(m) - f * std::cos(7 * m); Y1 = (R + f) * std::sin(m) - f * std::sin(7 * m); } else { X1 = (R - f) * std::cos(m) + f * std::cos(5 * m); Y1 = (R - f) * std::sin(m) - f * std::sin(5 * m); }
                const double r = std::hypot(X1, Y1) * g, a2 = base + std::atan2(Y1, X1) + lead; body.push_back(pt(a2, r));
            }
            shape(body, blend(IRON2, SOFT, 0.35), 1 - bl); if (bl < 1) { std::vector<Pt> o = body; o.push_back(o.front()); line(o, 2, CHALK, 0.9 * (1 - bl)); }
        }
        // Too fast to be seen, a rotor is a disc: the lobes a haze, the core solid.
        if (bl > 0) for (int part : {0, 1}) for (int q : {-1, 1}) { std::vector<Pt> o; for (int i = 0; i < 48; ++i) o.push_back(at1(q * R + std::cos(i * PI / 24) * (part ? R * 0.68 : tip * 0.985), std::sin(i * PI / 24) * (part ? R * 0.68 : tip * 0.985))); shape(o, blend(FLOOR, SOFT, part ? 0.50 : 0.28), bl); }
        for (int q : {-1, 1}) { const Pt c = at1(q * R, 0); disc(c.x, c.y, R * 0.20 * k, FLOOR); disc(c.x, c.y, R * 0.13 * k, SOFT); }
        for (int q : {-1, 1}) { line({at1(q * dutt, -far), at1(q * dutt, -std::sin(mouth) * hull)}, 2.4, SOFT, 0.9); line({at1(q * dutt, far), at1(q * dutt, std::sin(mouth) * hull)}, 2.4, SOFT, 0.9); }
    }
    // The belt from the crank to the rotors, each wheel as big as the drive asks for.
    void belt(double x, double y0, double y1, double small) {
        const double ratio = std::max(1.0, forced(8)), big = small * ratio; const auto spoke = [&](double Y, double r, double at0) { shape(ring(x, Y, r), IRON2); line(ring(x, Y, r, true), 1.8, SOFT); for (int i = 0; i < 3; ++i) { const double a = 2 * PI * (at0 + i / 3.0); line({P(x + std::cos(a) * r * 0.2, Y + std::sin(a) * r * 0.2), P(x + std::cos(a) * r * 0.86, Y + std::sin(a) * r * 0.86)}, 2.5, i ? QUIET : CHALK, blurred(3) > 0.5 ? 0.25 : 0.95); } };
        spoke(y0, small, wheelAt); spoke(y1, big, crankAt); const double s = (big - small) / (y1 - y0); std::vector<Pt> o; for (int i = 0; i <= 32; ++i) { const double a = PI + std::asin(s) + (PI - 2 * std::asin(s)) * i / 32.0; o.push_back(P(x + std::cos(a) * small, y0 + std::sin(a) * small)); } for (int i = 0; i <= 32; ++i) { const double a = -std::asin(s) + (PI + 2 * std::asin(s)) * i / 32.0; o.push_back(P(x + std::cos(a) * big, y1 + std::sin(a) * big)); } o.push_back(o.front()); line(o, std::max(3.0, k * 0.035), {0.36, 0.42, 0.44}); line(o, 1, CHALK, 0.35);
    }
    void blower(double x, double y, double w, double h) {
        const bool drive = w > h * 1.05; const double wide = drive ? 3.40 : 2.44; k = std::min(w / wide, h / 2.24); cx = x + (w - wide * k) / 2; cy = y + (h - 2.24 * k) / 2; const double X = wide - 1.22, Y = 1.12;
        if (drive) { belt(0.42, 0.52, 1.52, 0.17); label("rotors", 0.42, 0.24); label("belt", 0.42, 0.98); label("crankshaft", 0.42, 2.08); }
        rotors(X, Y, 0.50, false);
        const auto cold = [](double) { return COLD; }; { const Way top0 = lay({{X, 0.12}, {X, 0.62}}, 0), low = lay({{X, 1.66}, {X, 2.12}}, 0); stream(top0, 0, top0.len(), 0.07, airAt, 0.38, cold, 0.85); stream(low, 0, low.len(), 0.045, airAt, 0.38, cold, 0.95, 5); }
        label("air in", X + 0.50, 0.20, -1); label(k < 108 ? "air out" : "to the engine", X + 0.50, 2.14, -1);
    }
    // The bypass: a pipe round the rotors, with a flap that the vacuum behind the throttle pulls open.
    void round(double x, double y, double w, double h) {
        k = std::min(w / 3.3, h / 1.75); cx = x + (w - 3.3 * k) / 2; cy = y + (h - 1.75 * k) / 2; const double Y = 1.15, half = 0.10, open = 1 - forced(5), plate = clampd(now[22], 0, 1), tight = clampd(now[19] / std::max(0.3, spec().boostBar), 0, 1.3), thin = clampd(1 - forced(6), 0, 1); const auto cold = [](double) { return COLD; };
        const Way duct = lay({{0.02, Y}, {2.45, Y}}, 0), over = lay({{2.12, Y}, {2.12, 0.36}, {0.86, 0.36}, {0.86, Y}}, 0.16); tube(lay({{2.12, Y}, {2.12, 0.36}, {1.50, 0.36}}, 0.16), half * 0.85, CHALK, 0.05 + 0.26 * tight); tube(lay({{1.50, 0.36}, {0.86, 0.36}, {0.86, Y}}, 0.16), half * 0.85, CHALK, 0.05 + 0.26 * tight * open); tube(duct, half, CHALK, 0.05); shape(all({{1.82, Y - half * 0.94}, {2.45, Y - half * 0.94}, {2.45, Y + half * 0.94}, {1.82, Y + half * 0.94}}), CHALK, 0.26 * tight);
        for (double X : {0.86, 2.12}) { const std::vector<Pt> o = all({{X - half * 0.76, Y - half - 0.03}, {X + half * 0.76, Y - half - 0.03}, {X + half * 0.76, Y - half + 0.03}, {X - half * 0.76, Y - half + 0.03}}); shape(o, FLOOR); shape(o, CHALK, 0.05 + 0.26 * tight * (X > 1 ? 1 : open)); }      // no wall where they meet
        stream(duct, 0.02, 0.98, 0.11, airAt, half * 0.85, cold, 0.9); stream(duct, 1.98, duct.len(), 0.11, airAt, half * 0.85, cold, 0.9, 3); if (tight > 0.02) stream(duct, 1.98, duct.len(), 0.08, airAt, half * 0.85, cold, clampd(tight, 0, 1), 9);
        if (open > 0.02) { stream(over, 0, over.len(), 0.11, roundAt, half * 0.7, cold, open); stream(lay({{0.86, Y}, {1.1, Y}}, 0), 0, 0.24, 0.08, roundAt, half * 0.8, cold, open, 4); stream(lay({{1.9, Y}, {2.12, Y}}, 0), 0, 0.22, 0.08, roundAt, half * 0.8, cold, open, 6); }
        rotors(1.50, Y, 0.20, true); pots(2.46, Y - 0.23, 3.28, Y + 0.45);
        { const double t = (1 - plate) * PI / 2 * 0.86, l = half * 1.05; line({P(0.52 - std::cos(t) * l, Y - std::sin(t) * l), P(0.52 + std::cos(t) * l, Y + std::sin(t) * l)}, 3.5, CHALK); }
        { const double t = PI / 2 * (1 - 0.92 * open), l = half * 0.85; line({P(1.50 - std::cos(t) * l, 0.36 - std::sin(t) * l), P(1.50 + std::cos(t) * l, 0.36 + std::sin(t) * l)}, 3.5, open > 0.5 ? CHALK : SOFT); }
        label(open > 0.5 ? "bypass open" : "bypass shut", 1.49, 0.20, 0, open > 0.5 ? CHALK : QUIET); label(plate < 0.2 ? "throttle shut" : "throttle open", 0.40, Y + half + 16 / k, 0, plate < 0.2 ? CHALK : QUIET); if (thin > 0.3 && k > 95) label("vacuum", 0.75, Y + half + 16 / k, -1, CHALK); label("air in", 0.02, Y - half - 0.07, -1);
    }

    // The last seconds of one of them. What is shaded is the time with a foot on the gas.
    void trail(double x, double y, double w, double h, const std::string& name, const std::string& value, double Then::*what, double most1, bool first = false) {
        words(name, x, y + 11, 12, -1, SOFT); words(value, x + w, y + 11, 12, 1, CHALK); const double y0 = y + 17, ch = h - 20; if (ch < 8 || past.size() < 2) return; const double span = 6.5; const auto X = [&](double t) { return x + w * (1 - (time - t) / span); };
        for (size_t i = 0; i < past.size();) { size_t j = i; while (j < past.size() && past[j].gas > 0.4) ++j; if (j > i) { const double a = std::max(x, X(past[i].t)), b = X(past[j - 1].t); if (b > a) box(a, y0, b - a, ch, CHALK, 0.13); if (first && b - a > 104) { words("foot on the gas", b - 7, y0 + ch - 7, 12, 1, QUIET); } } i = j + 1; }
        box(x, y0 + ch, w, 1, RULE); std::vector<Pt> l; const size_t skip = std::max<size_t>(1, past.size() / 200); for (size_t i = 0; i < past.size(); ++i) if ((i % skip == 0 || i + 1 == past.size()) && past[i].t > time - span) l.push_back({X(past[i].t), y0 + ch - clampd(past[i].*what / most1, 0, 1) * (ch - 3)}); line(l, 2.4, CHALK); if (!l.empty()) disc(l.back().x - 2, l.back().y, 4, CHALK);
    }
    // Pockets a second. In real time it is what the sum above it comes to.
    double whine() const { return (now[24] < 0.999 ? forced(1) * now[24] : std::round(forced(1))) * spec().rotors.pockets; }
    // The pockets a second as they rise, by octaves, past the place where they stop being knocks and are a note.
    void climb(double x, double y, double w, double h) {
        words("the note", x, y + 11, 12, -1, SOFT); words(whine() < 20 ? "too slow to be one" : fixed(whine(), 0) + " Hz", x + w, y + 11, 12, 1, CHALK); const double y0 = y + 17, ch = h - 20, top0 = std::log(2000.0), span = 6.5; const auto Y = [&](double hz) { return y0 + ch - clampd(std::log(std::max(1.0, hz)) / top0, 0, 1) * (ch - 3); };
        box(x, y0 + ch, w, 1, RULE); box(x, Y(20), w, 1, RULE); if (ch > 60) words("from 20 Hz on you hear a note", x, Y(20) - 5, 12, -1, QUIET);
        std::vector<Pt> l; const size_t skip = std::max<size_t>(1, past.size() / 200); for (size_t i = 0; i < past.size(); ++i) if ((i % skip == 0 || i + 1 == past.size()) && past[i].t > time - span) l.push_back({x + w * (1 - (time - past[i].t) / span), Y(past[i].turns * spec().rotors.pockets)}); if (l.size() < 2) return; line(l, 2.4, CHALK); disc(l.back().x - 2, l.back().y, 4, CHALK);
    }

    // The picture, the numbers, and what goes to the speakers.
    void boosted() {
        const bool wide = W > H * 1.05, slowed = page == Turbo || page == Blower; const double strip = H > 300 ? (slowed ? 0 : clampd(H * 0.13, 40, 74)) : 0, h = H - strip, top0 = 20; double x = 8, y = top0, w = W - 16, room = h - top0;
        if (wide) { const double side = clampd(W * 0.40, W < 360 ? 150 : 200, 420), pw = W - side - 12; if (page < Blower) turboLoop(0, top0, pw, h - top0); else if (page == Bypass) round(4, top0, pw - 4, h - top0); else blower(4, top0, pw - 4, h - top0); x = W - side; w = side - 8; const double q = std::min(room, 360.0); y = top0 + (room - q) / 2; room = q; }
        else { const double ph = std::min(h * (page == Bypass ? 0.50 : slowed ? (h < 330 ? 0.60 : 0.66) : h < 420 ? 0.51 : 0.56), W * (page == Bypass ? 0.56 : 0.78)), foot = h - top0 - ph, loose = slowed ? std::max(0.0, foot - (page == Blower ? 90 : 190)) / 2 : 0; if (page < Blower) turboLoop(0, top0 + loose, W, ph); else if (page == Bypass) round(4, top0, W - 8, ph); else blower(4, top0 + loose, W - 8, ph); y = top0 + loose + ph + 14; room = h - y - 4; }
        std::string val[3], name[3]; const bool slim = w < 250 && room > 150, tight = w / 3 < 112; const double big = clampd(w * 0.062, 17, 26), turns = forced(1), rev = page == Whine ? std::round(turns) * 60 : std::round(turns * 60 / (page < Blower ? 1000 : 10)) * (page < Blower ? 1000 : 10);
        val[0] = fixed(now[19], 1) + " bar"; name[0] = "boost"; val[1] = fixed(rev, 0); name[1] = page < Blower ? tight ? "turbo rpm" : "rpm of the turbo" : tight ? "rotor rpm" : "rpm of the rotors";
        if (page == Whine) { val[2] = fixed(whine(), whine() < 9.95 ? 1 : 0); name[2] = tight ? "pockets/s" : "pockets a second"; } else { val[2] = fixed(now[2], 0); name[2] = tight ? "engine rpm" : "rpm of the engine"; }
        for (int i = 0; i < 3; ++i) if (slim) { const double q = y + (big + 5) * i + big * 0.8; words(val[i], x, q, big, -1, CHALK); words(name[i], x + w, q, 12, 1, QUIET); } else { const double X = x + w * i / 3; words(val[i], X, y + big * 0.8, big, -1, CHALK); words(name[i], X, y + big * 0.8 + 16, 12, -1, QUIET); }
        double Y = y + (slim ? 3 * big + 34 : big + 38); tell(); if (!note.empty()) Y += sum(x, Y, w) - 4; const double left = y + room - Y;
        if (page == Whine && left > 40) climb(x, Y, w, std::min(left, 170.0));
        if (page == Turbo && left > 62) { words("exhaust of cylinder 1 on its way to the turbine", x, Y + 12, 12, -1, QUIET); curve(2, x, Y + 18, w, std::min(left, 150.0) - 20, 0.2, 0, 720, false); }
        if (!slowed && page != Whine && left > 40) {
            const bool two = left > 104; const double each = two ? left / 2 : left; double fastest = 1; for (const Then& q : past) fastest = std::max(fastest, q.turns); topTurns = std::max(topTurns, fastest * 1.05);
            if (page == Bypass) { trail(x, Y, w, each, "how loud the supercharger is", fixed(100 * clampd(forced(7) / std::max(1e-3, most2), 0, 1), 0) + "%", &Then::loud, std::max(1e-3, most2) * 1.1, true); if (two) trail(x, Y + each, w, each, "boost", "", &Then::boost, std::max(0.3, spec().boostBar) * 1.1); }
            else if (page == Spool) { trail(x, Y, w, each, "speed of the wheel", "", &Then::turns, topTurns, true); if (two) trail(x, Y + each, w, each, "boost before the throttle", "", &Then::boost, std::max(0.3, spec().boostBar) * 1.1); }
            else { trail(x, Y, w, each, "boost before the throttle", "", &Then::boost, std::max(0.3, spec().boostBar) * 1.1, true); if (two) trail(x, Y + each, w, each, "speed of the wheel", "", &Then::turns, topTurns); }
        }
        most2 = since < 1.5 && !past.empty() ? past.back().loud : std::max(most2, forced(7));       // the revs of the page before die away first
        if (strip > 0) output(8, H - strip + 2, W - 16, strip - 4, alone(page, switched) ? page < Blower ? "the sound of the turbo by itself" : "the sound of the supercharger by itself" : "the sound you hear");
    }
    double summed = 0, topTurns = 1, most2 = 0;
    // The sum of each page.
    void tell() {
        const double turns = forced(1), rev = std::round(turns * 60 / 1000) * 1000, rpm = std::round(now[2] / 10) * 10, ratio = forced(8); const int n = spec().rotors.pockets; if (page != Lift && page != Spool && page != Whine && time - summed < 0.25 && time >= summed && !note.empty()) return;
        summed = time;
        switch (page) {
            case Turbo: note = "1.0 bar of normal air + " + fixed(now[19], 1) + " bar of boost = " + fixed(1 + std::round(now[19] * 10) / 10, 1) + " times the pressure"; break;
            case Spool: note = fixed(rev, 0) + " rpm \xC3\xB7 60 = " + fixed(rev / 60, 0) + " turns a second: " + fixed(rev / 60, 0) + " Hz"; break;
            case Lift: note = now[22] > 0.4 ? "on the gas: the air goes into the engine" : let > 0.05 ? "lifted: the valve lets the air out" : "off the gas: the wheel runs on"; break;
            case Blower: note = fixed(rpm, 0) + " rpm of the engine \xC3\x97 " + fixed(ratio, 2) + " = " + fixed(rpm * std::round(ratio * 100) / 100, 0) + " rpm of the rotors"; break;
            case Whine: note = now[24] < 0.999 ? "still " + fixed(rpm, 0) + " rpm: only the clock changes" : fixed(turns, 0) + " turns a second \xC3\x97 " + std::to_string(n) + " pockets = " + fixed(std::round(turns) * n, 0) + " Hz"; break;
            default: note = now[22] > 0.4 ? "1.0 bar outside + " + fixed(now[19], 1) + " bar of boost = " + fixed(1 + std::round(now[19] * 10) / 10, 1) + " bar in the intake" : fixed(forced(6), 1) + " bar in the intake, 1.0 bar outside: a vacuum"; break;
        }
    }
};
