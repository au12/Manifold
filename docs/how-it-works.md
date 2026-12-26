# How it makes sound

**See it in the app:** press How the sound is made, on the start screen or in Settings. You hear the engine first, then follow one cylinder through its four strokes, up to 500 times slower than real, and ride the pressure pulse down the exhaust until it is sound. Then you can take the muffler off while it runs. Six more pages, also in Settings under Turbos and superchargers, follow the air through a turbo and a supercharger, and let you hear either of them by itself. All of it is drawn from the simulation, and the wave on the screen is the one that goes to your speakers.

![The tour: the flame spreading from the spark plug, with the pressure in the cylinder](screenshots/desktop-tour.jpg)

The simulation runs 96,000 steps a second. In each step:

- Every cylinder has a volume, pressure, temperature and mass of gas. The crank sets the volume.
- Valves or ports open by crank angle, and gas flows through them, up to the speed of sound. It is as hot as it really is: glowing when you press the gas, cold air when you lift.
- Fuel burns over a range of crank angle and raises the pressure, which pushes the piston, which turns the crank.
- Pressure waves travel down each header, meet at the collector, and go on through the turbo, catalyst, resonator, muffler and tailpipe. At every change of width part of the wave turns back, and gas that rushes through takes some of it along, more the harder the engine works. Loud waves steepen as they go: that is rasp.
- A factory silencer has a chamber on the side, tuned to the note that would drone at everyday revs: the gas in its neck swings against it and cancels it. A sport silencer has a smaller one, a race can none, which is why they sound deeper.
- At the tip most of the wave turns back once more. What escapes is what you hear.
- A clutch, the car's own gear ratios, tyres, weight and wind load the engine. The road is a little uneven, so in gear the revs are never quite still.

So the burble of an American V8 is not an effect. Its firing order gives each bank two pulses close together and then a gap, and the pipes carry that out.

## What comes from where

| You hear | Because |
|---|---|
| V8 burble | Uneven pulses on each bank |
| Boxer rumble | One pair of headers is almost a metre longer |
| Lumpy idle | Exhaust leaks back into the intake while both valves are open, and the next charge burns badly |
| Pops on the overrun | Unburnt fuel lights in the hot pipe, or a charge is lit so late that it finishes there |
| Brap between gears | A full charge lit 60 to 90 degrees late during a dual-clutch shift |
| Flutter | The spring of the blow-off valve barely holds the pressure, so it opens and shuts about 15 times a second as it lets go |
| Turbo whistle | The compressor wheel, never perfectly even, pushing the air once a turn, and its blades cutting it. The wheel has weight, so it spools up, and runs on after you lift |
| Blow-off | You lift, the throttle shuts, and the compressed air tears out through a small valve |
| Turbo rasp | Blade tips going faster than sound, on a big wheel at high boost |
| Supercharger whine | Pockets of air let out by the rotors, a set number for each turn of the crank. Each engine has its own ratio and rotors |
| Whine that drops away when you lift | A valve lets the air go around the supercharger. Vacuum behind the throttle opens it, or the computer does |
| Metallic edge | The pipe walls ringing |
| Hiss, flat out | Gas tearing past the edges of the pipes. It grows with the square of its speed, so a car with two or four tailpipes hisses less |
| Ticking at idle | Valves landing on their seats, the chain, and the injectors of a direct-injection engine |

## What you see

The picture shows the same gas, at the same moment.

