# When something is wrong

Open Settings, Help and support, **Check everything**. It looks at the sound, the simulation, the picture and offline use, and says what to do.

- **No sound:** check the device's volume and the browser tab's mute. Tap Start again: browsers pause sound when a page has been in the background.
- **Crackling:** the device cannot keep up. Close other apps, or pick an engine with fewer cylinders. The check shows how much of its time the simulation uses.
- **Pedals feel late:** the page is on http, or you are on Bluetooth headphones, which add up to a quarter of a second. A phone's browser always keeps 80 ms of sound ready, so that it doesn't crackle.
- **Jerky picture:** within a few seconds it lowers its detail by itself, as far as it needs to run evenly. Settings, Picture can keep it low.
- **No engine drawn:** WebGL 2 is off. Turn on hardware acceleration in the browser. Everything else still works.

## Reports

**Make a report** saves one file. It opens with a summary that names the likely cause, then the checks, the last crash, your build and the newest lines of the record. Web addresses, IP addresses, email addresses and user names in file paths are removed as each line is written. Nothing is sent.

The phone apps' report also says how the app last ended, and it is shared from the phone's own share sheet.

**Debug mode** records in detail for a week, then switches itself off. **Mark this moment** adds a line when something goes wrong.
