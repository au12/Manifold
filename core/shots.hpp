// SPDX-License-Identifier: MIT
// Where the camera is on each page of the walk (show.hpp), and which parts of the engine step aside. This is the only place that says so. The apps' stages
// follow the numbers (film.js, film.hpp): they glide from wherever they are to what a page wants, so a page can be left in the middle of a flight.
#pragma once
#include <initializer_list>
#include "engine.hpp"

namespace shots {
// What the camera looks at: the whole engine with its rev counter, the same with room for the exhaust, cylinder 1 along the crankshaft, or the parts in FIT, whatever their size.
enum At { Whole, Pipes, Cylinder, Parts };
// The groups of parts, in the order of draw::Group and GROUPS. A mask of them is one number.
enum Of { Rest, One, Train, Manifold, Down, Muffler, Filter, Air, Cover, Wheel, Core, Hot, HotWheel, Gate, Valve, Case, Lobes, Gears, Drive, Bypass, GROUPS };
constexpr double all = (1 << GROUPS) - 1;
constexpr double mask(std::initializer_list<Of> l) { int m = 0; for (const Of o : l) m |= 1 << o; return m; }
// What a name can stand at. Which part that is on the engine is in SPOTS of film.js and film.hpp.
enum Spot { None, IntakeValve, ExhaustValve, Piston, Rod, Plug, Crank, Header, Cat, Resonator, Can, Compressor, CompressorWheel, Center, Turbine, TurbineWheel, Shaft, Actuator, Diverter, Throttle, Plenum, Charge, Inlet, Rotors, TimingGears, Pulley, BypassValve, Housing, Belt, Impeller, IntakePort, ExhaustPort, Chamber, SPOTS };

struct Shot {
    // yaw and pitch in radians, against the cylinder's own directions for that one. SECS: how long the flight takes. ORBIT: radians a second once there. NEAR: closer than what just fits, below 1.
    // WIDE, TALL, ASIDE: for the cylinder, in bores; ASIDE is how far toward the exhaust. EXPLODE: all of it apart, OPEN: only the turbo or the supercharger, along its shaft. GLASS: its housings can be seen through.
    // KEEP: the groups that stay, the others leave. CHAPTER: from one to another the camera passes the whole engine. WAYS: 1 the air's, 2 the exhaust's, 4 the one through the bypass, as far as that is open. AFTER: degrees after cylinder 1 has fired, -1 if the snapshot has to say it. FLAP: how far the bypass is open.
    enum { AT, YAW, PITCH, SECS, ORBIT, NEAR, WIDE, TALL, ASIDE, EXPLODE, OPEN, GLASS, DIAL, KEEP, FIT, CHAPTER, WAYS, AFTER, FLAP, TAG, N = TAG + 4 };
    static constexpr int TAGS = 4; double v[N]{}; const char* tags[TAGS]{};             // tags: names of parts, drawn over the picture by Show::tags()
    void name(int i, Spot at, const char* t) { v[TAG + i] = at; tags[i] = t; }
};

// shown: seconds on this page. slid: where its slider is, 0 to 1. switched: whether its switch is on.
inline Shot shot(int page, double shown, double slid, bool switched, const EngineSpec& s) {
    Shot o; double* const v = o.v; v[Shot::SECS] = 2; v[Shot::NEAR] = 1; v[Shot::KEEP] = all; v[Shot::DIAL] = 1; v[Shot::AFTER] = -1; v[Shot::FLAP] = 0;
    const auto look = [&](At at, double yaw, double pitch, double secs, int chapter) { v[Shot::AT] = at; v[Shot::YAW] = yaw; v[Shot::PITCH] = pitch; v[Shot::SECS] = secs; v[Shot::CHAPTER] = chapter; };
    const auto only = [&](std::initializer_list<Of> keep, std::initializer_list<Of> fit) { v[Shot::KEEP] = mask(keep); v[Shot::FIT] = mask(fit); v[Shot::DIAL] = 0; };
    const auto cylinder = [&](double wide, double tall, double secs, double yaw = 0, double aside = 0) { look(Cylinder, yaw, 0.03, secs, 1); v[Shot::WIDE] = wide; v[Shot::TALL] = tall; v[Shot::ASIDE] = aside; v[Shot::KEEP] = mask({One, Train, Manifold}); v[Shot::DIAL] = 0; };
    const bool turbo = s.blown == Blown::Turbo;
    double run = 0; for (const auto& c : s.cyl) run += c.headerLen / static_cast<double>(s.cyl.size()); const char* const pipes = turbo || (run < 4 * std::cbrt(4e-3 * s.liters / static_cast<double>(s.cyl.size()) * s.boreStroke / PI) && s.cyl.size() > 2) ? "Exhaust manifold" : "Exhaust header";      // a short casting, or a pipe of its own for each cylinder
    // A two-stroke breathes through ports in its wall, or in through the wall and out past valves. What stands in a diesel's head is no spark plug.
    const double side = s.propeller ? 1.57 : s.family == "Bikes" ? 3.14 : 4.71;      // where the mouth of a wheel on gears is: at the back of an aircraft engine, behind the cylinders of a motorcycle, in front of a V
    const bool two = s.kind == Kind::TwoStroke, ports = two && !s.uniflow, wheel = s.rotors.type == Rotors::Wheel; const Spot in = two ? IntakePort : IntakeValve, out = ports ? ExhaustPort : ExhaustValve;
    const char* const inlet = ports ? "Transfer port" : two ? "Intake port" : "Intake valve", * const outlet = ports ? "Exhaust port" : "Exhaust valve", * const plug = s.diesel ? "Injector" : "Spark plug", * const gate = s.vanes ? "Vane actuator" : "Wastegate actuator", * const lets = s.vents ? "Blow-off valve" : "Diverter valve";
    const char* const scroll = s.propeller ? "Supercharger housing" : "Volute";
    switch (page) {
        // It flies together out of its parts, close by, while the camera draws back.
        case 0: if (shown < 0.45) { look(Whole, -0.35, 0.10, 2.2, 0); v[Shot::NEAR] = 1.3; v[Shot::EXPLODE] = 1; } else { look(Whole, 0.62, 0.24, 2.4, 0); v[Shot::ORBIT] = 0.05; } break;
        case 1: look(Whole, 0.62, 0.24, 1.8, 0); v[Shot::ORBIT] = 0.04; break;
        // One cylinder, upright, the air on its left and the exhaust on its right. Closer for the squeeze and the fire.
        case 2: cylinder(3.5, 3.3, 2.0, -0.10, -0.15); o.name(0, in, inlet); o.name(1, Piston, "Piston"); o.name(2, Rod, "Connecting rod"); break;
        case 3: cylinder(2.7, 2.7, 1.0); o.name(0, in, inlet); o.name(1, out, outlet); o.name(2, Piston, "Piston"); o.name(3, Rod, "Connecting rod"); break;
        case 4: cylinder(2.7, 2.6, 1.0, 0.06); o.name(0, Plug, plug); o.name(1, Piston, "Piston"); o.name(2, Rod, "Connecting rod"); break;
        case 5: cylinder(3.6, 3.3, 1.3, 0.16, 0.35); o.name(0, out, outlet); o.name(1, Piston, "Piston"); o.name(2, Header, pipes); break;
        case 6: look(Pipes, 0.80, 0.24, 2.2, 2); o.name(0, Header, pipes); o.name(1, Cat, "Catalytic converter"); o.name(2, Resonator, "Resonator"); o.name(3, Can, "Muffler"); if (ports) o.name(1, Chamber, "Expansion chamber"); break;
        case 7: look(Whole, 0.62, 0.22, 1.6, 2); break;                 // and still: nothing may move but the engine, while the clock runs faster
        case 8: look(Pipes, 1.02, 0.28, 1.5, 2); if (!switched) o.name(0, Can, "Muffler"); break;
        // The turbo by itself. Together you see its housings, and apart the wheels that were in them.
        case 9: look(Parts, -0.42, 0.20, 1.8, 3); only({Cover, Wheel, Core, Hot, HotWheel, Gate, Valve}, {Cover, Wheel, Core, Hot, HotWheel, Gate}); v[Shot::OPEN] = slid;
            if (slid < 0.5) { o.name(0, Compressor, "Compressor housing"); o.name(1, Center, "Center housing"); o.name(2, Turbine, "Turbine housing"); o.name(3, Actuator, gate); }
            else { o.name(0, CompressorWheel, "Compressor wheel"); o.name(1, Center, "Center housing"); o.name(2, TurbineWheel, "Turbine wheel"); o.name(3, Shaft, "Shaft"); } break;
        // The way of the air, through housings of glass: filter, compressor, pipe, throttle.
        case 10: look(Parts, -0.62, 0.24, 1.8, 3); only({Manifold, Down, Filter, Air, Cover, Wheel, Core, Hot, HotWheel, Gate, Valve}, {Filter, Cover, Hot, Air}); v[Shot::GLASS] = 1; v[Shot::WAYS] = 3; o.name(0, CompressorWheel, "Compressor wheel"); o.name(1, TurbineWheel, "Turbine wheel"); o.name(2, Throttle, "Throttle body"); o.name(3, Plenum, "Intake manifold"); break;
        case 11: look(Parts, -1.12, 0.12, 1.6, 3); only({Cover, Wheel, Core, Hot, HotWheel, Gate, Valve}, {Cover, Wheel}); v[Shot::NEAR] = 0.94; o.name(0, CompressorWheel, "Compressor wheel"); o.name(1, Compressor, "Compressor housing"); o.name(2, Actuator, gate); break;
        case 12: look(Parts, -1.20, 0.20, 1.6, 3); only({Air, Cover, Wheel, Core, Hot, HotWheel, Gate, Valve}, {Cover, Air, Valve}); v[Shot::GLASS] = 1; v[Shot::WAYS] = s.vents ? 1 : 5; o.name(0, Diverter, lets); o.name(1, Throttle, "Throttle body"); o.name(2, CompressorWheel, "Compressor wheel"); break;
        // The supercharger, from the side of its belt.
        case 13: if (wheel) { look(Parts, side - (s.family == "Bikes" ? 0.95 : 0.55), 0.22, 2.0, 4); only({Cover, Wheel, Gears, Drive}, {Cover, Wheel, Gears, Drive}); v[Shot::OPEN] = slid; o.name(0, slid < 0.5 ? Compressor : Impeller, slid < 0.5 ? scroll : "Impeller"); o.name(1, TimingGears, "Drive gears"); if (slid >= 0.5) o.name(2, Compressor, scroll); break; }
            look(Parts, 3.70, 0.22, 2.0, 4); only({Case, Lobes, Gears, Drive, Bypass}, {Case, Lobes, Gears, Drive, Bypass}); v[Shot::OPEN] = slid;
            if (slid < 0.5) { o.name(0, Housing, "Rotor housing"); o.name(1, Belt, "Drive belt"); o.name(2, BypassValve, "Bypass valve"); } else { o.name(0, Rotors, "Rotors"); o.name(1, TimingGears, "Timing gears"); o.name(2, BypassValve, "Bypass valve"); o.name(3, Housing, "Rotor housing"); } break;
        case 14: if (wheel) { look(Parts, side - 0.25, 0.06, 1.8, 4); only({Cover, Wheel}, {Cover, Wheel}); v[Shot::GLASS] = 1; o.name(0, Impeller, "Impeller"); if (!s.propeller) o.name(1, Compressor, scroll); break; }
            look(Parts, 1.80, 0.06, 1.8, 4); only({Case, Lobes}, {Lobes}); o.name(0, Rotors, "Rotors"); break;
        case 15: if (wheel) { look(Parts, side - 0.75, 0.22, 1.8, 4); only({Cover, Wheel, Gears, Drive, Air, Valve}, {Cover, Wheel, Air, Valve}); v[Shot::GLASS] = 1; o.name(0, Impeller, "Impeller"); o.name(1, Diverter, lets); o.name(2, Throttle, "Throttle body"); break; }
            look(Parts, 3.90, 0.22, 1.8, 4); only({Case, Lobes, Gears, Bypass}, {Lobes, Gears, Bypass}); v[Shot::GLASS] = 1; v[Shot::WAYS] = 5; o.name(0, BypassValve, "Bypass valve"); o.name(1, Rotors, "Rotors"); o.name(2, Housing, "Rotor housing"); break;
        default: break;
    }
    if (page >= 9 && page < 13 && !turbo) v[Shot::KEEP] = all;
    return o;
}
}
