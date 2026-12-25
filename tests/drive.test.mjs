// Does it drive like the car it is named after? The limits are makers' and magazines' figures, and recordings of real engines.
import test from 'node:test';
import assert from 'node:assert/strict';
import { AUTOMATIC, GAS, S, TUNES, engines, start } from './car.mjs';

test('road cars reach 100 km/h about when the real ones do', () => {
  const real = { 'vw-cc': 7.6, 'golf-gti': 6.4, 'honda-s2000': 6.2, 'ferrari-458': 3.4, 'corvette-c6': 4.3 }, got = {};
  for (const id in real) { const c = start(id); c.set(AUTOMATIC, 1); c.set(GAS, 1); got[id] = Number(c.until((s) => s[S.kmh] >= 100, 25).toFixed(1)); }
  console.log(`# 0 to 100 km/h: ${JSON.stringify(got)}`);
  for (const id in real) assert.ok(Math.abs(got[id] / real[id] - 1) < 0.17, `${id}: ${got[id]} s, the real one ${real[id]}`);
});
test('in neutral a family car takes its time to rev, a racing engine does not', () => {
  const up = (id) => { const c = start(id); c.set(GAS, 1); return c.until((s) => s[S.rpm] > c.e.redline * 0.95, 6, 0.005); }, t = Object.fromEntries(['golf-gti', 'vw-cc', 'mx5-na', 'honda-s2000', 'mclaren-f1', 'f1-v10'].map((id) => [id, Number(up(id).toFixed(2))]));
  console.log(`# idle to redline in neutral: ${JSON.stringify(t)}`);
  for (const id of ['golf-gti', 'vw-cc', 'mx5-na']) assert.ok(t[id] > 0.85 && t[id] < 1.5, `${id}: ${t[id]} s`);
  assert.ok(t['f1-v10'] < 0.45 && t['f1-v10'] < t['mclaren-f1'] && t['mclaren-f1'] < t['honda-s2000'] && t['honda-s2000'] < t['golf-gti'], JSON.stringify(t));
});
test('a stock car hardly pops when you lift, a pops tune does', () => {
  const pops = (id, tune) => { const c = start(id, tune); let n = 0; for (let k = 0; k < 2; k++) { c.set(GAS, 1); c.until((s) => s[S.rpm] > c.e.redline * 0.85, 4); c.set(GAS, 0); let seen = c.snap()[S.events]; for (let q = 0; q < 50; q++) { c.hear(0.05); const s = c.snap(); for (let j = 0; j < Math.min(32, s[S.events] - seen); j++) if (s[S.event + j * 3 + 2] % 2) n++; seen = s[S.events]; } } return n / 2; };
  for (const id of ['golf-gti', 'vw-cc', 'honda-s2000']) { const stock = pops(id, {}), tuned = pops(id, TUNES(engines.find((e) => e.id === id))[2][2]); assert.ok(stock <= 2.5, `${id} stock: ${stock} a lift`); assert.ok(tuned > stock + 4, `${id} tuned: ${tuned} a lift`); }
});
test('lifting off under boost opens the blow-off valve for a moment, and one that flutters stays shut', () => {
  const puff = (id) => { const c = start(id); let pulling = 0, open = 0, last = 0; c.set(AUTOMATIC, 1); c.set(GAS, 1); c.until((s) => { pulling = Math.max(pulling, s[S.vent]); return s[S.kmh] > 60 && s[S.boost] > 0.3; }, 12); c.set(GAS, 0); for (let k = 1; k <= 50; k++) { c.hear(0.02); const v = c.snap()[S.vent]; open = Math.max(open, v); if (v > 0.05) last = k * 0.02; } return { pulling, open, last }; };
  for (const id of ['vw-cc', 'golf-gti', 'supra-mk4']) { const p = puff(id); assert.ok(p.pulling === 0 && p.open > 0.3 && p.open <= 1 && p.last > 0.1 && p.last < 0.7, `${id}: ${JSON.stringify(p)}`); }
  for (const id of ['evo-ix', 'golf-tdi', 'honda-s2000']) assert.equal(puff(id).open, 0, id);
});
test('at a steady speed the revs waver a little, as on any road', () => {
  const c = start('vw-cc'); c.set(AUTOMATIC, 1); c.set(GAS, 0.6); c.until((s) => s[S.kmh] > 70, 15); c.set(GAS, 0.2); c.hear(2.5); const gear = c.snap()[S.gear], r = []; for (let k = 0; k < 200; k++) { c.hear(0.02); const s = c.snap(); if (s[S.gear] !== gear) break; r.push(s[S.rpm]); }
  let wobble = 0; const n = r.length - 20; assert.ok(n > 80, `only ${n} steady readings`); for (let k = 10; k < r.length - 10; k++) { let m = 0; for (let j = -10; j <= 10; j++) m += r[k + j] / 21; wobble += (r[k] / m - 1) ** 2 / n; } wobble = 100 * Math.sqrt(wobble);
  assert.ok(wobble > 0.03 && wobble < 0.6, `${wobble.toFixed(3)} %`);                 // 0.1 to 0.5 in recordings
});
test('switched off, an engine is silent', () => {
  for (const id of ['vw-cc', 'mazda-787b']) { const c = start(id); c.set(GAS, 0.6); c.hear(1); c.set(GAS, 0); c.x.fo_ignition(); c.hear(6); c.peak = 0; c.hear(0.5); assert.ok(c.peak < 1e-4, `${id}: ${c.peak}`); }
});
