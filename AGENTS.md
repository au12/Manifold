# Manifold: notes for agents

**Goal:** the most convincing and best-looking engine sound toy there is. Every sound comes from the simulation; every picture shows what the simulation is doing.

A fork of [Meenic/firing-order](https://github.com/Meenic/firing-order). It follows Adam's app playbook, not upstream's working rules. Upstream's engines and physics can still be merged into `core/`.

## Settled

- **The name** is Manifold; until 2.0.0 it was Firing Order. In lower case a manifold is still an exhaust part and a firing order still the order cylinders fire, in the code and in the text. The `fo.` keys in browser storage and the seed of the daily quiz keep the old name, so nobody loses settings or gets a different five.
- **No recordings, no samples.** A new sound needs a physical cause in `core/`: a pipe, a valve, a flame, a gear. Filters are for microphones and rooms only.
- **The real car is the measure.** Gear ratios, weight, drag, tyres and rated power in `garage.hpp` are the car's own, and each engine is scaled to make its rated power. A stock car hardly pops when you lift; that is what the tunes are for. `tests/drive.test.mjs` and `tests/sound.test.mjs` hold this: if one fails, fix the cause in `core/`, not the limit.
- **No two cars share a pipe run** (`struct Run` in `garage.hpp`). Same lengths ring at the same notes, and then all cars sound alike.
- **One simulation.** `core/*.hpp` is used by the terminal program (`manifold.cpp`), through `core/bridge.cpp` by the web, Windows and Mac apps, and through `apps/phone/manifold.h` by the Android and iPhone apps. Never fork the physics per platform.
- **One list of engines:** `core/garage.hpp`. Names, notes, firing order, geometry and ratings all live there; the app reads them as `engines.json`, written by `tools/build-web.mjs`, and the phone apps as `phone.json`, written by `tools/build-phone.mjs`. Nothing about an engine is typed twice.
- **The drawing is built from the same numbers** (`web/public/js/model.js`, with the valve gear in `valves.js`, the exhaust in `pipes.js`, the air filter, throttle and turbo pipe in `intake.js` and what the cylinders hold in `gas.js`). A piston is at the top when its cylinder fires because both use `cyl[].fire`. No engine gets a hand-made model.
- **Nothing goes through anything else.** Pipes run where they would on a real engine: beside the block, under the crankcase, clear of each other. `tests/clearance.test.mjs` checks every pair of parts on every engine with every exhaust, turned over and taken apart. What may touch is listed at its top; add a pair there only when the two are bolted together or one sits inside the other.
- **The phone apps are native and never go online:** Kotlin and Compose on Android, SwiftUI and Metal on iPhone, no web view and no server. Everything that isn't a screen lives once in `apps/phone` (C++): drawing, camera, instruments, quiz, hints. It is a port of the web's `model.js`, `gas.js`, `valves.js`, `pipes.js`, `intake.js`, `stage.js`, `panels.js` and `quiz.js`; `tests/phone.test.mjs` fails when the two draw differently, when a stroke chart has one mark in another place, or when an engine or its rev counter leaves the space it has on any screen. Change both together. The shaders come from `gl.js`; the Metal ones in `Shaders.h` are a translation by hand. The test checks their numbers, and runs both side by side as C++ (`tests/shaders.mjs`), so a slip shows without a Mac.
- **The two phone apps match, screen by screen.** `Drive.kt` and `DriveScreen.swift` hold the same controls in the same places. Pedals under the thumbs, ESC above the gas, one N-D-M lever, the engine in the space between.
- **The web and desktop app is the same cockpit,** chosen by Adam from three layouts: pedals in the bottom corners, instruments always in view between them, one row with the lever, the tools and a round start button, the engine above. The words are the phone apps' words. On a phone it is the phone apps' screen. `deck.js` holds it, and `layout()` in `app.js` is the only place that measures the page.
- **Where the engine may stand** is said by `Stage` in `Drive.kt` and `ManifoldApp.swift`, and by `room()` in `app.js`. What slides in counts from the start with the place it will have, or the engine swells and shrinks on the way. On iPhone that is reckoned from its size, because SwiftUI's places swing about while something slides. On a phone on its side, Listen and Slow leave no room under the dials, so the dials go and the engine takes their place.
- **The web lays itself out by the width a phone's camera leaves:** `--u` in `app.css`, never `100vw`. `tests/ui.mjs` checks 24 sizes, some with a camera at one end, some as small as a browser with its own bars makes them.
- **What can be changed on an engine is one list of rows,** `exhaustRows` and `tuneRows` in `garage.js`. The web draws its Build panel from it, and the phone apps get it as `phone.json`.
- **The walk from air to sound** (`core/show.hpp`) opens on the first visit and is on the start screen and in Settings. It draws the engine that is heard, through `Host::inside`, and has all the words. The apps only play its orders and give it buttons: `tour.js`, `Tour.kt`, `TourScreen.swift`. Never draw something in it that the simulation doesn't say. `P_HOLD` and `P_WATCH` are for it alone; with both off the sound is the same to the last bit.
- **The phones draw to the display's own clock** (`apps/phone/rhythm.hpp`): up to 120 pictures a second, and fewer but even ones where a phone can't keep that up. Never move the engine on by a time measured where it is drawn; that makes it shake. The web does the same in `rhythm.js`. When too many pictures come late the whole canvas gets coarser, not only the engine on it: that looked blocky and saved little.
- **ESC is on by default and eases the throttle;** it never drops a spark. `stability()` in `core/engine.hpp` works out how far to open from the grip, the gear and the torque a bar of air makes. In code and storage it is still called `traction`. `tests/drive.test.mjs` checks that nothing spins with it and strong cars do without it.
- **Exhaust parts change pipes** (`core/exhaust.hpp`), and stay calibrated to the stock car, so louder parts are louder. `tests/unit.test.mjs` checks the order: stock, sport, straight, open.
- **The stroke chart and the pressure loop run with the engine in the picture,** not with the messages from the simulation: a flame crosses the line when it burns in the drawing. `Trace` in `panels.js` and `sheet.hpp` moves by `stage.turned`. Anything that moves by the clock or by when a message came will stutter.
- **Above about 2 turns a second the picture is slowed** like a timing light, and says so. In slow motion nothing is faked: angle, flame and pressure come from the simulation.
- **The gas in the cylinders is the simulation's own** (`gas.js` and the shader `GAS`, `gas.hpp` on the phones): how dense, how hot, how fresh, how much has burnt and how fast it flows come from the snapshot. In slow motion that is the cylinder's own gas now. At speed one picture spans a good part of a turn, so it is an average over that part, from what the simulation noted down along the cycle (`notes`). The glow that runs down a header is that gas too, moved by the simulated flow. How it should look: the see-through engine of Smarter Every Day 166, which Adam sent a clip of.
- **Colour means temperature.** Iron, chalk, then red to white for hot and pale blue for cold. The violet spark and the thin blue front of a flame are the only exceptions. Buttons and panels are chalk, never orange. No glass effects.
- **No framework and no bundler.** Plain modules served as they are. The whole app is about 1 MB.
- **The server keeps nothing:** no volume, no `TZ`, no `PUID`. That is why the template has one setting. If it ever stores data, follow the playbook's container rules in full.
- **Port 18436** is the start of a small-block V8's firing order, 1-8-4-3-6.
- **Bundle ID** `com.au12.manifold`, on every platform. Mac is Swift with a web view, Windows is Tauri. Both hold the same `dist/` and have `--self-test`, which CI runs on the installed app.
- **The icon** is an exhaust header that reads as a lower-case m, chosen by Adam from three. `icon.svg` is the only drawing; `npm run icons` makes the rest from it.
- **Car names** say what was modelled. No logos, badges or maker artwork.

## Working on it

- `npm run build`, `npm test`, `npm run test:ui`, `cmake -S . -B build && cmake --build build && ctest --test-dir build`. With `npm run phone` in between for the phone apps, whose Android screens can be tapped through and photographed on a computer. All must pass before a push. See `docs/development.md`.
- The numbers in `core/host.hpp` (parameters and snapshot layout) must match `web/public/js/audio.js`, and `manifold.h` must match `Core.kt`.
- A chat cannot hear. Measure (levels, harmonics, notes that stand still while the revs climb, how much the revs waver), next to recordings of real cars where there are any, say what was measured, and let Adam judge the sound. Recordings are for measuring only and never go in the repo.
- `levels` in `engines.json` are four numbers per engine: how loud the exhaust, the intake and the machinery are, and the power factor. `build-web.mjs` measures them on every build. All apps hand them to `fo_select`.
- In shaders keep `precision highp sampler2D`. Without it phones and WebKit read depth roughly and draw false lines.
- After a visible change run `npm run build && npm run shots`, and for the phone apps `npm run shots:phone`. Before a release that changes them, run Phone screens (`screens.yml`) and look at every picture; small copies are in the run's log. The iPhone half needs an Apple silicon Mac. When GitHub has none free, the log of iPhone app (`ios.yml`) has the engine and every screen too, from the tests.

## Releases

A commit on `main` that changes `VERSION`, with a `## vX.Y.Z` entry in `CHANGELOG.md`, is a release. `build.yml` does the rest: image, Windows, Mac, Android, iPhone, TestFlight, tag, GitHub release. TestFlight only warns when it fails.

## Open, for Adam

- Whether the quiz should keep household scores (needs storage on the server).
