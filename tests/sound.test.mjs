// Does it sound like an engine? Measured on a slow run through the revs, foot down: a heavy flywheel makes neutral slow enough.
import test from 'node:test';
import assert from 'node:assert/strict';
import { GAS, RATE, S, TUNE, start } from './car.mjs';

const N = 16384, wave = Float64Array.from({ length: N }, (_, i) => 0.5 - 0.5 * Math.cos(2 * Math.PI * i / N));
function spectrum(y, at) {
  const re = new Float64Array(N), im = new Float64Array(N);
  for (let i = 0, j = 0; i < N; i++) { re[j] = y[at + i] * wave[i]; let b = N >> 1; while (j & b) { j ^= b; b >>= 1; } j ^= b; }
  for (let n = 2; n <= N; n *= 2) for (let k = 0; k < n / 2; k++) { const c = Math.cos(2 * Math.PI * k / n), s = -Math.sin(2 * Math.PI * k / n); for (let i = k; i < N; i += n) { const o = i + n / 2, a = re[o] * c - im[o] * s, b = re[o] * s + im[o] * c; re[o] = re[i] - a; im[o] = im[i] - b; re[i] += a; im[i] += b; } }
  return re.map((v, i) => v * v + im[i] * im[i]).subarray(0, N / 2);
}
const BANDS = Array.from({ length: 75 }, (_, i) => 1000 * 2 ** ((i - 42) / 12)), middle = (a) => [...a].sort((p, q) => p - q)[a.length >> 1], hz = RATE / N;
// The strongest note that stays put while the revs climb, in dB above its surroundings. The firing and its overtones move
// through all the bands, so whatever sticks out is a ring of the pipes, and too much of it sounds like a toy.
function standing(y) {
  const sum = new Float64Array(N / 2); for (let k = 0; k + N < y.length; k += N / 4) { const p = spectrum(y, k); let all = 0; for (let i = Math.ceil(150 / hz); i < N / 2; i++) all += p[i]; for (let i = 0; i < N / 2; i++) sum[i] += p[i] / all; }
  const level = BANDS.map((b) => { let t = 0, n = 0; for (let i = Math.ceil(b * 2 ** (-1 / 24) / hz); i < b * 2 ** (1 / 24) / hz; i++) { t += sum[i]; n++; } return 10 * Math.log10(t / n + 1e-20); });
  const mid = level.map((_, k) => { const w = Math.min(9, k, level.length - 1 - k); return middle(level.slice(k - w, k + w + 1)); }), smooth = mid.map((_, k) => { let t = 0; for (let j = -4; j <= 4; j++) t += mid[Math.max(0, Math.min(mid.length - 1, k + j))] / 9; return t; });
  return Math.max(...BANDS.map((b, i) => (b > 400 && b < 5000 ? level[i] - smooth[i] : 0)));
}
const loud = (y) => { let low = 0, t = 0; for (const v of y) { low += 0.0634 * (v - low); t += (v - low) ** 2; } return 10 * Math.log10(t / y.length + 1e-12); };      // with less bass, as an ear hears it
const sounds = Object.fromEntries(['vw-cc', 'golf-gti', 'honda-s2000', 'mx5-na', 'bmw-435i', 'bmw-m5-e60', 'corvette-c6', 'ferrari-458', 'street-triple'].map((id) => {
  const c = start(id), idle = loud(c.hear(1)), parts = []; c.set(TUNE.flywheel, 8); c.x.fo_retune(); c.set(GAS, 1); let r = 0;
  for (let k = 0; k < 60 && r < 0.95; k++) { const y = c.hear(0.256); r = c.snap()[S.rpm] / c.e.redline; if (r > 0.3) parts.push(y); }
  const y = new Float32Array(parts.length * parts[0].length); parts.forEach((p, k) => y.set(p, k * p.length)); c.set(GAS, 0); c.hear(0.4);
  return [id, { note: standing(y), idle, low: loud(parts[0]), top: loud(parts.at(-1)), lifted: loud(c.hear(0.3)), peak: c.peak }];
}));
test('no note stands still while the revs climb', () => {
  console.log(`# strongest standing note, dB: ${Object.entries(sounds).map(([id, s]) => `${id} ${s.note.toFixed(1)}`).join(', ')}`);
  for (const id in sounds) assert.ok(sounds[id].note < 6.9, `${id}: ${sounds[id].note.toFixed(1)} dB`);
});
test('loud where a real one is loud: idle, pulling, flat out, foot off', () => {
  for (const id in sounds) {
    const s = sounds[id], text = `${id} ${JSON.stringify(s, (k, v) => (typeof v === 'number' ? Math.round(v * 10) / 10 : v))}`;
    assert.ok(s.top - s.idle > 9, text); assert.ok(s.top - s.low > 3, text); assert.ok(s.top - s.lifted > 1, text); assert.ok(s.peak < 0.95, text);
  }
});
