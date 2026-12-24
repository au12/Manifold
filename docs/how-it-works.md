# How it makes sound

The simulation runs 96,000 steps a second. In each step:

- Every cylinder has a volume, pressure, temperature and mass of gas. The crank sets the volume.
- Valves or ports open by crank angle, and gas flows through them, up to the speed of sound.
- Fuel burns over a range of crank angle and raises the pressure, which pushes the piston, which turns the crank.
- Pressure waves travel down each header, meet at the collector, and go on through the turbo, catalyst, resonator, muffler and tailpipe. At every change of width part of the wave turns back. Loud waves steepen as they go: that is rasp.
- At the tip most of the wave turns back once more. What escapes is what you hear.
- A clutch, gearbox, tyres and the car's weight load the engine.

So the burble of an American V8 is not an effect. Its firing order gives each bank two pulses close together and then a gap, and the pipes carry that out.

## What comes from where

| You hear | Because |
|---|---|
| V8 burble | Uneven pulses on each bank |
| Boxer rumble | One pair of headers is almost a metre longer |
| Lumpy idle | Exhaust leaks back into the intake while both valves are open, and the next charge burns badly |
| Pops on the overrun | Unburnt fuel lights in the hot pipe, or a charge is lit so late that it finishes there |
| Brap between gears | A full charge lit 60 to 90 degrees late during a dual-clutch shift |
| Flutter | Air chopping back through the compressor when the throttle shuts |
| Supercharger whine | Rotor lobes meshing, tied to crank speed |
| Metallic edge | The pipe walls ringing |

## Listening

The exhaust, the intake, the machinery and the road are four separate signals, mixed for where the microphone is. The roadside mic delays each one by its distance from you, so the Doppler shift happens by itself.

## Checked by measuring

- Each engine starts, idles within 12% of its target and reaches its redline.
- The strongest notes match the firing order. A Subaru's stock headers put most of the sound at 1.5 times crank speed; equal-length ones move it to 2, as a plain four has.
- Averaged over the rev range, a Golf GTI goes up by about 6 dB with a sport cat-back, 16 with a straight pipe and 21 with open headers.
- Simulated peak power lands within about a third of the rated figure for most of the road cars. Bikes, race engines and a few others are further off. The numbers on screen are scaled to match the rating.

The model is simplified: gas moves in one dimension, chemistry is a burn curve, and pipe lengths and cam timings are estimates.
