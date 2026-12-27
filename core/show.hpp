// SPDX-License-Identifier: MIT
// "How the sound is made": the walk through the simulation that every app opens with. You hear an engine, slow it down, follow
// one cylinder through its four strokes, ride the pressure pulse down the exhaust, speed the same clock up again until the
// pulses are a note, and then change the engine yourself. After that come a turbo and a supercharger, from the parts inside to what you hear.
// The picture is the app's own engine (stage.js, stage.hpp). What the camera looks at on each page, and which parts step aside, is in shots.hpp.
// Here is the rest, the same for every app: the words, the pages and chapters, how the engine that is heard has to run, and what is written and
// drawn over the picture. All of it is read from the engine that is being heard (Host::inside); until an app has sound, one of its own runs unheard.
//
// Each picture goes: feed(), press(), step(), then the app draws the engine as film() says and tells in places where parts and ways are on the
// screen, and draw() gives what lies over it. The orders are those of apps/phone/sheet.hpp, and two more:  5 glow [5, x,y, r, r,g,b,a]  6 disc [6, x,y, r, r,g,b,a]
// Color means temperature, here as everywhere: pale blue air, and red to white for hot. Pressure and sound are chalk.
#pragma once
#include "host.hpp"
#include "shots.hpp"

class Show {
public:
    enum Page { Title, Idle, Intake, Compression, Combustion, Exhaust, Pipe, Note, Live, Turbo, Air, Spool, Lift, Blower, Whine, Bypass, PAGES };
    static constexpr int CHAPTERS = 5;
    // What say() knows of a page. Text and Other have [terms] in brackets, and Terms explains them: "term|what it is", one a line, in that order. Other: Live for an engine without a muffler. Off, On: what the
    // page's switch says, before and after. Leave: the way out of a page whose main button goes on. From, To: the ends of its slider. Chapter: the name of its chapter. Seen: the picture, for those who can't see it.
    enum Say { Head, Text, Small, Button, Other, Off, On, Leave, Terms, From, To, Chapter, Seen, SAYS };
    enum Switch { None, NoMuffler, Alone, OtherValve };             // what that switch changes: the muffler comes off, only the turbo or the supercharger is heard (or the other way round, see alone()), the blow-off valve flutters or stops fluttering
    enum Slide { Still, Clock, Apart };                             // what a page's slider moves: how fast time goes, or how far the parts are from each other
    struct Rgb { double r, g, b; };
    std::vector<float> v;                                             // the orders of the last draw()
    // Where things are on the sheet, from the app that has drawn the engine: each of the page's tags (x, y, and 1 if it is to be seen), then the ways of the air and of the exhaust, POINTS of x and y each, and 1 for each way there is.
    static constexpr int TAGS = shots::Shot::TAGS, WAYS = 2, POINTS = 24, PLACES = TAGS * 3 + WAYS * (POINTS * 2 + 1);
    float places[PLACES]{};
    // What an app has to know of a step: how slow and at how many rpm the engine that is heard should run, whether it is silent, how far to open its throttle, how slow the picture is (the pace, unless the page looks at the
    // parts as a timing light would), where the slider is, how much of a page that turns by itself is over (-1: it doesn't), and the part of the sheet that is free for the engine.
    enum Step { Pace, Hold, Silent, Throttle, Look, Slid, Over, X, Y, Wide, High, STEPS };
    double told[STEPS]{};

    static int chapter(int page) { return page <= Idle ? 0 : page <= Exhaust ? 1 : page <= Live ? 2 : page <= Bypass && page >= Blower ? 4 : 3; }
    static int first(int chapter) { const int at[] = {Title, Intake, Pipe, Turbo, Blower, PAGES}; return at[std::max(0, std::min(CHAPTERS, chapter))]; }
    // Which engines a page can be about. A rotor has no strokes to follow this way yet, and a whoopee cushion has none at all. The pages about boost are for those that have that kind.
    static bool offers(int engine, int page) { const EngineSpec& s = garage()[engine]; return s.kind != Kind::Rotary && !s.flap && (page < Turbo || s.blown == (page < Blower ? Blown::Turbo : Blown::Roots)); }
    // The engine somebody chose: one for the first three chapters, one for the turbo and one for the supercharger. -1: none yet.
    static inline int picks[3]{-1, -1, -1};
    static void pick(int engine, int page) { if (engine >= 0 && engine < static_cast<int>(garage().size()) && offers(engine, page)) picks[page < Turbo ? 0 : page < Blower ? 1 : 2] = engine; }
    // Has this engine a muffler that can come off?
    static bool muffled(int engine) { const EngineSpec& s = garage()[engine]; if (!s.line.fixed) return true; for (const PipeSpec& p : s.exhaust) if (p.part == Part::Muffler) return true; return false; }
    // The engine a page is about: the one chosen for it, or the one from the first chapters if it has what the page is about. Until somebody chooses, that is Adam's choice: a Golf GTI, and for the supercharger a Mini.
    static int shows(int page) {
        const auto named = [](const char* id) { for (size_t i = 0; i < garage().size(); ++i) if (garage()[i].id == id) return static_cast<int>(i); return 0; };
        const int own = picks[page < Turbo ? 0 : page < Blower ? 1 : 2]; if (own >= 0) return own;
        return picks[0] >= 0 && offers(picks[0], page) ? picks[0] : named(page < Blower ? "golf-gti" : "mini-r53");
    }
    static Switch switches(int engine, int page) { return page == Live ? muffled(engine) ? NoMuffler : None : page == Spool || page == Whine || page == Bypass ? Alone : page == Lift && garage()[engine].bov != Valve::None ? OtherValve : None; }
    static Slide  slides(int page) { return page == Note || page == Whine ? Clock : page == Turbo || page == Blower ? Apart : Still; }
    // Is only the turbo or the supercharger to be heard? Two pages begin that way.
    static bool alone(int page, bool switched) { return page == Spool || page == Whine ? !switched : page == Bypass && switched; }
    // The valve on the page about lifting off: the factory's, or the other kind.
    static Valve valve(int engine, bool switched) { const Valve v = garage()[engine].bov; return !switched ? v : v == Valve::Flutter ? Valve::BlowOff : Valve::Flutter; }
    static bool pedal(int page) { return page == Idle || page == Live || page == Air || page == Spool || page == Lift || page == Bypass; }      // has it a gas pedal for you?
    static bool pauses(int page) { return page >= Intake && page <= Pipe; }                                              // these can be held still, and turn by themselves
    static int  mic(int page) { return page >= Turbo ? 1 : 0; }                                                          // boost is made under the hood, so that is where you listen
    static inline bool us = false;                                                                                       // psi, pounds and Fahrenheit
    // Your foot, whether the page's switch is on, where your finger has the slider (below 0: nowhere yet), and whether time stands still.
    void press(double gas, bool on, double slide = -1, bool still1 = false) { if (gas > 0.02) yoursNow = true; foot = gas; hand = slide; frozen = still1 && pauses(page); if (switched != on) { switched = on; flip(); } }

    void open(int engine, const double* levels, int at0 = Title) {
        which = engine; const EngineSpec& s = spec(); own = std::make_unique<Host>(); own->select(engine, levels[0], levels[1], levels[2], levels[3]); own->set(P_WATCH, 1); own->set(P_MIC, mic(at0)); own->engine->warmStart(); const double turns = at0 >= Turbo ? steadyRpm(at0) : slow(); own->set(P_HOLD, turns); own->set(P_THROTTLE, 1); own->engine->hold(turns);
        count = static_cast<int>(s.cyl.size()); news.clear(); past.clear(); page = -1; tall = 0; foot = 0; hand = -1; yoursNow = switched = frozen = false; loudest = scaled = 0.3; time = at = 0; load = 0; fed = warm = 0; sized = false; mine = true; wait = heardOnce ? 1 : 0; pace = wait > 0 || at0 >= Turbo ? 1 : 0.02; breath = 48; breathe(8);       // it needs a second to breathe itself in. All at once that was a picture that stood still for up to half a second, so most of it is done while the first pictures are drawn, see step()
        own->inside(mail); measure(mail); film = shots::shot(at0, 0, at0 == Whine, false, s);        // a phone may draw the engine before it draws the page
    }
    // The engine of its own does what the page's switch says, as the one that is heard does.
    void flip() { if (!own || page < Turbo) return; own->set(P_MIC, mic(page)); own->set(P_ALONE, alone(page, switched)); if (page <= Lift) { own->set(P_BOV, static_cast<int>(valve(which, page == Lift && switched))); own->retune(); } }
    void close() { own.reset(); news.clear(); page = -1; }
    // The latest from the engine that is heard: Host::INSIDE numbers. A new one runs in real time for a moment, until its cylinders breathe as they would, and slows down before your eyes and ears.
    void feed(const float* in) { if (static_cast<int>(in[29]) != which) return; heardOnce = true; wait = 0; if (fed <= 0) { warm = page < 0 || slowly(page) ? 0.7 : 0; news.clear(); } fed = 0.5; push(in); mine = false; if (!sized && warm <= 0) { sized = true; measure(in); } }
    // Is it the engine of its own that is drawn? Then the picture has to be made from its snapshot, too.
    bool quiet() const { return mine; }
    void snapshot(float* snap) { if (own) own->snapshot(snap); }

