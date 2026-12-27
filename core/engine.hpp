// SPDX-License-Identifier: MIT
// What an engine is (EngineSpec) and the simulation that runs it (Engine).
#pragma once
#include "dsp.hpp"
#include "exhaust.hpp"
#include "boost.hpp"

enum class Kind  { FourStroke, TwoStroke, Rotary };
enum class Blown { None, Turbo, Roots };
// How a turbo lets go when you lift. A valve whose spring barely holds the pressure opens and shuts again and again as it lets go: that is the
// flutter. In a light one it closes only part of the way; in a full one nearly all the way, with more air behind each puff, and for longer.
enum class Valve { None, BlowOff, Flutter, Light };
enum class Layout { Inline, V, Flat, Radial, Rotary };
enum class Valvetrain { Overhead, Pushrods, SideValves };   // cams over the valves; one in the block, with pushrods; one in the block, under the valves
enum class Numbering { Along, Split, Alternate, Corners };   // front to back; one bank then the other; side to side; a V4 from corner to corner

struct CylSpec  { double fireDeg; int bank; double headerLen; int header; }; // header -1 = its own

// A well-known upgrade for one engine, offered next to the maps: names as in Tune and Parts, and their new values.
struct Kit { std::string name, text; std::vector<std::pair<std::string, double>> tune, parts; double hp = 0; };      // hp: the car comes with this kit on it, and makes this much

struct EngineSpec {
    std::string name, blurb;                     // the terminal's name (20 characters) and one line about it
    std::string id, car, code, years, note;      // for the app: slug, full name, engine code, why it sounds like this
    std::string family;                          // group in the engine list
    Layout layout = Layout::Inline;
    double bankAngle = 0;                        // degrees between the banks
    double narrow = 0;                           // a W: each bank is two rows, this many degrees apart
    double wheels = 0;                           // a pair of big flywheels, one at either end: their radius in bores. 0 = the usual one
    bool   geared = false;                       // gears drive the supercharger, not a belt
    bool   raised = false;                       // the open pipes point up and back, as on a dragster: what leaves them presses it down
    std::vector<int> order;                      // cylinder numbers in firing order, as the maker counts them
    Numbering numbering = Numbering::Split;
    bool   rearEngine = false;
    int    valves = 4;                           // per cylinder; this and the next two are for the drawing
    Valvetrain train = Valvetrain::Overhead;
    bool   finned = false;                       // cooled by air
    Kind   kind = Kind::FourStroke;
    bool   uniflow = false;                      // a two-stroke with valves in its head: a blower pushes the air in through ports at the bottom, see sweep()
    bool   hitMiss = false;                      // its governor holds the exhaust valve open instead of closing a throttle, see govern()
    bool   diesel = false;
    bool   pumpInjector = false;                 // the camshaft drives the injectors, so they knock
    std::vector<CylSpec> cyl;

    double hp = 0;                               // rated power, only shown and used to scale the dyno sheet
    double liters = 2, boreStroke = 1.0, compression = 10.5, rodRatio = 1.7;
    double idle = 850, redline = 6500, inertia = 0.12;
    double breath = 1.0;                         // valve area multiplier
    double evo = 128, evc = 374, ivo = 346, ivc = 588;   // valve timing, deg after firing TDC
    double friction = 1.0;
    double burnVar = 0.03;                       // how much each combustion differs
    double burnDur = 52;
    bool   flap = false;                         // the sound comes from a loose flap, see flapSound()
    bool   byHand = false;                       // somebody turns it with a crank handle: no starter motor to be heard

    double headerDia = 0.042;
    Line   line;                                 // the factory exhaust system
    std::vector<PipeSpec> exhaust;               // per bank, collector to tip; only read when line.fixed
    double steep = 1.0;                          // exhaust rasp
    double exNoise = 1.0;                        // turbulence hiss
    double airHz = 6500;                         // the treble leaves a pipe as a beam, and the listener stands beside it

    double runnerLen = 0.32, plenum = 3.0;       // meters, liters
    double ductLen = 0.45;

    Blown  blown = Blown::None;
    double boostBar = 0, spool = 1.0, whistle = 1.0;
    Valve  bov = Valve::None;
    double wakes = 1;                            // how much more gas than usual the turbine wants before there is full boost
    bool   vents = false;                        // the blow-off valve lets the air straight out, as those do that people fit
    bool   vanes = false;                        // vanes round the turbine hold the boost, as in a VW diesel, where others have a wastegate. Only for the drawing and the words
    int    turbos = 1;                           // they share the work, and never turn at quite the same speed
    Rotors rotors;                               // the supercharger, if it has one

    bool   plain = false;                        // the plain mix: steady hiss and wind, no extra knock or variation
    double bare = 0;                             // 1 = open headers: full gas lets all the hiss and wind through
    double crackle = 0.0;                        // pops on the overrun: 1 is about nine a second, most cars do none
    double popLoud = 1, popSharp = 1;            // size and crispness of each one
    double popWindow = 1.0;                      // seconds of pops after the foot lifts
    double popFrom = 0.25;                       // none below this share of redline
    double brap = 0;                             // charges lit very late during a quick shift: 1 is about four
    bool   carburetor = false;                  // keeps feeding fuel when you lift
    bool   sparkCut = false;                     // the limiter cuts the spark, not the fuel, so fuel reaches the exhaust
    bool   antiLag = false;                      // keeps the turbo lit off the throttle, loudly
    double launch = 0.42;                        // launch control, share of the way from idle to redline
    bool   water = false;                        // water and methanol sprayed into the charge: colder, so denser and slower to knock
    bool   softLimit = false;                    // limiter closes the throttle instead of cutting the spark

    // A second cam profile above camRpm (VTEC and friends). 0 = none.
    double camRpm = 0, cam2 = 10, camLift = 1.22;   // rpm, extra degrees at each end, extra lift
    double exLevel = 1, inLevel = 0.35, mechLevel = 0.18, gearWhine = 0;
    std::array<double, 3> block{{0, 0, 0}};      // structure resonances, Hz; 0 = work them out from the size of the block
    bool   direct = false;                       // gasoline injected straight into the cylinder: the injectors tick

    double mass = 1400, dragArea = 0.66;         // vehicle: kg with the driver in it, and drag coefficient times frontal area, m2
    double rolling = 0.012;                      // tire drag, share of the weight
    int    gears = 0;
    std::vector<double> gearing;                 // crank turns per meter of road in each gear, see gears() and topSpeeds()
    double shiftTime = 0.22;                     // seconds; under 0.1 = quick-shift
    double grip = 0.9;                           // tire grip through the driven wheels, in g
    double squeal = 1.0;                         // tire noise (0 on dirt)
    double pedalTime = 0.20;                     // seconds for the foot to push the gas right down
    bool   propeller = false;                    // propeller load instead of a car
    std::vector<Kit> kits;
    double propGear = 1.0; int propBlades = 3; double propLevel = 0.5;
};

struct Telemetry {
    double rpm = 0, throttle = 0, pedal = 0, brake = 0, clutch = 1, map = 1, boost = 0, kmh = 0, kw = 0, nm = 0, slip = 0, g = 0;
    int  gear = 0;
    bool running = false, limiter = false, shifting = false, clutchSlip = false, traction = false, launch = false;
    bool automatic = false, tcOn = true, cam2 = false, cranking = false;
    double valve = 0, egt = 0;
};

// What you can change without opening the engine. Starts from the car's own numbers.
struct Tune {
    double idle = 0, redline = 0, boost = 0, spool = 0, whistle = 0;
    double crackle = 0, popLoud = 1, popSharp = 1, popWindow = 3, popFrom = 0.25, brap = 0, launch = 0.42;
    double lope = 0;                             // a bigger cam: 0 factory, 1 barely idles
    double flywheel = 1, finalDrive = 1;
    int    bov = 0; bool antiLag = false, softLimit = false, fuelCut = true, water = false;
    static Tune of(const EngineSpec& s) {
        Tune t; t.idle = s.idle; t.redline = s.redline; t.boost = s.boostBar; t.spool = s.spool; t.whistle = s.whistle;
        t.crackle = s.crackle; t.popLoud = s.popLoud; t.popSharp = s.popSharp; t.popWindow = s.popWindow; t.popFrom = s.popFrom;
        t.brap = s.brap; t.launch = s.launch; t.bov = static_cast<int>(s.bov); t.antiLag = s.antiLag; t.softLimit = s.softLimit;
        t.fuelCut = !s.carburetor;
        return t;
    }
};

// How a car comes in the list: stock, or with the kit that has its power (Kit::hp).
struct Own { Parts parts; Tune tune; };
static Own ownBuild(const EngineSpec& s) {
    Own o{Parts(), Tune::of(s)}; Parts& p = o.parts; Tune& t = o.tune;
    for (const Kit& kit : s.kits) if (kit.hp > 0) {
        const std::vector<std::pair<const char*, double*>> sliders{{"idle", &t.idle}, {"redline", &t.redline}, {"boost", &t.boost}, {"spool", &t.spool}, {"whistle", &t.whistle}, {"crackle", &t.crackle}, {"popLoud", &t.popLoud}, {"popSharp", &t.popSharp},
            {"popWindow", &t.popWindow}, {"popFrom", &t.popFrom}, {"brap", &t.brap}, {"launch", &t.launch}, {"lope", &t.lope}, {"flywheel", &t.flywheel}, {"finalDrive", &t.finalDrive}, {"pipe", &p.pipe}, {"tip", &p.tip}};
        const std::vector<std::pair<const char*, int*>> choices{{"bov", &t.bov}, {"manifold", &p.manifold}, {"cat", &p.cat}, {"mid", &p.mid}, {"muffler", &p.muffler}, {"exit", &p.exit}, {"valve", &p.valve}, {"metal", &p.metal}, {"intake", &p.intake}};
        const std::vector<std::pair<const char*, bool*>> switches{{"antiLag", &t.antiLag}, {"softLimit", &t.softLimit}, {"fuelCut", &t.fuelCut}, {"water", &t.water}};
        for (const auto& all : {kit.tune, kit.parts}) for (const auto& [name, v] : all) {
            for (const auto& [k, at] : sliders) if (name == k) *at = v;
            for (const auto& [k, at] : choices) if (name == k) *at = static_cast<int>(v);
            for (const auto& [k, at] : switches) if (name == k) *at = v > 0;
        }
    }
    return o;
}

struct FireEvent { double t; int cyl, kind; };   // kind: 0 fired, 1 fired late, 2 no spark, 3 a pop in the exhaust (cyl = bank)

// How much of its full area a valve gives the gas, from opening (0) to closing (1). It lets most of it through long before
// it is all the way open: from about a quarter of its width on, the port behind it is the narrower place. A table, because
// every cylinder asks for it on every step.
inline const struct ValveArea {
    static constexpr int N = 1024;
    double at[N + 2];
    ValveArea() {
        for (int i = 0; i <= N + 1; ++i) {
            const double s = std::sin(PI * std::min(1.0, i / static_cast<double>(N))), lift = s * s * (1.35 - 0.35 * s * s);
            at[i] = 1 - std::pow(std::max(0.0, 1 - lift), 1.6);
        }
    }
    double operator()(double u) const { const double x = u * N; const int i = static_cast<int>(x); return at[i] + (at[i + 1] - at[i]) * (x - i); }
} valveArea;

class Engine {
public:
    EngineSpec spec;

    explicit Engine(const EngineSpec& s, bool calibrate = true) : spec(s), stock(s) {
        build();
        if (calibrate) { calibrateLevels(); gPower = measurePower(); }
    }

    // ---- the garage: change parts and tune while it runs ----------------------
    // How loud the engine itself is next to its exhaust, for a microphone behind the car. Every factory exhaust is set to
    // the same level, so valves and injectors of a car with a louder one are quieter by as much: a V8 rumbles at idle, a
    // family car ticks. A diesel is heard through anything, and an engine in the back is closer.
    double beside() const { return std::min(1.0, clampd(gEx / 0.147, spec.diesel ? 0.5 : 0.16, 1) * (spec.rearEngine ? 2 : 1)); }
    // Levels stay calibrated to the factory car, so a louder exhaust really is louder.
    void fit(const Parts& p) { const bool air = p.intake != parts.intake; parts = p; if (air) inlet(); plumb(); }
    const Parts& fitted() const { return parts; }
    const Fitted& system() const { return line; }
    void retune(const Tune& t) {
        // The flywheel has to carry the pistons over the next compression, and too light a crank, or too wild a cam, doesn't do that any slower.
        // As it left the factory a car's holds more than four times what it takes, and can spare half of it. A motorcycle's can spare a quarter,
        // and one that breathes its own exhaust nothing, a Rotary or a two-stroke with several cylinders: many of its burns in a row can fail.
        const double w = stock.idle * 2 * PI / 60, held = stock.inertia * w * w / 2, spare = stock.kind == Kind::TwoStroke && !stock.uniflow && cyls.size() > 1 ? 0 : held > 4 * hump ? 0.5 : stock.kind == Kind::Rotary ? 0 : 0.25;
        spec.idle = std::max(t.idle, stock.idle * std::sqrt((1 - spare + 0.5 * t.lope) / std::max(0.1, t.flywheel)));
        spec.redline = t.redline; spec.boostBar = stock.blown == Blown::None ? 0 : t.boost;
        spec.spool = std::max(0.15, t.spool); turbine = spec.spool / std::max(0.15, stock.spool); spec.whistle = t.whistle; spec.crackle = t.crackle; spec.popLoud = t.popLoud;
        spec.popSharp = t.popSharp; spec.popWindow = t.popWindow; spec.popFrom = t.popFrom; spec.brap = t.brap; spec.launch = t.launch;
        spec.antiLag = t.antiLag && stock.blown == Blown::Turbo; spec.softLimit = t.softLimit; fuelCutOn = t.fuelCut;
        spec.bov = static_cast<Valve>(t.bov); tuneWhistle(); spec.water = t.water && stock.blown != Blown::None && !stock.diesel;
        if (stock.flap) {                                                  // what the fart engine has instead of pops and a blower
            lunch = t.popLoud; tight = std::pow(std::max(0.2, t.popSharp), 0.8); moist = clampd(t.brap, 0, 1);      // rubber gives: the tighter, the less a turn more does
        }
        const double l = t.lope;
        spec.evo = stock.evo - 8 * l; spec.evc = stock.evc + 18 * l; spec.ivo = stock.ivo - 18 * l; spec.ivc = stock.ivc + 14 * l;
        spec.burnVar = stock.burnVar + 0.06 * l;
        spec.inertia = stock.inertia * t.flywheel; finalDrive = t.finalDrive; climbing = climb();
    }

