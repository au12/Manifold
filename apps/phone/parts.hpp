// SPDX-License-Identifier: MIT
// What the drawing of an engine is made of: its numbers, its parts, and what the parts should be doing. valves.hpp,
// pipes.hpp, intake.hpp and model.hpp build it, each the C++ of the file with that name in web/public/js.
#pragma once
#include <map>
#include <optional>
#include <set>
#include <string>
#include "../../core/garage.hpp"
#include "shape.hpp"

namespace draw {

// Named places in a snapshot, see Host::snapshot().
namespace snap { enum { rpm, throttle, pedal, brake, clutch, map, boost, kmh, kw, nm, slip, g, gear, flags, valve, egt, crank, cycle, seconds, carX, distance, doppler, cyls, headers, banks, sections, cross, events, load, heat, spool, redline,
                       cyl = 32, header = 96, section = 224, pipe = 272, pv = 368, event = 548, intake = 644, vent = 708, spark, bag, lips, wheel = 744, pulley, propped, gas = 752, notes = 864 }; }

constexpr V3 STEEL{0.46, 0.49, 0.50}, ALLOY{0.62, 0.64, 0.63}, DARK{0.20, 0.22, 0.235}, IRON{0.30, 0.31, 0.32}, BRASS{0.66, 0.56, 0.38}, COLD{0.30, 0.37, 0.41}, TITAN{0.50, 0.49, 0.53}, RUST{0.40, 0.33, 0.29};

// An engine as the drawing needs it: core/garage.hpp's numbers, with bore and stroke worked out.
struct Look {
    struct Cyl { int num, side, slot; double fire; int bank; double header; };
    std::string id; Kind kind; Layout layout; Blown blown; Valvetrain train; bool diesel, bov, flap, propeller, bike, finned, rear, fixed, uniflow, hitMiss, geared, wheel, screw, raised, vents; int valve, cross, turbos, pockets;
    double bankAngle, narrow, wheels, liters, headerDia, bore, stroke, rod, compression, evo, evc, ivo, ivc, camRpm, idle, redline, propGear, drive, hp, boost; int blades, gears, valves;
    std::vector<Cyl> cyl;
    double cycle() const { return kind == Kind::TwoStroke ? 360 : kind == Kind::Rotary ? 1080 : 720; }
    int rotors() const { return static_cast<int>(cyl.size()) / 3; }