    // Moves on by dt seconds, on a sheet of w by h, as far as the engine goes. draw() is the rest.
    void step(int to, double dt, double w, double h) {
        U = clampd(std::min(w / 560, h / 560), std::min(w, h) < 200 ? 0.85 : 1, 1.6); W = w / U; H = h / U; dt = clampd(dt, 0, 0.1); time += dt; beat = dt;
        if (to != page) {                                               // from real time into slow motion: the throttle opens first, because slowed down it would take minutes, and then you hear and see the engine slow down
            if (slowly(to) && !slowly(page) && page >= 0 && fed > 0) { warm = 0.7; pace = 1; }
            if (page == Title && !slowly(to)) pace = 1;
            lead = page >= Turbo && to >= Turbo && gasNow > 0.3 ? 0 : to == Spool ? 0.8 : 0.3;      // a foot that is down stays down when the page turns, or the blow-off valve would hiss at every turn
            page = to; since = shown = done = clock = 0; rings.clear(); past.clear(); most2 = topTurns = topBoost = let = 0; peakP = 0; rounds = 0; slid = slides(page) == Clock ? page == Whine : 0; yoursNow = switched = frozen = false; hand = -1; foot = 0; flip();
        }
        steer(dt); shown += dt; fed -= dt; wait -= dt; if (!frozen) since += dt;
        if (warm > 0) warm -= dt;
        if (frozen) pace = std::max(Studio::HELD, held * std::exp(-dt * 14));
        held = pace;
        if (fed <= 0 && own) {
            const bool ready = breath <= 0; if (!ready) { own->set(P_PACE, 1); own->set(P_HOLD, hold); own->set(P_THROTTLE, page >= Turbo ? gasNow : hold > 0); breathe(3); } if ((ready && !mine) || (!ready && breath <= 0)) join(); mine = true;
            if (breath <= 0) { own->set(P_PACE, pace); own->set(P_HOLD, hold); own->set(P_THROTTLE, page >= Turbo ? gasNow : hold > 0); if (hold <= 0 && since < dt * 1.5) own->engine->warmStart(); for (double left = clampd(dt * RATE + rest, 0, 4800); ;) { const int n = std::min(1024, static_cast<int>(left)); if (n < 1) { rest = left; break; } own->render(n); left -= n; } own->inside(mail); push(mail); } }
        if (news.empty() && own) { own->inside(mail); push(mail); }
        if (!news.empty()) { follow(dt); count1(); if (page >= Turbo) remember(dt); }
        const double low = foot1(); const double all[STEPS] = {warm > 0 ? 1 : pace, warm > 0 ? page >= Turbo ? steadyRpm(page) : slow() : hold, page <= Title ? 1.0 : 0.0, page >= Turbo ? warm > 0 && page != Spool ? 1 : gasNow : (warm > 0 ? slow() : hold) > 0 || (pedal(page) && foot > 0.02) ? 1.0 : 0.0,
            look(), slid, pauses(page) ? done : -1, 0, 20 * U, w, h - (20 + low) * U}; std::copy(all, all + STEPS, told);
        film = shots::shot(page, shown, slid, switched, spec()); if (!news.empty()) film.v[shots::Shot::AFTER] = after / by(); if (!news.empty()) film.v[shots::Shot::FLAP] = page == Lift ? clampd(let * 1.5, 0, 1) : 1 - clampd(forced(5), 0, 1);
    }
    shots::Shot film;                                                 // what the camera does on this page now

    // What lies over the picture: the names of parts, the ways of the gas, and at the foot the one number and the one curve of the page.
    void draw() {
        v.clear(); if (news.empty()) return;
        ways(); tags(); const double h = foot1(), y = H - h; speed();
        const double x = 8, w = W - 16;
        switch (page) {
            case Title: case Idle: output(x, y, w, h, page == Title ? "" : "the sound you hear, last second"); break;
            case Pipe: pipe(x, y, w, h); break;
            case Note: { const double hz = now[2] / 120 * by() * count * now[24]; const double top0 = value(x, y, w, hz < 9.95 ? fixed(hz, 1) : fixed(hz, 0), "combustions a second", hz < 12 ? "single pulses" : hz < 24 ? "blending together" : "one note"); output(x, y + top0, w, h - top0, ""); break; }
            case Live: output(x, y, w, h, "the sound you hear, last second"); break;
            case Air: { const double top0 = value(x, y, w, pressure(now[19]), "of boost", burns > 0.5 ? "" : "off the gas"); trail(x, y + top0, w, h - top0, &Then::boost, most1()); break; }
            case Spool: { const double top0 = value(x, y, w, fixed(std::round(forced(1) * 60 / 1000) * 1000, 0), "rpm of the turbo", ""); for (const Then& q : past) topTurns = std::max(topTurns, q.turns * 1.05); trail(x, y + top0, w, h - top0, &Then::turns, std::max(1.0, topTurns)); break; }
            case Lift: { const double top0 = value(x, y, w, pressure(now[19]), spec().diesel ? "of boost" : "of boost before the throttle", let > 0.05 ? "valve open" : ""); trail(x, y + top0, w, h - top0, &Then::boost, most1()); break; }
            case Whine: { const double hz = (now[24] < 0.999 ? forced(1) * now[24] : std::round(forced(1))) * spec().rotors.pockets; const double top0 = value(x, y, w, hz < 9.95 ? fixed(hz, 1) : fixed(hz, 0), spec().rotors.type == Rotors::Wheel ? "blades a second" : "pulses a second", hz < 20 ? "one by one" : "the whine"); output(x, y + top0, w, h - top0, ""); break; }
            case Bypass: { most2 = shown < 1.5 && !past.empty() ? past.back().loud : std::max(most2, forced(7)); const double top0 = value(x, y, w, fixed(100 * clampd(forced(7) / std::max(1e-3, most2), 0, 1), 0) + "%", "loudness of the supercharger", spec().rotors.bypass && forced(5) < 0.5 ? spec().bov == Valve::None ? "bypass open" : "off the gas" : ""); trail(x, y + top0, w, h - top0, &Then::loud, std::max(1e-3, most2) * 1.1); break; }
            case Turbo: value(x, y, w, fixed(std::round(forced(1) * 60 / 1000) * 1000, 0), "rpm of both wheels", ""); break;
            case Blower: value(x, y, w, fixed(std::max(1.0, forced(8)), 2), spec().rotors.type == Rotors::Wheel ? "wheel turns per crankshaft turn" : "rotor turns per crankshaft turn", ""); break;
            default: stroke(x, y, w, h); break;
        }
    }