    // ---- for the picture: everything here is read, never written, by the screen ------
    double speed() const { return vel; }              // m/s
    double heatNow() const { return heat; }
    double spoolNow() const { return spec.blown == Blown::Turbo ? shaft : spec.rotors.full > 0 ? clampd(boost / (std::max(0.01, spec.boostBar) * 1e5), 0, 1) : 0; }
    double wheelNow() const { return spec.blown == Blown::Turbo ? spinning() * topSpin : 0; }                // turns a second of the turbo
    double pulleyNow() const { return spec.blown == Blown::Roots ? pulley() : 1; }                             // how much faster than stock the supercharger is driven
    // How far the blow-off valve is open, 0..1: as much as you hear of it.
    double ventNow() const {
        if (bovT <= 0) return 0;
        const bool deep = spec.bov == Valve::Flutter;
        const double t = vented(), full = (deep ? 0.30 : 0.22) * std::sqrt(bovGust);                 // it flies open, holds while there is pressure behind it, and then lets the rest out slowly while the spring shuts it
        const double hunts = deep || spec.bov == Valve::Light ? 1 - ((deep ? 0.65 : 0.45) + (deep ? 0.22 : 0.30) * smooth01(t / 0.35)) * (0.5 - 0.5 * std::cos(2 * PI * bovPhase)) : 1;
        return bovAmp * hunts * std::exp(-1.0 * t - (deep ? 2.3 : 3.2) * std::max(0.0, t - full)) * (1 - std::exp(-t * 300)) * std::min(1.0, bovT / 0.15);
    }
    // The cushion of the fart engine: how full it is, 0..1, how far its lips are open, and the same 32 times over the last 1/64 of a second, oldest first.
    // Close to bursting it trembles with every stroke.
    double bagNow() const { const double s = std::min(1.0, stored / 1.8); return spec.flap ? clampd(0.34 * tank * std::min(1.0, 0.4 + 0.6 * lunch) + 0.62 * s + 0.05 * s * s * sinT, 0, 1) : 0; }
    // Another first time than the last: the same dice would throw the same one again.
    void shuffle(uint32_t times) { if (spec.flap) rng.s = 0x9E3779B9u * (2 * times + 1); }
    double lipsNow() const { return spec.flap ? parted() : 0; }
    double lipsAt(int k) const { return lips[(steps / LIP + k) & 31]; }
    std::array<double, 4> levels() const { return {{gEx, gIn, gMech, gPower}}; }
    // Held at one speed, flat out. Returns torque in Nm; loud is the exhaust's level in dB.
    double dyno(double atRpm, double& loud) {
        ignition = true; holdRpm = true; gasTarget = pedal = thrLP = 1; heat = 1; turbo = 0.8; catchT = 0; muteExtras = true;
        const double was = spec.spool; spec.spool = 0.12;
        omega = atRpm * 2 * PI / 60;
        exFlow = 1.2 * rushRef * atRpm / stock.redline * (1 + spec.boostBar) / (1 + stock.boostBar);      // about what it will settle at
        double sum = 0; int n = 0; OnePole h; h.set(180);
        const int span = static_cast<int>(SR * std::max(0.17, std::ceil(0.17 * atRpm * 6 / cycle) * cycle / (atRpm * 6) * (atRpm * 6 * 0.17 < cycle)));      // a slow engine needs longer for one whole cycle
        for (int i = 0; i < 2 * span; ++i) {
            if (i == span) { dynoSum = dragSum = 0; dynoN = 0; }
            double a, b, c, d; step(a, b, c, d);
            const double y = h.hp(0.7 * (a + b)); if (i > span) { sum += y * y; ++n; }
        }
        spec.spool = was; loud = 10 * std::log10(sum / n + 1e-9);
        return dynoSum / static_cast<double>(std::max(1, dynoN));
    }
    // How much harder the gas has to push for the engine to make its rated power somewhere on the dyno sheet.
    double measurePower() {
        Engine t(stock, false); double power = 1e9;
        for (int k = 0; k < 9; ++k) {
            double loud; const double r = spec.redline * (0.24 + 0.76 * k / 8), net = t.dyno(r, loud), drag = t.dragSum / std::max(1, t.dynoN);
            power = std::min(power, (stock.hp * 7127 / r + drag) / std::max(1e-3, net + drag));
        }
        return power;
    }
    // Skips both measurements: the numbers levels() gave the last time.
    void setLevels(double ex, double in, double me, double power) { gEx = ex; gIn = in; gMech = me; gPower = power; }
    double power() const { return gPower; }
    int    cylinders() const { return static_cast<int>(cyls.size()); }
    double crankDeg() const { return thetaDeg; }
    double cycleDeg() const { return cycle; }
    double seconds() const { return static_cast<double>(steps) * DT; }
    double cylPressure(int i) const { return cyls[i].P; }
    double cylTemp(int i) const { return cyls[i].T; }
    double cylGlow(int i) const { return cyls[i].burning ? cyls[i].xb * (1 - cyls[i].xb) * 4 : 0; }
    // The gas in a cylinder: how dense it is next to the air outside, its temperature in K, the share of it that is fresh, the share of its charge
    // that has burned, and what streams in and out, where 1 empties a cylinder full of outside air in half a turn.
    static constexpr int GAS = 6, NOTES = 90;
    std::array<float, GAS> cylGas(int i) const { return gasIn(cyls[i]); }
    double cylSpark(int i) const { const Cylinder& c = cyls[i]; return c.burning || c.xb > 0 ? (c.lastPh - c.burnStart) / std::max(1.0, rpm() * 0.006 * norm) : -1; }      // milliseconds since its spark; below 0 there was none yet
    double sparkNow() const { return sparkLP; }      // where the plugs fire, degrees after the top
    double proppedNow() const { return !cyls.empty() && cyls[0].propped; }      // does the governor hold the exhaust valve open
    float  notes[NOTES][GAS]{};                      // the same through a whole cycle, from the top where it fires: what the last few cylinders to pass that place had
    int    headerCount() const { return static_cast<int>(headers.size()); }
    int    bankCount() const { return static_cast<int>(banks.size()); }
    double headerWave(int h, double u) const { return headers[h].pipe.at(u); }
    double pipeWave(int b, int k, double u) const { return banks[b].pipes[k].at(u); }
    double intakeWave(int i, double u) const { return cyls[i].runner.at(u); }
    // For the walk through the simulation (core/show.hpp). Held: a dyno's brake keeps the crank at this speed, whatever the gas does. 0 lets go.
    // No crank jumps from one speed to another, and one that did was a crack in the sound: it gets there in about a third of a second.
    void hold(double atRpm) {
        if (atRpm <= 0) { holdRpm = false; holdAt = 0; return; }
        if (!holdRpm) { holdRpm = ignition = true; starter = catchT = 0; firstFuel = false; }
        holdAt = atRpm * 2 * PI / 60;
    }
    double haste = 1;                                // how many times slower than life it is heard: what belongs to the walk and not to the engine, a speed it is brought to or a part that is faded out, keeps the listener's time
    struct Inside { double after, P, T, V, m, fresh, xb, start, dur, Q, ex, in, out; bool burning; };
    // When valves or ports are open, in degrees after it fired, over 720 for every engine: a two-stroke does it all in one turn, so its degrees count twice, as in notes and pv.
    struct Times { double evo, evc, ivo, ivc; };
    static Times times(const EngineSpec& s) { return s.kind != Kind::TwoStroke ? Times{s.evo, s.evc, s.ivo, s.ivc} : s.uniflow ? Times{s.evo * 2, s.evc * 2, s.ivo * 2, s.ivc * 2} : Times{s.evo * 2, 720 - s.evo * 2, s.ivo * 2, 720 - s.ivo * 2}; }
    // One cylinder, all of it: degrees since it fired (of 720, see times()), the gas in it, how the burn goes, how far the valves are open, and what flows out in m3/s.
    Inside inside(int i) const {
        const Cylinder& c = cyls[i]; double sh = thetaDeg - c.s.fireDeg; if (sh < 0) sh += cycle;
        const double by = 720 / cycle, a = sh * by, w = spec.cam2 * camMix, turn = spec.kind == Kind::TwoStroke ? 2 : 1; const Times t = times(spec);
        return {a, c.P, c.T, c.V, c.m, clampd(c.mf / std::max(c.m, 1e-12), 0, 1), c.xb, c.burnStart * turn, c.burnDur * turn, c.Q, opening(a, t.evo - w, t.evc + w), opening(a, t.ivo - w, t.ivc + w), c.Ux, c.burning};
    }
    // The two waves in a header or in a section of the line, each on its own, in Pa: u runs from the engine to the far end.
    void headerWaves(int i, double u, double& out, double& back) const { headers[cyls[i].header].pipe.both(u, out, back); }
    void pipeWaves(int i, int k, double u, double& out, double& back) const { banks[cyls[i].s.bank].pipes[k].both(u, out, back); }
    double soundSpeed() const { return std::sqrt(GAM * RGAS * 850) * gasSpeed; }      // in the pipes, now
    // What pushes the air in. spin: how fast the turbo turns, 1 at full boost. turns: of its wheel, or of the rotors, a second, and phase where in its turn it is. vent:
    // how far the blow-off valve is open. shut: the supercharger's bypass. behind: the pressure behind the throttle, bar. loud: how loud all of it is.
    struct Forced { double spin, turns, phase, flow, vent, shut, behind, loud, ratio; };
    Forced forced() const {
        if (spec.blown == Blown::None) return {0, 0, 0, 0, 0, 1, pPlenum * 1e-5, 0, 1};
        const bool wheel = spec.blown == Blown::Turbo; const double ratio = spec.rotors.ratio * pulley();
        return {wheel ? spinning() : 0, wheel ? spinning() * topSpin : omega / (2 * PI) * ratio, wheel ? phTurbo[0] : phBlower, clampd(exFlow / rushRef, 0, 1.2), ventNow(), wheel ? 1 : shut, (wheel ? pPlenum : suck) * 1e-5, std::sqrt(singing), wheel ? 1 : ratio};
    }
    bool alone = false;                              // hear only that
    double unheard = 0;                              // how loud the rest would have been under the hood. The recorder's level control still goes by it, or a lone whistle would be turned up until it is as loud as the whole engine
    // An oscilloscope that runs by the crank instead of the clock: what one cycle looks like at the valve of cylinder 1, at the end of its header and at the tailpipe.
    static constexpr int SCOPE = 180;
    bool  watched = false;
    float seen[3][SCOPE]{};

    static constexpr int PV = 180;
    float  pv[PV]{};                                 // cylinder 1's pressure through its cycle, bar
    std::array<FireEvent, 256> events{{}}; uint32_t eventCount = 0;

    // ---- controls ------------------------------------------------------------
    // The pedals are targets: a foot needs a moment to travel, see pedals().
    void setThrottle(double t) { gasTarget = clampd(t, 0, 1); }
    void setBrake(double b)    { brakeTarget = clampd(b, 0, 1); }
    void setClutch(double c)   { clutchTarget = clampd(c, 0, 1); }              // 1 = pedal pushed down
    void setAutomatic(bool on) { automatic = on && !spec.propeller; }
    void setTraction(bool on)  { tcOn = on; }
    void toggleIgnition()      { if (ignition) ignition = false; else start(); }
    void start()               { ignition = true; starter = 5.0; catchT = 0.45 + 0.5 * rng.uni(); }
    void warmStart()           { ignition = true; catchT = 0; turning = spec.idle; omega = spec.idle * 2 * PI / 60; }

    enum class Shift { Ok, AtEnd, TooFast };
    Shift shift(int dir) {
        if (spec.propeller) return Shift::AtEnd;
        const int from = shifting ? shiftTo : gear;
        int to = std::max(0, std::min(spec.gears, from + dir));
        if (to == from) return Shift::AtEnd;
        // From neutral while rolling, pick the gear that suits the speed.
        if (from == 0) while (to < spec.gears && gearRpm(to) > spec.redline * 0.85) ++to;
        if (dir < 0 && to > 0 && gearRpm(to) > spec.redline * 1.02) return Shift::TooFast;   // would over-rev
        if (shifting && swapped) { queued = dir; return Shift::Ok; }                       // finish this one first
        if (shifting) { shiftTo = to; return Shift::Ok; }
        beginShift(to);
        return Shift::Ok;
    }
    Shift userShift(int dir) { userHold = 2.5; return shift(dir); }     // the automatic leaves the driver's choice alone for a bit
    void neutral() { if (gear || shifting) { queued = 0; beginShift(0); } }
    double gearRpm(int g) const { return wheel * ratio(g) * 60 / (2 * PI); }              // rpm the wheels would ask for

    Telemetry telemetry() const {
        Telemetry t;
        t.rpm = rpm(); t.throttle = thr; t.pedal = pedal; t.brake = brake; t.clutch = 1 - clutchPedal;
        t.map = pPlenum / PATM; t.boost = boost / 1e5;
        t.kmh = vel * 3.6; t.nm = showT; t.kw = std::max(0.0, showT * omega / 1000);
        t.gear = shifting && swapped ? shiftTo : gear;
        t.running = ignition && starter <= 0 && turning > spec.idle * 0.35; t.limiter = limiting;      // from when the starter lets go until it has to help again
        t.cranking = ignition && !t.running;                                                           // an engine that turns and does neither is running down
        t.shifting = shifting; t.clutchSlip = gear > 0 && !shifting && !locked && pedal > 0.03 && ignition;
        t.cam2 = camMix > 0.5; t.valve = valveOpen; t.egt = 120 + 830 * heat;
        t.slip = slip; t.g = accel / 9.81; t.traction = allow < 0.92 * pedal; t.launch = launchHold; t.automatic = automatic; t.tcOn = tcOn;
        return t;
    }
    double rpm() const { return omega * 60 / (2 * PI); }
    // Switched off, at a standstill and cold: nothing in here moves any more, and nothing can be heard. Until a pedal, the lever or the key is touched there is nothing to work out, which spares a
    // phone's battery. And what still fades then is made of such small numbers that some processors take three times as long over them. See Host::render().
    bool resting() const { return !ignition && !holdRpm && still <= 0 && omega < 0.01 && vel < 0.01 && !shifting && heat < 0.01 && shaft < 0.01 && pedal == gasTarget && brake == brakeTarget && clutchPedal == clutchTarget && (!spec.flap || parted() < 1e-3); }
    void rest() { omega = vel = heat = shaft = turbo = laden = 0; }

    bool   twoTips() const { return banks.size() > 1; }               // each side has its own sound
    double topSpeed() const { return spec.gears ? spec.redline / 60 / (spec.gearing.back() * finalDrive) : 60; }       // m/s, as far as the revs go
    double road = 0;             // tires and wind, a fifth microphone signal written by step()
    double puff = 0;             // what the blow-off valve lets into the open, for the microphones to pick up
    bool   inCabin = false;      // set by the microphone: inside a car the hiss stays steady at any load
    bool   inBay = false;        // and this one too

    // One simulation step. Fills the exhaust (stereo), intake and mechanical signals.
    void step(double& exL, double& exR, double& in, double& mech) {
        pedals();
        gearbox();
        controls();
        if (holdRpm && holdAt > 0) { omega += (holdAt - omega) * std::min(1.0, DT * haste / 0.05); turning = omega * 60 / (2 * PI); }
        const double dTheta = omega * DT;                               // crank radians this step
        thetaDeg += dTheta * (180 / PI);
        if (thetaDeg >= cycle) thetaDeg -= cycle;

        if ((++steps & 63) == 0) slowThings();
        const double rad = thetaDeg * (PI / 180);
        sinT = std::sin(rad); cosT = std::cos(rad);
        for (auto& h : headers) { h.pipe.arrive(gasSpeed); h.U = 0; }
        for (auto& b : banks) for (size_t k = 0; k < b.pipes.size(); ++k) b.pipes[k].arrive(b.speed[k]);

        double torque = 0, knock = 0, runnerFlow = 0;
        for (auto& c : cyls) {
            if (spec.kind != Kind::TwoStroke) stepFourStroke(c, dTheta, torque, knock, runnerFlow);
            else if (spec.uniflow)            sweep(c, dTheta, torque, knock, runnerFlow);
            else                              stepTwoStroke(c, dTheta, torque, knock, runnerFlow);
        }

        if (spec.pumpInjector) running += ((starter > 0 || catchT > 0 ? 0.0 : 1.0) - running) * DT * 24;
        stepIntake(runnerFlow, in);
        stepExhaust(exL, exR);
        if (spec.flap) exL = exR = flapSound();
        if (watched) {
            double sh = thetaDeg - cyls[0].s.fireDeg; if (sh < 0) sh += cycle;
            const int k = std::min(SCOPE - 1, static_cast<int>(sh * norm * (SCOPE / 720.0)));
            seen[0][k] = static_cast<float>(cyls[0].Ux); seen[1][k] = static_cast<float>(headers[cyls[0].header].pipe.outF); seen[2][k] = static_cast<float>(exL + exR);
        }
        stepCrank(torque);
        stepMechanical(knock, mech);
        road = roadSound();

        // Coasting with the gas shut is quiet, unless the tune keeps the exhaust popping.
        banged -= banged * DT * 9;
        const double coast = lagging ? 1 : std::max(0.3, std::min(1.0, banged));
        hush += ((overrun && !plain ? coast : 1) - hush) * DT * (thrLP > 0.05 || coast > hush ? 60 : 3);
        exL *= hush * gEx * spec.exLevel; exR *= hush * gEx * spec.exLevel;
        const double song = blowerSound(), sung = box2.lp(box1.lp(song)) * (!inBay || !watched ? 1 : spec.blown == Blown::Turbo ? 0.70 : 0.42);      // in the walk the microphone hangs over the block and not in front of the air filter, or the engine would drown: the Mini's whine is 10 dB louder than it there
        in = in * gIn * spec.inLevel * airbox + sung;
        if (spec.blown == Blown::Turbo) { exL += song * outlet; exR += song * outlet; }        // with little in its way, the turbine is heard out of the tailpipe too
        if (spec.propeller) { double p = propSound(); exL += p; exR += p; }
        if (alone || solo > 0) {                                          // the walk through the sound: the engine itself steps back, and the turbo or the supercharger is left
            solo = clampd(solo + (alone ? DT : -DT) * haste / 0.4, 0, 1); const double rest = 1 - smooth01(solo), out = spec.blown == Blown::Turbo ? song * outlet : 0;
            const double less = (1 - rest) * earLow.hp(1.5 * (in - sung) + 1.6 * mech + 0.3 * road + 0.29 * (exL + exR - 2 * out)); unheard += (less * less - unheard) * DT / 0.01;
            exL = out + (exL - out) * rest; exR = out + (exR - out) * rest; in = sung + (in - sung) * rest; mech *= rest; road *= rest;
        } else unheard = 0;
        if (watched) singing += (sung * sung - singing) * DT / 0.04;
        // Switched off and stopped: leftover pressure waves and the wind of a rolling car fade out.
        still = clampd(still + DT * (ignition || omega > 1 ? 10 : -1), 0, 1);
        exL *= still; exR *= still; in *= still; mech *= still; road *= still; puff *= still;
    }

private:
    struct Cylinder {
        CylSpec s{};
        int header = 0;
        double sinF = 0, cosF = 1;                         // firing angle, see volumeNow()
        double V = 0, P = PATM, T = 460, m = 0, mf = 0;   // volume, pressure, temp, mass, fresh mass
        double back = 0;                                   // burned gas pushed back into the intake
        double mouth = 0;                                  // flow through the intake runner's mouth, as a pressure
        double Q = 0, xb = 0, burnStart = 0, burnDur = 50; // heat release
        bool   armed = true, burning = false;
        double Ux = 0;                                     // last exhaust flow
        double eddy = 0, drift = 0;                        // the whirls in it
        double trim = 1;                                   // each cylinder is a little different
        double Pcc = PATM;                                 // crankcase pressure (two-stroke)
        bool   propped = false;                            // the governor holds its exhaust valve open, see govern()
        double lastPh = 0;
        double fresh = 0, in = 0, out = 0; int note = -1;   // for the picture: how fresh the charge was before it burned, the flow through its valves in kg/s, and the last place noted down
        Pipe   runner;
    };
    struct Header { Pipe pipe; int bank = 0; double U = 0, Ulast = 0, J = 0, Uj = 0, Yj = 0; };      // J, Uj, Yj: the loss where it joins the others
    struct Bank {
        std::vector<Pipe> pipes;
        std::vector<double> R, J, Uj, speed;               // resistance at each joint, how it grows with the flow, that flow, speed of sound by section
        std::vector<int>  heads;
        OnePole tip, n1, n2, air, air2;
        double fuel = 0, popEnv = 0, popTail = 0, popAmp = 0, popRise = 0, popTau = 0.002, popRough = 0, panL = 0.7, panR = 0.7;
        double pj = 0, fIn = 0, end = 0.88;                // what the open end sends back
        double join = 0, steady = 0;                       // pressure where the headers meet, now and on average
        double sideU = 0, sideP = 0, sideR = 0, sideL = 0, sideC = 0;      // the muffler's tuned chamber: gas swinging through its neck, pressure inside
    };

