<p align="center"><a href="https://au12.github.io/Manifold/"><img src="icon.png" width="112" alt="The Manifold logo: an exhaust header in the shape of an m"></a></p>
<h1 align="center">Manifold</h1>
<p align="center">Real engines you can hear, see into, modify and drive.<br>There are no recordings: the sound is gas leaving cylinders, simulated live as you listen.</p>
<h3 align="center"><a href="https://au12.github.io/Manifold/">▶ Open Manifold in your browser</a></h3>
<p align="center">Free, nothing to install, no account. Works on computers and phones.</p>
<p align="center"><a href="#get-it">Get the app</a> · <a href="#what-you-can-do">What you can do</a> · <a href="#how-to-drive">How to drive</a> · <a href="docs/engines.md">All 79 engines</a> · <a href="docs/how-it-works.md">How it works</a></p>

[![A Ferrari 458's V8 at 7,710 rpm, drawn in cutaway on its own rev counter, with glowing headers](docs/screenshots/desktop-drive.jpg)](https://au12.github.io/Manifold/)

## Get it

The quickest way is the **[web app](https://au12.github.io/Manifold/)**. Everything is in it, and after the first visit it works offline too. The apps below are the same engines and the same simulation, installed on your device.

| | Download | Good to know |
|---|---|---|
| **Any browser** | **[Open the web app](https://au12.github.io/Manifold/)** | To keep it on a phone, [add it to the home screen](docs/install.md#phones). |
| **Windows** | [Manifold-Setup.exe](https://github.com/au12/Manifold/releases/latest/download/Manifold-Setup.exe) | Windows 10 or 11. It is not signed: if Windows says it protected your PC, choose More info, then Run anyway. |
| **Mac** | [Manifold.pkg](https://github.com/au12/Manifold/releases/latest/download/Manifold.pkg) | macOS 13 or later, Apple Silicon or Intel. [Or install it from the terminal](docs/install.md#mac). |
| **Android** | [The `.apk` on the newest release](https://github.com/au12/Manifold/releases/latest) | Android 12 or later, phones and tablets. [How to install it](docs/phones.md#install) |
| **iPhone, iPad** | [Open the web app](https://au12.github.io/Manifold/) | There is a native app too, but it isn't in the App Store. [How to get it](docs/phones.md#install) |
| **Your own server** | [Docker or Unraid](#host-it-yourself) | One small container that stores nothing. |

## What you can do

- **Drive 79 engines.** V8s, sixes, fives, rotaries, boxers, bikes, an F1 V10, a Spitfire, a tractor. [The full list](docs/engines.md)
- **Change the exhaust.** Headers, cats, downpipes, X- and H-pipes, mufflers, or no muffler at all. Each part changes the pipes in the simulation, so the sound changes for the same reason it does on a car. A dyno shows the power and loudness next to stock. [How parts work](docs/exhaust-and-tune.md)
- **Change the tune.** Pops and burble, anti-lag, launch control, boost, blow-off valves, cams, redline. [Every setting](docs/exhaust-and-tune.md#the-tune)
- **See inside.** Pistons, valves, cams and turbos move with the simulation, and headers glow with the heat. Turn the engine, take it apart, or slow time up to 1,000 times and watch the spark light the charge.
- **Learn how the sound is made.** Follow one cylinder through intake, compression, combustion and exhaust until its pulses become a note, then see how turbos and superchargers make boost. [How it works](docs/how-it-works.md)
- **Guess the engine.** You hear one and pick from six. Easy, hard, endless, and five a day that are the same for everyone.
- **Listen from anywhere.** Behind the car, in the engine bay, in the cabin, by the side of the road with real Doppler shift, or in a tunnel. Record any of it to a WAV file.

![Four cylinders of a Honda Integra Type R, 200 times slower than real: cold air swirling in, hot gas on its way out, and a flame with a blue front spreading from the spark plug](docs/screenshots/desktop-fire.jpg)

<p align="center"><em>A Honda Integra Type R, slowed 200 times: cold air in blue, and a flame spreading from the spark plug.</em></p>

| | |
|---|---|
| ![Exhaust parts with pressure waves in slow motion](docs/screenshots/desktop-exhaust.jpg)<br>Pressure waves in the exhaust | ![Pops and burble settings](docs/screenshots/desktop-tune.jpg)<br>Tuning the pops and burble |
| ![The engine taken apart](docs/screenshots/desktop-apart.jpg)<br>Taken apart | ![Guess the engine](docs/screenshots/desktop-quiz.jpg)<br>Guess the engine |
| ![Choosing from 79 engines](docs/screenshots/desktop-engines.jpg)<br>79 engines to choose from | ![Settings](docs/screenshots/desktop-settings.jpg)<br>Settings |

### On a phone

The native apps for Android, iPhone and iPad never need a connection. The pedals sit under your thumbs, and you can feel the engine. [The phone apps](docs/phones.md)

| | | | |
|---|---|---|---|
| ![The phone app: a Ferrari 458 flat out in fourth](docs/screenshots/app-drive.jpg) | ![The phone app: a straight pipe on a BMW M3](docs/screenshots/app-build.jpg) | ![The phone app: a four-rotor Mazda popping on the overrun](docs/screenshots/app-rotary.jpg) | ![The phone app: a radial aircraft engine](docs/screenshots/app-radial.jpg) |

![The phone app on its side](docs/screenshots/app-sideways.jpg)

## How to drive

1. **Press Start.** The first visit opens with a short walk through how the sound is made; Skip takes you straight to the engine.
2. **Hold the gas pedal,** and slide up to press harder. On a keyboard, hold **W**.
3. **Move the lever.** N revs freely, D shifts by itself, and M leaves the shifting to you.
4. **Press Build** to change the exhaust and the engine.

| Key | Action | Key | Action |
|---|---|---|---|
| `W` / `S` | Gas / brake | `C` | All engines |
| `E` / `Q` | Shift up / down | `X` | Build |
| `Enter` | Start or stop | `P` | Slow motion |

Gamepads work too. Headphones or good speakers make the biggest difference. [All the controls](docs/controls.md)

## Host it yourself

```sh
docker run -d --name manifold -p 18436:18436 --read-only --cap-drop ALL --restart unless-stopped ghcr.io/au12/manifold:latest
```

Then open `http://your-server:18436`. The container keeps no data, so there is no volume and there are no settings. For other ways to run it:

- [Docker Compose](docker-compose.yml)
- [Unraid](docs/install.md#unraid), with a template
- [Behind a reverse proxy](docs/install.md#https). Use https: browsers need it for the fastest sound, installing and offline use.

## Honest limits

- The physics is simplified. It aims for a believable sound, not engineering accuracy: power is scaled to each car's rated figure, and pipe lengths and cam timings are estimates.
- The engines were tuned by measurement (harmonics, idle, rev times) more than by ear. If yours sounds wrong, [say how](https://github.com/au12/Manifold/issues).
- The Mac and Windows apps are built, installed and started by automatic tests, but have had little use on real desks yet.
- The Android and iPhone apps are driven through every screen by automatic tests, but have had little use on real phones yet. How they sound, feel and run on yours is worth [an issue](https://github.com/au12/Manifold/issues).
- The web app has been tested in Chrome and in WebKit on Linux.

## More

| Using it | Behind it |
|---|---|
| [Engines](docs/engines.md) | [How it makes sound](docs/how-it-works.md) |
| [Exhaust and tune](docs/exhaust-and-tune.md) | [Development](docs/development.md) |
| [Controls](docs/controls.md) | [Changelog](CHANGELOG.md) |
| [Phone apps](docs/phones.md) | [Roadmap](ROADMAP.md) |
| [Installing](docs/install.md) | [Report a problem or an idea](https://github.com/au12/Manifold/issues) |
| [When something is wrong](docs/troubleshooting.md) | [The original terminal program](docs/development.md#the-terminal-program) |

## Credits

- [Firing Order](https://github.com/Meenic/firing-order) by Meenic is the original: the simulation in C++ and the terminal program. This is a fork, and was called Firing Order too until version 2.0.0.
- [keir.is/revving](https://keir.is/revving) by [@probabletrain](https://x.com/probabletrain) set the bar for how an engine page can look and feel. The idea of a live cutaway with instruments round it comes from there; the code and drawings here are new.
- Type: [Barlow](https://tribby.com/barlow/) by Jeremy Tribby, SIL Open Font License.

Car and engine names say what each model was based on. None of the makers are involved.

[MIT license](LICENSE)
