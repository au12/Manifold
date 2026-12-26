// A car for the tests: the module the apps use, one engine started, and a few ways to drive and listen.
// Needs dist/ (node tools/build-web.mjs).
import { readFileSync } from 'node:fs';
globalThis.addEventListener ||= () => {};
const root = new URL('../', import.meta.url), js = (f) => import(new URL(`web/public/js/${f}`, root));
const mod = new WebAssembly.Module(readFileSync(new URL('dist/engine.wasm', root))), need = {}; for (const i of WebAssembly.Module.imports(mod)) (need[i.module] ||= {})[i.name] = () => 52;
export const engines = JSON.parse(readFileSync(new URL('dist/engines.json', root)));
export const { FLAG, S, TUNE } = await js('audio.js'), { TUNES } = await js('garage.js');
export const GAS = 0, BRAKE = 1, VOLUME = 3, MIC = 4, PACE = 5, AUTOMATIC = 7, ESC = 8, RATE = 48000;
const BLOCK = 128;

// An engine that has been running for two seconds, and what to do with it.
export function start(id, tune = {}) {
  const i = engines.findIndex((e) => e.id === id), e = engines[i], x = new WebAssembly.Instance(mod, need).exports; x._initialize?.();
  x.fo_select(i, ...e.levels); for (const k in tune) x.fo_set(TUNE[k], tune[k]); x.fo_retune(); x.fo_start(1);
  const car = {
    e, x, peak: 0, set: (k, v) => x.fo_set(k, v), snap: () => new Float32Array(x.memory.buffer, x.fo_snapshot(), 752).slice(),
    // Lets time pass and returns the sound, both ears as one.
    hear(secs) {
      const y = new Float32Array(Math.ceil(secs * RATE / BLOCK) * BLOCK);
      for (let n = 0; n < y.length; n += BLOCK) { const a = new Float32Array(x.memory.buffer, x.fo_render(BLOCK), BLOCK * 2); for (let j = 0; j < BLOCK; j++) { y[n + j] = (a[2 * j] + a[2 * j + 1]) / 2; car.peak = Math.max(car.peak, Math.abs(a[2 * j]), Math.abs(a[2 * j + 1])); } }
      return y;
    },
    // Waits until the snapshot says so, and returns the seconds it took.
    until(done, limit, step = 0.02) { let t = 0; while (t < limit) { car.hear(step); t += Math.ceil(step * RATE / BLOCK) * BLOCK / RATE; if (done(car.snap())) return t; } return limit; },
  };
  car.hear(2); return car;
}