    std::vector<Cylinder> cyls;
    std::vector<Header>   headers;
    std::vector<Bank>     banks;
    Pipe duct;
    OnePole ductTip, inNoise, box1, box2, earLow;
    double turbine = 1;                                                  // turbo size against the factory one
    double airbox = 1, outlet = 0, chargeT = 315;                                   // how much intake sound gets out; charge temperature, K
    Rng rng;
    Rng camNoise{0x94ac3721u};
    double cam = 0, seat = 0;                     // injector knock: cam load, needle closing
    Biquad head, needle;

    EngineSpec stock;                         // as it left the factory; retune() starts from here
    Parts  parts;
    Fitted line;
    uint64_t steps = 0;
    double backP = 0, stockBack = 0;
    double sinT = 0, cosT = 1, gasSpeed = 1, valveOpen = 0, camMix = 0, overT = 0;
    bool   fuelCutOn = true;
    double thrWas = -1, thrArea = 0, dynoSum = 0, dragSum = 0; int dynoN = 0;
    Biquad shell[3]; double shellLevel = 0;

    double cycle = 720, norm = 1;             // shaft degrees per cycle; scale to 4-stroke degrees
    double Vd = 0, Vc = 0, crankR = 0, rodL = 0, pistonA = 0;
    double Aex = 0, Ain = 0, Athr = 0, Vpl = 0;

    double omega = 0, thetaDeg = 0;
    double sparkLP = -15;                         // for the picture, see sparkNow()
    // First guess at the air an idle needs. A Rotary with its ports in the rim breathes its own exhaust, and needs more.
    double idleTrim = spec.diesel ? 0.15 : spec.kind == Kind::Rotary ? std::max(0.015, 0.0007 * (spec.evc - spec.ivo)) : 0.015;
    double pedal = 0, thr = 0, thrLP = 0, warmth = 0, idleAir = 0, idleSpark = 1, rateLP = 0, lastRpm = 0, turning = 0, brake = 0;
    double gasTarget = 0, brakeTarget = 0, clutchTarget = 0, clutchPedal = 0, want = 0, alpha = 0, surge = 0, climbing = 0, lastOmega = 0;
    double shaft = 0, laden = 0, shut = 1, suck = PATM;      // how fast the turbo turns, 1 at full boost; how much air it has to move on top, 1 at full power; how far the bypass is shut; pressure behind the throttle
    double pPlenum = PATM, boost = 0, turbo = 0, exFlow = 0, exFlowRef = 1, throttleFlow = 0;
    bool   plain = spec.flap || spec.plain;
    double loose = spec.plain ? 1 : 0;                             // how much of spec.bare is heard now
    double running = 0;                           // pump injectors: silent (0) while cranking, else 1
    double whir = 0, ease = 1;                    // ease: 0 lets a diesel knock and hiss in full, see stepExhaust()
    double fresh = 0;                             // 1 = the plain mix while cranking, gone 1.5 s after the engine runs
    double still = 1;                             // 0 once the engine is off and has stopped
    double banged = 0;                            // 1 at a late burn or a pop, gone a quarter of a second later
    double air = 1, hush = 1, warm = 1, calm = 0.2, rush = 0, rushRef = 1, exDull = 1, exBright = 1, inDull = 1, inBright = 1;     // flow noise, see stepExhaust()
    const double kEddy = lpCoef(700), kDrift = lpCoef(150), swirl = 0.08 * std::sqrt(3 * (2 - kEddy) / kEddy);      // whirls: how quick, how slow, how strong
    double churn = 0;                             // how strong right now
    double heat = 0.4, torqueLP = 0, peakTorque = 100, hits = 0;      // hits: the share of the last cycles that fired, if the engine misses some on purpose
    bool   ignition = false;
    bool   firstFuel = false;
    double catchT = 0, starter = 0, fuelCut = 0, limitHold = 0, limitCut = 0, limitSum = 0;
    bool   settling = false;                      // from cranking until the revs are down or the gas is touched
    bool   limiting = false, overrun = false, cutSpark = false;
    bool   holdRpm = false; double holdAt = 0;
    // gearbox and clutch
    int    gear = 0, shiftFrom = 0, shiftTo = 0, queued = 0;
    bool   shifting = false, swapped = false, quick = false, locked = false, automatic = false, launchHold = false;
    double shiftT = 0, bite = 1, twist = 0, shaftT = 0, autoWait = 0, userHold = 0, matchedT = 0, lately = 0;
    // car
    const double kBump = lpCoef(8, SR / 64), roughness = 0.0035 * std::sqrt(3 * (2 - kBump) / kBump);
    double bump = 0, uneven = 0;                 // the road under the driven wheels
    double vel = 0, accel = 0, wheel = 0, slip = 0, tireF = 0, finalDrive = 1, showT = 0;
    bool   tcOn = true;
    double allow = 1, trim = 1, perBar = 0, mapLP = PATM, inLP = PATM, airLP = 0, fuelLP = 0, meet = 0, calmT = 0, rubs = 0;           // see stability()
    double bovGust = 1, bovPhase = 0, bovT = 0, bovAmp = 0, lastThr = 0, vent = 0;
    double phTurbo[4] = {0, 0.4, 0.7, 0.15}, solo = 0, singing = 0, motor = 0, phBlower = 0, phGear = 0, phStart = 0, phProp = 0;
    OnePole propLp, propHp, roadLp, windLp, windHp, scrubLp;
    Biquad sq1, sq2, tread;
    double sqEnv = 0, clunk = 0;
    double wob = 0;

    // loose flap
    double push = 0, gut = 0, tank = 1, flapX = -1, flapV = 0, flowWas = 0, leak = 0, grip = 1;
    double lunch = 1, tight = 1, moist = 0;                           // see retune()
    double stored = 0, hold01 = 0, spent = 0, stuck = 0, tone = 1, glide = 1, quiet = 1, pip = 1, pipIn = 1.2, sorry = 0, second = 0, squeak = 0, kick = 0, late = 0;
    int turns = 0; bool wasOn = false, cranked = false; double topWas = 0;
    float  lips[32]{};
    OnePole sway, soft, wet;
    Biquad cheeks;

    Biquad res[5], housing, dart;
    double tick = 0, squirt = 0, ringing = 0; OnePole wobble, tickLp, knockHp, mechLp, ringLp1, ringLp2;

    double gEx = 1, gIn = 1, gMech = 1, gPower = 1;
    double hump = 0;                             // J, see build()

    // ---- construction --------------------------------------------------------
    void build() {
        const int n = static_cast<int>(spec.cyl.size());
        cycle = spec.kind == Kind::Rotary ? 1080 : (spec.kind == Kind::TwoStroke ? 360 : 720);
        norm  = spec.kind == Kind::Rotary ? 720.0 / 1080.0 : 1.0;
        Vd = spec.liters * 1e-3 / n;
        if (spec.kind == Kind::Rotary) Vd = spec.liters * 1e-3 / (n / 3.0);     // three faces per rotor
        Vc = Vd / (spec.compression - 1);
        const double bore = std::cbrt(4 * Vd * spec.boreStroke / PI);
        pistonA = PI * bore * bore / 4;
        crankR = Vd / pistonA / 2;
        rodL = crankR * 2 * spec.rodRatio;
        Aex = 0.120 * pistonA * spec.breath;
        Ain = 0.155 * pistonA * spec.breath;
        const int breathers = spec.kind == Kind::Rotary ? n / 3 : n;
        // Few cylinders share a throttle poorly (their intake strokes do not overlap), so it must be larger.
        Athr = 0.085 * pistonA * breathers * spec.breath * std::pow(std::max(1.0, 4.0 / breathers), 0.7);
        if (spec.kind == Kind::TwoStroke) Athr *= spec.uniflow ? 3 : 1.4;                 // a blower moves far more air than the cylinders hold
        Vpl = spec.plenum * 1e-3;

        const double cIn = 345, rhoIn = 1.19;

        cyls.resize(n);
        for (int i = 0; i < n; ++i) {
            Cylinder& c = cyls[i];
            c.s = spec.cyl[i];
            const double f = c.s.fireDeg * PI / 180;
            c.sinF = std::sin(f); c.cosF = std::cos(f);
            c.trim = 1 + 0.05 * rng.bi();
            const double at = std::fmod(cycle - c.s.fireDeg, cycle) * norm;                // where the first step finds it: still, and as warm as its walls
            c.V = volume(at); c.m = PATM * c.V / (RGAS * c.T); c.lastPh = at > cycle * norm / 2 ? at - cycle * norm : at;
            const double Sr = 0.28 * pistonA * spec.breath;
            c.runner.init(spec.runnerLen * (1 + 0.008 * rng.bi()), Sr, cIn, rhoIn, 6500, 1.0, 0);   // no broadband loss: it would act as an air leak
        }
        // What the crank has to give, at the worst, to get over the next compression when nothing burns.
        const double shut = volume(150); double most = 0, least = 1e9;
        const auto squeeze = [&](double ph) { return ph < 150 ? PATM * shut / 0.35 * (std::pow(shut / volume(ph), 0.35) - 1) : 0; };
        for (double at = 0; at < cycle; at += 4) {
            double work = 0;
            for (const Cylinder& c : cyls) work += squeeze(std::fabs(std::remainder(at - c.s.fireDeg, cycle)) * norm);
            most = std::max(most, work); least = std::min(least, work);
        }
        hump = spec.kind == Kind::Rotary ? squeeze(0) * (spec.evc - spec.ivo) / 40 : most - least;       // ports in the rim let the exhaust back in
        plumb();

        inlet();
        exDull = lpCoef(350); exBright = lpCoef(900); inDull = lpCoef(500); inBright = lpCoef(1200);

        // The block rings at many notes at once, lower the bigger it is.
        const double size = std::cbrt(Vd / 0.5e-3) * std::pow(n / (spec.layout == Layout::Inline ? 4.0 : 8.0), 0.3) * std::pow(spec.boreStroke, 0.25);
        const double lo = spec.block[0] ? spec.block[0] : 800 / size, mid = spec.block[1] ? spec.block[1] : 1790 / size, hi = spec.block[2] ? spec.block[2] : 3700 / size;
        const double mode[5] = {lo, std::sqrt(lo * mid), mid, std::sqrt(mid * hi) * 1.03, hi};
        for (int i = 0; i < 5; ++i) res[i].bandpass(mode[i], i == 0 ? 1.8 : 2.6, SR);
        dart.bandpass(5200, 1.2, SR);
        if (spec.pumpInjector) { head.bandpass(690, 1.1, SR); needle.bandpass(2150, 1.4, SR); }
        wobble.set(12); housing.bandpass(1000, 1.0, SR); tickLp.set(5500); knockHp.set(700); mechLp.set(9000); ringLp1.set(1000); ringLp2.set(1000);
        kOpen = lpCoef(25); kClose = lpCoef(spec.shiftTime < 0.1 ? 18 : 11);
        jetHp.set(1200); earLow.set(170); propLp.set(700); propHp.set(60);
        roadLp.set(260); tread.bandpass(800, 0.7, SR); windLp.set(900); windHp.set(250); scrubLp.set(2600);
        sway.set(2.5); soft.set(2600); wet.set(3500); cheeks.bandpass(250, 1.1, SR);
        sq1.bandpass(815, 14, SR); sq2.bandpass(1240, 11, SR);

        if (spec.blown != Blown::None) {
            Rng luck; luck.s += static_cast<uint32_t>(spec.hp * 7 + spec.liters * 1000);             // every wheel and every pair of rotors has its own small faults
            if (spec.blown == Blown::Turbo || spec.rotors.type == Rotors::Wheel) { const int blades = spec.blown == Blown::Turbo ? 6 : spec.rotors.pockets; sing = wheelTurn(blades, false, luck); saw = wheelTurn(blades, true, luck); tuneWhistle(); }
            else song = rotorTurn(spec.rotors, luck);
            snout.init(0.35 + 0.6 * spec.ductLen, 3e-3, 345, 1.19, spec.blown == Blown::Turbo ? 1500 : 6000, 0.95, 0);      // the foam and the rubber on a turbo's side of the filter eat the treble, or its rush would ring like a tin tube
        }
        const double perCycle = spec.kind == Kind::TwoStroke ? 2 : 1;
        const double shown = spec.liters * (spec.kind == Kind::Rotary ? 2 : 1);
        peakTorque = std::max(95 * shown * perCycle * (1 + 0.8 * spec.boostBar), 0.7 * spec.hp * 7127 / spec.redline);       // nitro makes far more of a liter than gasoline
        climbing = climb();
        exFlowRef = shown * 1e-3 * perCycle * 1.1 * spec.redline / 120 * 0.42;
        rushRef = exFlowRef / 0.42 * 0.7 * (1 + spec.boostBar);
        calm = plain ? 1 : 0.20;
    }

    // The pipe the engine breathes through. A factory airbox is a muffler for the intake; an open filter is not.
    void inlet() {
        const double cIn = 345, wide = Athr * (parts.intake ? 2.2 : 1.7);
        // The filter damps what would ring in the pipe; the box around it swallows the treble as well.
        duct.init(spec.ductLen, wide, cIn, 1.19, parts.intake ? 9000 : 1800, parts.intake ? 0.85 : 0.7, 0);
        ductTip.set(clampd(0.18 * cIn / std::sqrt(wide / PI), 500, 6000));
        airbox = parts.intake ? 1.9 : 1;
        const double box = parts.intake ? 9000 : spec.blown == Blown::Roots ? 5000 : 5500;      // and what the turbo sings into it
        box1.set(box); box2.set(box);
    }

    // Everything from the exhaust ports to the tips. Runs again whenever a part is swapped.
    void plumb() {
        const double cEx = 575, rhoEx = 0.40;
        int nb = 0;
        for (auto& c : spec.cyl) nb = std::max(nb, c.bank + 1);
        line = fitExhaust(spec.line, spec.exhaust, nb, spec.blown == Blown::Turbo, parts);
        if (stockBack == 0) stockBack = fitExhaust(stock.line, stock.exhaust, nb, spec.blown == Blown::Turbo, Parts()).back + 0.02;
        headers.clear(); banks.clear(); banks.resize(nb);

        double dia = spec.headerDia, mean = 0;
        for (auto& c : spec.cyl) mean += c.headerLen / static_cast<double>(spec.cyl.size());
        if (parts.manifold) dia *= 1.05;
        const double Sh = PI * dia * dia / 4;
        Rng r;                                                             // its own, so a swap does not change the engine's luck
        for (Cylinder& c : cyls) {
            double len = c.s.headerLen;
            if (parts.manifold == 1) len = std::max(mean, 0.42);           // every pulse travels the same distance
            if (parts.manifold == 2) len = std::max(mean, 0.42) * 1.65;
            int h = c.s.header;
            if (h < 0) h = static_cast<int>(headers.size());
            if (h >= static_cast<int>(headers.size())) {
                headers.resize(h + 1);
                headers[h].bank = c.s.bank;
                headers[h].pipe.init(len * (1 + 0.004 * r.bi()), Sh, cEx * 1.06, rhoEx, 3500, 0.92, spec.steep);
                headers[h].J = 0.5 * headers[h].pipe.Z * headers[h].pipe.Z / (GAM * PATM);         // its speed is lost in the bends of the port and the join
                banks[c.s.bank].heads.push_back(h);
            }
            c.header = h; c.Ux = 0;
        }
        for (int b = 0; b < nb; ++b) {
            Bank& bk = banks[b];
            for (auto& p : line.pipes) {
                bk.pipes.emplace_back();
                // small left/right length differences keep the two tips from sounding cloned
                bk.pipes.back().init(p.len * (1 + 0.035 * b / std::max(1, nb)), PI * p.dia * p.dia / 4,
                                     cEx * 0.95, rhoEx, p.lossHz, p.gain, spec.steep);
            }
            bk.R.assign(line.pipes.size(), 0); bk.J.assign(line.pipes.size(), 0); bk.Uj.assign(line.pipes.size(), 0); bk.speed.assign(line.pipes.size(), 1);
            // A factory muffler has a chamber on the side whose air swings at the note that drones at everyday revs, and cancels it.
            if (line.tuned > 0 && spec.kind == Kind::FourStroke) {
                double n = 0; for (auto& c : spec.cyl) n += c.bank == b;
                const double w = 2 * PI * 0.5 * spec.redline / 120 * n;
                bk.sideC = DT * GAM * PATM / line.tuned; bk.sideL = DT * w * w * line.tuned / (GAM * PATM);
            }
            const double rTip = line.pipes.back().dia / 2;
            bk.tip.set(clampd(0.18 * cEx / rTip, 800, 9000));
            bk.n2.set(80); bk.air.set(spec.airHz); bk.air2.set(spec.airHz);
            const double pan = nb == 1 ? 0 : 2.0 * b / (nb - 1) - 1;       // the first bank leaves on the left, the last on the right
            bk.panL = std::cos((pan + 1) * PI / 4); bk.panR = std::sin((pan + 1) * PI / 4);
        }
        // The walls ring too, a little: a tube that is squeezed oval swings back, higher the thinner the pipe.
        const double lv[3] = {0.003, 0.012, 0.005}, oval = clampd(980 * std::pow(0.063 / line.pipes[line.pipes.size() > 2 ? 1 : 0].dia, 2) * (parts.metal == 2 ? 1.15 : 1), 400, 2000);
        const double open = parts.muffler >= 2 || parts.exit == 2 ? 1.5 : 1.0;
        shell[0].bandpass(oval, 6, SR); shell[1].bandpass(oval * 2.83, 7, SR); shell[2].bandpass(oval * 5.42, 7, SR);
        shellLevel = lv[parts.metal] * open;
        outlet = 0.12 * (parts.muffler >= 2 || parts.exit == 2 || spec.line.fixed ? 1 : clampd(1.1 - spec.line.quiet * (parts.muffler ? 0.6 : 1), 0, 1)) * (spec.line.cats && parts.cat < 2 ? 0.5 : 1);
        spec.bare = parts.exit == 2 ? 1 : std::max(stock.bare, parts.muffler == 3 ? 0.6 : parts.muffler == 2 ? 0.25 : 0.0);     // how much hiss gets out
        slowThings();
    }