    static Look of(const EngineSpec& s) {
        Look e; const int n = static_cast<int>(s.cyl.size()); const bool rot = s.kind == Kind::Rotary;
        e.id = s.id; e.kind = s.kind; e.layout = s.layout; e.blown = s.blown; e.train = s.train; e.diesel = s.diesel; e.bov = s.bov != Valve::None; e.flap = s.flap; e.propeller = s.propeller; e.bike = s.family == "Bikes"; e.finned = s.finned; e.rear = s.rearEngine; e.fixed = s.line.fixed; e.cross = s.line.cross;
        e.uniflow = s.uniflow; e.vents = s.vents; e.valve = static_cast<int>(s.bov); e.hitMiss = s.hitMiss; e.geared = s.geared; e.wheel = s.blown == Blown::Roots && s.rotors.type == Rotors::Wheel; e.screw = s.blown == Blown::Roots && s.rotors.type == Rotors::Screw; e.raised = s.raised; e.turbos = s.turbos; e.pockets = s.rotors.pockets; e.hp = s.hp; e.boost = Tune::of(s).boost; e.narrow = s.narrow; e.wheels = s.wheels;
        e.bankAngle = s.bankAngle; e.liters = s.liters; e.headerDia = s.headerDia; const double shown = rot ? s.liters * 1e-3 / (n / 3.0) : s.liters * 1e-3 / n;
        e.bore = std::cbrt(4 * shown * s.boreStroke / PI); e.stroke = e.bore / s.boreStroke; e.rod = e.stroke * s.rodRatio; e.compression = s.compression;
        e.evo = s.evo; e.evc = s.evc; e.ivo = s.ivo; e.ivc = s.ivc; e.camRpm = s.camRpm; e.idle = s.idle; e.redline = s.redline; e.propGear = s.propGear; e.drive = s.rotors.ratio; e.blades = s.propBlades; e.gears = s.propeller ? 0 : s.gears; e.valves = s.valves;
        for (int k = 0; k < n; ++k) { const int num = s.order[k]; e.cyl.push_back({num, rot ? 0 : sideOf(s, num, n), rot ? num - 1 : slotOf(s, num, n), s.cyl[k].fireDeg, s.cyl[k].bank, s.cyl[k].headerLen}); }
        return e;
    }
};

// What the walk shows by itself and lets the rest go dim round it. A name decides it; what isn't in the list belongs to its cylinder, or to the rest of the engine.
enum class Group { Rest, One, Train, Manifold, Down, Muffler, Filter, Air, Cover, Wheel, Core, Hot, HotWheel, Gate, Valve, Case, Lobes, Gears, Drive, Bypass };
constexpr const char* GROUPS[] = {"Rest", "One", "Train", "Manifold", "Down", "Muffler", "Filter", "Air", "Cover", "Wheel", "Core", "Hot", "HotWheel", "Gate", "Valve", "Case", "Lobes", "Gears", "Drive", "Bypass"};
inline Group groupOf(const std::string& name, bool first) {
    static const std::map<std::string, Group> all = [] {
        std::map<std::string, Group> o; for (const auto& [g, names] : std::vector<std::pair<Group, std::vector<const char*>>>{{Group::Train, {"crank", "camshaft"}}, {Group::Manifold, {"header", "flange", "log", "merge", "join", "ring", "stub"}}, {Group::Down, {"pipe", "collector", "cat", "resonator", "crossover", "chamberpipe", "tip", "flame"}}, {Group::Muffler, {"muffler", "can"}},
            {Group::Filter, {"hose", "filter", "airbox", "scoop"}}, {Group::Air, {"charge", "throttle", "plate", "plenum", "duct", "trunk"}}, {Group::Cover, {"compressor", "drum"}}, {Group::Wheel, {"wheel", "impeller"}}, {Group::Core, {"core", "backplate", "shaft"}}, {Group::Hot, {"turbine"}}, {Group::HotWheel, {"hotwheel"}}, {Group::Gate, {"actuator", "gate"}},
            {Group::Valve, {"diverter", "poppet", "blowoff", "breath"}}, {Group::Case, {"blower"}}, {Group::Lobes, {"lobe"}}, {Group::Gears, {"gear"}}, {Group::Drive, {"snout", "belt"}}, {Group::Bypass, {"bypass", "disc"}}}) for (const char* n : names) o[n] = g;
        return o; }();
    const auto at = all.find(name); return at != all.end() ? at->second : first ? Group::One : Group::Rest;
}

enum class Layer { Solid, Shell, Glow, Gas };
using Wave = std::array<float, 8>;

struct Item {
    const char* name = ""; std::shared_ptr<Mesh> mesh; M4 home, m; V3 color = STEEL, out, from; Layer layer = Layer::Solid;
    float rough = 0.6f, soft = 1; double hot0 = 0, hot1 = 0, fresh = 0; const Wave* wave = nullptr;
    bool cold = false, hide = false, heats = false, turbine = false, log = false, air = false, quick = false, flip = false, lamp = false; int header = -1, cyl = -1, bank = -1, id = 0; Group part = Group::Rest; V3 apart, go, way; bool opens = false, inner = false, off = false, sent = false; size_t key = 0; std::array<float, 32> g{};       // air: part of the intake. cyl: the cylinder it belongs to. part: its group. apart: where it goes when the turbo or the supercharger is taken apart. inner: of the second turbo on its side. opens: becomes see-through close up. go, way, off, sent: in the walk, how far out of the way it is, where it goes to, whether it is out of sight, and whether it has set out (film.hpp). quick: it moves with the crank. from: the side a new part drops in from. id: which part, for its outline. g: gas, as numbers for its shader, or with a lamp the light of the fire beside it (shineOn in gas.hpp). flip: gas that stands in a mirrored frame, which turns its front and back around
};
// How a new part looks, chained: Style().color(...).out(...). out: which way it flies in the exploded view, and how far.
struct Style {
    Item it;
    Style& color(V3 c) { it.color = c; return *this; } Style& rough(double r) { it.rough = static_cast<float>(r); return *this; } Style& out(V3 o) { it.out = o; return *this; } Style& from(V3 d) { it.from = d; return *this; }
    Style& shell() { it.layer = Layer::Shell; return *this; } Style& glow(double soft) { it.layer = Layer::Glow; it.soft = static_cast<float>(soft); it.color = {}; return *this; } Style& gas() { it.layer = Layer::Gas; it.hide = it.quick = true; return *this; }
    Style& wave(const Wave* w) { it.wave = w; return *this; } Style& cold() { it.cold = true; return *this; } Style& heats() { it.heats = true; return *this; } Style& quick() { it.quick = true; return *this; } Style& lamp() { it.lamp = true; return *this; } Style& hide() { it.hide = true; return *this; } Style& header(int i) { it.header = i; return *this; } Style& cyl(int i) { it.cyl = i; return *this; } Style& bank(int i) { it.bank = i; return *this; } Style& inner(bool on) { it.inner = on; return *this; } Style& apart(V3 a) { it.apart = a; return *this; } Style& opens(bool on = true) { it.opens = on; return *this; }
};

// What the parts should be doing now. deg: the crank; heat 0..1 of the headers; spool: the turbo's angle, and blow how hard it blows. gas: the newest
// snapshot; pipe: in slow motion, the waves in the pipes, out of it. calm: nothing may flicker.
// At speed an engine turns more than once from one picture to the next. So a picture is made of several moments, the way a camera with its
// shutter open makes it: by is how far the crank came since the last picture (below 0: work it out), and at at which parts of that way it is
// looked at, the last being 1, where it is now. open: how far the turbo or the supercharger is apart, and close: above a half, one sees through its housings. fresh: how much of the light is from this picture, 1 is all of it.
struct Pose { double deg = 0, heat = 0, load = 0, fuel = 0, late = 0, spool = 0, explode = 0, open = 0, close = 0, rock = 0, throttle = -1, pulley = 1, vent = 0, blow = 0, flap = 0, by = -1, fresh = 1; std::vector<double> at{1}; const float* gas = nullptr; const float* pipe = nullptr; bool calm = false, vents = false; };

// The engine as valves.hpp and pipes.hpp see it: where its cylinders stand, how big it is, and the parts so far.
struct Body {
    // u: up the bore, w: across it, ex: its exhaust side, axis: where the crank passes it. off: how far the bore passes beside the crank's middle.
    // hu, hw, hx: the same for its head, which stands between two narrow rows. lane: the row it is in.
    struct Place { int i = 0; double x = 0, a = 0; V3 u, w, ex, axis, o, hu, hw, hx; double off = 0, fire = 0, pin = 0; int bank = 0, slot = 0; double sign = 1, lane = 1; };
    struct Port { V3 p, d; Place c; };
    struct Tip { Item* it; V3 p, x, y, z; double r; int bank; double life = 0, size = 0; };
    struct Section { PipeSpec q; V3 a, b; double r; Item* it; Wave* wave; int bank, j; };
    struct Turning { Item* it; double rate; V3 at; bool belt; };
    struct Log { Item* it; Wave* wave; std::vector<int> from; };
    struct Wheel { Item* it; V3 at, up, out, nose; };                                             // up, out: it turns from out to up. nose: which way its axle points
    struct Vent { const Item* it = nullptr; V3 p, d; };                                         // the opening of a diverter valve
    struct Mouth { V3 p, d, turn, out; double reach = 0; bool there = false; V3 apart{}; };                  // where the plenum breathes in, which way, and where the pipe bends to
    struct Cold { V3 mouth, out, d, axis; double r; bool room; std::optional<V3> fly; Vent valve{}; V3 apart{}; int bank = -1; bool shown = false; };                   // a compressor: its mouth, its outlet and which way that points, and the line it turns about, from its mouth inward. r: its mouth's radius. shown: the one the walk takes apart. room: for a filter. fly: how that one moves when the engine is taken apart, if not like the rest of the intake
    struct Plate { Item* it = nullptr; V3 at, d, x; }; struct Poppet { Item* it; V3 by; };      // by: how far it goes when it is open
    struct Cushion { Item *bag = nullptr, *neck = nullptr, *lips[2] = {nullptr, nullptr}; V3 a; double R = 1, k = 1, hinge = 0, L = 0, back = 0; Tip puff{}; };       // the fart engine's, see cushion.hpp
    struct Gear { const Place* c; int e; Item *it, *sp; V3 seat, up; double x; V3 top; double mid, k; const std::vector<float>* lift = nullptr; double camX = 0; V3 way{}; Item *push = nullptr, *rock = nullptr; V3 pushAt{}, rockU{}, rockG{}; double arm = 1; };

