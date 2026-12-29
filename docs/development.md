# Development

| Folder | What is in it |
|---|---|
| `core/` | The simulation, header-only C++17: `dsp`, `exhaust`, `engine`, `garage` (the engines), `studio` (microphones), `driver` (the demo). `show.hpp` is the walk from combustion to sound: what it draws, what it says and how slowly the engine runs for it, the same for every app; `shots.hpp` is where its camera goes. `host.hpp` holds the numbers every app and the simulation agree on, and `bridge.cpp` is the WebAssembly interface. |
| `web/public/` | The app: plain JavaScript modules, no framework. `worklet.js` runs the simulation. `model.js` builds the engine from its numbers, with `valves.js` for the valve gear, `pipes.js` for the exhaust, `boosters.js` for the turbo and the supercharger, `intake.js` for the way in and `gas.js` for what burns in the cylinders, `cushion.js` for the end of the fart engine's pipe, `stage.js` moves it and `gl.js` renders. `deck.js` is the cockpit: pedals, lever, tools and instruments, whose charts are in `panels.js`. `garage.js` holds what can be changed on an engine, `paint.js` draws the rev counter, `tour.js` shows the walk in `core/show.hpp`, `film.js` flies through the engine for it, `boot.js` says so when the app cannot load, and `rhythm.js` decides which pictures to draw so that they come evenly. |
| `server/` | A small Go server for the built files. |
| `apps/mac`, `apps/windows` | Windows around the same app. |
| `apps/phone` | What both phone apps share, in C++: the engine's drawing, the camera, the instruments, the quiz, and `manifold.h`, the one interface to all of it. |
| `apps/android` | The Android app: Kotlin and Compose, drawing with OpenGL ES 3 and playing through AAudio. |
| `apps/ios` | The iPhone and iPad app: SwiftUI, drawing with Metal and playing through AVAudioEngine. |
| `manifold.cpp` | The terminal program. |

## Build and run

Needs Node 22, Go 1.24 and Zig, which brings its own C++ compiler for WebAssembly: `pip install ziglang==0.17.1`.

```sh
npm install
npm run build                 # writes dist/
cd server && go run . -dir ../dist
```

Then open http://localhost:18436.

## Test

```sh
npm test                      # simulation, driving, sound, links, quiz, the phones' drawing, parts that collide, the desktop apps' start test and menu
npx playwright install chromium && npm run test:ui
cd server && go test ./...
cd apps/mac && swift test     # also on Linux
```

`tests/drive.test.mjs` drives the cars and compares them with the real ones: 0 to 100 km/h, how fast they rev in neutral, how often they pop when you lift. `tests/sound.test.mjs` listens to a slow run through the revs, for notes that stand still while the revs climb and for how loud idle, flat out and lifting off are next to each other. Both sit in the car through `tests/car.mjs`.

`npm run test:ui` drives the real app in Chrome: every engine, every key, button and setting, the quiz, 24 window sizes where nothing may overlap, a phone, two fingers, offline, a server that fails, plain http, and the desktop apps' start test. It also measures whether the engine in the picture turns as fast as the simulation's. `node tests/ui.mjs http://localhost:18436 true to speed` runs only the steps with those words in their name, against a server you started. With `1/2` and `2/2` instead of words, two of them share the steps and finish in half the time. `npm run shots` retakes the web app's screenshots, and `npm run icons` redraws every icon from `icon.svg`.

The pictures in the engine list are drawn by `tools/portraits.mjs` while the app is built, from the same model that runs on the screen. `tests/ui.mjs` steps through all the engines at 13 sizes and fails if an arrow moves by a pixel.

## The desktop apps

- **Mac:** `apps/mac/install.sh` builds, packs and opens the installer.
- **Windows:** `cd apps/windows && npx @tauri-apps/cli@2 build`.
- Both accept `--self-test out.json`: they start, run an engine for six seconds, and write what works.

## The phone apps

`npm run build && npm run phone` writes `build/phone`: the engine list, the parts and maps, the pictures of the engines, and the shaders, all taken from `core/` and `web/`. Both apps are built from it, so nothing about an engine is typed in Kotlin or Swift. `npm test` then checks that the C++ draws all 75 engines the way the web app does, corner by corner, also at the many moments one picture of a fast engine is made of, and the firing order mark for mark, that the camera stands in the same place with every engine and its rev counter in full view, and that the quiz of the day is the same.

- **Android:** open `apps/android` in Android Studio, or run `./gradlew :app:assembleDebug` there. It needs NDK 29 and CMake 3.31.
- **Android's screens on a computer:** build the shared library for it, then run the tests. They tap through every screen at five sizes, with the engine drawn by the app's own renderer. `CornersTest` looks at half a screen, large text, the quiz sideways and what a screen reader is told, and `LifeTest` lives through calls, headphones and other apps. Add `-Pshots=/some/folder` to keep the pictures.
  ```sh
  cmake -S apps/android/app/src/main/cpp -B build/phone/jvm -DCMAKE_BUILD_TYPE=Release && cmake --build build/phone/jvm
  cd apps/android && ./gradlew :app:testDebugUnitTest :app:lintDebug
  ```
- **iPhone and iPad:** on a Mac with Xcode 26, `apps/ios/tools/generate.sh` makes the Xcode project from `project.yml`. Its tests draw the engine with Metal, because the phone compiles the shaders itself and nothing else would notice a mistake in them. They also open every screen at four sizes. Actions, iPhone app, Run workflow does it on GitHub's Macs and puts small pictures of all of them into the log of the run.
- **Both in a simulator and an emulator:** Actions, Phone screens, Run workflow. It taps through the real apps and keeps the pictures and the logs.
- `npm run shots:phone` retakes the phone pictures in the README.

## The web page

`pages.yml` puts the web app on [au12.github.io/Manifold](https://au12.github.io/Manifold/). `build.yml` calls it after each release from `main`. To publish a release again, or an older one, start it by hand on `main`: Actions, Web page, Run workflow. It always builds from a release's tag, so work that is only on `main` never shows up there.

## The terminal program

```sh
cmake -S . -B build && cmake --build build --config Release
```

Or without CMake:

```sh
g++ -O2 -std=c++17 manifold.cpp -o manifold -pthread -ldl                  # Linux
clang++ -O2 -std=c++17 manifold.cpp -o manifold -framework AudioToolbox   # macOS
cl /O2 /std:c++17 /EHsc /utf-8 manifold.cpp                                    # Windows
```

Run `./manifold` to drive, `--list` for the engines, `--render 6 out.wav 30` to write a sound file, and `--test` to check every engine. The window must be at least 80 by 24. Terminals that report key releases (kitty, Ghostty, foot) give the best pedals.

## Add an engine

Copy an entry in `core/garage.hpp`, give it an `id` of its own and change the numbers. The drawing, the dyno, the quiz and the list follow. A well-known upgrade can go in `kits`; it appears next to the maps. Two valves a cylinder, pushrods and air cooling are set in the short lists at the end of the file. Then `npm run build && npm test`, and `./manifold --test`.