    // Temperatures, valves and cams move slowly: 1,500 times a second is plenty.
    void slowThings() {
        const double dt = 64 * DT, r = rpm() / std::max(1.0, spec.redline);
        if (spec.gears) stability(dt);
        // No road is flat. A tire gives a little over every bump and rolls as if it were smaller for a moment, so in gear
        // the revs are never quite still.
        bump += kBump * (rng.bi() - bump); uneven = roughness * bump * std::min(1.0, vel / 10);
        // Gas cools on the way out, so sound slows down along the pipe.
        gasSpeed = 0.86 + 0.22 * heat;
        // Steady back pressure: the flow squared, less what an open exhaust valve lets past.
        const double full = clampd(exFlow / (1.15 * rushRef), 0, 1.3), bypass = spec.line.valve && parts.muffler < 2 ? 0.05 * valveOpen : 0;
        double felt = 0;                                                   // part of it is in the waves already: what the gas pushes through in the pipes
        for (auto& b : banks) { b.steady += (b.join - b.steady) * dt * 8; felt += b.steady / static_cast<double>(banks.size()); }
        backP += (std::max(0.0, (line.back - bypass) * 1e5 * full * full - std::max(0.0, felt)) - backP) * std::min(1.0, dt * 40);
        const double want01 = parts.valve == 1 ? 1 : parts.valve == 2 ? 0 : (r > spec.line.valveRpm || (thr > 0.75 && r > 0.3) ? 1 : 0);
        valveOpen += (want01 - valveOpen) * std::min(1.0, dt * 14);
        // Gas that rushes from a narrow pipe into a wide one tears loose and takes some of the wave with it. The loss
        // grows with the square of its speed, so the harder the engine works, the less its pipes ring.
        const double blow = exFlow / static_cast<double>(banks.size()) / (0.40 * 575 * 0.95);
        for (auto& b : banks) {
            const double n = static_cast<double>(b.pipes.size());
            const double out = std::min(0.5, blow / b.pipes.back().S);     // speed at the tip, 1 = the speed of sound
            b.end = 0.88 * (1 - out) / (1 + out);
            if (line.can > 0) b.sideR = (0.15 + 0.4 * valveOpen * spec.line.valve) * b.pipes[line.can - 1].Z;
            for (size_t k = 0; k < b.pipes.size(); ++k) {
                b.speed[k] = 0.84 + (0.24 - 0.16 * k / n) * heat;
                const PipeSpec& p = line.pipes[k]; Pipe& q = b.pipes[k];
                if (p.valved) {
                    const double v = 0.4 * valveOpen, d = p.dia + v * (line.pipes[0].dia * 1.45 - p.dia);
                    q.S = PI * d * d / 4; q.Z = 0.40 * 575 * 0.95 / q.S; q.Y = 1 / q.Z;
                    q.g = p.gain + v * (0.965 - p.gain);
                    const double a = lpCoef(p.lossHz + v * (std::max(1000.0, 1.5 * p.lossHz) - p.lossHz)); q.lossF.a = q.lossB.a = a;
                    b.R[k] = p.res * (1 - v) * q.Z;
                } else b.R[k] = p.res * q.Z;
            }
            for (size_t k = 1; k < b.pipes.size(); ++k) {
                const double s0 = b.pipes[k - 1].S, s1 = b.pipes[k].S, m = std::min(s0, s1) / std::max(s0, s1), Z = std::max(b.pipes[k - 1].Z, b.pipes[k].Z);
                const PipeSpec &p = line.pipes[k], &before = line.pipes[k - 1];
                const double step = (s1 > s0 ? (1 - m) * (1 - m) : 0.5 * (1 - m)) * Z;
                b.R[k] += before.out * (before.valved ? 1 - 0.4 * valveOpen : 1) * b.pipes[k].Z;
                b.J[k] = (0.5 * step + (p.part == Part::Turbo ? 35 * p.res * b.pipes[k].Z : 0)) * Z / (GAM * PATM);       // most of all in the narrow throat of a turbine
            }
        }
        const bool high = spec.camRpm > 0 && rpm() > spec.camRpm * (camMix > 0.5 ? 0.96 : 1.0) && thr > 0.25;
        camMix += ((high ? 1.0 : 0.0) - camMix) * std::min(1.0, dt * 45);
    }

    // Run on a virtual dyno for a moment and set each microphone to the same level,
    // so exLevel / inLevel / mechLevel mean the same thing for every engine.
    void calibrateLevels() {
        Engine t(stock, false);
        t.ignition = true; t.holdRpm = true; t.gasTarget = t.pedal = 1; t.heat = 1; t.turbo = 1;
        const double red = spec.redline * 2 * PI / 60;
        double e = 0, i = 0, m = 0; int k = 0;
        OnePole hL, hR, hI; hL.set(35); hR.set(35); hI.set(35);
        const double slow = std::max(1.0, spec.redline < 1000 ? 4000 / spec.redline : 1);                       // an old farm engine takes seconds for a few cycles
        const int warm = static_cast<int>(SR * 0.35 * slow), total = static_cast<int>(SR * 0.95 * slow);
        t.spec.exLevel = t.spec.inLevel = t.spec.mechLevel = 1; t.muteExtras = true;
        for (int s = 0; s < total; ++s) {
            t.omega = red * (0.45 + 0.55 * std::max(0.0, (s - warm) / static_cast<double>(total - warm)));      // up to the redline: at one speed alone a pipe may ring, or be silent
            double a, b, c, d; t.step(a, b, c, d);
            a = hL.hp(a); b = hR.hp(b); c = hI.hp(c);
            if (s > warm) { e += a * a + b * b; i += c * c; m += d * d; ++k; }
        }
        gEx = 1 / std::sqrt(e / k + 1e-12);
        gIn = 1 / std::sqrt(i / k + 1e-12);
        gMech = 1 / std::sqrt(m / k + 1e-12);
    }
    bool muteExtras = false;

    // ---- geometry ------------------------------------------------------------
    double volume(double deg) const {
        const double a = deg * PI / 180;
        if (spec.kind == Kind::Rotary) return Vc + Vd * 0.5 * (1 - std::cos(a));
        const double s = crankR * std::sin(a);
        return Vc + pistonA * (crankR + rodL - crankR * std::cos(a) - std::sqrt(rodL * rodL - s * s));
    }
    // The same for one cylinder now, from one sine and cosine shared by all of them.
    double volumeNow(const Cylinder& c) const {
        const double sn = sinT * c.cosF - cosT * c.sinF, cs = cosT * c.cosF + sinT * c.sinF;
        const double s = crankR * sn;
        return Vc + pistonA * (crankR + rodL - crankR * cs - std::sqrt(rodL * rodL - s * s));
    }
    // Opening of a valve (smooth cam) or port (quick, square-ish) at an angle, 0..1.
    double opening(double ph, double open, double close) const {
        if (ph <= open || ph >= close) return 0;                           // most of the time, and a division is dear
        const double u = (ph - open) / (close - open);
        if (u >= 1) return 0;
        return spec.kind == Kind::FourStroke ? valveArea(u) : std::sqrt(std::sin(PI * u));
    }

    // ---- the driver's feet ----------------------------------------------------------
    static double travel(double now, double to, double secondsUp, double secondsDown) {
        return now + clampd(to - now, -DT / secondsDown, DT / secondsUp);
    }
    void pedals() {
        pedal       = travel(pedal, gasTarget, spec.pedalTime, spec.pedalTime * 0.55);
        brake       = travel(brake, brakeTarget, 0.25, 0.12);
        clutchPedal = travel(clutchPedal, clutchTarget, 0.09, 0.11);
    }

    // ---- gearbox: what the driver's hand, foot and the gearbox do during a shift ----------
    void beginShift(int to) {
        shiftFrom = gear; shiftTo = to; shifting = true; swapped = false; shiftT = matchedT = 0;
        quick = spec.shiftTime < 0.1 && gear > 0 && to > gear;
        if (gear == 0) { bite = 0; locked = false; }
    }
    void swapGear() {
        gear = shiftTo; swapped = true; twist = 0;
        clunk = 6.0 + 9.0 * clampd(std::fabs(shaftT) / peakTorque, 0, 1);              // dogs / synchros engaging
    }
    void finishShift() {
        shifting = false; autoWait = std::max(0.30, userHold); userHold = 0;
        if (queued) { const int q = queued; queued = 0; shift(q); }
    }
    void gearbox() {
        alpha += ((omega - lastOmega) / DT - alpha) * DT * 70; lastOmega = omega;          // crank acceleration
        want = pedal; cutSpark = false;
        double biteTo = 1, open = 0.045, close = 0.12;
        launchHold = !spec.carburetor && !spec.diesel && ignition && gear == 1 && !shifting
                     && brake > 0.35 && pedal > 0.75 && vel < 0.7;

        if (shifting) {
            shiftT += DT;
            const double S = spec.shiftTime, idleW = spec.idle * 2 * PI / 60, redW = spec.redline * 2 * PI / 60;
            const double wt = std::max(wheel * ratio(shiftTo), idleW);                     // crank speed the new gear needs
            if (shiftTo == 0) {                                                            // out of gear
                biteTo = 0; open = 0.025;
                if (bite < 0.05 || gear == 0) { swapGear(); bite = 1; locked = false; finishShift(); }
            } else if (quick) {                                                            // sequential / dual clutch, foot stays down
                cutSpark = !(swapped && omega < wt * 1.05) && shiftT < S * 1.2 + 0.15;
                open = S * 0.3; close = S * 0.6;
                biteTo = swapped ? 1 : 0;
                if (!swapped && bite < 0.1 && shiftT > S * 0.5) { swapGear(); locked = true; }
                if (swapped && bite > 0.99 && !cutSpark) finishShift();
            } else if (shiftTo > shiftFrom && shiftFrom > 0) {                              // foot lifts, clutch, lever, clutch, foot down
                want = swapped ? pedal * smooth01((bite - 0.25) / 0.6) : 0;
                biteTo = swapped || shiftT < 0.03 ? 1 : 0;
                close = S * 0.8;
                if (!swapped && bite < 0.05 && shiftT > S * 0.6) { swapGear(); locked = wt > idleW * 1.1; }
                if (swapped && bite > 0.99) finishShift();
            } else {                                                                       // down: blip the gas to match revs
                if (!swapped && bite < 0.05 && shiftT > S * 0.5) { swapGear(); locked = wt > idleW * 1.1; bite = 0; }
                const double ahead = omega + alpha * 0.050;                                 // where the revs are heading
                if (std::fabs(omega - wt) < 0.030 * redW) matchedT += DT;
                const bool ready = swapped && (matchedT > 0.012 || shiftT > S + 0.50);
                biteTo = ready ? 1 : 0; close = 0.10;
                const double blip = clampd(9.0 * (wt * 1.01 - ahead) / redW + 0.05, 0, spec.diesel ? 0.5 : 0.95);      // a diesel has plenty down there
                want = ready ? std::max(pedal * smooth01((bite - 0.2) / 0.6), blip * (1 - bite) * 0.4) : blip;
                if (ready && bite > 0.99) finishShift();
            }
        } else if (automatic) automaticShifts();
        bite = travel(bite, biteTo, close, open);

        want = std::min(want, allow);
    }
    // ESC: the throttle opens only as far as the tires can take, however hard the pedal is pushed. It knows from the drive
    // so far how much torque a bar in the manifold makes and how much air the engine swallows, so it can work out how far
    // to open instead of waiting for the wheels to spin. Where all of the engine's torque finds grip it does nothing.
    double reach() const { return 0.93 * spec.mass * 9.81 * spec.grip / (0.90 * ratio(gear)); }        // crank torque that takes the tires near their peak
    void stability(double dt) {
        const double none = 0.2 * PATM, up = PATM + boost;                                 // below 0.2 bar the pistons only pump
        mapLP += (pPlenum - mapLP) * dt * 14; fuelLP += (thr - fuelLP) * dt * 14;
        airLP += (throttleFlow - airLP) * dt * 30; inLP += (pPlenum - inLP) * dt * 30;
        const double most = 1.4 * spec.hp * 7127 / spec.redline, rated = most / ((0.8 + stock.boostBar) * PATM), worth = spec.diesel ? mapLP * fuelLP : mapLP - none;
        if (perBar == 0) perBar = rated;
        calmT = spark && !limiting && fuelCut < 0.01 && !shifting && worth > 0.35 * PATM && torqueLP > 0 && std::fabs(pPlenum - mapLP) < 0.12 * up ? calmT + dt : 0;
        if (calmT > 0.15) perBar = clampd(perBar + ((torqueLP + rubs) / worth - perBar) * dt * 4, 0.5 * rated, 1.5 * rated);
        if (!tcOn || gear == 0 || pedal < 0.03) trim = 1;
        if (!tcOn || gear == 0 || shifting || launchHold || pedal < 0.03) { allow = 1; return; }
        // What the tires can take, what the crank needs to gain speed with them, and enough to hold the revs where the clutch wants them.
        const double wheels = wheel * ratio(gear), aim = locked ? wheels : std::max(wheels, 1.2 * meet);
        const double ask = std::max(0.2 * reach(), trim * (reach() + (locked ? spec.inertia * ratio(gear) * std::max(0.0, accel) : 0)) + spec.inertia * (aim - omega) / 0.15), need = (ask + rubs) / perBar;
        double to = 1;
        if (spec.diesel) to = need / up;
        else if (const double x = (need + none) / up; x < 1) {
            const double f = x < 0.53 ? 1 : std::sqrt(std::max(0.01, 1 - (x - 0.53) * (x - 0.53) / (0.47 * 0.47)));                  // the slower the closer the pressures are
            to = std::pow(std::max(1e-5, airLP / inLP * (need + none) / (0.0404 / 17.6 * Athr * up * f)), 1 / 1.7);
        }
        to = clampd(to, 0.02, 1); allow += (to - allow) * dt * (to >= allow ? 22 : locked ? 80 : 12);                   // off quickly, back on gently. While the clutch slips it guards the tires, so there is no hurry
        // What the tires do counts once the engine does what it was told.
        const double used = tireF / (spec.mass * 9.81 * spec.grip), told = std::max(0.0, 1 - std::fabs(torqueLP - ask) / (0.2 * ask));
        if (allow < pedal && locked) trim = clampd(trim + dt * told * std::min(8 * (0.91 - used), 30 * (0.13 - slip)), 0.7, 1.4);
    }
    void automaticShifts() {
        lately = std::max(pedal, lately + (pedal - lately) * DT * 1.2);                        // lift off and it holds the gear for a while
        if (autoWait > 0) { autoWait -= DT; return; }
        const double red = spec.redline, r = rpm();
        if (!ignition || r < spec.idle * 0.7) return;
        if (gear == 0) { if (pedal > 0.03) shift(+1); return; }
        const double up = std::max(spec.idle * 1.8, red * (0.29 + 0.685 * lately));
        const double down = red * std::max(0.17 + 0.55 * pedal, brake > 0.1 ? 0.32 + 0.34 * brake : 0.0);
        if (gear < spec.gears && locked && pedal > 0.02 && r > up && std::fabs(slip) < 0.25) shift(+1);
        else if (gear > 1 && gearRpm(gear - 1) < down) shift(-1);
    }

