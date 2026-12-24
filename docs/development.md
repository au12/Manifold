# Development

| Folder | What is in it |
|---|---|
| `core/` | The simulation, header-only C++17: `dsp`, `exhaust`, `engine`, `garage` (the engines), `studio` (microphones), `driver` (the demo). `bridge.cpp` is the WebAssembly interface. |
| `web/public/` | The app: plain JavaScript modules, no framework. `worklet.js` runs the simulation, `stage.js` and `model.js` draw the engine, `gl.js` renders. |
| `server/` | A small Go server for the built files. |
| `apps/mac`, `apps/windows` | Windows around the same app. |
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
npm test                      # simulation, links, quiz
npx playwright install chromium && npm run test:ui
cd server && go test ./...
cd apps/mac && swift test     # also on Linux
```

`npm run test:ui` drives the real app in Chrome: every engine, the garage, the quiz, a phone, offline, and plain http. `npm run shots` retakes the screenshots, and `npm run icons` redraws every icon from `icon.svg`.

## The desktop apps

- **Mac:** `apps/mac/install.sh` builds, packs and opens the installer.
- **Windows:** `cd apps/windows && npx @tauri-apps/cli@2 build`.
- Both accept `--self-test out.json`: they start, run an engine for six seconds, and write what works.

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

Copy an entry in `core/garage.hpp`, give it an `id` of its own and change the numbers. The drawing, the dyno, the quiz and the list follow. A well-known upgrade can go in `kits`; it appears next to the maps. Then `npm run build && npm test`, and `./manifold --test`.
