<p align="center"><img src="icon.png" width="112" alt=""></p>
<h1 align="center">Manifold</h1>
<p align="center">Sixty-one engines you can hear, see into, modify and drive.<br>A physics-based engine sound simulator. There are no recordings: you hear gas leaving cylinders, worked out as you listen.</p>

![A Ferrari 458's V8 at 9,000 rpm, drawn in cutaway on its own rev counter, with glowing headers](docs/screenshots/desktop-drive.jpg)

## What it does

- **Sixty-one engines.** V8s, sixes, fives, rotaries, boxers, bikes, an F1 V10, a Spitfire, a tractor. [The full list](docs/engines.md).
- **A real exhaust to change.** Equal-length headers, high-flow cats, catless downpipes, X- and H-pipes, sport and race mufflers, straight pipes, open headers. Each one changes the pipes in the simulation, so the sound changes for the same reason it does on a car. A built-in dyno shows the power and loudness next to stock. [How parts work](docs/exhaust-and-tune.md).
- **A tune to change.** Pops and burble: how many, how loud, how sharp, for how long. The brap between dual-clutch shifts. Anti-lag, launch control, boost, blow-off valves, cams, redline. [Every setting](docs/exhaust-and-tune.md#the-tune).
- **An engine you can see into.** Pistons, valves, cams and turbos move in step with the simulation, headers glow with the heat, and you can turn it, take it apart, or slow time down by 50 and watch the pressure waves run through the pipes.
- **Guess the engine.** You hear one, you pick from six. Easy, hard, endless, and five a day that are the same for everyone.
- **Places to listen.** Behind it, in the engine bay, in the cabin, by the side of the road with real Doppler shift, or in a tunnel. Record any of it to a WAV file.

| | |
|---|---|
| ![Exhaust parts with pressure waves in slow motion](docs/screenshots/desktop-exhaust.jpg) | ![Pops and burble settings](docs/screenshots/desktop-tune.jpg) |
| ![The engine taken apart](docs/screenshots/desktop-apart.jpg) | ![Guess the engine](docs/screenshots/desktop-quiz.jpg) |

| | | | |
|---|---|---|---|
| ![Driving on a phone](docs/screenshots/mobile-drive.jpg) | ![Changing the exhaust on a phone](docs/screenshots/mobile-exhaust.jpg) | ![The quiz on a phone](docs/screenshots/mobile-quiz.jpg) | ![A radial aircraft engine](docs/screenshots/mobile-radial.jpg) |

## Get it

| | |
|---|---|
| **Windows** | [Manifold-Setup.exe](https://github.com/au12/Manifold/releases/latest/download/Manifold-Setup.exe). Windows 10 or 11. It is not signed: if Windows says it protected your PC, choose More info, then Run anyway. |
| **Mac** | [Manifold.pkg](https://github.com/au12/Manifold/releases/latest/download/Manifold.pkg), or `curl -fsSL https://raw.githubusercontent.com/au12/Manifold/main/get.sh \| bash`. macOS 13 or later, Apple Silicon or Intel. |
| **iPhone, iPad, Android** | Open your own server's https address and add it to the home screen. After that it works offline. [How](docs/install.md#phones) |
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

Hold **W** to rev, **E** and **Q** to shift, **S** to brake, **Enter** to start and stop. **C** lists the engines, **X** opens the exhaust and tune, **P** is slow motion. Phones get pedals, and gamepads work. [All the controls](docs/controls.md)

## Honest limits

- The physics is simplified. It aims for a believable sound, not engineering accuracy: power is scaled to each car's rated figure, and pipe lengths and cam timings are estimates.
- The engines were tuned by measurement (harmonics, idle, rev times) more than by ear. If yours sounds wrong, [say how](https://github.com/au12/Manifold/issues).
- The Mac and Windows apps are built, installed and started by automatic tests, but have had little use on real desks yet.
- It has been tested in Chrome and in WebKit on Linux, not yet on a real iPhone.

## More

[Engines](docs/engines.md) · [Exhaust and tune](docs/exhaust-and-tune.md) · [Controls](docs/controls.md) · [Installing](docs/install.md) · [How it makes sound](docs/how-it-works.md) · [When something is wrong](docs/troubleshooting.md) · [Development](docs/development.md) · [Changelog](CHANGELOG.md) · [Roadmap](ROADMAP.md)

## Credits

- [Firing Order](https://github.com/Meenic/firing-order) by Meenic is the original: the simulation in C++ and the terminal program. This is a fork, and was called Firing Order too until version 2.0.0.
- [keir.is/revving](https://keir.is/revving) by [@probabletrain](https://x.com/probabletrain) set the bar for how an engine page can look and feel. The idea of a live cutaway with instruments round it comes from there; the code and drawings here are new.
- Type: [Barlow](https://tribby.com/barlow/) by Jeremy Tribby, SIL Open Font License.

Car and engine names say what each model was based on. None of the makers are involved.

[MIT licence](LICENSE)