    // How fast the revs climb flat out with no car to pull, in rad/s². Half a turn of that adds 5 % of the redline on nitro. On gasoline it is less than 2 %, which
    // no limiter needs to allow for, and then this says 0.
    double climb() const {
        const double a = stock.hp * 7127 / (stock.redline * stock.inertia);
        return a * 286 > 0.03 * stock.redline * stock.redline ? a * stock.inertia / spec.inertia : 0;
    }
    // ---- idle control, limiter, turbo --------------------------------------------------
    void controls() {
        const double r = rpm(), red = spec.redline;
        // A racing engine's limiter stops all cylinders at once. A road car's drops one after the other, lets them back in the same way and closes the throttle.
        const bool hard = stock.sparkCut || spec.carburetor || spec.crackle > 0.6;
        if (limiting && spec.softLimit) want *= 0.05; else if (!hard && !launchHold) want *= 1 - 0.85 * limitCut;
        // However fast it is told to, a throttle plate needs some 80 ms to swing open and 50 to fall shut. A blip would crack otherwise.
        thrLP += clampd((want > thrLP ? kOpen : kClose) * (want - thrLP), -DT / 0.05, DT / 0.08);

        // Idle governor: bleeds in just enough air (diesel: fuel) to keep the engine turning.
        const double err = clampd((spec.idle - r) / spec.idle, -1, 1);
        rateLP += ((r - lastRpm) / (DT * spec.idle) - rateLP) * DT * 12;    // idle speeds gained per second
        lastRpm = r;
        if (ignition && !holdRpm && r < spec.idle * 2.2 && thrLP < 0.03 && catchT <= 0 && starter <= 0 && !(gear > 0 && locked))       // patient while the revs are on their way
            idleTrim = clampd(idleTrim + clampd(err, -0.3, 0.4) * DT * (spec.diesel ? 0.6 : 2.6 * idleTrim) / (err * rateLP > 0 ? 1 + 10 * rateLP * rateLP : 1), 0.0005, spec.diesel ? 0.45 : 0.08);
        // A cold diesel gets a rich shot of fuel until it first reaches idle.
        if (starter > 0) firstFuel = spec.diesel;
        if (firstFuel && r > spec.idle * 0.97) { firstFuel = false; idleTrim = std::max(idleTrim, 0.16); }
        if (spec.diesel) { thr = clampd(std::max(thrLP, clampd(idleTrim + 0.30 * err, 0, 0.5)), 0, 1); idleAir = 0; }
        else             { thr = clampd(thrLP, 0, 1); idleAir = clampd(idleTrim + 0.012 * err - 0.002 * rateLP, 0, 0.12); }
        if (firstFuel) thr = std::max(thr, clampd(1.3 - 1.17 * r / spec.idle, 0.16, 0.7));      // full fuel first, eased down on the way to idle
        idleSpark = (r < spec.idle * 1.5 || settling) && thr < 0.05 && !spec.hitMiss ? clampd(1 + 2.5 * err, 0.45, 1.25) : 1;
        if (!ignition) thr = idleAir = 0;

        // Rev limiter: cuts the spark until the revs have dropped a little. Holding the brake
        // and the gas in first gear uses it as launch control, at a lower speed.
        const double lim = launchHold ? spec.idle + spec.launch * (red - spec.idle) : red;
        // One cylinder after the other takes time, and so does closing the throttle: when the revs come up fast it starts a little early.
        const double early = (spec.softLimit ? 0.055 : hard ? 0 : 0.02) * std::max(0.0, alpha) * 60 / (2 * PI);
        // A spark is gone at once, but what burns already pushes on for half a turn. Where that counts, see climb(), the limiter comes in as much sooner.
        surge = gear > 0 ? std::max(alpha, surge - surge * DT * 20) : climbing;
        const double alight = climbing > 0 ? std::min(surge * 286 / lim, 0.1 * lim) : 0;
        if (limiting) { limitHold -= DT; if (limitHold <= 0 && r < lim * 0.978 - alight) limiting = false; }
        else if (r + early > lim - alight && !holdRpm && !spec.hitMiss) { limiting = true; limitHold = 0.012; }
        limitCut = hard ? limiting : limiting ? clampd(std::max(limitCut + DT / 0.05, (r / lim - 1) / 0.02), 0, 1) : std::max(0.0, limitCut - DT / 0.05);

        // Overrun: most injected engines stop fueling when you lift off, and ease it back in near idle.
        settling = starter > 0 || catchT > 0 || (settling && want < 0.02 && (warm < 1 || r > spec.idle * 1.5));
        // It comes back sooner when the revs drop fast, or a light crank would be past idle before the fuel is there.
        overrun = !settling && want < 0.02 && thrLP < 0.08 && !spec.diesel && !spec.hitMiss && r + 0.2 * spec.idle * std::min(0.0, rateLP) > spec.idle * (overrun ? 1.5 : 2.0);
        overT = overrun ? overT + DT : 0;
        // Anti-lag keeps the turbo turning until you are back on the gas: only in gear, and a rally car holds on longer.
        lagging = spec.antiLag && overrun && gear > 0 && overT < (stock.antiLag ? 3 : 1.5) && r > spec.redline * 0.35 && ignition;
        const bool cutNow = overrun && fuelCutOn && !lagging;
        fuelCut = clampd(fuelCut + DT * (cutNow ? 7.0 : (want > 0.02 ? -40.0 : -4.0)), 0, 1);
        if (catchT > 0) catchT -= DT;                                   // still cranking, not caught yet
        spark = ignition && !cutSpark && !(limitCut >= 1 && !spec.softLimit) && catchT <= 0;
        if (lagging) idleAir = std::max(idleAir, 0.055);                // throttle cracked open: air to burn in the manifold

        // A light crank bounces off every compression, so what counts is its speed over a whole turn.
        turning += (r - turning) * std::min(1.0, DT * std::max(5.0, r / 60));
        if (starter > 0) { starter -= DT; if (turning > spec.idle * 0.7 && catchT <= 0) starter = 0; }
        else if (ignition && !holdRpm && turning < spec.idle * 0.35) { starter = 2; catchT = 0.3; }      // about to stall: crank it again, first without spark to clear it out

        // Forced induction
        if (spec.blown == Blown::Turbo) {
            // The gas pushes the turbine with the cube of its flow, and a small wheel has to be spun up to a hundred
            // thousand revs and more: a second or so low down, a few tenths up high. Then the wastegate opens.
            // A bigger turbine needs more gas to turn, and so does more boost.
            double drive = clampd(exFlow / (exFlowRef * spec.wakes * turbine * std::sqrt(std::max(0.05, spec.boostBar) / std::max(0.05, stock.boostBar))), 0, 1.7);
            // A diesel has no throttle, so there is always plenty of gas. Off the pedal it is only lukewarm, and has little to give the turbine until the fuel has heated it.
            if (spec.diesel) { warmth += (thr - warmth) * DT / 0.4; drive *= 0.5 + 0.5 * std::sqrt(warmth); }
            if (lagging) drive = std::max(drive, 0.72);
            const double gate = ignition || omega > 1 ? 0.4 + 0.6 * std::max(thr, lagging ? 0.6 : 0.0) : 0;        // with the engine off it runs down
            const double tau = 1.1 * spec.spool * (0.72 + 0.28 * (line.back + 0.02) / stockBack);         // a freer exhaust spools sooner
            const double pushed = (drive * drive * drive - turbo * turbo * turbo) / (tau * std::max(turbo, 0.2)) * DT;
            turbo = turbo < gate ? std::min(gate, turbo + pushed) : std::max(gate, turbo + std::min(pushed, -3 * DT));
            const double out = vent * DT / 0.03; vent -= out; turbo -= out;               // an open blow-off valve empties the pipes in a tenth of a second: at once, it would crack
            // A compressor moves only so much air. Asked for more than its wheel is made for, it lets the boost sag.
            const double asked = exFlow / (1.3 * rushRef * turbine * turbine);
            boost = spec.boostBar * 1e5 * turbo * turbo * std::max(0.5, 1 - 0.4 * std::max(0.0, asked - 1));
            if (blowOff()) vent = 0.2 * turbo;
            // The shaft gains speed with the boost, but nothing brakes it when you lift: it runs on for seconds. A compressor whose air
            // chops back and forth is braked harder. What is still turning when you step on the gas again fills the pipes at once.
            if (thr > 0.3 && turbo < std::min(gate, shaft)) turbo += (std::min(gate, shaft) - turbo) * DT / 0.15;
            shaft = std::max(turbo, shaft - shaft * std::max(shaft, 0.25) * DT / (2.4 * wheelDia() / 0.051));
            // The same boost takes a faster wheel the more air there is to move. It has weight, so that comes quickly under power and goes slowly after it.
            const double full = std::min(1.2, exFlow / rushRef); laden += (full - laden) * DT / (full > laden ? 0.15 : 2.5);
        } else if (spec.blown == Blown::Roots) {
            // The bypass is worked by the vacuum behind the throttle. While the engine sucks at a shut throttle it stands open: the air goes
            // round in a circle, and the rotors turn with no load. Step on it and the vacuum is gone, the valve shuts and the whine is there.
            suck += (pPlenum - suck) * DT / 0.03;
            const double to = !spec.rotors.bypass || muteExtras ? 1 : smooth01((suck / PATM - 0.62) / 0.26);
            shut += (to - shut) * DT / (to > shut ? 0.07 : 0.05);
            if (spec.uniflow) boost = spec.boostBar * 1e5 * std::min(1.5, r * r / (red * red));       // no throttle: it blows at all times, and what the ports let through grows with the pressure
            else if (spec.rotors.full > 0) {
                // A wheel throws the air outward. That makes pressure with the square of its speed, so there is next to none low down and everything at the top.
                const double u = r / (red * spec.rotors.full), x = 1 + throws * u * u, made = x * x * x * std::sqrt(x) - 1;
                boost = std::min(spec.boostBar, made) * 1e5 * smooth01(thr * 1.3) * shut;
                if (spec.bov != Valve::None) blowOff();
            } else boost = spec.boostBar * 1e5 * smooth01(thr * 1.3) * clampd(r / red * 1.8, 0, 1) * shut;
        }
        // Water and methanol boil off in the charge while there is boost, and carry its heat away.
        const double wet = spec.water ? smooth01(boost / 0.5e5) : 0;
        chargeT = 315 + 17e-5 * std::max(0.0, boost - stock.boostBar * 1e5) - (parts.intake ? 5 : 0) - 20 * wet;   // the factory intercooler falls behind
        // Most of what a hit-and-miss engine pumps through its exhaust is air, so only the cycles that fire heat it.
        double load = spec.hitMiss ? clampd(hits * r / red, 0, 1) : clampd(exFlow / exFlowRef, 0, 1);
        heat += (load - heat) * DT * 1.2;
    }
    // The throttle shuts on pipes full of air under pressure, and it has to go somewhere: that opens the blow-off valve. True in the step it does.
    bool blowOff() {
        const bool opens = lastThr - thrLP > 0.35 && boost > 0.22e5 && (bovT <= 0 || vented() > 0.4) && spec.bov != Valve::None;
        if (opens) {
            // More pressure in the same pipes takes longer to escape, and does it louder. 1 at the factory boost.
            bovGust = clampd(boost / (std::max(0.2, stock.boostBar) * 1e5), 1, 4);
            bovT = bovLong(); bovPhase = 0;
            bovAmp = clampd(boost / (spec.boostBar * 1e5), 0, 1);
        }
        lastThr += (thrLP - lastThr) * DT * 9;
        if (thrLP > 0.3 && thrLP > lastThr) bovAmp -= bovAmp * DT / 0.04;      // the throttle is open again, the air has somewhere to go
        return opens;
    }
    bool spark = false, lagging = false;
    void log(int cyl, int kind) { events[eventCount++ & 255] = {seconds(), cyl, kind}; }
    double kOpen = 0, kClose = 0;                                       // throttle plate speed

    // ---- combustion ------------------------------------------------------------
    // Called once per cycle: decides how much heat this charge will release and when.
    void armCombustion(Cylinder& c) {
        const double n = clampd(rpm() / spec.redline, 0, 1);
        const double fresh = clampd(c.mf / std::max(c.m, 1e-9), 0, 1), residual = 1 - fresh;
        const double fuelMix = 2.55e6;                                   // J per kg of mixture
        double eff = 1, late = 0;
        c.burning = false; c.xb = 0; c.fresh = fresh;
        if (c.propped) { log(static_cast<int>(&c - cyls.data()), 2); return; }                 // nothing in there to burn

        if (spec.diesel) {
            if (!ignition || catchT > 0) return;
            double full = c.mf * 1.75e6 * (1 - limitCut);                // its limiter is a governor: less fuel for all
            c.Q = full * std::min(1.0, thr) * (1 + spec.burnVar * rng.gauss()) * c.trim;
            if (rpm() > spec.redline * 0.97) c.Q *= clampd((spec.redline * 1.03 - rpm()) / (spec.redline * 0.06), 0, 1);
            c.burnStart = -9 - 7 * n; c.burnDur = 62;
            c.burning = c.Q > 0; if (c.burning) log(static_cast<int>(&c - cyls.data()), 0);
            c.mf *= 1 - 0.9 * clampd(c.Q / std::max(full, 1e-9), 0, 1);      // oxygen used up
            return;
        }
        // Exhaust gas left in the cylinder slows and sometimes kills the burn -> lumpy idle.
        double dil = clampd((residual - 0.24) / 0.40, 0, 1);
        // Combustion is steadier at full load than at idle, but no two burns are alike.
        const double steady = 1 - 0.65 * clampd(pPlenum / PATM, 0, 1), luck = clampd(rng.gauss(), -2.5, 2.5), least = plain ? 0 : 1 - loose;
        const double slack = 1 - clampd(pPlenum / PATM, 0, 1);
        const double vary = spec.kind == Kind::Rotary ? 0 : (0.03 + 0.12 * slack) * least;              // more would stall the Rotary
        eff = 1 - 0.45 * dil + (std::max(vary, spec.burnVar * steady * 1.4) + 0.16 * dil) * luck;
        // With the foot off, electronics hold the idle with the spark: earlier when it slows, later when it runs ahead.
        if (!spec.carburetor && !plain && pedal < 0.02 && rpm() < 1.5 * spec.idle) eff *= clampd(1 + 2 * (spec.idle - rpm()) / spec.idle, 0.5, 1.4);
        // Flat out at low revs the charge knocks easily, so the spark is held back, and the lazy mixture burns badly.
        const double full = clampd(pPlenum / PATM, 0, 1);
        eff *= 1 - (spec.blown == Blown::None ? 0.36 : 0.12) * clampd(1 - n / 0.75, 0, 1) * full * full;
        const int id = static_cast<int>(&c - cyls.data());
        // How keen the exhaust is to pop: the map, the time since the foot lifted, the revs, the catalyst. Pops come
        // so many a second, not so many a firing, and one is often followed by another.
        const double keen = spec.crackle * line.pops * (overT < spec.popWindow ? 1 : std::exp(-3 * (overT - spec.popWindow))) * popSpeed();
        const double firings = std::max(1.0, omega * (180 / PI) / cycle * static_cast<double>(cyls.size()));       // a second
        const bool sparky = stock.sparkCut || spec.carburetor || spec.crackle > 0.6;                             // unburned fuel gets out
        bool fire = spark && !(rng.uni() < (dil - 0.62) * 0.9);

        if (fire && limitCut > 0 && !spec.softLimit) { limitSum += limitCut; if (limitSum >= 1) { limitSum -= 1; fire = false; } }
        if (fire && fuelCut > 0) {
            // On the overrun a crackle tune fires the odd cylinder very late, straight into the exhaust.
            if (rng.uni() < 9 * keen * fuelCut * (0.55 + 1.6 * banged) / firings) { late = 38 + 38 * rng.uni(); eff *= 0.35 + 0.6 * rng.uni(); banged = 1; }
            else if (rng.uni() < fuelCut) { banks[c.s.bank].fuel += c.mf * std::min(keen, 1.0) * 0.12; return; }
        }
        if (fire && lagging) {                                           // anti-lag: some charges burn in the manifold, some only light up out there
            const double die = rng.uni() * firings, often = stock.antiLag ? 20 : 10;      // so many a second, whatever the revs
            if (die > often) return;
            if (die < often / 4) { banks[c.s.bank].fuel += c.mf * 1.2; log(id, 2); return; }
            late = 55 + 30 * rng.uni(); eff *= 0.5 + 0.45 * rng.uni();
        }
        // The "brap" of a dual-clutch shift: the charge is lit so late that it finishes in the exhaust. It takes a full cylinder.
        if (!fire && cutSpark && ignition && rng.uni() < 4 * spec.brap * full * full * (1 - fuelCut) / (firings * std::max(0.05, spec.shiftTime))) { fire = true; late = 45 + 35 * rng.uni(); eff *= 0.5 + 0.4 * rng.uni(); banged = 1; }
        if (!fire) {
            log(id, 2);
            if (catchT <= 0 && sparky && (ignition || spec.carburetor)) banks[c.s.bank].fuel += c.mf * (0.25 + 0.6 * std::min(1.0, spec.crackle * line.pops));   // unburned mixture leaves
            return;
        }
        c.Q = c.mf * fuelMix * clampd(eff, 0.1, 1.25) * c.trim * idleSpark;
        double adv = 9 + 17 * n + 6 * (1 - clampd(pPlenum / PATM, 0, 1)) - 6 * dil;
        if (stock.boostBar > 0) adv -= (spec.water ? 2.5 : 5) * boost / (stock.boostBar * 1e5);    // later under boost, to stay clear of knock
        c.burnStart = -adv + late - (2 + 5 * slack) * least * luck;                  // a weak burn is also a late one
        c.burnDur = spec.burnDur * (1 + 0.55 * dil) * (1 + 0.08 * steady * rng.gauss());
        c.burning = true; log(id, late > 0 ? 1 : 0); if (!(late > 0)) sparkLP += 0.3 * (c.burnStart - sparkLP);
        c.mf *= 0.02;                                                    // burned: no longer fresh mixture
    }

