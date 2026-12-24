# Changelog

## v2.0.0 — 2026-12-24

Firing Order leaves the terminal. It now has a face, sixty engines, an exhaust and a tune you can change, a guessing game, and versions for Windows, Mac, Unraid and phones.

### Added

- **An engine you can see into.** Every engine is drawn as a working cutaway from the numbers the simulation uses: pistons, rods, valves, cams, turbos, superchargers, rotors and propellers. Turn it, zoom in, or take it apart. It stands on its own rev counter.
- **Forty engines, for sixty in all.** Including the BMW N55, S54, S65 and S85, Audi RS3, Nissan RB26 and VR38, Honda F20C with VTEC, Ferrari F40, Lexus LFA, Mazda 787B, a John Deere B and a chainsaw. The earlier ones now carry the name of the car they were modelled on.
- **Exhaust parts.** Headers, catalyst, middle section, muffler, exit, valve, material and diameters. On cars, straight pipes come out 14 to 21 dB louder than stock, and equal-length headers take the rumble out of a Subaru, because the pipes themselves change.
- **A tune.** Pops and burble (amount, loudness, character, how long, from what speed), brap on quick shifts, anti-lag, launch control, limiter type, boost, turbo size, blow-off or flutter, cam, redline, idle, flywheel and final drive.
- **A dyno.** Every change is measured in the background against stock, for power and loudness. Hold a button to hear stock again.
- **Slow motion.** 10 or 50 times slower, for the simulation itself. You see its pressure waves run down the pipes and hear single pulses.
- **Guess the engine.** Six names, one sound. Easy, hard, endless, and the same five for everyone each day.
- **Places to listen.** A roadside mic with Doppler shift, and a tunnel, next to outside, engine bay and cabin.
- **Links that carry a build,** so someone else hears exactly your car.
- **Windows and Mac apps, a Docker image for Unraid, and an installable web app** that works offline on phones.
- **Help and support.** A check of every part, a one-file report with nothing personal in it, and a debug mode.

### Changed

- **Upstream's newest sound work** by Meenic is in: no two burns are quite alike, hiss that follows the flow, diesel and injector knock, a starter that strains against each compression, and silence once the engine has stopped.
- **More of the physics.** Catalysts and mufflers resist the flow, back pressure costs power, exhaust gas cools on its way out, pipe walls ring, and engines with two cam profiles switch between them.
- **Loud builds no longer flatten.** The level control holds peaks back, so a straight-piped V12 keeps its edges: samples near the limit fell from 14% to 0.3%.
- **The terminal program** shows the engines in pages of thirty and shares its simulation with the apps.