    struct Words { const char *head, *text, *terms, *seen; };
    // What is different in a diesel, a two-stroke, and in every other kind of turbo and supercharger. Where nothing is said here, the words in say() are true for all.
    static void vary(const EngineSpec& s, int page, Words& w) {
        const bool two = s.kind == Kind::TwoStroke, ports = two && !s.uniflow; const Rotors& q = s.rotors; bool chamber = false; for (const PipeSpec& p : s.exhaust) chamber = chamber || (ports && p.part == Part::Chamber);
        switch (page) {
            case Intake:
                if (ports) w = {"Scavenging", "The piston uncovers the [transfer ports]. The fresh charge, squeezed in the crankcase below it, streams up into the cylinder and drives out what is left of the exhaust. A two-stroke does this on every turn.", "transfer ports|Openings in the cylinder wall, fed from the crankcase. The piston itself opens and shuts them, so this engine needs no valves in its head.", "One cylinder, cut open. Blue air streams in through the wall while the piston is at the bottom."};
                else if (two) w = {"Scavenging", "The piston uncovers [intake ports] at the foot of the cylinder. The supercharger blows air in through them, and it sweeps the burned gas up and out past the exhaust valves in the head.", "intake ports|Openings all around the cylinder wall that the piston opens and shuts. Air comes in at the bottom and gas leaves at the top: uniflow scavenging.", "One cylinder, cut open. Blue air streams in at the foot of the cylinder while the piston is at the bottom."};
                else if (s.diesel) { w.text = "The intake valve opens and the piston falls, drawing in a fresh [charge]. In a diesel that is air alone: the fuel comes later. What you hear is the same engine, slowed down along with the picture."; w.terms = "charge|What a cylinder takes in for one combustion. In a diesel that is always as much air as fits, and the amount of fuel sets the power."; }
                else if (s.direct) w.text = "The intake valve opens and the piston falls, drawing in fresh air. An injector sprays fuel straight into the cylinder, and together they are the [charge]. What you hear is the same engine, slowed down along with the picture.";
                break;
            case Compression:
                if (s.diesel) { w.text = "The cylinder is sealed, and the rising piston squeezes the air into the small space above it: %1 to 1 in this engine, its [compression ratio]. That heats the air past %2, hot enough to light diesel fuel without a spark."; w.seen = "The piston rises and the blue air grows dense."; }
                else if (ports) w.text = "The ports are covered again, and the rising piston squeezes the charge into the small space above it. The [compression ratio] is %1 to 1 in this engine. That alone heats the charge past %2, before there is any fire.";
                break;
            case Combustion:
                if (s.diesel) w = {"Combustion", "Just before [top dead center], the injector sprays fuel into the hot air, and it lights by itself: [compression ignition]. The first of it burns almost at once, which is the diesel clatter. Then the gas drives the piston down.", "top dead center|The highest point of the piston's travel. The spray starts a little before it, because the fuel needs a moment to mix and catch fire.\ncompression ignition|Fuel that is lit by the heat of squeezed air. A gasoline engine must avoid it, and calls it knock. A diesel runs on it.", "Fuel is sprayed in and catches fire, and the piston is driven down."};
                else if (two) w.text = "The spark plug fires just before [top dead center]. A flame front sweeps through the charge, the pressure soars, and the piston is driven down. A two-stroke has a power stroke on every turn of the crank.";
                break;
            case Exhaust:
                if (ports) w = {"Exhaust", "The falling piston uncovers the [exhaust port] while there is still pressure in the cylinder, and the gas bursts out: the [blowdown]. It sends a pressure pulse down the pipe, and that pulse is where the sound begins.", "exhaust port|An opening in the cylinder wall, a little higher than the transfer ports, so the burned gas gets out before the fresh charge comes in.\nblowdown|The first rush of exhaust, driven by the pressure left over from combustion. The fresh charge then pushes out the rest.", "Glowing gas rushes out through the wall of the cylinder."};
                else if (two) w.terms = "blowdown|The first rush of exhaust, driven by the pressure left over from combustion. The air from the supercharger then sweeps out the rest.";
                break;
            case Pipe: if (chamber) { w.text = "The pulse runs into the [expansion chamber], and its cones send part of it back. If it returns just in time, it pushes escaping charge back into the cylinder. The revs at which that works are the [powerband]."; w.terms = "expansion chamber|The fat part of a two-stroke's exhaust. Its widening and narrowing cones turn one pulse into a pull and then a push, at the right moment.\npowerband|The range of engine speed that gives the most power. In a two-stroke it is narrow, because one length of pipe fits only one speed."; } break;
            case Note: if (0.9 * s.redline / 120 * static_cast<double>(s.cyl.size()) < 12) w.text = "Each combustion sends one pulse. This engine turns so slowly that you can count them even in real time. In a faster one they crowd together until your ear hears a single note: the [firing frequency]."; break;
            case Turbo: if (s.turbos > 1) w.text = s.turbos > 2 ? "Two wheels share one shaft. Exhaust gas spins the [turbine], the shaft turns the [compressor], and the compressor packs more air into the engine. This one has four of them." : "Two wheels share one shaft. Exhaust gas spins the [turbine], the shaft turns the [compressor], and the compressor packs more air into the engine. This one has two of them."; break;
            case Air: if (s.diesel) w.terms = "boost|How far the intake pressure is above the air outside. At %3 of boost, the engine breathes about twice the air.\nintercooler|A radiator for the intake air, left out of this picture. Cooler air is denser, and it keeps the pistons and the turbine from getting too hot."; break;
            case Spool:
                if (!s.diesel && s.bov == Valve::None) { w.text = "This is the turbo alone. No wheel is perfectly balanced, so it whistles once per turn, over the rush of the air. The real one has an electric motor on its shaft against [turbo lag], the [MGU-H]. Here the exhaust does it alone."; w.terms = "turbo lag|The wait between stepping on the gas and full boost, while the exhaust brings the wheels up to speed.\nMGU-H|Motor generator unit, heat. Formula 1 used it from 2014 to 2025 to spin the turbo up before the exhaust can."; }
                else if (s.vanes) { w.text = "This is the turbo alone. No wheel is perfectly balanced, so it whistles once per turn, over the rush of the air. Getting up to speed takes a moment, the [turbo lag]. Then its [variable vanes] open and hold the boost."; w.terms = "turbo lag|The wait between stepping on the gas and full boost, while the exhaust brings the wheels up to speed.\nvariable vanes|A ring of vanes around the turbine. Nearly shut, they speed up a thin stream of exhaust; opened, they let a strong one pass."; }
                break;
            case Lift:
                if (s.diesel) { w = {"Lift off the gas", "A diesel has no [throttle] to slam shut. Lift, and only the fuel stops. The boost is never trapped: it flows on through the engine and fades as the turbo slows down. No valve, no pshh, only a falling whistle.", "throttle|The flap that governs a gasoline engine by letting in less air. A diesel breathes freely at all times, and the amount of fuel sets the power.", "The pipe from the compressor to the engine, with no throttle in it."}; }
                else if (s.bov == Valve::None) w = {"Lift off the gas", "The throttle shuts, but there is no pshh. This Formula 1 engine has a motor-generator on the shaft of its turbo, the [MGU-H]. It can brake the wheels and turn their speed into electricity, so the boost needs no way out.", "MGU-H|Motor generator unit, heat. Formula 1 used it from 2014 to 2025. It also spins the turbo up before the exhaust can, which gets rid of the lag.", "The pipe from the compressor to the throttle."};
                else if (s.bov == Valve::Flutter) w.text = "The throttle shuts, but the turbo spins on, and its boost has nowhere to go. A [diverter valve] should let it out in one pshh. The one on this engine opens and shuts again and again, and you hear [flutter].";
                else if (s.vents) { w.text = "The throttle shuts, but the turbo spins on, and its boost has nowhere to go. A [blow-off valve] lets it out: pshh. Let that valve chatter, and you hear [flutter]."; w.terms = "blow-off valve|It vents the trapped boost to the open air, for all to hear. A diverter valve does the same job but sends it back to the intake, which is quieter.\nflutter|If the valve is too stiff to stay open, the pressure falls in bursts, and air stutters back through the compressor. Tuners call that compressor surge."; }
                break;
            case Blower:
                if (s.uniflow) w.text = "Without its supercharger, a two-stroke diesel could not breathe at all. This is a [Roots] type: two rotors carry air around inside the housing, driven by gears from the crankshaft. The power that takes is the [parasitic loss].";
                else if (q.type == Rotors::Screw) { w.text = "It does a turbo's job, but %5 from the crankshaft. This is a [twin-screw] type: two rotors turn into each other like screws and squeeze the air between them. There is no lag, but there is [parasitic loss]."; w.terms = "twin-screw|Each pocket of air moves along the rotors and shrinks on the way. The air is compressed inside, which heats it less than a Roots type does.\nparasitic loss|Power the engine spends on driving what is attached to it. At full boost, a supercharger takes back a good share of the power it adds."; }
                else if (q.type == Rotors::Wheel) w = {"Inside a supercharger", "It does a turbo's job, but %5 from the crankshaft. This is a [centrifugal] type: one wheel, like the compressor of a turbo, flings the air outward. There is no turbo lag, but there is [parasitic loss].", "centrifugal|Its wheel turns many times faster than the engine. Twice the speed makes about four times the pressure, so most of the boost comes at high revs.\nparasitic loss|Power the engine spends on driving what is attached to it. At full boost, a supercharger takes back a good share of the power it adds.", "A centrifugal supercharger: a wheel with blades in a snail-shaped housing."};
                if (q.type == Rotors::Wheel && q.stages > 1) w.text = "It does a turbo's job, but %5 from the crankshaft. This is a [centrifugal] type: a wheel flings the air outward. The real one has a second wheel to squeeze it again. There is no lag, but there is [parasitic loss].";
                break;
            case Whine:
                if (q.type == Rotors::Screw) w.text = "Each pocket of air opens to the engine side with a jolt, because the pressure in it is never quite the same as there: one pulse, %4 per turn. Slide the clock up, and they become the whine, at the [lobe-pass frequency].";
                else if (q.type == Rotors::Wheel) w = {"Why it whines", "Each blade gives the air a push as it sweeps past, and there are %4 of them. Slide the clock up, and the pushes become a whine, at the [blade-pass frequency].", "blade-pass frequency|Pushes per second: the speed of the wheel times its blades. Gears tie the wheel to the crankshaft, so the pitch follows the engine exactly.", "The wheel of the supercharger, seen from the side the air comes from."};
                break;
            case Bypass:
                if (s.uniflow) w = {"It never hushes", "This engine has no throttle, and it needs the [scavenging air] on every turn, with your foot down or not. So the rotors always work, and the whine never goes away: lifting only softens it, and it falls as the engine slows down.", "scavenging air|The air that sweeps the burned gas out of a two-stroke. An engine without an exhaust stroke depends on it.", "The supercharger, which works all the time."};
                else if (q.type == Rotors::Wheel && s.bov != Valve::None) w = {"Lift, and it chirps", "Gears keep the wheel spinning, but the throttle is shut, and the boost has nowhere to go. A [blow-off valve] lets it out in quick puffs: that is the chirp. With no air to push, the whine fades.", "blow-off valve|A valve between the supercharger and the throttle. It opens when you lift, and vents the pressure that would otherwise be trapped.", "The supercharger and the valve that lets its pressure out."};
                else if (q.type == Rotors::Wheel) w = {"Lift, and it hushes", "Gears keep the wheel spinning as long as the engine turns. But with the [throttle] shut there is hardly any air for it to push. The boost is gone, and the whine fades with it.", "throttle|The flap that sets how much air the engine gets, and with it the power. Your foot moves it.", "The supercharger, with its wheel still turning."};
                else if (q.electric) w.text = "The rotors stop only when the engine does. But off the gas, the engine computer opens a [bypass valve], and the air just circulates. With no boost to burst back into the pockets, the whine fades.";
                else if (!q.bypass) w = {"Lift, and it hushes", "The rotors stop only when the engine does. But here the air passes the throttle first: a [draw-through] layout. Off the gas, the pockets come around almost empty. With no boost to burst back into them, the whine fades.", "draw-through|The throttle sits ahead of the supercharger, so shutting it starves the rotors. There is no boost to get rid of, and no bypass valve is needed.", "The supercharger, with the throttle at its inlet."};
                break;
            default: break;
        }
    }