    // What a cylinder or a chamber holds: tip is the end of its plug. lit: the parts its fire shines on, and under the one it burns against. now: its gas, a: where it is in its cycle of 720 degrees, swept: how far it came in this moment of the picture, start: where the spark is. leads: which of its ports lead out.
    struct Charge { V3 tip; Item *space = nullptr, *pocket = nullptr, *ports[2] = {nullptr, nullptr}, *sparks[2] = {nullptr, nullptr}, *under = nullptr; bool leads[2] = {false, true}; std::vector<Item*> lit; std::array<float, 6> now{}; double seed = 0, fire = 0, swept = 0, a = 0, start = 0; };

    Look s; std::vector<std::unique_ptr<Item>> items, exhaustItems; std::vector<Tip> tips; std::vector<Section> line; std::vector<Wave> pulse, suck; std::vector<double> flash;
    double B = 0, P = 0, R = 0, LL = 0, D = 0, cr = 0, k = 0, span = 0, low = 0; int crossAt = -1;
    // under: how far the crankcase reaches down. face: how far out the exhaust side of the head is. half: of the angle between the banks. xEnd: where the
    // flywheel sits, and nose the pulley at the other end. length: half the block's. back: the flywheel's end, away from you. cam: where one in the block turns.
    // two: a two-stroke with nothing but ports. tight: two rows of cylinders under one head. fed: the compressor of a supercharger, which stays when the exhaust changes.
    double under = 0, face = 0, half = 0, lean = 0, length = 0, xEnd = 0, nose = 0, drum = 0, drumX = 0; int back = 1; bool across = false, two = false, vr = false, tight = false, flat = false, vee = false, radial = false; V3 S = Z, A = X, cam;
    std::vector<Place> place; std::vector<Port> port; V3 let0; std::vector<Turning> turning; std::vector<Wheel> wheels; std::vector<Poppet> poppets; Plate disc; std::vector<Cold> cold; std::optional<Cold> fed; Mouth mouth; V3 down; Plate plate; Cushion cushion; Wave* boost = nullptr; std::vector<Tip> breath; std::vector<Log> logs; std::vector<std::unique_ptr<Wave>> waves;
    // gasR: the radius of the space it fills. whole: how many of the 720 degrees of a cycle the picture shows, awake: how clearly the gas shows, own: whether it is each cylinder's own
    // opens and shuts: when its way in does, swirls: whether the charge goes round the bore instead of rolling over. flow: how far it has, and how far it has streamed in and out (momentum in gas.hpp)
    struct Flow { std::vector<float> roll, into, out; };
    std::vector<Charge> gas; double gasR = 1, whole = 0, awake = 0, opens = 0, shuts = 0; bool own = false, swirls = false; Flow flow; std::vector<V3> fires;      // fires: where it burns, in every cylinder
    std::vector<Gear> valves; std::vector<float> lobes[2]; bool row = false; int to = -1; double coil = 0;
    double time = 0, swept = 0, thin = 1, faint = 1, went = 0, fresh = 1, gain = 1, spool = 0, whirl = 0;         // went: how far the crank came since the last picture, and swept in one moment of it. gain: how much brighter than the rest a flash is taken for
    std::vector<double> at{1};
    int near = 0;                                               // the bank on your side
    struct Ways { std::vector<V3> air, gas, pair, loop; } ways;          // the lines the air and the exhaust take through a turbo, or the air on both sides of a supercharger's rotors, when it is together. down: where what is behind the turbine goes when it is taken apart

