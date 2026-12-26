// Does it drive like the car it is named after? The limits are makers' and magazines' figures, and recordings of real engines.
import test from 'node:test';
import assert from 'node:assert/strict';
import { AUTOMATIC, ESC, FLAG, GAS, S, TUNES, engines, start } from './car.mjs';

test('road cars reach 100 km/h about when the real ones do', () => {
  const real = { 'vw-cc': 7.6, 'golf-gti': 6.4, 'honda-s2000': 6.2, 'ferrari-458': 3.4, 'corvette-c6': 4.3 }, got = {};
  for (const id in real) { const c = start(id); c.set(AUTOMATIC, 1); c.set(GAS, 1); got[id] = Number(c.until((s) => s[S.kmh] >= 100, 25).toFixed(1)); }
  console.log(`# 0 to 100 km/h: ${JSON.stringify(got)}`);
  for (const id in real) assert.ok(Math.abs(got[id] / real[id] - 1) < 0.17, `${id}: ${got[id]} s, the real one ${real[id]}`);
});
test('ESC keeps strong cars from spinning their wheels and costs hardly any time', () => {
  const pull = (id, esc) => { const c = start(id); let slip = 0, eased = 0, n = 0; if (esc !== undefined) c.set(ESC, esc); c.set(AUTOMATIC, 1); c.set(GAS, 1); const t = c.until((s) => { slip = Math.max(slip, s[S.slip]); eased += (s[S.flags] & FLAG.traction) > 0; n++; return s[S.kmh] >= 100; }, 12); return { t: Number(t.toFixed(2)), slip: Number(slip.toFixed(2)), eased: eased / n }; }, got = {};
  for (const id of ['hellcat', 'ferrari-812', 'panigale-v4', 'f1-v10']) {
    const on = pull(id), off = pull(id, 0); got[id] = [on.t, off.t, on.slip, off.slip];
    assert.ok(on.slip < 0.18 && on.eased > 0.2, `${id}, on as it comes: ${JSON.stringify(on)}`); assert.ok(off.slip > 0.5 && !off.eased, `${id}, off: ${JSON.stringify(off)}`); assert.ok(on.t < off.t * 1.05, `${id}: ${on.t} s, without ${off.t}`);
  }
  console.log(`# to 100 km/h with ESC and without, and the most the tyres slip: ${JSON.stringify(got)}`); assert.equal(pull('vw-cc').eased, 0, 'a CC has grip to spare');
});
test('ESC eases the throttle, it does not stutter: nothing jumps and no charge is dropped', () => {
  const c = start('hellcat'); c.set(AUTOMATIC, 1); c.set(GAS, 1); c.until((s) => s[S.gear] === 1 && s[S.kmh] > 15, 5); let was = c.snap()[S.throttle], jump = 0, eased = 0, seen = c.snap()[S.events], dropped = 0;
  for (let k = 0; k < 40; k++) { c.hear(0.02); const s = c.snap(); jump = Math.max(jump, Math.abs(s[S.throttle] - was)); was = s[S.throttle]; eased += (s[S.flags] & FLAG.traction) > 0; for (let j = 0; j < Math.min(32, s[S.events] - seen); j++) if (s[S.event + j * 3 + 2] === 2) dropped++; seen = s[S.events]; if (s[S.gear] !== 1) break; }
  assert.ok(eased > 30 && jump < 0.12 && dropped === 0, `eased in ${eased} of 40 readings, largest step ${jump.toFixed(2)}, ${dropped} charges dropped`);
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
test('lifting off under boost opens the blow-off valve for a moment, also one that flutters', () => {
  const puff = (id) => { const c = start(id); let pulling = 0, open = 0, last = 0; c.set(AUTOMATIC, 1); c.set(GAS, 1); c.until((s) => { pulling = Math.max(pulling, s[S.vent]); return s[S.kmh] > 60 && s[S.boost] > 0.3; }, 12); c.set(GAS, 0); for (let k = 1; k <= 50; k++) { c.hear(0.02); const v = c.snap()[S.vent]; open = Math.max(open, v); if (v > 0.05) last = k * 0.02; } return { pulling, open, last }; };
  for (const id of ['vw-cc', 'golf-gti', 'supra-mk4', 'evo-ix', 'skyline-r34']) { const p = puff(id); assert.ok(p.pulling === 0 && p.open > 0.3 && p.open <= 1 && p.last > 0.1 && p.last < 1.1, `${id}: ${JSON.stringify(p)}`); }
  for (const id of ['golf-tdi', 'honda-s2000']) assert.equal(puff(id).open, 0, id);
});
test('at a steady speed the revs waver a little, as on any road', () => {
  const c = start('vw-cc'); c.set(AUTOMATIC, 1); c.set(GAS, 0.6); c.until((s) => s[S.kmh] > 70, 15); c.set(GAS, 0.2); c.hear(2.5); const gear = c.snap()[S.gear], r = []; for (let k = 0; k < 200; k++) { c.hear(0.02); const s = c.snap(); if (s[S.gear] !== gear) break; r.push(s[S.rpm]); }
  let wobble = 0; const n = r.length - 20; assert.ok(n > 80, `only ${n} steady readings`); for (let k = 10; k < r.length - 10; k++) { let m = 0; for (let j = -10; j <= 10; j++) m += r[k + j] / 21; wobble += (r[k] / m - 1) ** 2 / n; } wobble = 100 * Math.sqrt(wobble);
  assert.ok(wobble > 0.03 && wobble < 0.6, `${wobble.toFixed(3)} %`);                 // 0.1 to 0.5 in recordings
});
test('switched off, an engine is silent', () => {
  for (const id of ['vw-cc', 'mazda-787b']) { const c = start(id); c.set(GAS, 0.6); c.hear(1); c.set(GAS, 0); c.x.fo_ignition(); c.hear(6); c.peak = 0; c.hear(0.5); assert.ok(c.peak < 1e-4, `${id}: ${c.peak}`); }
});
test('settings at their limits do not stop an engine: the lightest flywheel, no boost', () => {
  for (const id of ['honda-s2000', 'yamaha-r1', 'ducati-1098', 'harley']) {
    const c = start(id, { flywheel: 0.4 }); let low = 1e9, sound = 1; c.hear(1); for (let k = 0; k < 40; k++) { c.peak = 0; c.hear(0.1); low = Math.min(low, c.snap()[S.rpm]); sound = Math.min(sound, c.peak); }
    assert.ok(low > 0.6 * c.e.idle && sound > 0.01, `${id}: down to ${low.toFixed(0)} rpm at idle, quietest ${sound.toFixed(3)}`);
  }
  for (const id of ['hellcat', 'gasser-55']) { const c = start(id, { boost: 0 }); c.set(GAS, 1); c.hear(1); c.peak = 0; c.hear(0.5); assert.ok(c.peak > 0.1, `${id} without boost: ${c.peak}`); }
});
test('light engines keep idling: a superbike with the race map, a Rotary with the lightest flywheel', () => {
  for (const [id, tune] of [['panigale-v4', TUNES(engines.find((e) => e.id === 'panigale-v4')).find((t) => t[0] === 'Race')[2]], ['rx3-peripheral', { flywheel: 0.4 }]]) {
    const c = start(id, tune); let died = 0, ran = true; for (let k = 0; k < 600; k++) { c.hear(0.05); const runs = c.snap()[S.flags] % 2 > 0; if (ran && !runs) died++; ran = runs; }
    assert.ok(died < 2, `${id}: stopped ${died} times in half a minute`);
  }
});
test('the K04 on the CC takes a moment, then pulls: a hard pull in third from 1,500 rpm', () => {
  const kits = engines.find((e) => e.id === 'vw-cc').kits, got = {};
  for (const k of kits) {
    const c = start('vw-cc', k.tune); for (let n = 0; n < 3; n++) { c.x.fo_shift(1); c.set(GAS, 0.3); c.hear(1.2); } c.set(GAS, 0); c.until((s) => s[S.rpm] < 1500, 20);
    c.set(GAS, 1); c.until((s) => s[S.boost] > 0.9 * k.tune.boost, 12); const s = c.snap(); got[k.name] = Math.round(s[S.rpm]); assert.equal(s[S.gear], 3);
  }
  console.log(`# nine tenths of the boost at, rpm: ${JSON.stringify(got)}`); for (const k in got) assert.ok(got[k] > 2700 && got[k] < 3900, `${k}: ${got[k]}`);
});
