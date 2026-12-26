<p align="center"><img src="icon.png" width="112" alt=""></p>
<h1 align="center">Manifold</h1>
<p align="center">Real engines you can hear, see into, modify and drive.<br>A physics-based engine sound simulator. There are no recordings: you hear gas leaving cylinders, worked out as you listen.</p>

![A Ferrari 458's V8 at 9,000 rpm, drawn in cutaway on its own rev counter, with glowing headers](docs/screenshots/desktop-drive.jpg)

## What it does

- **Real engines.** V8s, sixes, fives, rotaries, boxers, bikes, an F1 V10, a Spitfire, a tractor. [The full list](docs/engines.md).
- **A real exhaust to change.** Equal-length headers, high-flow cats, catless downpipes, X- and H-pipes, sport and race mufflers, straight pipes, open headers. Each one changes the pipes in the simulation, so the sound changes for the same reason it does on a car. A built-in dyno shows the power and loudness next to stock. [How parts work](docs/exhaust-and-tune.md).
- **A tune to change.** Pops and burble: how many, how loud, how sharp, for how long. The brap between dual-clutch shifts. Anti-lag, launch control, boost, blow-off valves, cams, redline. [Every setting](docs/exhaust-and-tune.md#the-tune).
- **An engine you can see into.** Pistons, valves, cams and turbos move in step with the simulation, headers glow with the heat, and you can turn it, take it apart, or slow time down, up to 1,000 times. Then zoom in and watch the air curl into a cylinder, the spark light it, the flame spread, and the pressure waves run through the pipes.
- **A look at how the sound is made.** Slow the running engine down up to 500 times and follow one cylinder through intake, compression, combustion and exhaust, until its pulses are a note. Then take the muffler off, and see how a turbo and a supercharger pack the air and why one whistles and the other whines. It is drawn from the engine you hear while it runs. [How it works](docs/how-it-works.md).
- **Guess the engine.** You hear one, you pick from six. Easy, hard, endless, and five a day that are the same for everyone.
- **In your pocket.** Native apps for Android, iPhone and iPad that never need a connection, with pedals under your thumbs and an engine you can feel. [The phone apps](docs/phones.md).
- **Places to listen.** Behind it, in the engine bay, in the cabin, by the side of the road with real Doppler shift, or in a tunnel. Record any of it to a WAV file.

![Four cylinders of a Honda Integra Type R, 200 times slower than real: cold air swirling in, hot gas on its way out, and a flame with a blue front spreading from the spark plug](docs/screenshots/desktop-fire.jpg)

| | |
|---|---|
| ![Exhaust parts with pressure waves in slow motion](docs/screenshots/desktop-exhaust.jpg) | ![Pops and burble settings](docs/screenshots/desktop-tune.jpg) |
| ![The engine taken apart](docs/screenshots/desktop-apart.jpg) | ![Guess the engine](docs/screenshots/desktop-quiz.jpg) |
| ![Choosing from 75 engines](docs/screenshots/desktop-engines.jpg) | ![Settings](docs/screenshots/desktop-settings.jpg) |

| | | | |
|---|---|---|---|
| ![The phone app: a Ferrari 458 flat out in fourth](docs/screenshots/app-drive.jpg) | ![The phone app: a straight pipe on a BMW M3](docs/screenshots/app-build.jpg) | ![The phone app: a four-rotor Mazda popping on the overrun](docs/screenshots/app-rotary.jpg) | ![The phone app: a radial aircraft engine](docs/screenshots/app-radial.jpg) |

![The phone app on its side](docs/screenshots/app-sideways.jpg)

## Get it

| | |
|---|---|
| **Windows** | [Manifold-Setup.exe](https://github.com/au12/Manifold/releases/latest/download/Manifold-Setup.exe). Windows 10 or 11. It is not signed: if Windows says it protected your PC, choose More info, then Run anyway. |
| **Mac** | [Manifold.pkg](https://github.com/au12/Manifold/releases/latest/download/Manifold.pkg), or `curl -fsSL https://raw.githubusercontent.com/au12/Manifold/main/get.sh \| bash`. macOS 13 or later, Apple Silicon or Intel. |
| **Android** | `Manifold-X.Y.Z.apk` on the [newest release](https://github.com/au12/Manifold/releases/latest). Android 12 or later, phones and tablets. [More](docs/phones.md) |
| **iPhone, iPad** | A native app too, iOS 17 or later. It isn't in the App Store: it goes to testers through TestFlight, and the release has an unsigned `.ipa` to sign yourself. [More](docs/phones.md#install) |
| **Any phone, from your own server** | Open your server's https address and add it to the home screen. [How](docs/install.md#phones) |
| **Terminal** | The original program that started it. [Build it from source](docs/development.md#the-terminal-program). |

### Unraid

Until it is in Community Applications, add the template by hand. In a terminal on the server:

```sh
wget -P /boot/config/plugins/dockerMan/templates-user https://raw.githubusercontent.com/au12/Manifold/main/unraid/manifold.xml
```

Then Docker, Add Container, and pick Manifold. The page is at `http://your-server:18436`.

### Docker

```sh
docker run -d --name manifold -p 18436:18436 --read-only --cap-drop ALL --restart unless-stopped ghcr.io/au12/manifold:latest
```

There is a [docker-compose.yml](docker-compose.yml) too. The container keeps no data, so there is no volume and there are no settings.

### Reverse proxy

**Use https.** Browsers only allow the fast sound path, installing and offline use on https. On plain http it still plays, with pedals about 50 ms later. In Nginx Proxy Manager, point a host at port 18436 and turn on SSL; WebSockets are not needed. [More](docs/install.md#https)

## Drive

Hold the gas pedal and slide up to press harder. The lever goes from N, which revs freely, to D, which shifts by itself, to M, where you do. **Build** changes the exhaust and the engine.

With a keyboard, **W** is the gas, **S** the brake, **E** and **Q** shift, **Enter** starts and stops, **C** lists the engines and **P** is slow motion. Gamepads work too. [All the controls](docs/controls.md)

## Honest limits

- The physics is simplified. It aims for a believable sound, not engineering accuracy: power is scaled to each car's rated figure, and pipe lengths and cam timings are estimates.
- The engines were tuned by measurement (harmonics, idle, rev times) more than by ear. If yours sounds wrong, [say how](https://github.com/au12/Manifold/issues).
- The Mac and Windows apps are built, installed and started by automatic tests, but have had little use on real desks yet.
- The Android and iPhone apps have been driven through every screen by automatic tests in an emulator and a simulator, not yet on real phones. How they sound, feel and run on yours is worth [an issue](https://github.com/au12/Manifold/issues).
- The web app has been tested in Chrome and in WebKit on Linux.

## More

[Engines](docs/engines.md) · [Exhaust and tune](docs/exhaust-and-tune.md) · [Controls](docs/controls.md) · [Phone apps](docs/phones.md) · [Installing](docs/install.md) · [How it makes sound](docs/how-it-works.md) · [When something is wrong](docs/troubleshooting.md) · [Development](docs/development.md) · [Changelog](CHANGELOG.md) · [Roadmap](ROADMAP.md)

## Credits

- [Firing Order](https://github.com/Meenic/firing-order) by Meenic is the original: the simulation in C++ and the terminal program. This is a fork, and was called Firing Order too until version 2.0.0.
- [keir.is/revving](https://keir.is/revving) by [@probabletrain](https://x.com/probabletrain) set the bar for how an engine page can look and feel. The idea of a live cutaway with instruments round it comes from there; the code and drawings here are new.
- Type: [Barlow](https://tribby.com/barlow/) by Jeremy Tribby, SIL Open Font License.

Car and engine names say what each model was based on. None of the makers are involved.

[MIT license](LICENSE)