    static std::string say(int engine, int page, int what) {
        static const Words all[PAGES] = {
            {"No recordings.\nJust physics.", "Nothing here was recorded. Manifold simulates the gas dynamics of a running engine, in 96,000 steps a second, and the sound is worked out from that alone.", "", "An engine flies together out of its parts."},
            {"You are hearing math", "Your device computes this sound as you listen, from the pressure, temperature and flow in every cylinder and pipe. Step on the gas, and it answers. Then slow it down and look inside.", "", "The engine is running."},
            {"Intake", "The intake valve opens and the piston falls, drawing in a fresh [charge] of air and fuel. What you hear is the same engine, slowed down along with the picture.", "charge|The air and fuel a cylinder takes in for one combustion. The more of it there is, the harder the piston is pushed.", "One cylinder, cut open. Blue air streams in past the open intake valve as the piston goes down."},
            {"Compression", "Both valves are shut, and the rising piston squeezes the charge into the small space above it. The [compression ratio] says how far: %1 to 1 in this engine. That alone heats the charge past %2, before there is any fire.", "compression ratio|The volume of the cylinder with the piston at the bottom, divided by the volume left at the top. A higher ratio gets more work out of the same fuel.", "The piston rises and the blue charge grows dense."},
            {"Combustion", "The spark plug fires just before [top dead center]. A flame front sweeps through the charge, the pressure soars, and the piston is driven down. This is the power stroke.", "top dead center|The highest point of the piston's travel. The spark comes a little before it, because the flame needs time to spread.", "A violet spark, then a flame that fills the cylinder and pushes the piston down."},
            {"Exhaust", "The exhaust valve opens while the cylinder is still under pressure, and the gas bursts out: the [blowdown]. It sends a pressure pulse down the pipe, and that pulse is where the sound begins.", "blowdown|The first rush of exhaust, driven by the pressure left over from combustion. The rising piston then pushes out the rest.", "Glowing gas rushes out past the open exhaust valve."},
            {"Shaped by the exhaust", "The pulse travels at the speed of sound. Wherever the pipe's [cross-section] changes, and at its open end, part of it is reflected. No two exhausts reflect alike, so every engine has its own voice.", "cross-section|The area of the pipe's opening, seen end-on. Where it suddenly changes, a pulse splits: part of it goes on, and part turns back.", "The exhaust from the engine to the tailpipe, and a pulse that runs through it."},
            {"Pulses become a note", "Each combustion sends one pulse. Slide the clock from slow motion to real time, and the pulses crowd together until your ear stops counting them and hears one note: the [firing frequency].", "firing frequency|How many combustions there are in a second. A four-stroke with four cylinders at 3,000 rpm fires 100 times a second, so its main note is at 100 Hz.", "The whole engine, running faster and faster."},
            {"Now change the engine", "Hold the gas and take the muffler off. No sound file is swapped, because there is none. The pipe has changed, so the [standing waves] in it have changed, and so has the sound.", "standing waves|Pulses going out meet reflections coming back. At some pitches they add up, at others they cancel. That pattern is the voice of an exhaust.", "The engine and its exhaust. The muffler slides off when you remove it."},
            {"Inside a turbo", "Two wheels share one shaft. Exhaust gas spins the [turbine], the shaft turns the [compressor], and the compressor packs more air into the engine.", "turbine|The wheel in the path of the exhaust. It turns heat and pressure that would be lost through the tailpipe into power at the shaft.\ncompressor|A wheel that flings air outward at great speed. The snail-shaped housing around it, the volute, helps to slow that air down, and its speed turns into pressure.", "A turbocharger comes apart along its shaft: compressor housing, compressor wheel, center housing, turbine wheel, turbine housing."},
            {"More air, more power", "The compressor lifts the intake pressure above that of the air around you: [boost]. Squeezing heats the air, so an [intercooler] cools it on the way. Denser air can burn more fuel, and that makes more power.", "boost|How far the intake pressure is above the air outside. At %3 of boost, the engine breathes about twice the air.\nintercooler|A radiator for the intake air, left out of this picture. Cooler air is denser, and it helps to keep the charge from igniting too early, which is knock.", "Blue air runs through the compressor to the engine, and hot exhaust through the turbine to the tailpipe."},
            {"Why it whistles", "This is the turbo alone. No wheel is perfectly balanced, so it whistles once per turn, over the rush of the air. Getting up to speed takes a moment, the [turbo lag]. Then the [wastegate] opens and holds the boost.", "turbo lag|The wait between stepping on the gas and full boost, while the exhaust brings the wheels up to speed.\nwastegate|A valve that lets exhaust bypass the turbine once the boost is where it should be. Without it, the turbo would keep speeding up.", "A look into the mouth of the compressor, where its wheel spins."},
            {"Lift off the gas", "The throttle shuts, but the turbo spins on, and its boost has nowhere to go. A [diverter valve] lets it out: pshh. Let that valve chatter, and you hear [flutter].", "diverter valve|It sends the trapped boost back to the intake. A blow-off valve does the same job but vents it to the open air, which is louder.\nflutter|If the valve is too stiff to stay open, the pressure falls in bursts, and air stutters back through the compressor. Tuners call that compressor surge.", "The pipe from the compressor to the throttle, with the valve that lets the pressure out."},
            {"Inside a supercharger", "It does a turbo's job, but %5 from the crankshaft. This is a [Roots] type: two rotors carry air around inside the housing. With no exhaust to wait for there is no lag, but there is [parasitic loss].", "Roots|Its rotors carry air in pockets and don't squeeze it. The pressure builds past the outlet, because they deliver more than the engine can swallow.\nparasitic loss|Power the engine spends on driving what is attached to it. At full boost, a supercharger takes back a good share of the power it adds.", "A supercharger comes apart: its drive, the timing gears, two rotors and the housing."},
            {"Why it whines", "As each pocket of air opens to the engine side, the boost there bursts back into it: one pulse, %4 per turn. Slide the clock up, and the pulses become the whine, at the [lobe-pass frequency].", "lobe-pass frequency|Pulses per second: the speed of the rotors times the pockets in each turn. The crankshaft drives them, so the pitch follows the engine exactly.", "The ends of the two rotors, as their lobes turn into each other."},
            {"Lift, and it hushes", "The rotors stop only when the engine does. But off the gas, vacuum opens a [bypass valve], and the air just circulates. With no boost to burst back into the pockets, the whine fades.", "bypass valve|A flap between the outlet and the inlet of the supercharger. Open, it lets the pressure go, and the rotors turn almost for free.", "The supercharger and the pipe that leads around it."}};
        static const char* const chapters[] = {"Start", "Four strokes", "The note", "Turbo", "Supercharger"};
        if (page < 0 || page >= PAGES) return "";
        const EngineSpec& s = garage()[engine]; const int c = chapter(page), from = first(c); Words w = all[page]; vary(s, page, w); if (page == Live && !muffled(engine)) w.head = "Now step on the gas"; const bool two = s.kind == Kind::TwoStroke;
        // How hot the squeezed charge gets, rounded down to something that is easy to read.
        const double hot1 = 330 * std::pow(s.compression, 0.31) - 273, warm1 = us ? std::floor((hot1 * 1.8 + 32) / 100) * 100 : std::floor(hot1 / 50) * 50;
        const auto fill = [&](std::string t) { const std::string with[] = {fixed(s.compression, s.compression == std::floor(s.compression) ? 0 : 1), fixed(warm1, 0) + (us ? "\xC2\xA0\xC2\xB0" "F" : "\xC2\xA0\xC2\xB0" "C"), us ? "14.7 psi" : "1 bar", std::to_string(s.rotors.pockets), s.geared || s.rotors.type == Rotors::Wheel ? "it is driven by gears" : "it is driven by a belt"}; for (size_t i = 0; i < 5; ++i) { const size_t at0 = t.find("%" + std::to_string(i + 1)); if (at0 != std::string::npos) t.replace(at0, 2, with[i]); } return t; };
        switch (what) {
            case Head: return w.head; case Text: return fill(w.text); case Terms: return fill(w.terms); case Seen: return w.seen; case Chapter: return c == 1 && two ? "Two strokes" : chapters[c];
            case Small: return page <= Idle ? chapters[0] : c == 1 ? (two ? "Step " : "Stroke ") + std::to_string(page - Title - 1) + " of 4" : std::string(chapters[c]) + " " + std::to_string(page - from + 1) + " of " + std::to_string(first(c + 1) - from);
            case Button: return page == Title ? "Start the engine" : page == Idle ? "Slow it down" : page == Live ? "Next: turbos" : page == Bypass ? "Start driving" : "Next";
            case Other: return page == Live ? "Hold the gas. More air and fuel burn, the pressure rises, the engine speeds up, and the sound follows. All of it is worked out as you listen." : "";      // with nothing to take off
            case Leave: return page == Live || (page >= Turbo && page < Bypass) ? "Start driving" : "";
            case Off: case On: { const bool on = what == On, flutters = s.bov == Valve::Flutter; switch (page) { case Live: return on ? "Put it back" : "Remove muffler"; case Spool: return on ? "Turbo only" : "Add the engine"; case Whine: return on ? "Supercharger only" : "Add the engine"; case Bypass: return on ? "Add the engine" : "Supercharger only"; case Lift: return on == flutters ? "Let it flutter" : "Clean blow-off"; default: return ""; } }
            case From: return slides(page) == Clock ? "Slow motion" : slides(page) == Apart ? "Together" : ""; case To: return slides(page) == Clock ? "Real time" : slides(page) == Apart ? "Apart" : "";
            default: return "";
        }
    }

private:
    static constexpr int N = Host::INSIDE; static constexpr double STILL = 0.001;      // as slow as slow motion goes
    struct Pt { double x, y; };
    std::unique_ptr<Host> own; std::vector<std::array<float, N>> news; float mail[N]{}; std::array<float, N> now{};
    int which = 0, page = -1, count = 4, rounds = 0; double W = 0, H = 0, U = 1, time = 0, beat = 0, since = 0, shown = 0, fed = 0, rest = 0, at = 0, after = 0, was = 0, moved = 0, warm = 0, pace = 1, held = 1, hold = 0, load = 0, near = 1, full = 60, tall = 0, hand = -1, slid = 0, done = 0, clock = 0, peakP = 0, lead = 0; bool frozen = false;      // since: seconds on this page, without those it was held still; shown: with them. clock: seconds since the slider reached real time
    const EngineSpec& spec() const { return garage()[which]; }
    double by() const { return spec().kind == Kind::TwoStroke ? 2 : 1; }      // a two-stroke does it all in one turn. Its degrees count twice, so that a cycle is 720 for all, see Engine::times()
    static bool slowly(int p) { return p == Title || (p >= Intake && p <= Note); }
    static double mix(double a, double b, double t) { return a + (b - a) * t; }
    static double mod(double a, double m) { a = std::fmod(a, m); return a < 0 ? a + m : a; }
    static std::string pressure(double bar) { return us ? fixed(bar * 14.5038, 0) + " psi" : fixed(bar, bar < 9.95 ? 1 : 0) + " bar"; }
    // Boost is heard in motion, as in a car: on these pages the revs climb while there is a foot on the gas and fall when it lifts, between these two. At one speed a whistle and a whine are just a beep.
    // An engine that turns to fourteen thousand has to turn faster for it, and none can be held below its idle.
    double tall1() const { return std::max(1.0, spec().redline / 7500); }
    double steadyRpm(int p) const { return std::min(std::max(1.15 * spec().idle, tall1() * (p <= Spool ? 1900.0 : p == Lift ? 2600.0 : p == Blower ? 1600.0 : p == Whine ? 1500.0 : 2400.0)), 0.4 * spec().redline); }
    double highRpm(int p) const { return std::min(tall1() * (p < Spool ? 4000.0 : p == Spool ? 4200.0 : p == Lift ? 4400.0 : p == Blower ? 4200.0 : p == Whine ? 6000.0 : 5200.0), 0.85 * spec().redline); }
    void drive(double dt, double up) {
        const double low = steadyRpm(page), high = highRpm(page); if (hold <= 0) hold = clampd(now[2], low, high); if (gasNow > 0.05 && hold < high) hold = std::min(high, hold + (high - low) / up * gasNow * dt); else { const double to = gasNow > 0.05 ? high : low; hold += (to - hold) * (1 - std::exp(-dt / 0.9)); }
    }
    double look() const { return page == Turbo || page == Air ? 1 / 400.0 : page == Blower ? 1 / 300.0 : pace; }         // how slow the picture is: three pages show the parts as a timing light would, while the sound stays as it is
    double slow() const { return std::min(1500.0, 0.9 * spec().redline); }
    double noteFrom() const { return std::min(std::max(slow(), 1.15 * spec().idle), 0.9 * spec().redline); }      // the page that ends in real time
    double fast() const { return std::min(std::max(3000.0, 1.5 * noteFrom()), 0.9 * spec().redline); }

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
        const double speed = (a[2] + b[2]) * 3 * by(), turns = std::round((speed * span - (b[4] - a[4])) / 720); was = after; after = mod(a[4] + (b[4] - a[4] + turns * 720) * t, 720); moved = mod(after - was, 720); if (moved > 700) moved = 0;
        if (t < 1 && b[10] < a[10]) for (int i : {9, 10, 11, 12, 13, 14}) now[i] = t < 0.5 ? a[i] : b[i];                         // a new charge: nothing in between
        // What was played runs on evenly, a little behind the news.
        std::copy(z.begin() + Host::HIST_AT, z.end(), now.begin() + Host::HIST_AT); now[28] = z[28]; { const auto off2 = [&](double x) { double d = std::fmod(z[28] - x, 65536); return d < -32768 ? d + 65536 : d > 32768 ? d - 65536 : d; }; heardTo += dt * 500; const double d = off2(heardTo) - 14; if (std::fabs(d) > 60) heardTo += d; else heardTo += d * (1 - std::exp(-dt * 3)); }
        load += (now[22] - load) * (1 - std::exp(-dt * 6));
    }
    double heardTo = 0;
    double scope(int row, double a) const { const double f = mod(a, 720) / 720 * Engine::SCOPE - 0.5; const int i = static_cast<int>(std::floor(f)); const auto g = [&](int k) { return static_cast<double>(now[Host::SCOPE_AT + row * Engine::SCOPE + (k + Engine::SCOPE) % Engine::SCOPE]); }; return mix(g(i), g(i + 1), f - i); }
    bool passed(double a) const { return moved > 0 && moved < 200 && mod(a - was, 720) < moved; }
    // The part of the cycle a page is about, in degrees after cylinder 1 has fired.
    void about(double& from, double& to) const {
        const Engine::Times t = Engine::times(spec()); const bool two = by() > 1; switch (page) {
            case Title: from = 340; to = 1000; break; case Intake: from = t.ivo - 6; to = t.ivc + 4; break; case Compression: from = (two ? t.evc : t.ivc) - 12; to = 700; break;
            case Combustion: from = mod(now[12], 720) - 10; to = 720 + t.evo; break; case Exhaust: from = t.evo - 10; to = two ? t.ivo + 90 : t.evc; break; default: from = t.evo - 16; to = two ? t.evo + 360 : 420; break;
        }
    }
    // A page that turns by itself is over once its part of the cycle was seen twice, and never before there was time to read.
    void count1() {
        if (!pauses(page) || frozen || warm > 0 || wait > 0) return;
        double from, to; about(from, to); if (since > 1 && passed(mod(to, 720))) ++rounds;
        const double x = mod(after - from, 720) / (to - from); done = std::max(done, std::min(since / 11, (rounds + (x < 1 ? x : 0)) / 2.0)); done = std::min(done, 1.0);
    }

    // How slow, and how fast it turns. Each page takes its time over its own part of the cycle, and hurries through the rest.
    void steer(double dt) {
        const bool coming = warm > 0 || wait > 0; if (coming) since = 0; near = 1;
        const auto time1 = [&](double from, double seconds) { return smooth01((since - from) / seconds); };
        // Where the slider is: in your hand, or on its own way until you take it.
        const double slowest = page == Whine ? clampd(19 / (steadyRpm(page) / 60 * std::max(0.5, spec().rotors.ratio) * spec().rotors.pockets), 1 / 200.0, 1 / 8.0) : slow() / noteFrom() / 25; if (hand >= 0) slid = hand; else if (page == Note) slid = clampd((since - 3.5) / 7, 0, 1); else if (page == Whine) slid = 1 - time1(1.0, 1.8) + time1(4.2, 5.0); else if (slides(page) == Apart) slid = time1(3.0, 1.8) - time1(9.0, 1.6);
        clock = slides(page) == Clock && slid > 0.999 && since > 3 ? clock + dt : 0;
        const auto glide = [&](double want) { const double k = 1 - std::exp(-dt * 12); pace = std::exp(mix(std::log(std::max(pace, STILL)), std::log(want), k)); if (want >= 1 && pace > 0.98) pace = 1; };
        switch (page) {
            case Title: case Intake: case Compression: case Combustion: case Exhaust: case Pipe: break;
            case Note: { const double t = clampd((clock - 2) / 3, 0, 1); hold = noteFrom() * std::pow(fast() / noteFrom(), t); if (coming) pace = 1; else glide(std::exp(std::log(slowest) * (1 - slid))); return; }
            // Boost: in real time, with a foot on the gas that comes and goes until yours takes over.
            case Whine: { gasNow = 1; const double low = steadyRpm(page), to = low * std::pow(highRpm(page) / low, 0.5 - 0.5 * std::cos(PI * std::min(clock / 4.0, 1 + mod(clock - 4, 9) / 4.5))); if (hold <= 0) hold = low; hold += (to - hold) * (1 - std::exp(-dt / 0.15)); if (coming) pace = 1; else glide(std::exp(std::log(slowest) * (1 - slid))); return; }
            case Turbo: case Air: case Blower: case Spool: case Lift: case Bypass: { quicken(dt); const bool calm = look() < 0.1; const double on = calm ? 5.0 : page == Spool ? 4.0 : 2.6, off = calm || page == Spool ? 2.4 : 2.6, t = mod(since - lead, on + off); gasNow = yoursNow ? foot : since < lead || t > on ? 0 : calm ? 0.8 : 1; drive(dt, on); return; }
            default: quicken(dt); hold = 0; return;
        }
        double from, to; about(from, to); const double quick = page == Title ? 170 : 620, rate = page == Title ? 100 : page == Intake ? 74 : page == Compression ? 46 : page == Combustion ? after > 640 || after < 42 ? 18 : 18 + 40 * smooth01((after - 42) / 40) : page == Exhaust ? 48 : 36;      // degrees of the crank a second, on the screen
        const double x = mod(after - from, 720), len = to - from, in = x < len ? 1 : std::max(clampd(1 - (720 - x) / 130, 0, 1), clampd(1 - (x - len) / 40, 0, 1)); hold = slow(); near = page == Title ? 1 : smooth01((in - 0.55) / 0.35);      // brakes early: the news is a little late
        const double want = clampd(mix(quick, rate, in) / (6 * hold), 0.002, 1); if (coming) { pace = 1; return; } if (pace > 0.1) pace = std::max(want, pace * std::exp(-dt * 4)); else pace += (want - pace) * (1 - std::exp(-dt * 14));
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
    static std::string fixed(double x, int d) { char t[40]; std::snprintf(t, sizeof t, "%.*f", d, x); std::string s = t; const size_t dot = s.find('.'); for (int i = static_cast<int>(dot == std::string::npos ? s.size() : dot) - 3; i > (x < 0 ? 1 : 0); i -= 3) s.insert(i, ","); return s; }
    static double area(const EngineSpec& s) { const double one = s.liters * 1000 / static_cast<double>(s.cyl.size()), bore = std::cbrt(4 * one * s.boreStroke / PI); return PI / 4 * bore * bore; }      // of a piston, in cm2

    // How high the foot of the page is: what is written and drawn below the engine. The two pages with parts have only a number there.
    double foot1() const { return page == Turbo || page == Blower ? 44 : page == Title ? clampd(H * 0.14, 34, 80) : page == Pipe ? clampd(H * 0.24, 66, 130) : clampd(H * 0.28, 74, 176); }
    double ease(double a) const { return 1 - std::exp(-beat * a); }
    double most1() { for (const Then& q : past) topBoost = std::max(topBoost, q.boost); return std::max({0.3, spec().boostBar, topBoost}) * 1.1; }
    // The one number of a page, large, and what it is. Behind it, at the other end, a word that comes and goes. Returns how high that is.
    double value(double x, double y, double w, const std::string& number, const std::string& name, const std::string& now1) {
        const double big = clampd(w * 0.055, 20, 30), Y = y + big * 0.82; words(number, x, Y, big, -1, CHALK); double at0 = x + 9; for (char c : number) at0 += big * (c == '.' || c == ',' || c == ' ' ? 0.24 : c == '%' ? 0.86 : 0.54); words(name, at0, Y, 13, -1, SOFT); if (!now1.empty() && w > 330 && at0 - x + 6.4 * static_cast<double>(name.size() + now1.size()) + 14 < w) words(now1, x + w, Y, 13, 1, QUIET); return big + 8;
    }

    // ---- over the engine: names of its parts, and the ways of the gas ---------------------------------------------------------
    // The names stand at the edge, each at the height of its part, and only a thin line goes there. They come once the camera has arrived.
    void tags() {
        struct Name { std::string t; Pt p; double a, y; bool left; }; std::vector<Name> all; std::vector<double> xs; for (int i = 0; i < TAGS; ++i) if (const float* p = places + i * 3; p[0] != 0 || p[1] != 0) xs.push_back(p[0] / U); std::sort(xs.begin(), xs.end()); const size_t many = xs.size(); const double mean = many > 1 ? (xs[many / 2] + xs[(many - 1) / 2]) / 2 : W / 2;
        for (int i = 0; i < TAGS; ++i) {                                // which side it stands on is settled when it comes, and when another name follows it is gone before that comes
            Tag& t = shownTags[i]; const float* p = places + i * 3; const bool same = t.t == film.tags[i], on = same && t.t && p[2] > 0.5f; t.a += ((on ? 1 : 0) - t.a) * (1 - std::exp(-beat * (on ? 7 : 12))); if (on) { if (t.a < 0.15) t.left = p[0] / U < mean; t.p = {p[0] / U, p[1] / U}; } if (!same && t.a < 0.04) { t.t = film.tags[i]; t.a = 0; }
            if (t.a > 0.02 && t.t) all.push_back({t.t, t.p, t.a, 0, t.left});
        }
        const double low = 40, high = H - foot1() - 14; std::sort(all.begin(), all.end(), [](const Name& a, const Name& b) { return a.p.y < b.p.y; });
        for (const bool left : {true, false}) {
            double last = low - 24; std::vector<Name*> side; for (Name& n : all) if (n.left == left) { n.y = std::max(last + 24, clampd(n.p.y - 26, low, high)); last = n.y; side.push_back(&n); }
            for (double top0 = high; !side.empty(); side.pop_back(), top0 -= 24) side.back()->y = std::min(side.back()->y, top0);      // and back up, if they ran out at the foot
        }
        for (const Name& n : all) { const double wide = 6.9 * static_cast<double>(n.t.size()) + 10, x = n.left ? 8 : W - 8 - wide, end = n.left ? x + wide : x; line({{end, n.y - 4}, n.p}, 1.2, SOFT, 0.7 * n.a); disc(n.p.x, n.p.y, 2.6, CHALK, n.a); box(x, n.y - 16, wide, 23, FLOOR, 0.8 * n.a); words(n.t, x + 5, n.y, 13, -1, CHALK, n.a); }
    }
    struct Tag { const char* t = nullptr; Pt p{0, 0}; double a = 0; bool left = true; } shownTags[TAGS];
    // Specks show which way the gas goes and how much of it: blue air to the engine, glowing exhaust from it.
    void ways() {
        for (int q = 0; q < WAYS; ++q) {
            const float* p = places + TAGS * 3 + q * (POINTS * 2 + 1); if (p[POINTS * 2] < 0.02f || page < Turbo) continue; std::vector<Pt> o; for (int i = 0; i < POINTS; ++i) o.push_back({p[i * 2] / U, p[i * 2 + 1] / U}); const Way way = lay(o); if (way.len() < 20) continue;
            const bool fire1 = q == 1 && page < Lift; const double heat = 0.55 + 0.25 * clampd(now[18], 0, 1); stream(way, way.len() / 11, (fire1 ? fireAt : airAt) * way.len() * 0.35, 6, [&](double s) { return fire1 ? hot(heat - 0.22 * s / way.len()) : COLD; }, clampd(0.35 + share(), 0, 0.95) * p[POINTS * 2], q * 3.0);
        }
    }

    // ---- one of the four strokes -------------------------------------------------------------------------------------------------
    // The pressure in the cylinder over the whole cycle, with this stroke's part of it lit and a dot where the piston in the picture is.
    void stroke(double x, double y, double w, double h) {
        const EngineSpec& s = spec(); const Engine::Times t = Engine::times(s); const bool two = by() > 1; const double P = now[5], start = mod(now[12], 720); if (page == Combustion) { if (after > 60 && after < 640) { if (after < 90 && P > 0) peakP = std::max(peakP, 0.0); } else peakP = after > 640 && after < 690 ? 0 : std::max(peakP, P); }
        const double top0 = value(x, y, w, pressure(P), "in the cylinder", page == Combustion && peakP > 8 ? force(peakP * area(s)) + " on the piston at the peak" : "");
        const double from = page == Intake ? t.ivo : page == Compression ? two ? t.evc : t.ivc : page == Combustion ? start : t.evo, to = page == Intake ? t.ivc : page == Compression ? start : page == Combustion ? 720 + t.evo : t.evc; const double cy = y + top0, ch = h - top0 - 20; if (ch < 14) return;
        // A four-stroke has a quarter of it for each. In a two-stroke they overlap: the burned gas is still leaving while the fresh air comes in.
        const double at0 = two ? t.ivo : 360; const std::vector<double> marks = two ? std::vector<double>{0, (t.evc - at0) / 720, (start - at0) / 720, (720 + t.evo - at0) / 720, 1} : std::vector<double>{0, 0.25, 0.5, 0.75, 1}; curve(0, x, cy, w, ch, 0, from, to, at0, marks);
        const char* const strokes[] = {two ? "Scavenging" : "Intake", "Compression", "Combustion", "Exhaust"}; for (int i = 0; i < 4; ++i) { const bool end = two && i == 3; words(strokes[i], end ? x + w : x + w * (marks[i] + marks[i + 1]) / 2, cy + ch + 15, w < (two ? 460 : 330) ? 11 : 12.5, end ? 1 : 0, i == page - Intake ? CHALK : QUIET); }
    }
    static std::string force(double barCm2) { return us ? fixed(std::round(barCm2 * 1.0197 * 2.2046 / 100) * 100, 0) + " lb" : fixed(std::round(barCm2 * 1.0197 / 50) * 50, 0) + " kg"; }
    // One of the curves the simulation keeps of a whole cycle. under: how much of its height is for what is below nothing. Left is shift, where the air comes in, so a cycle reads from air to exhaust.
    void curve(int row, double x, double y, double w, double h, double under, double from, double to, double shift, const std::vector<double>& marks) {
        double top1 = 1e-6; for (int i = 0; i < Engine::SCOPE; ++i) top1 = std::max(top1, std::fabs(static_cast<double>(now[Host::SCOPE_AT + row * Engine::SCOPE + i]))); double& m = peak[row]; m = m <= 0 || std::fabs(std::log(m / top1)) > 3 ? top1 : m + (top1 - m) * ease(top1 > m ? 26 : 1.8); if (!row) tall = std::max(tall, m * 1.08); const double M = row ? std::max(m * 1.06, 1e-9) : std::max(full, tall);
        const double base = y + h * (1 - under); const auto Y = [&](double q) { return base - clampd(q / M, under > 0 ? -under / (1 - under) : 0, 1) * h * (1 - under); }; constexpr int n = 180;
        for (const double q : marks) box(x + w * q - 0.5, y, 1, h, RULE, 0.5);
        box(x, base, w, 1, RULE, 0.8);
        std::vector<Pt> line0; std::vector<std::vector<Pt>> lits; bool on0 = false; for (int i = 0; i <= n; ++i) {
            const double a = i * 720.0 / n + shift, X = x + w * i / n, q = Y(scope(row, i == n ? a - 1 : a)); line0.push_back({X, q}); const double b = i == n ? mod(shift - 0.1, 720) : mod(a, 720); const bool in = to - from < 719 && (to <= 720 ? b >= from && b < to : b >= from || b <= to - 720); if (in && !on0) lits.emplace_back(); if (in) lits.back().push_back({X, q}); on0 = in;
        }
        line(line0, to - from < 719 ? 1.6 : 2, to - from < 719 ? QUIET : row == 4 ? CHALK : row ? CHALK : hot(0.72), 0.95);
        for (const std::vector<Pt>& lit : lits) if (lit.size() > 2) {      // a stroke that runs over the edge is lit at both ends
            std::vector<Pt> s = lit; const bool cold = page == Intake; const Rgb c = cold ? COLD : page == Compression ? CHALK : hot(0.70); s.push_back({lit.back().x, base}); s.push_back({lit.front().x, base}); shape(s, c, 0.22); line(lit, 2.8, c); }
        const double here = mod(after - shift, 720) / 720, X = x + w * here, q = Y(row ? scope(row, after) : pace < 0.2 ? now[5] : scope(0, after)); if (pace < 0.2) { box(X - 0.5, y, 1, h, CHALK, 0.25); disc(X, q, 4.5, CHALK); }
    }
    double peak[5]{};

    // ---- what goes to the speakers: the last second of it, as it was -------------------------------------------------------------------
    // One scale for the whole walk. It only ever grows, so louder always looks louder.
    double loudest = 0.3, scaled = 0.3;
    void output(double x, double y, double w, double h, const std::string& name) {
        const double top1 = h > 28 ? 13 : 0, mid = y + top1 + (h - top1) / 2, half = (h - top1) / 2 - 1; loudest *= std::exp(-beat / 1.5); for (int i = 0; i < Host::HIST * 2; ++i) loudest = std::max(loudest, std::fabs(static_cast<double>(now[Host::HIST_AT + i]))); scaled += (loudest * 1.04 - scaled) * ease(5); const double gain = 1 / std::max(scaled, 0.003); words(name, x, y + 9, 12, -1, SOFT); if (page == Title) { line({{x, mid}, {x + w, mid}}, 2, CHALK, 0.8); return; }
        const int n = Host::HIST - 24, first = static_cast<int>(std::floor(heardTo)) - n; const double slip = heardTo - std::floor(heardTo), dx = w / n; const int newest = static_cast<int>(now[28]); std::vector<Pt> up, low; int join = std::max(1, static_cast<int>(std::ceil(1.2 / dx)));
        for (int i = 0; i < n; i += join) {
            float lo = 9, hi = -9; for (int j = 0; j < join; ++j) { int back = newest - (first + i + j); back = ((back % 65536) + 65536) % 65536; if (back > Host::HIST || back < 1) continue; const int q = Host::HIST - back; lo = std::min(lo, now[Host::HIST_AT + q * 2]); hi = std::max(hi, now[Host::HIST_AT + q * 2 + 1]); } if (lo > hi) lo = hi = 0;
            const double X = x + std::max(0.0, (i - slip) * dx), a = clampd(hi * gain, -1, 1) * half, b = clampd(lo * gain, -1, 1) * half; up.push_back({X, mid - a - 0.9}); low.push_back({X, mid - b + 0.9});
        }
        up.insert(up.end(), low.rbegin(), low.rend()); shape(up, CHALK, 0.95);
    }

    // ---- the pipe from the valve to the open end, unrolled ----------------------------------------------------------------------
    // Each part is as wide as it is, and glows with the pressure at that place: the pulse on its way out, and what comes back of it.
    void pipe(double x, double y, double w, double h) {
        const double x0 = x + 12, x1 = x + w - 20, wide = x1 - x0, first = now[26]; const int ns = static_cast<int>(now[21]); double whole = first, widest = first > 0 ? now[27] : 0.04; for (int i = 0; i < ns; ++i) { whole += now[Host::SEC_AT + i * 3]; widest = std::max(widest, static_cast<double>(now[Host::SEC_AT + i * 3 + 1])); }
        if (whole < 0.01) return;
        const double fat = std::min(h - 46, 64.0) / widest, mid = y + 20 + widest * fat / 2; double strongest = 1; for (int i = 0; i < Host::WAVES * 2; ++i) strongest = std::max(strongest, std::fabs(static_cast<double>(now[Host::OUT_AT + i]))); most += (std::max(strongest, 8.0) - most) * ease(strongest > most ? 30 : 0.72);
        const auto wave = [&](int at0, double u) { const double f = clampd(u * Host::WAVES - 0.5, 0, Host::WAVES - 1.001); const int i = static_cast<int>(f); const double q = mix(now[at0 + i], now[at0 + i + 1], f - i) / most; return q < 0 ? -std::pow(-q, 0.6) : std::pow(q, 0.6); };      // the faint ones lifted, or only the burst itself would show
        double at0 = 0, named = -1e9; Part last = Part::Pipe; for (int i = -1; i < ns; ++i) {
            const double len = i < 0 ? first : now[Host::SEC_AT + i * 3], dia = i < 0 ? now[27] : now[Host::SEC_AT + i * 3 + 1], X = x0 + at0 / whole * wide, L = len / whole * wide, half = std::max(4.0, dia * fat / 2); const Part part = i < 0 ? Part::Pipe : static_cast<Part>(static_cast<int>(now[Host::SEC_AT + i * 3 + 2]));
            box(X, mid - half, L, half * 2, IRON); const int cells = std::max(1, static_cast<int>(L / 3.5)); for (int c = 0; c < cells; ++c) { const double u = (at0 + len * (c + 0.5) / cells) / whole, p = wave(Host::OUT_AT, u) + wave(Host::BACK_AT, u); if (p > 0.03) box(X + L * c / cells, mid - half, L / cells + 0.6, half * 2, CHALK, clampd(0.10 + p * 0.85, 0, 1)); else if (p < -0.03) box(X + L * c / cells, mid - half, L / cells + 0.6, half * 2, FLOOR, clampd(-p * 1.2, 0, 0.9)); }
            line({{X, mid - half}, {X + L, mid - half}}, 1.8, SOFT, 0.85); line({{X, mid + half}, {X + L, mid + half}}, 1.8, SOFT, 0.85); if (i >= 0) { const double before = std::max(4.0, (i ? now[Host::SEC_AT + i * 3 - 2] : now[27]) * fat / 2); if (std::fabs(before - half) > 0.5) for (int q : {-1, 1}) line({{X, mid + q * before}, {X, mid + q * half}}, 1.8, SOFT, 0.85); }
            const char* name = part == Part::Muffler ? "muffler" : part == Part::Cat ? (w > 420 ? "catalytic converter" : "catalyst") : part == Part::Turbo ? "turbo" : part == Part::Resonator ? "resonator" : part == Part::Chamber ? "expansion chamber" : ""; if (*name) { const double gap = w > 420 ? 96 : 62; double m = clampd(X + L / 2, x0 + 26, x1 - 26); if (part != last && m - named < gap && m - named > gap - 56) m = named + gap; if (m - named > gap - 1 && (part != last || part != Part::Chamber)) { named = m; last = part; words(name, m, mid + widest * fat / 2 + 17, 12, 0, QUIET); } }
            at0 += len;
        }
        const double open = now[15], tip = std::fabs(wave(Host::OUT_AT, 1)); words(by() > 1 && !spec().uniflow ? "exhaust port" : "exhaust valve", x0 - 4, y + 12, 12, -1, open > 0.02 ? CHALK : QUIET); words("open end", x1 + 8, y + 12, 12, 1, QUIET); box(x0 - 7, mid - 12 - open * 8, 4, 24, open > 0.02 ? CHALK : SOFT); glow(x1 + 4, mid, 16 + 44 * clampd(tip, 0, 1), CHALK, 0.4 * clampd(tip * 1.5, 0, 1)); ripples(x1 + 6, mid, tip, beat);
    }
    double most = 10; struct Ring { double r, a; }; std::vector<Ring> rings; double hush = 0;
    void ripples(double x, double y, double loud, double dt) { hush -= dt; if (loud > 0.10 && hush <= 0) { rings.push_back({6, clampd(loud * 3, 0.3, 0.9)}); hush = 0.22; } size_t n = 0; for (Ring& q : rings) { q.r += dt * 60; q.a -= dt * 0.8; if (q.a <= 0) continue; std::vector<Pt> p; for (int i = -5; i <= 5; ++i) p.push_back({x + std::cos(i * 0.16) * q.r, y + std::sin(i * 0.16) * q.r}); line(p, 2, CHALK, q.a); rings[n++] = q; } rings.resize(n); }

    // How slow it is, always in sight, so nobody takes slow motion for the real thing.
    void speed() {
        if (page == Title || page == Idle || page == Live) return;
        slowTold += (std::log(1 / std::max(look(), STILL)) - slowTold) * (1 - std::exp(-beat * 8)); const double n = std::exp(slowTold), r = n > 100 ? 50 : n > 20 ? 10 : 1;
        std::string t = frozen ? "held still" : n < 1.5 ? "real time" : fixed(std::max(2.0, std::round(n / r) * r), 0) + "\xC3\x97 slower"; if (page >= Intake && page <= Exhaust && near < 0.3 && pace < 0.12 && !frozen) t = "skipping ahead"; if (look() < pace * 0.5) t = W > 480 ? "sound in real time, picture " + fixed(1 / look(), 0) + "\xC3\x97 slower" : "picture " + fixed(1 / look(), 0) + "\xC3\x97 slower";
        words(t, 8, 15, 13, -1, SOFT);
    }
    double slowTold = 4;

    // ---- boost ----------------------------------------------------------------------------------------------------------------
    // How fast it turns, how much air and gas moves, how far each valve is open and how loud it all is come from the simulation. The specks only show which way the air goes.
    struct Then { double t, gas, boost, turns, loud; }; std::vector<Then> past;      // the last seconds of it
    double foot = 0, gasNow = 0, airAt = 0, fireAt = 0, burns = 1, let = 0, topTurns = 1, topBoost = 0, most2 = 0; bool yoursNow = false, switched = false;
    double forced(int i) const { return now[Host::BOOST_AT + i]; }
    double share() const { return clampd(forced(3) * 1.8, 0, 1.2); }        // of the most air this engine moves
    void remember(double dt) {
        airAt += dt * share(); fireAt += dt * (0.15 + share()); let = std::max(forced(4), let * std::exp(-dt / 0.2)); burns += ((now[22] > 0.3 ? 1 : 0) - burns) * (1 - std::exp(-dt * 8));
        past.push_back({time, now[22], now[19], forced(1), forced(7)}); size_t old = 0; while (old < past.size() && past[old].t < time - 7) ++old; past.erase(past.begin(), past.begin() + static_cast<std::ptrdiff_t>(old));
    }
    struct Way { std::vector<Pt> p; std::vector<double> d; double len() const { return d.empty() ? 0 : d.back(); } };
    static Way lay(const std::vector<Pt>& c) { Way o; for (const Pt& q : c) { o.d.push_back(o.p.empty() ? 0 : o.d.back() + std::hypot(q.x - o.p.back().x, q.y - o.p.back().y)); o.p.push_back(q); } return o; }
    static Pt on(const Way& o, double s, Pt& across) {
        size_t i = 1; while (i + 1 < o.p.size() && o.d[i] < s) ++i; const Pt a = o.p[i - 1], b = o.p[i]; const double l = std::max(1e-9, o.d[i] - o.d[i - 1]), t = clampd((s - o.d[i - 1]) / l, 0, 1); across = {-(b.y - a.y) / l, (b.x - a.x) / l}; return {mix(a.x, b.x, t), mix(a.y, b.y, t)};
    }
    static double scatter(double x) { return 2 * mod(std::sin(x * 12.9898) * 43758.5453, 1) - 1; }      // -1 to 1, the same for the same speck
    // Specks all along a way, about gap apart, where run says how far they have come.
    template <class C> void stream(const Way& o, double gap, double run, double half, C color, double a, double seed) {
        const double L = o.len(); const int n = std::max(1, static_cast<int>(L / gap)); for (int i = 0; i < n * 3; ++i) {
            const double q = run + i * L / (n * 3), lap = std::floor(q / L), s = q - lap * L, side = scatter((i - lap * n * 3) * 0.7549 + seed) * 0.86; Pt n1; const Pt c = on(o, s, n1); const double fade = clampd(std::min(s, L - s) / (L * 0.06), 0, 1); disc(c.x + n1.x * half * side, c.y + n1.y * half * side, 2.1, color(s), a * fade);
        }
    }
    // The last seconds of one of them. What is shaded is the time with a foot on the gas.
    void trail(double x, double y, double w, double h, double Then::*what, double most1) {
        const double ch = h - 4; if (ch < 8 || past.size() < 2) return; const double span = 6.5; const auto X = [&](double t) { return x + w * (1 - (time - t) / span); };
        for (size_t i = 0; i < past.size();) { size_t j = i; while (j < past.size() && past[j].gas > 0.4) ++j; if (j > i) { const double a = std::max(x, X(past[i].t)), b = X(past[j - 1].t); if (b > a) box(a, y, b - a, ch, CHALK, 0.13); if (b - a > 104) words("on the gas", b - 7, y + ch - 7, 12, 1, QUIET); } i = j + 1; }
        box(x, y + ch, w, 1, RULE); std::vector<Pt> l; const size_t skip = std::max<size_t>(1, past.size() / 200); for (size_t i = 0; i < past.size(); ++i) if ((i % skip == 0 || i + 1 == past.size()) && past[i].t > time - span) l.push_back({X(past[i].t), y + ch - clampd(past[i].*what / most1, 0, 1) * (ch - 3)}); line(l, 2.4, CHALK); if (!l.empty()) disc(l.back().x - 2, l.back().y, 4, CHALK);
    }
};