    explicit Body(const Look& look) : s(look), pulse(look.cyl.size()), suck(look.cyl.size()), flash(look.cyl.size()) { for (auto& w : pulse) w.fill(0); for (auto& w : suck) w.fill(0); }

    Item* add(const char* name, std::shared_ptr<Mesh> mesh, const M4& m, const Style& o = {}, bool pipe = false) { auto it = std::make_unique<Item>(o.it); it->name = name; if (it->part == Group::Rest) it->part = groupOf(name, it->cyl >= 0 && s.cyl[it->cyl].num == 1); it->mesh = std::move(mesh); it->home = it->m = m; auto& list = pipe ? exhaustItems : items; list.push_back(std::move(it)); return list.back().get(); }
    // What shoots out of an opening at p, along d: a flame, or air. of: the part with the opening, which takes it along. shapes: its skins, one in
    // the other. Hidden until it blows, and then l long and w times as wide.
    Tip plume(const char* name, const Item* of, V3 p, V3 d, const std::vector<std::vector<P2>>& shapes, double r = 0, int bank = 0) {
        const V3 y = norm(d), x = norm(cross(std::fabs(y.y) > 0.9 ? X : Y, y)), z = cross(x, y); Geo g; for (auto& s : shapes) g.lathe(s, 22);
        Style o = Style().glow(2).hide().out(of->out); o.it.air = of->air; o.it.apart = of->apart; return {add(name, g.mesh(), frame(p, x, y, z), o, true), p, x, y, z, r, bank};
    }
    // The middle of a part of the engine, where it is now. Of two, such as turbos, the one on your side counts.
    std::optional<V3> anchor(Group part) const {
        V3 lo{1e9, 1e9, 1e9}, hi = lo * -1;
        for (auto* list : {&items, &exhaustItems}) for (auto& it : *list) {
            if (it->part != part || it->layer == Layer::Glow || it->layer == Layer::Gas || (it->bank >= 0 && it->bank != near)) continue;
            const M4& w = it->m; const auto& b = it->mesh->box;
            for (int k = 0; k < 8; ++k) for (int r = 0; r < 3; ++r) { const double v = w[12 + r] + w[r] * b[k & 1 ? 3 : 0] + w[4 + r] * b[k & 2 ? 4 : 1] + w[8 + r] * b[k & 4 ? 5 : 2]; lo[r] = std::min(lo[r], v); hi[r] = std::max(hi[r], v); }
        }
        if (lo.x > hi.x) return {};
        return (lo + hi) * 0.5;
    }
    static void blow(Tip& t, double l, double w) { t.it->home = frame(t.p, t.x * w, t.y * l, t.z * w); }
    M4 still() const { return frame({}, A, Y, S); }
    static M4 here() { return frame({}, X, Y, Z); }
    // A part that turns with the crank, rate times as fast, about a line along it through at. On a belt it goes faster still with a smaller pulley.
    void turns(Item* it, double rate, V3 where = {}, bool belt = false) { it->quick = true; turning.push_back({it, rate, where, belt}); }
    // A point beside a cylinder: up the bore, out of its exhaust side, x along the crank.
    V3 by(const Place& c, double up, double out, double x = 0) const { return c.o + (A * x + (c.u * up + c.ex * out)); }
    // The same in terms of a head that two narrow rows share.
    V3 head(const Place& c, double up, double out) const { return c.axis + (c.hu * up + c.hx * out); }
    double phase(double deg, double fire) const { const double a = std::fmod(deg - fire, s.cycle()); return a < 0 ? a + s.cycle() : a; }
    double lift(double busy) const { return 1 + (gain - 1) * 0.40 * std::pow(1 - std::min(1.0, busy), 2); }     // how much brighter than the rest a pulse in a pipe is taken for. busy: what part of the time there is one
    // Something that moves, such as a pulse in a pipe, is drawn as long as the way it has come and that much fainter, as an eye would see it.
    // way: how far it went; sharp: how short it is, as in exp(-q * q * sharp). Sets how short it looks (thin) and how bright (faint).
    void smear(double sharp, double way) { thin = 1 / (1 / sharp + way * way / 6); faint = std::sqrt(thin / sharp); }
    double flicker(int k) const { const double x = std::sin((std::fmod(std::floor(time * 30), 977) + k * 57) * 12.9898) * 43758.5453; return x - std::floor(x); }     // 0..1, a new value thirty times a second
};
// Something across d, and a place whose y looks along d.
inline V3 across(V3 d) { return norm(cross(std::fabs(d.y) > 0.9 ? X : Y, d)); }
inline M4 facing(V3 p, V3 d, V3 x) { return frame(p, x, d, cross(x, d)); }
inline M4 facing(V3 p, V3 d) { return facing(p, d, across(d)); }
inline void set(M4& m, int column, V3 v) { for (int k = 0; k < 3; ++k) m[column * 4 + k] = static_cast<float>(v[k]); }

}  // namespace draw