    double burnHeat(Cylinder& c, double ph) {                            // ph: -360..360 around TDC
        if (!c.burning || ph < c.burnStart) return 0;
        double u = (ph - c.burnStart) / c.burnDur, x;
        if (u >= 1) { x = 1; c.burning = false; }
        else {
            x = 1 - std::exp(-6 * u * u * u);
            if (spec.diesel) {                                           // premixed "clack", then the slow burn
                double p = clampd(u / 0.085, 0, 1);
                double share = 0.34 - 0.20 * thr;
                x = share * p * p * (3 - 2 * p) + (1 - share) * (1 - std::exp(-4.6 * u));
            }
        }
        double dq = c.Q * std::max(0.0, x - c.xb);
        c.xb = std::max(c.xb, x);
        return dq;
    }

    // Shared by all engine types: compression/expansion, heat release, wall losses, crank torque.
    void compress(Cylinder& c, double Vn, double ph, double dTheta, double under, double& torque, double& knock) {
        const double P0 = c.P, r = (Vn - c.V) / Vn;
        c.P *= 1 - GAM * r + 0.5 * GAM * (GAM - 1) * r * r;
        double dq = burnHeat(c, ph);
        c.T = c.P * Vn / (c.m * RGAS);
        const double hA = 1500 * pistonA * (0.25 + c.P * 4e-7) * (0.4 + omega * 2.2e-3);
        dq -= hA * (c.T - 460) * DT * 2.2;
        c.P += (GAM - 1) * dq / Vn;
        if (c.P < 3000) c.P = 3000;
        if (dTheta > 1e-7) torque += (0.5 * (P0 + c.P) - under) * (Vn - c.V) / dTheta;
        knock += c.P - P0;
        c.V = Vn;
    }

    void exhaustFlow(Cylinder& c, double A) {
        Header& h = headers[c.header];
        if (A <= 1e-9) { c.Ux = c.out = 0; return; }
        double Up;
        const double Pp = PATM + backP + 2 * h.pipe.outB + h.pipe.Z * (h.Ulast - c.Ux);
        // What leaves keeps its own heat: flat out it is glowing gas that fills the pipe with a bang, but with the throttle
        // shut it is cold air that takes up little room. What flows back in is as hot as the pipe. gasSpeed turns the
        // volume into the pressure it makes in a pipe that is hotter or colder than the 850 K the pipes are laid out for.
        const double pipeT = 850 * gasSpeed * gasSpeed;
        const double md = valveFlow(c.P, c.T, c.V, Pp, c.P >= Pp ? c.T : pipeT, h.pipe.Z / gasSpeed, A, Up, c.Ux * gasSpeed);
        moveMass(c, md, pipeT, 0); c.out = md;
        Up /= gasSpeed;
        // The gas tears through the valve in whirls, so no two pulses are alike.
        c.eddy += kEddy * (rng.bi() - c.eddy); c.drift += kDrift * (c.eddy - c.drift);
        Up *= std::max(0.0, 1 + churn * (c.eddy - c.drift));
        c.Ux = Up; h.U += Up;
        exFlow += std::max(0.0, md) * DT * 6;
    }

    // Move mass across a cylinder boundary (md > 0 leaves). fresh: share of incoming gas that can burn.
    void moveMass(Cylinder& c, double md, double Tin, double fresh) {
        const double dm = md * DT;
        if (dm >= 0) {
            double f = std::min(0.5, dm / c.m);
            c.P -= GAM * RGAS * c.T * dm / c.V;
            // Two-stroke ports aim the fresh charge away from the exhaust, so mostly burned gas leaves first.
            const double lost = spec.kind == Kind::TwoStroke ? 0.3 : 1.0;
            c.m *= 1 - f; c.mf = std::min(c.mf * (1 - f * lost), c.m * 0.97);
        } else {
            c.P -= GAM * RGAS * Tin * dm / c.V;
            c.m -= dm; c.mf -= dm * fresh;
        }
        c.P = std::max(c.P, 3000.0);
        c.T = c.P * c.V / (c.m * RGAS);
    }

    // ---- for the picture: what the gas is like now, and through a cycle ------------
    std::array<float, GAS> gasIn(const Cylinder& c) const {
        const double air = 1.2, left = c.mf / std::max(c.m, 1e-9), flow = cycle / 4 * PI / 180 / std::max(omega, 1.0) / (Vd * air);
        return {{static_cast<float>(c.m / (c.V * air)), static_cast<float>(c.T), static_cast<float>(c.burning ? c.fresh + (left - c.fresh) * c.xb : left), static_cast<float>(c.xb), static_cast<float>(c.in * flow), static_cast<float>(c.out * flow)}};
    }
    void note(Cylinder& c, double a) {                                    // a: 0..720, wherever the shaft really is
        const int k = std::min(NOTES - 1, static_cast<int>(a * (NOTES / 720.0))); if (k == c.note) return;
        c.note = k; const auto g = gasIn(c); const float by = 1.0f / static_cast<float>(std::min<size_t>(4, cyls.size())); for (int j = 0; j < GAS; ++j) notes[k][j] += by * (g[j] - notes[k][j]);
    }

    // ---- four-stroke piston and rotary -------------------------------------------
    void stepFourStroke(Cylinder& c, double dTheta, double& torque, double& knock, double& runnerFlow) {
        double sh = thetaDeg - c.s.fireDeg;
        if (sh < 0) sh += cycle;
        const double a = sh * norm;                                      // 0..720, 0 = firing TDC
        const double ph = a > 360 ? a - 720 : a;
        if (c.lastPh < -75 && ph >= -75) armCombustion(c);
        if (spec.pumpInjector && running > 0 && !muteExtras) {
            // Injector follower load, then needle closure.
            if (c.lastPh < -14 && ph >= -14)
                cam += running * c.trim * (0.8 + 0.3 * camNoise.bi());
            if (c.lastPh < 8 && ph >= 8 && c.Q > 0 && c.burning)
                seat += running * (0.6 + 0.8 * thr) * (1 + 0.25 * camNoise.bi());
        }
        valveTicks(c, a);
        if (spec.hitMiss && c.lastPh > 0 && c.lastPh < FULL && ph >= FULL) { hits += ((c.propped ? 0 : 1) - hits) * 0.2; c.propped = govern(c.propped); }      // propped until now: this cycle didn't fire
        c.lastPh = ph;

        compress(c, spec.kind == Kind::Rotary ? volume(a) : volumeNow(c), ph, dTheta, PATM, torque, knock); note(c, a);
        if (&c == cyls.data()) pv[std::min(PV - 1, static_cast<int>(a * (PV / 720.0)))] = static_cast<float>(c.P * 1e-5);
        const double w = spec.cam2 * camMix, lift = 1 + (spec.camLift - 1) * camMix;
        exhaustFlow(c, Aex * lift * (c.propped ? 1 : opening(a, spec.evo - w, spec.evc + w)));

        c.runner.arrive(1.0);
        double Up = 0; c.in = 0;
        const double Aiv = c.propped ? 0 : Ain * lift * opening(a, spec.ivo - w, spec.ivc + w);
        if (Aiv > 1e-9) {
            const double Pp = PATM + 2 * c.runner.outB;
            const double md = valveFlow(c.P, c.T, c.V, Pp, chargeT, c.runner.Z, Aiv, Up);
            intakeMass(c, md);
        }
        finishRunner(c, Up, runnerFlow);
    }

    void intakeMass(Cylinder& c, double md) {
        c.in = -md;
        if (md >= 0) { c.back += md * DT * (1 - c.mf / c.m); moveMass(c, md, chargeT, 1); }
        else {
            double burned = std::min(c.back, -md * DT);                    // re-breathes its own exhaust first
            c.back -= burned;
            moveMass(c, md, chargeT + 250 * burned / std::max(1e-12, -md * DT), 1 - burned / std::max(1e-12, -md * DT));
        }
    }
    void finishRunner(Cylinder& c, double Up, double& runnerFlow) {
        const double plen = pPlenum - PATM;
        const double inF = c.runner.outB + c.runner.Z * Up;
        // Air rushing through the mouth of the runner takes pressure to speed up. That also calms the pipe: without it, each would sing like a flute.
        const double rushing = std::fabs(c.mouth) / (2.8 * PATM);           // half the Mach number
        const double inB = (plen - c.runner.outF * (1 - rushing)) / (1 + rushing);
        c.mouth = c.runner.outF - inB;
        runnerFlow += (c.runner.outF - inB) * c.runner.Y;
        c.runner.send(inF, inB);
    }

    // Hit and miss: the engine has no throttle. When it runs faster than it is set to, weights on its flywheel fly out and push a catch under
    // the rod of the exhaust valve, just as the cam holds it wide open. With that valve open the piston moves air in and out of the exhaust and
    // squeezes nothing; the valve for the mixture, which only a vacuum opens, stays shut. So it coasts and puffs until it has slowed down enough,
    // the catch lets go, and it takes one full charge again. The pedal sets the speed.
    static constexpr double FULL = 250;          // degrees after it fired: the exhaust valve is wide open
    bool govern(bool was) const { return !holdRpm && rpm() > (spec.idle + thrLP * (0.96 * spec.redline - spec.idle)) * (was ? 0.985 : 1); }

    // ---- two-stroke with a blower: air comes in through ports at the foot of the cylinder and drives the burned gas out through valves in the head --------
    void sweep(Cylinder& c, double dTheta, double& torque, double& knock, double& runnerFlow) {
        double a = thetaDeg - c.s.fireDeg;
        if (a < 0) a += 360;
        const double ph = a > 180 ? a - 360 : a, prev = c.lastPh < 0 ? c.lastPh + 360 : c.lastPh, r = rpm() / spec.redline;
        if (c.lastPh < -75 && ph >= -75) armCombustion(c);
        if (prev < spec.evc && a >= spec.evc) tick += (0.25 + r) * (0.25 + r) * (0.7 + 0.5 * rng.uni());                       // four valves drop on their seats
        if (c.lastPh < -14 && ph >= -14) tick += (0.35 + r) * (0.6 + 0.9 * thr) * (0.7 + 0.5 * rng.uni());                 // and a rocker drives the plunger of the injector down, once every turn
        c.lastPh = ph;
        compress(c, volumeNow(c), ph, dTheta, PATM, torque, knock); note(c, a * 2);
        if (&c == cyls.data()) pv[std::min(PV - 1, static_cast<int>(a * (PV / 360.0)))] = static_cast<float>(c.P * 1e-5);
        const auto within = [&](double from, double to) { return clampd((a - from) / (to - from), 0, 1); };
        exhaustFlow(c, Aex * 1.7 * valveArea(within(spec.evo, spec.evc)));
        c.runner.arrive(1.0);
        double Up = 0; c.in = 0;
        const double u = within(spec.ivo, spec.ivc), ports = u > 0 && u < 1 ? Ain * 2.4 * std::sqrt(std::sin(PI * u)) : 0;
        if (ports > 1e-9) intakeMass(c, valveFlow(c.P, c.T, c.V, PATM + 2 * c.runner.outB, chargeT, c.runner.Z, ports, Up));
        finishRunner(c, Up, runnerFlow);
    }

    // ---- two-stroke: ports plus crankcase pumping ----------------------------------
    void stepTwoStroke(Cylinder& c, double dTheta, double& torque, double& knock, double& runnerFlow) {
        double a = thetaDeg - c.s.fireDeg;
        if (a < 0) a += 360;
        const double ph = a > 180 ? a - 360 : a;
        if (c.lastPh < -75 && ph >= -75) armCombustion(c);
        c.lastPh = ph;

        const double Vn = volumeNow(c);
        if (&c == cyls.data()) pv[std::min(PV - 1, static_cast<int>(a * (PV / 360.0)))] = static_cast<float>(c.P * 1e-5);
        const double Vcc = 2.5 * Vd - (Vn - Vc), VccOld = 2.5 * Vd - (c.V - Vc);
        c.Pcc *= std::pow(VccOld / Vcc, 1.35);
        compress(c, Vn, ph, dTheta, c.Pcc, torque, knock); note(c, a * 2);
        exhaustFlow(c, Aex * 2.3 * opening(a, spec.evo, 360 - spec.evo));

        // transfer ports: crankcase -> cylinder
        const double At = Ain * 1.9 * opening(a, spec.ivo, 360 - spec.ivo); c.in = 0;
        if (At > 1e-9) {
            double U;
            const double md = valveFlow(c.P, c.T, c.V, c.Pcc, 330, GAM * c.Pcc * DT / Vcc, At, U);
            intakeMass(c, md);
            c.Pcc += GAM * RGAS * 330 * md * DT / Vcc;
        }
        // reed valve: intake -> crankcase, one way only
        c.runner.arrive(1.0);
        double Up = 0;
        const double Pp = PATM + 2 * c.runner.outB;
        if (Pp > c.Pcc) {
            const double md = valveFlow(c.Pcc, 330, Vcc, Pp, 305, c.runner.Z, Ain * 1.1, Up);
            c.Pcc -= GAM * RGAS * 305 * md * DT / Vcc;
        }
        finishRunner(c, Up, runnerFlow);
    }

    double throttleArea() {
        if (std::fabs(thr - thrWas) > 1e-7) { thrWas = thr; thrArea = std::pow(thr, 1.7); }
        return thrArea;
    }
    // ---- intake manifold, throttle and air inlet -------------------------------------
    void stepIntake(double runnerFlow, double& in) {
        duct.arrive(1.0);
        // The duct's engine end is at the throttle, its far end is the open inlet.
        const double open = spec.diesel || spec.hitMiss ? 1.0 : std::min(1.0, 0.0004 + idleAir + throttleArea());
        double Ud = 0;
        const double md = valveFlow(pPlenum, 320, Vpl, PATM + boost + 2 * duct.outB, 310, duct.Z, Athr * open, Ud);
        const double Pup = md >= 0 ? pPlenum : PATM + boost + 2 * duct.outB;
        pPlenum += 1.4 * DT / Vpl * (runnerFlow * pPlenum - md / std::max(1e-3, Pup) * RGAS * 312 * Pup);
        if (omega < 5) pPlenum += (PATM - pPlenum) * DT * 3;
        pPlenum = clampd(pPlenum, 0.12 * PATM, 6 * PATM);
        throttleFlow += 0.02 * (-md - throttleFlow);

        inNoise.a = inDull + (inBright - inDull) * rush;
        const double hiss = inNoise.lp(rng.bi()) * std::fabs(Ud) * duct.Z * 0.05 * rush;
        const double back = -ductTip.lp(duct.outF) * 0.96;
        const double inside = muteExtras || plain ? 0 : ease * (1 - loose);          // levels are set with the plain hiss
        in = duct.outF + back + hiss * (1 - inside);
        duct.send(duct.outB + duct.Z * Ud + hiss * inside, back);
    }