- **Blue** is cool air on its way in. The denser it is in the simulation, the brighter: faint at idle, where the throttle lets little through, and strong under boost. The piston squeezes it and it warms up, so the blue fades.
- **It never stands still.** Air that streams in past a valve sets the whole charge turning over like a wave. Moving air has momentum, so it keeps turning while the piston stands still at the bottom, and faster the flatter it is squeezed. In a diesel, and where a cylinder has only two valves, it goes round the bore instead. The sound doesn't depend on this turning, so it is the one thing here that is worked out for the picture alone, from the pull of the piston and the timing of the valves.
- **The spark** jumps where the map lights the charge, and lights up the plug, the valves and the piston. A diesel has none. Its fire starts where the jets of fuel reach.
- **The fire** spreads from the plug as fast as the fuel burns, behind a thin blue front that the turning air has folded. Its colour is its heat: pale gold at first, then orange, and red once the piston has taken most of the energy out.
- **Warm gas** is drawn to the exhaust valve, leaves through it as fast as it flows in the simulation, and runs on down the header. Each push moves the one before it along, and it cools on the way.

Slow motion shows each step. At speed they run together, as they would for your eyes. Fire outshines air, so at high revs the cylinders glow orange, and the blue is left in the pipes and ports that lead to them.

## Listening

The exhaust, the intake, the machinery and the road are four separate signals, mixed for where the microphone is. **Outside** stands three metres behind the car, so the engine is further away than the pipes, and each side reaches each ear at its own moment. A car with a loud exhaust hides its valves and injectors, so a V8 rumbles at idle where a family car ticks. The roadside mic delays each signal by its distance from you, so the Doppler shift happens by itself.

A level control like a recorder's halves the steps in loudness: idle stays audible and flat out still hits harder. It is too slow to follow single pulses, and it turns down before a peak arrives, so nothing is cut off.

## Grip

Tyres hold only so much. Flat out in first gear, a Hellcat makes half as much torque again as its rear tyres can take.

**ESC** is on from the start. It works out how much torque the driven wheels can put down in this gear and opens the throttle that far, however hard you push the pedal. From there it eases the throttle on as the car gains speed, and the clutch bites no harder than the tyres can hold. So a Hellcat pulls away on half throttle and has it wide open in second, and you hear that. Where the tyres can take everything, as on a CC, it does nothing.

The light on the button flickers while it holds the throttle back. Switch ESC off and all of it goes to the tyres.

## Checked by measuring

- Each engine starts, idles within 12% of its target and reaches its redline.
- The strongest notes match the firing order. A Subaru's stock headers add notes at 1.5 and 2.5 times crank speed, and those are the rumble. With equal-length ones only 2 and 4 are left, as in a plain four.
- A freer exhaust is louder. At the tailpipe a sport cat-back adds about 10 dB on the CC, 4 on a Corvette and 2 on a Ferrari 458, which is loud from the factory. A race can adds 21, 8 and 5, and a straight pipe 34, 23 and 15.
- With the pedal down in automatic, the CC, Golf GTI, S2000, 458 and Corvette reach 100 km/h within 10% of the real cars' times. A GTI needs 1 second from idle to the redline in neutral and 3.5 to fall back, a Formula 1 V10 takes 0.3 to get there. Launch control, which is brake and gas together, gives the times in magazines.
- Flat out from a standstill, 32 of the 57 cars, bikes and trucks would spin their wheels. With ESC none does. A superbike gets to 100 km/h 6% sooner for it, and no car more than 3% later.
- Every engine makes its rated power. The gas pushes harder or softer by one factor per engine to get there, about 1.2 for a typical one.
- Overtones and the noise between them were compared with recordings of a real Ferrari 458, a BMW M1 Procar and a four-cylinder BAC Mono at the same speed. The recordings are only measured against and are not in the app.
- Flat out in the middle of its revs, a stock four-cylinder has a quarter to half of its sound below 400 Hz, weighted as an ear hears it, and near the redline the middle of the sound lies between 650 and 850 Hz. More below is a drone, more above is a hiss.
- No note stands still while the revs climb. If one does, it is a pipe ringing, and too much of that is what makes an engine sound like a toy.

The model is simplified: gas moves in one dimension, chemistry is a burn curve, and pipe lengths and cam timings are estimates. For the pipes under the car they start from its wheelbase and where the engine and the catalyst sit.