    // ---- exhaust system ----------------------------------------------------------------
    void stepExhaust(double& exL, double& exR) {
        exL = exR = 0;
        exFlow -= exFlow * DT * 6;
        // 0 with no flow, 1 from about 70% of the redline at full load.
        fresh = plain || spec.diesel ? 0 : starter > 0 || catchT > 0 ? 1 : std::max(0.0, fresh - DT / 1.5);
        const double pull = clampd(exFlow / rushRef, 0, 1), load = inCabin || plain ? 1 : std::max(pull, fresh);
        if (!plain) loose += (spec.bare * clampd(2 * pull - 1, 0, 1) - loose) * DT / 0.4;
        // A diesel knocks and hisses in full, except rolling along with little gas.
        ease = plain ? 0 : !spec.diesel ? 1 - fresh : inCabin ? 0 : clampd(vel / 5, 0, 1) * clampd(2 - 2 * load, 0, 1);
        // Turbulence grows faster than the flow and gets brighter with it. Some is always left,
        // but it takes 2 s to build up after a start.
        warm = plain ? 1 : starter > 0 || catchT > 0 ? 0 : std::min(1.0, warm + DT / 2);
        const double least = 0.20 + 0.24 * warm;
        calm += (least + (1 - least) * load * load - calm) * DT / 0.15;
        rush = load + ease * (calm - load);
        if (spec.pumpInjector && !muteExtras) rush += running * (0.09 + 0.59 * pull - rush);
        air += ((catchT > 0 ? 0.3 : 1) - air) * DT * 20;                         // only a little air moves before the first burn
        rush *= air;
        // The whirls fade as the gas slows down. Only the weak pulses of a shut throttle stay as uneven as those at full flow.
        const double turn = std::min(1.0, 4 * rpm() / spec.redline);
        churn = omega < 1 ? 0 : swirl * (plain ? 0.25 : clampd(std::max(pull / 0.6, 1.2 * turn * (1 - pPlenum / PATM)), 0.3 + 0.4 * turn, 1));
        const double bright = exDull + (exBright - exDull) * rush;
        for (auto& b : banks) {                                            // headers meet at the collector
            Pipe& p0 = b.pipes[0];
            double num = p0.Y * p0.outB, den = p0.Y;
            for (int h : b.heads) { Header& H = headers[h]; H.Yj = 1 / (H.pipe.Z + H.J * std::fabs(H.Uj)); num += H.Yj * H.pipe.outF; den += H.Yj; }
            b.join = b.pj = (2 * num + afterfire(b)) / den;
        }
        const size_t np = banks[0].pipes.size();
        for (auto& b : banks) for (int h : b.heads) {
            Header& H = headers[h];
            H.Uj = (2 * H.pipe.outF - b.pj) * H.Yj;
            H.pipe.send(H.pipe.outB + H.pipe.Z * H.U, H.pipe.outF - H.pipe.Z * H.Uj);
            H.Ulast = H.U;
        }
        for (auto& b : banks) b.fIn = b.pj - b.pipes[0].outB;

        for (size_t k = 0; k < np; ++k) {
            if (k + 1 < np) {
                const bool cross = static_cast<int>(k) == line.crossAfter;
                if (!cross) {                                              // two sections meeting, maybe through something that resists
                    for (auto& b : banks) {
                        Pipe &p = b.pipes[k], &q = b.pipes[k + 1];
                        const double side = static_cast<int>(k) + 1 == line.can ? b.sideU : 0;
                        const double U = (2 * (p.outF - q.outB) - p.Z * side) / (p.Z + q.Z + b.R[k + 1] + b.J[k + 1] * std::fabs(b.Uj[k + 1]));
                        b.Uj[k + 1] = U;
                        const double nextIn = q.outB + q.Z * U, back = p.outF - p.Z * (U + side);
                        p.send(b.fIn, back);
                        if (static_cast<int>(k) + 1 == line.can) { b.sideU += (p.outF + back - b.sideP - b.sideR * side) * b.sideL; b.sideP += b.sideU * b.sideC; }
                        b.fIn = nextIn;
                    }
                    continue;
                }
                double avg = 0;
                for (auto& b : banks) {
                    Pipe &p = b.pipes[k], &q = b.pipes[k + 1];
                    b.pj = 2 * (p.Y * p.outF + q.Y * q.outB) / (p.Y + q.Y);
                    avg += b.pj;
                }
                avg /= static_cast<double>(banks.size());
                const double mix = line.crossMix;
                for (auto& b : banks) {
                    Pipe &p = b.pipes[k], &q = b.pipes[k + 1];
                    const double pj = b.pj + mix * (avg - b.pj);
                    const double nextIn = pj - q.outB;
                    p.send(b.fIn, pj - p.outF);
                    b.fIn = nextIn;
                }
            } else {
                for (auto& b : banks) {                                    // the tailpipe tip
                    Pipe& p = b.pipes[k];
                    const double low = b.tip.lp(p.outF), back = -low * b.end;
                    // An open end hardly radiates the lowest notes; a little of them comes along with the gas.
                    double rad = p.outF - low + 0.02 * (0.2 + 0.8 * load) * low;
                    // It hisses with the square of its speed: hardly at idle, in puffs with every pulse, and loud flat out.
                    const double speed = std::min(1.0, std::fabs(p.outF - back) * p.Y * (k ? std::max(p.Z, b.pipes[k - 1].Z) : p.Z) / (GAM * PATM));     // never faster than sound
                    b.n1.a = bright;
                    double nz = b.n1.lp(rng.bi()); nz -= b.n2.lp(nz);
                    nz *= 35000 * speed * speed * air * spec.exNoise * line.hiss;
                    const double inside = muteExtras || plain ? 0 : ease * (1 - loose);
                    rad += nz * (1 - inside); b.fIn += nz * inside;      // hiss from inside the tailpipe takes on its sound
                    p.send(b.fIn, back);
                    if (shellLevel > 0 && &b == &banks[0]) {
                        const double x = b.pipes[0].outF;
                        rad += shellLevel * (shell[0].run(x) + 0.8 * shell[1].run(x) + 0.5 * shell[2].run(x));
                    }
                    rad = b.air2.lp(b.air.lp(rad));
                    exL += rad * b.panL; exR += rad * b.panR;
                }
            }
        }
    }

    double popSpeed() const { return smooth01((rpm() / spec.redline - spec.popFrom + 0.05) / 0.1); }      // too slow, and nothing pops
    // Unburned mixture lighting up in the hot exhaust: the pops and bangs. With a carburetor or a rotor also at idle.
    double afterfire(Bank& b) {
        b.fuel -= b.fuel * DT * 1.6;
        if (b.popEnv < 0.02) {
            const double unit = Vd * 1.2;
            const double f = b.fuel / unit;
            // How often it pops depends on how much of that there is in all, not on how many pipes it is spread over: sixteen stubs don't pop sixteen times as often.
            if (f > 0.15 && heat > 0.12 && rng.uni() < DT * std::min(f, 4.0) * 2.5 * (0.2 + std::min(1.5, spec.crackle)) * (lagging ? 1.6 : 1) * std::min(1.0, 2.0 / static_cast<double>(banks.size()))
                && (spec.carburetor || spec.kind == Kind::Rotary || rng.uni() < popSpeed())) {
                const double luck = rng.uni();
                b.popAmp = std::min(f, 3.0) * (0.15 + 1.1 * luck * luck) * unit * 55000; banged = 1;
                b.popEnv = b.popTail = 1; b.popRise = 0; b.popTau = (0.0012 + 0.0030 * rng.uni()) / std::max(0.2, spec.popSharp);
                log(static_cast<int>(&b - banks.data()), 3);
                b.fuel *= 0.35;
            }
        }
        if (b.popTail <= 1e-4) return 0;
        b.popEnv  -= b.popEnv * DT / b.popTau;
        b.popTail -= b.popTail * DT / (b.popTau * 4);
        b.popRise += (1 - b.popRise) * DT / 0.00012;
        // The burning pocket swells, then shrinks again as it cools: a crack, not a thud.
        // Limited so it never exceeds a strong blowdown pulse.
        const double swell = (b.popEnv - 0.25 * b.popTail) * b.popRise;
        b.popRough += 0.12 * (rng.bi() - b.popRough);                      // a flame front is ragged, not hissing
        return clampd(b.popAmp * 1.25 * swell, -0.25, 0.60) * spec.popLoud * (1 + 2.2 * b.popRough)
               * (0.25 + 0.75 * warm) * (plain || spec.kind == Kind::Rotary ? 1 : clampd(rpm() / spec.idle - 1, 0.3, 1));     // softer right after a start and near idle
    }

    // ---- a loose flap ---------------------------------------------------------------------
    // Gas pressure pushes the lips of a rubber cushion open, the pressure drops, they slap shut, and again. Nothing times it: the
    // pitch comes from how tightly they are stretched, which is never steady, and from how much gas is left. A wet lip sticks, so
    // the last of the gas gets out in ever slower flutters. The brake is the muscle: it holds the lips shut while the gas piles up.
    static constexpr double HOLD = 2.6;          // the most it can hold in
    static constexpr int    LIP = 47;            // steps between two notes for the picture
    double parted() const { return clampd(flapX / 0.25, 0, 1); }
    double flapSound() {
        const double n = clampd(rpm() / spec.redline, 0, 1); const bool on = ignition && starter <= 0 && catchT <= 0, gas = thr > 0.03 && on;
        // How much there is. A long one runs out, sputters, and finds a second wind.
        if (second > 0) { second -= DT; tank += DT * (1 - tank) / 0.25; }
        else {
            tank += DT * (gas ? (0.04 - tank) / (2.4 * std::sqrt(std::max(0.1, lunch))) : (1 - tank) / 1.2);
            if (gas && tank < 0.12 && rng.uni() < DT * 0.9 / clampd(lunch, 0.25, 1.3)) second = 0.5;
        }
        spent += DT * (gas ? (1 - spent) / 1.4 : -spent / 1.6);                             // a quick tap ends at once, a long one trails off
        // Held in, the gas has nowhere to go. Let go, and it all leaves: the longer it was held, the longer that takes.
        hold01 += (clampd(brake * 1.6, 0, 1) - hold01) * DT * (brake * 1.6 > hold01 ? 25 : 60);
        const bool held = hold01 > 0.5;
        if (held && on) stored += DT * (0.65 + 0.9 * thr) * std::sqrt(std::max(0.1, lunch)) * (1 - stored / HOLD);
        else if (stored > 0) {
            const double was = stored; stored -= DT * (0.25 + 0.55 * stored);
            if (stored <= 0) { stored = 0; if (sorry <= 0 && spent < 0.9) sorry = 0.5 + 0.5 * rng.uni(); }        // and a small one after
            if (was > 0.6) spent = std::max(spent, std::min(1.0, was / HOLD));
        }
        // While the starter strains, a compression now and then gets past the lips. Then the engine catches, there is a pause, and it means it.
        if (thetaDeg < topWas) { ++turns; if (starter > 0 && turns % 3 == 1) kick = 1.7 + 0.5 * rng.uni(); } topWas = thetaDeg; kick -= kick * DT / 0.045;
        if (starter > 0) cranked = true; else if (cranked && on) { cranked = false; late = 0.40; }
        if (late > 0 && (late -= DT) <= 0) stored = std::max(stored, 1.1);
        if (wasOn && !ignition) sorry = 0.35;
        wasOn = ignition;
        // Left alone it waits, and then doesn't.
        if (leak > 0) leak -= DT;
        else if (sorry > 0) { if ((sorry -= DT) <= 0) { leak = 0.10 + 0.08 * rng.uni(); pip = 1.1; } }
        else if (on && !gas && !held && stored <= 0 && (pipIn -= DT) <= 0) {
            const bool again = rng.uni() < 0.3; pipIn = again ? 0.12 + 0.12 * rng.uni() : 1.3 + 4.5 * rng.uni() * rng.uni() + 0.8 * rng.uni();
            leak = 0.05 + 0.16 * rng.uni() * (again ? 0.6 : 1.4); pip = std::exp(0.35 * rng.bi() - 0.1);
        }
        const double to = (gas ? 1.15 + std::sqrt(thr) * (0.15 + 1.75 * tank) * std::sqrt(std::max(0.1, lunch)) : 0) * (spark || !gas ? 1 : 0.55) + (stored > 0 && !held ? (gas ? 0.3 : 1.25) + 1.4 * stored : 0);
        push += (to - push) * DT / (to > push ? 0.02 : 0.02 + 1.7 * spent * spent * std::min(1.5, lunch));
        double P = push + kick + (leak > 0 ? 1.7 : 0);

        // Shut tight, but at the limit of what it can hold some of it flutters past.
        double shutBy = hold01 * 9, strain = 1;
        if (held) {
            P = 1.2 + stored;
            if (squeak > 0) { squeak -= DT; shutBy = 0; strain = 0.7; P = 1.75; } else if (stored > 0.6 && rng.uni() < DT * 1.6 * stored) squeak = 0.07 + 0.22 * rng.uni();
        } else squeak = 0;

        // Every one has a pace of its own, and slides to another. All stay slow enough to hear the single slaps: faster ones are a squeak.
        if (flapX > 0) { if (quiet > 0.12) { tone = std::exp(0.2 * rng.bi()); glide = tone * std::exp(0.3 * rng.bi()); } quiet = 0; } else quiet += DT;
        tone += (glide - tone) * DT / 0.7; if (rng.uni() < DT * 0.5) glide = std::exp(0.25 * rng.bi());
        const double stretch = tight * strain * tone * (leak > 0 && !gas ? pip : 1) * std::pow(parts.tip, -1.6);
        const double tune = stretch * (30 + 27 * n) * (0.45 + 0.35 * std::min(P, 3.0)) * std::exp(30 * sway.lp(rng.bi()));      // Hz
        const double w = 2 * PI * std::min(tune, 1500.0), seep = std::pow(clampd(P - 1, 0.02, 1), 1.5), refill = 60 - 46 * moist, fast = std::min(stretch, 12.0);
        const double open = 0.1 * std::tanh(25 * std::max(0.0, flapX)), flow = open * std::sqrt(gut);
        gut = std::max(0.0, gut + DT * fast * (refill * seep * (P - gut) - 3500 * flow));
        const bool shut = flapX < 0;
        if (shut && gut > grip + shutBy + stuck) stuck = 0;
        flapV += DT * (w * w * (gut - grip - shutBy - stuck - flapX * (shut ? 4 : 1)) - w * (shut ? 1.6 : 0.25) * flapV);
        flapX += DT * flapV;
        if (!shut && flapX < 0) {                                                        // sticks a little differently each time
            grip = 1 + 0.22 * rng.uni() * (rng.uni() < 0.12 * (1.6 - tank) ? 2 : 1); stuck = (0.10 + 0.25 * moist) * (0.6 + 0.8 * rng.uni());
        }
        if (steps % LIP == 0) lips[(steps / LIP - 1) & 31] = static_cast<float>(parted());

        const double air = wet.lp(rng.bi()), jet = flow * (1 + 0.10 * air);  // the air is turbulent
        double y = soft.lp((jet - flowWas) * SR / 2000); flowWas = jet;
        y += 0.7 * cheeks.run(y);
        return y;
    }

    // ---- crankshaft, clutch, gearbox, car -----------------------------------------------
    double ratio(int g) const { return g <= 0 || g > spec.gears ? 0 : spec.gearing[g - 1] * finalDrive * 2 * PI; }      // crank radians per meter of road
    void stepCrank(double gasTorque) {
        const double n = omega * 60 / (2 * PI) / spec.redline;
        const double vol = spec.liters * 1e-3 * (spec.kind == Kind::Rotary ? 2 : 1);
        const double fmep = (0.70 + 0.60 * n + 1.60 * n * n) * 1e5 * spec.friction;       // pistons, bearings, pumps and belts
        const double strokes = spec.kind == Kind::TwoStroke ? 2 * PI : 4 * PI;
        double T = gasTorque * gPower;                                     // from here on it is the real car: the gas pushes as hard as the maker says
        double drag = fmep * vol / strokes;
        if (spec.blown == Blown::Roots) drag += 0.10 * boost * vol / strokes * 4;
        T -= omega > 0.5 ? drag : drag * omega * 2;
        rubs = drag;

        if (starter > 0) {
            const double cranking = 27.0;                                   // rad/s, about 260 rpm
            T += std::max(0.0, cranking * 1.25 - omega) * peakTorque * 0.09 * std::max(1.0, gPower);
        }
        torqueLP += (T - torqueLP) * DT * 14;
        if (holdRpm) { dynoSum += T / gPower; dragSum += drag; ++dynoN; }
        showT += (T / gPower - showT) * DT * 5;

        double load = 0;
        if (spec.propeller) {
            const double wr = spec.redline * 0.97 * 2 * PI / 60;
            load = peakTorque * 0.92 * (omega / wr) * (omega / wr);
        } else if (spec.hitMiss) {                                          // a belt to a pump or a saw, which slips before it stalls the engine: the brake pedal is the work
            load = spec.hp * 7127 / spec.redline * 0.9 * brake * smooth01((rpm() / spec.idle - 0.6) / 0.3);
        } else if (!spec.gears) {                                           // a chainsaw: its clutch grips by itself above idle, and the brake is the wood
            load = spec.hp * 7127 / (0.7 * spec.redline) * (0.05 + 0.85 * brake) * smooth01(rpm() / spec.idle - 1.3);
        } else {
            load = clutchTorque();
            stepCar(load * ratio(gear) * 0.90);
        }
        if (!holdRpm) omega = std::max(0.0, omega + (T - load) / spec.inertia * DT);
    }

    // The clutch is a friction plate in series with a springy driveline. It locks once both
    // sides turn together, and slips when asked for more torque than it is clamped for.
    double clutchTorque() {
        if (gear == 0) { twist = shaftT = 0; locked = false; return 0; }
        const double idleW = spec.idle * 2 * PI / 60, redW = spec.redline * 2 * PI / 60;
        const double wg = wheel * ratio(gear), d = omega - wg;
        double engage = bite * (1 - smooth01(clutchPedal * 1.15));
        if (locked && !shifting && (wg < idleW * 0.90 || (pedal < 0.03 && wg < idleW * 1.12))) locked = false;
        if (!locked) {                                                    // pulling away: hold the revs up and let it slip
            const double lift = std::pow(pedal, 1.3);
            meet = idleW * 1.42 * (1 - lift) + (idleW + 0.42 * (redW - idleW)) * lift;
            engage *= launchHold ? 0 : smooth01((omega - 0.82 * meet) / (0.55 * meet));
            if (std::fabs(d) < 0.012 * redW && wg > idleW * 1.15 && bite > 0.9 && clutchPedal < 0.1) locked = true;
        }
        double cap = peakTorque * 2.3 * engage * std::sqrt(engage);
        if (tcOn) cap = std::min(cap, reach() * clampd(1.15 - 4 * std::max(0.0, slip - 0.12), 0.3, 1.15));       // and the clutch lets go before the tires do
        if (cap < 1e-6) { twist = shaftT = 0; return 0; }
        const double wn = 2 * PI * (3.6 + 0.9 * gear), K = spec.inertia * wn * wn, C = 2 * 0.24 * spec.inertia * wn;
        twist += d * DT;
        double Ts = K * twist + C * d;
        if (std::fabs(Ts) > cap) { Ts = Ts > 0 ? cap : -cap; twist = (Ts - C * d) / K; }
        shaftT = Ts;
        return Ts;
    }

    // Driven wheels and car are separate, joined by tire grip, so the wheels can spin or lock.
    void stepCar(double drive) {
        const double m = spec.mass, mw = m * 0.05;
        const double rolls = vel * (1 + uneven);
        slip = (wheel - rolls) / std::max(1.5, std::max(wheel, rolls));
        tireF = m * 9.81 * spec.grip * std::sin(1.5 * std::atan(8.5 * slip));
        const double stop = brake * std::min(9.0, spec.grip * 10.5) * m;
        const double dragK = 0.5 * 1.2 * spec.dragArea, roll = spec.rolling * 9.81;
        const double before = vel;
        wheel += DT / mw * (drive - tireF - 0.35 * stop * clampd(wheel * 8, 0, 1));
        vel   += DT / m * (tireF - 0.65 * stop * clampd(vel * 8, 0, 1) - roll * m * clampd(vel * 4, 0, 1) - dragK * vel * vel);
        if (wheel < 0) wheel = 0;
        if (vel < 0) vel = 0;
        accel += ((vel - before) / DT - accel) * DT * 12;                  // smoothed for the g-meter
    }

    // ---- valve train, block, starter, gears -----------------------------------------------
    void valveTicks(Cylinder& c, double a) {
        const double prev = c.lastPh < 0 ? c.lastPh + 720 : c.lastPh;
        if (spec.kind != Kind::FourStroke) return;
        const auto loud = [&] { const double r = rpm() / spec.redline; return spec.diesel || spec.plain ? (0.25 + r) * (0.25 + r) : 0.21 + 0.1 * r * r; };
        if (prev < spec.ivc && a >= spec.ivc) tick += loud() * (0.7 + 0.5 * rng.uni());
        if (prev < spec.evc && a >= spec.evc && prev > 90) tick += loud() * (0.5 + 0.5 * rng.uni());
        if (spec.direct && fuelCut < 0.5 && ((prev < 430 && a >= 430) || (rpm() < 2.5 * spec.idle && prev < 640 && a >= 640))) squirt += 0.8 + 0.4 * rng.uni();     // twice a cycle when slow
    }
    void stepMechanical(double knock, double& mech) {
        const double k = knockHp.hp(knock) * 2.2e-4;
        clunk -= clunk * DT * 420;
        // A diesel knocks almost as hard at idle as under load, and the whole block rings with it.
        double low = 1, knocks = k, ring = 0;
        if (spec.diesel && !plain) {
            const double top = 0.7 * spec.redline;
            low = 1 + (std::max(1.0, top / std::max(rpm(), 0.9 * spec.idle)) - 1) * (1 - ease * (0.2 + 0.8 * thrLP));
            const double f = inCabin ? 0 : clampd((low - 1) / (top / spec.idle - 1), 0, 1);      // 1 at idle, 0 at high revs
            knocks *= 1 + 3 * f;
            ringing = std::max(ringing * (1 - DT / 0.014), std::fabs(k));
            ring = ringLp2.lp(ringLp1.lp(rng.bi())) * ringing * 3 * f * (1 + 3 * f) * low;
        }
        // Valves closing on their seats, chains, bearings and pumps: an engine is never silent, least of all when it idles.
        const double n = rng.bi(), turn = rpm() / spec.redline;
        double ex = (knocks + (plain || spec.diesel ? 2 * tickLp.lp(tick * (0.6 + n)) : 0)) * low + clunk * (0.7 + 0.6 * n);
        if (!plain && !muteExtras) {
            const double run = 1.55 * (0.55 + turn) * clampd(turn * 25, 0, 1) * (1 + 0.35 * sinT) * n;
            ex += (39 * tickLp.lp(tick * (0.4 + n)) + run) / gMech * (spec.diesel ? 0.5 : 1);
        }
        tick -= tick * DT * 2600;
        double y = ring + res[0].run(ex) * 0.7 - res[1].run(ex) * 0.8 + res[2].run(ex) - res[3].run(ex) + res[4].run(ex) * 0.9;
        mech = mechLp.lp(y) * gMech * spec.mechLevel;
        squirt -= squirt * DT / 0.0004;
        if (spec.direct && !muteExtras) mech += dart.run(squirt * rng.bi()) * 0.05;
        if (muteExtras) return;
        if (spec.pumpInjector) {
            cam -= cam * DT / 0.007;
            seat -= seat * DT / 0.0016;
            const double rattle = head.run(camNoise.bi() * cam);
            const double tap = needle.run(camNoise.bi() * seat);
            const double speed = rpm() / spec.redline;
            mech *= 1 - running * (0.48 + 0.33 * turbo);
            mech += (0.30 + 1.65 * speed + 0.45 * turbo) * (2.5 * rattle + 1.16 * tap);
        }

        whir += ((starter > 0 && !spec.flap && !spec.byHand ? 1 : 0) - whir) * DT * (starter > 0 ? 25 : 10);
        if (whir > 1e-3) {                                                  // starter: a small gear driving the flywheel's teeth
            motor += (starter > 0 ? (std::min(omega, 34.0) - motor) * (motor < 24 ? 40 : 9) : -motor * 4) * DT;     // lets go when the engine outruns it, then runs down
            phStart += motor * 10 * DT; if (phStart > 2 * PI) phStart -= 2 * PI;       // 10 motor turns per crank turn
            const double n = rng.bi(), push = clampd(2 - omega / 27, 0.35, 1.3);      // strains against each compression
            const double p = phStart * 9 + 40 * wobble.lp(n);                         // 9 teeth, never perfectly even
            const double teeth = std::sin(p) + 0.5 * std::sin(2 * p + 0.4) + 0.3 * std::sin(3 * p + 1.1);
            const double whine = teeth * (0.30 + 0.15 * (std::sin(phStart) + 0.6 * std::sin(3 * phStart + 1))), brush = 0.6 * n * (1 + 0.5 * std::sin(2 * phStart));
            mech += (0.35 * whine + 0.07 * brush + housing.run(whine + brush)) * 0.046 * push * whir * clampd(omega / 20, 0, 1);
        }
        if (spec.gearWhine > 0 && gear > 0 && !spec.propeller) {            // straight-cut gears
            phGear += wheel * ratio(gear) * (11 + 2.2 * gear) * DT;           // the driving gear has more teeth in the higher gears
            if (phGear > 2 * PI) phGear -= 2 * PI * std::floor(phGear / (2 * PI));
            const double l = 0.3 + clampd(std::fabs(shaftT) / peakTorque, 0, 1);
            mech += (std::sin(phGear) + 0.4 * std::sin(2 * phGear)) * spec.gearWhine * l * 0.05 * clampd(vel / 25, 0, 1);
        }
    }
    double roadSound() {
        if (muteExtras || spec.propeller) return 0;
        // Tires roar loudest around 800 Hz, where the tread slaps the road, and rumble below. At speed the wind joins in.
        const double n = rng.bi(), sp = vel / 40, roll = std::min(1.5, sp);
        double y = roadLp.lp(n) * (0.6 + 2.4 * loose) * roll + tread.run(n) * 0.5 * roll * std::sqrt(roll) + windHp.hp(windLp.lp(n)) * (0.4 + 0.55 * loose) * sp * sp;
        // Tires past their grip: scrub plus a wavering squeal.
        const double over = clampd((std::fabs(slip) - 0.16) * 4, 0, 1) * clampd(std::fabs(wheel - vel) / 2.0, 0, 1);
        sqEnv += (over - sqEnv) * DT * (over > sqEnv ? 25 : 12);
        if (sqEnv > 0.002) y += sqEnv * ((sq1.run(n) * 17.0 + sq2.run(n) * 9.0) * spec.squeal + scrubLp.lp(n) * 1.3);
        return y;
    }

    // ---- turbo, blow-off valve, supercharger, propeller ----------------------------------------
    double bovLong() const { return (spec.bov == Valve::Flutter ? 1.6 : 1.25) * std::sqrt(bovGust); }
    double vented() const { return bovLong() - bovT; }                // seconds since the blow-off valve opened
    double blowerSound() {
        if (muteExtras || spec.blown == Blown::None) return 0;
        wob += 0.0006 * (rng.bi() - wob); gust += 0.0012 * (rng.bi() - gust);
        double y = 0, rush1 = 0;
        if (spec.blown == Blown::Turbo) {
            // Every pulse of the exhaust gives the turbine a little push.
            const double push = clampd((banks[0].join - banks[0].steady) / 3e4, -1, 1) * 0.004;
            y = whistle(spinning(), topSpin, clampd(exFlow / rushRef, 0, 1.2), push);
            if (bovT > 0) letGo(17, 4);                                         // spring and pressure near balance: the valve hunts, about 15 times a second
        } else if (spec.rotors.type == Rotors::Wheel) {
            const double r = rpm() / stock.redline;
            y = whistle(r, stock.redline / 60 * spec.rotors.ratio * pulley(), r * thr, 0);
            // Lift, and a valve on the airbox lets the packed air out. It hunts like any blow-off valve on a light spring, only quicker, as there is little air behind it: that is the chirp.
            if (bovT > 0) { letGo(27, 9); y *= 1 + 2.5 * ventNow(); }
        } else {
            // Rotors on a belt: the pitch is tied to the crank. Each pocket that opens lets the boost burst back into it, so the whine follows
            // the boost. With the bypass open there is none, and only gears and a thin hum are left. A smaller pulley spins them faster.
            const double turns = omega / (2 * PI) * spec.rotors.ratio * pulley();
            phBlower += turns * (1 + 0.004 * wob) * DT; phBlower -= std::floor(phBlower);
            const double r = clampd(rpm() / stock.redline, 0, 1.2), load = boost / std::max(0.2e5, stock.boostBar * 1e5);
            // How hard it bursts back is the pressure at that moment, and every cylinder that breathes in takes a bite out of it. The belt is never quite steady either.
            const double bite = clampd((pPlenum - suck) / std::max(0.2e5, boost), -0.5, 0.5);
            const double lvl = (0.05 + 0.95 * std::pow(clampd(load, 0, 3), 0.8)) * std::pow(r, 0.8) * (1 + 10 * gust + bite);
            y = song(phBlower) * lvl * 0.60 * spec.whistle;
            // What bursts back is a jet through a gap that has only just opened, so each pocket brings a puff of rush along with its note. And there is the air on its way round when the bypass opens.
            const double pocket = phBlower * spec.rotors.pockets, puffed = 0.35 + 2.6 * std::exp(-4 * (pocket - std::floor(pocket)));
            rush1 = hiss.run(rng.bi(), 900 + 2600 * r, 0.9) * (1.8 * puffed * lvl * spec.whistle * smooth01(load * 2) + 0.77 * (1 - shut) * shut * r);
        }
        // It leaves through the pipe to the air filter, which answers to some notes more than to others, so the whine changes color as it climbs.
        snout.arrive(1.0);
        const double back = -0.45 * snout.outF;
        snout.send(y + 0.45 * snout.outB, back);
        return 0.75 * y + 0.50 * snout.outF + 0.9 * rush1;
    }
    // What the blow-off valve lets out. hunts: how often a second it nearly shuts, if it is one that flutters, and how much slower that gets as the pressure falls.
    void letGo(double hunts, double slower) {
        bovT -= DT; if (bovT <= 0) puff = 0;
        const double n = rng.bi();
        if (spec.bov == Valve::Flutter || spec.bov == Valve::Light) { bovPhase += (hunts - slower * vented()) * DT; bovPhase -= std::floor(bovPhase); }
        // Air under pressure tears out through a gap a few millimeters wide: noise from a thousand hertz to the end of hearing, hardest in
        // the first moment. As the pressure falls it gets duller and its pitch sinks. It goes straight into the open, not through the airbox.
        const double p = ventNow(), first = std::exp(-vented() * 16);
        jetLp += (0.45 + 0.40 * p) * (n - jetLp);
        // A factory blow-off lets the air back into the intake, so less of it gets out.
        const double heard = parts.intake || spec.vents || spec.bov != stock.bov || inBay ? 3.2 : 0.6;      // but under the hood you are next to it
        puff = (jetHp.hp(jetLp) * (0.55 + 0.45 * first) + 0.8 * plume.run(n, 2200 + 4400 * p, 0.35)) * p * std::pow(bovGust, 0.6) * heard * (spec.bov == Valve::Flutter ? 1.4 : 1);
    }
    // A compressor wheel: spin is 1 at full boost, top the turns a second it makes there, flow 1 at full power.
    double whistle(double spin, double top, double flow, double push) {
        double y = 0;
        const double speed = tipMach * spin, shocks = smooth01((speed - 1.2) / 0.3);
        const double lvl = std::pow(spin, 1.2) * (0.7 + 0.3 * thr) * (0.6 + 0.4 * std::min(1.0, 1.3 * flow)) * spec.whistle * 0.55 / std::sqrt(spec.turbos);
        // The wastegate holds the boost, but it is a flap on a spring in a storm of pulses: it hunts, about twice a second, and the wheel with it.
        gate1 += 2 * PI * 2 * DT * (rng.bi() - gate1); gate2 += 2 * PI * 2 * DT * (gate1 - gate2); const double hunt = spec.blown == Blown::Turbo ? 3.6 * gate2 * smooth01((spin - 0.5) * 3) : 0;
        drift += 0.00002 * (rng.bi() - drift);      // two turbos share the work, but never quite evenly: they slide past each other, about 0.15 % apart
        for (int k = 0; k < spec.turbos; ++k) {
            phTurbo[k] += spin * top * (1 + 0.8 * drift * k + 0.05 * wob * (1 - k) + push + hunt) * DT; phTurbo[k] -= std::floor(phTurbo[k]);
            y += (sing(phTurbo[k]) * (1 - shocks) + saw(phTurbo[k]) * shocks) * lvl * (1 + (k ? -6 : 6) * gust);
        }
        // Air torn off at the blade tips: a rush whose pitch climbs with the wheel. Loudest when there is much boost and little flow yet,
        // the moment you step on it.
        const double rush = std::pow(spin, 1.8) * (0.4 + 0.6 * thr) * (0.5 + 0.8 * flow + 1.2 * std::max(0.0, turbo - flow));
        return y + hiss.run(rng.bi(), 500 + 2.6 * spin * top, 0.6) * rush * 2.8 * (0.5 + 0.4 * spec.whistle);
    }
    // The compressor follows from the power: so much air for so many horses, through a wheel just wide enough. Its rim has to run at a certain
    // speed to make the boost, so a small one whistles high and a truck's low.
    double spinning() const { return shaft * (0.72 + 0.28 * laden); }                                       // 1 at full boost and full power
    double pulley() const { return std::pow((1 + spec.boostBar) / (1 + stock.boostBar), 0.8); }            // more boost takes a smaller pulley
    double wheelDia() const { return 0.051 * std::sqrt(stock.hp * (stock.diesel ? 1.5 : 1) / 220 / stock.turbos * turbine); }
    void tuneWhistle() {
        const double rim = std::sqrt(2 * 1005 * 298 * 0.5 * (std::pow(1 + std::max(0.15, spec.boostBar), 0.2857) - 1) / (0.72 * 0.65));
        tipMach = rim / 346; topSpin = rim / (PI * wheelDia()); throws = std::pow(1 + spec.boostBar, 1 / 3.5) - 1;
    }
    Turn sing, saw, song; Sweep hiss, plume; double jetLp = 0; OnePole jetHp; Pipe snout;
    double gust = 0, drift = 0, gate1 = 0, gate2 = 0, topSpin = 2000, tipMach = 1, throws = 0;       // throws: how much the wheel of a supercharger heats what it packs, at full boost
    double propSound() {
        if (muteExtras) return 0;
        const double n = rpm() / spec.redline;
        phProp += omega / (2 * PI) * spec.propGear * spec.propBlades * DT;
        if (phProp >= 1) { phProp -= std::floor(phProp); wob = 0.18 * rng.bi(); }
        const double w = 0.11 - 0.05 * clampd(n, 0, 1);                              // sharper near sonic tips
        const double x = (phProp - 0.5) / w, bump = -x * std::exp(-0.5 * x * x);
        const double swish = propHp.hp(propLp.lp(rng.bi())) * (0.35 + 1.4 * std::exp(-0.5 * x * x));
        return (bump * (1 + wob) + swish * 1.6) * std::pow(clampd(n, 0, 1.1), 2.1) * spec.propLevel * 1.3;
    }
};
