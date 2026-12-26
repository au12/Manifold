// Does it sound like an engine? Measured on a slow run through the revs, foot down: a heavy flywheel makes neutral slow enough.
import test from 'node:test';
import assert from 'node:assert/strict';
import { BRAKE, GAS, MIC, PACE, RATE, S, TUNE, TUNES, VOLUME, engines, start } from './car.mjs';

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
// How deep and how shrill: the share of the sound below 400 Hz, in percent, and the note with as much sound above as below, Hz. Weighted as an ear hears it (dB(A)).
const ear = (f) => { const q = f * f; return (1.2589 * (12194 ** 2 * q * q) / ((q + 20.6 ** 2) * Math.sqrt((q + 107.7 ** 2) * (q + 737.9 ** 2)) * (q + 12194 ** 2))) ** 2; };
function tone(y) {
  let all = 0, low = 0, sum = 0; for (let k = 0; k + N <= y.length; k += N / 2) { const p = spectrum(y, k); for (let i = 8; i < N / 2; i++) { const v = p[i] * ear(i * hz); all += v; sum += v * Math.log2(i * hz); if (i * hz < 400) low += v; } }
  return [100 * low / all, 2 ** (sum / all)];
}
const join = (parts) => { const y = new Float32Array(parts.reduce((n, p) => n + p.length, 0)); let at = 0; for (const p of parts) { y.set(p, at); at += p.length; } return y; };
const loud = (y) => { let low = 0, t = 0; for (const v of y) { low += 0.0634 * (v - low); t += (v - low) ** 2; } return 10 * Math.log10(t / y.length + 1e-12); };      // with less bass, as an ear hears it
const pull = (id, tune) => {
  const c = start(id, tune), waiting = c.hear(1), idle = loud(waiting), parts = [], pulling = [], high = []; c.set(TUNE.flywheel, 8); c.x.fo_retune(); c.set(GAS, 1); let r = 0;
  for (let k = 0; k < 60 && r < 0.95; k++) { const y = c.hear(0.256); r = c.snap()[S.rpm] / c.e.redline; if (r > 0.3) { parts.push(y); if (r < 0.65) pulling.push(y); if (r > 0.8) high.push(y); } }
  c.set(GAS, 0); c.hear(0.4);
  return { note: standing(join(parts)), deep: tone(join(pulling))[0], shrill: tone(join(high))[1], rumble: tone(waiting)[0], idle, low: loud(parts[0]), top: loud(parts.at(-1)), lifted: loud(c.hear(0.3)), peak: c.peak };
};
const sounds = Object.fromEntries(['vw-cc', 'golf-gti', 'honda-s2000', 'mx5-na', 'bmw-435i', 'audi-rs3', 'bmw-m5-e60', 'corvette-c6', 'ferrari-458', 'street-triple'].map((id) => [id, pull(id)]));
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
test('flat out it neither drones nor hisses', () => {
  console.log(`# below 400 Hz while pulling, and the middle of the sound near the redline: ${Object.entries(sounds).map(([id, s]) => `${id} ${s.deep.toFixed(0)} % ${s.shrill.toFixed(0)} Hz`).join(', ')}`);
  for (const id in sounds) { const s = sounds[id]; assert.ok(s.deep < 65, `${id}: ${s.deep.toFixed(0)} % of the sound lies below 400 Hz`); assert.ok(s.shrill > 450 && s.shrill < 1150, `${id}: ${s.shrill.toFixed(0)} Hz`); }
});
test('at idle a V8 rumbles and a family car ticks', () => {
  console.log(`# below 400 Hz at idle: ${Object.entries(sounds).map(([id, s]) => `${id} ${s.rumble.toFixed(0)} %`).join(', ')}`);
  assert.ok(sounds['corvette-c6'].rumble > 10, `corvette-c6: ${sounds['corvette-c6'].rumble.toFixed(1)} %`); assert.ok(sounds['corvette-c6'].rumble > sounds['golf-gti'].rumble);
});
const step = (y) => { let m = 0; for (let i = 1; i < y.length; i++) m = Math.max(m, Math.abs(y[i] - y[i - 1])); return m; };      // the largest jump from one sample to the next
test('another microphone, slow motion or volume does not click', () => {
  const c = start('golf-gti'), got = {}; c.set(GAS, 0.5); c.hear(1); const calm = step(c.hear(0.5));
  for (const [what, k, values] of [['microphone', MIC, [1, 2, 0, 2, 1, 0]], ['slow motion', PACE, [0.1, 1, 0.1, 1]], ['volume', VOLUME, [0.3, 0.8]], ['only the turbo', 18, [1, 0, 1, 0]]]) { got[what] = 0; for (const v of values) { c.hear(0.137); c.set(k, v); got[what] = Math.max(got[what], step(c.hear(0.05))); } }
  console.log(`# largest step in the wave: ${calm.toFixed(3)} untouched, ${Object.entries(got).map(([k, v]) => `${k} ${v.toFixed(3)}`).join(', ')}`);
  for (const k in got) assert.ok(got[k] < Math.max(0.16, 3 * calm), `${k}: ${got[k].toFixed(3)} against ${calm.toFixed(3)}`);
});
test('a throttle that shuts under boost does not crack', () => {
  for (const id of ['golf-gti', 'vw-cc', 'skyline-r34']) {
    const c = start(id); c.set(GAS, 1); c.hear(0.4); const calm = step(c.hear(0.3)), limiter = step(c.hear(1)); c.set(GAS, 0); const lift = step(c.hear(0.6));
    assert.ok(Math.max(limiter, lift) < Math.max(0.16, 3 * calm), `${id}: ${limiter.toFixed(3)} at the limiter and ${lift.toFixed(3)} after the lift against ${calm.toFixed(3)}`);
  }
});
// The fart engine: every map its own, the brake holds it in, and what was held in comes out.
// Slaps of the lips in a second, from where they were 32 times in every 64th of one.
const slaps = (c, secs) => { let n = 0, was = false; const times = Math.round(secs * 62.5); for (let k = 0; k < times; k++) { c.hear(0.016); for (const v of c.snap().subarray(S.lips + 1, S.lips + 33)) { const open = v > 0.02; if (open && !was) n++; was = open; } } return n / secs; };
test('the fart engine has a kind for every occasion', () => {
  const e = engines.find((q) => q.flap), rate = {}, level = {}; for (const [name, , tune] of TUNES(e)) { const c = start(e.id, tune); c.set(GAS, 1); c.hear(0.3); rate[name] = slaps(c, 1.5); level[name] = loud(c.hear(0.5)); }
  console.log(`# slaps a second: ${Object.entries(rate).map(([k, v]) => `${k} ${v.toFixed(0)}`).join(', ')}`);
  // Adam chose slow, ragged flaps, 20 to 80 a second, and didn't like squeaks. Another luck each time, so with some room.
  for (const k in rate) { assert.ok(rate[k] > 12 && rate[k] < 130, `${k} flaps ${rate[k].toFixed(0)} times a second`); assert.ok(level[k] > level.Stock - 9, `${k}: ${JSON.stringify(level)}`); }
  assert.ok(rate['Loose seal'] < 0.6 * rate.Stock && rate['It was the chair'] < 0.6 * rate.Stock, JSON.stringify(rate));
  const c = start(e.id); c.set(GAS, 0.1); c.hear(0.5); assert.ok(slaps(c, 2) > 8, 'a little gas is enough');
});
test('the brake holds it in, and then it has to go', () => {
  const id = engines.find((q) => q.flap).id, c = start(id), long = (held) => { c.hear(4); c.set(BRAKE, 1); c.hear(held); const full = c.snap()[S.bag]; c.set(BRAKE, 0); let t = 0, last = 0; while (t < 5) { t += 0.1; if (slaps(c, 0.1) > 15) last = t; else if (t - last > 0.35) break; } return { full, last }; };
  const a = long(0.5), b = long(5); assert.ok(b.full > a.full + 0.1 && b.last > a.last + 0.7, JSON.stringify([a, b]));
  c.hear(4); c.set(GAS, 1); c.set(BRAKE, 1); c.hear(0.4); assert.ok(slaps(c, 0.3) < 5, 'nothing gets out at once');
  c.set(BRAKE, 0); c.set(GAS, 0); let quiet = 0, heard = 0; c.hear(5); for (let k = 0; k < 120; k++) { if (slaps(c, 0.128) > 0) heard++; else quiet++; } assert.ok(heard > 2 && quiet > heard, `at idle it is heard ${heard} times of ${heard + quiet}`);
});

// How much louder the blower makes the band of 2 % around a note, dB. at: turns of the crank it takes for one wave, or a function of the snapshot.
const near = (y, hz0) => { const p = spectrum(y, 0); let t = 0; for (let i = Math.floor(hz0 * 0.99 / hz); i <= hz0 * 1.01 / hz; i++) t += p[i]; return 10 * Math.log10(t + 1e-20); };
const climb = (id, tune, share) => { const c = start(id, { flywheel: 8, ...tune }); c.set(MIC, 1); c.set(GAS, 1); c.until((s) => s[S.rpm] > c.e.redline * share, 12); return c; };
test('every supercharger whines at the pitch of its own rotors', () => {
  const orders = { 'mini-r53': 2.06 * 6, hellcat: 2.36 * 5, 'gasser-55': 1.15 * 6, spitfire: 9.09 }, got = {};
  for (const id in orders) { const [on, off] = [{}, { whistle: 0 }].map((tune) => { const c = climb(id, tune, 0.6), a = c.snap()[S.rpm], y = c.hear(N / RATE), rpm = (a + c.snap()[S.rpm]) / 2; return near(y, orders[id] * rpm / 60); }); got[id] = Number((on - off).toFixed(1)); }
  console.log(`# the note of the rotors above the engine without them, dB: ${JSON.stringify(got)}`); for (const id in got) assert.ok(got[id] > 6, `${id}: ${got[id]} dB`);
});
test('a smaller pulley makes the Mini whine higher', () => {
  const { tune, parts } = engines.find((e) => e.id === 'mini-r53').kits[0], order = 2.06 * 6 * (2 / 1.7) ** 0.8, [on, off] = [tune, { ...tune, whistle: 0 }].map((t) => { const c = climb('mini-r53', t, 0.6), a = c.snap()[S.rpm], y = c.hear(N / RATE); return near(y, order * (a + c.snap()[S.rpm]) / 120); });
  assert.ok(parts.muffler === 1 && on - off > 6, `${(on - off).toFixed(1)} dB`);
});
test('the Mini and the Hellcat do not whine alike', () => {
  const colour = (id, order) => { const c = climb(id, {}, 0.6), a = c.snap()[S.rpm], y = c.hear(N / RATE), f = order * (a + c.snap()[S.rpm]) / 120, one = near(y, f); return [2, 3, 4, 1.5].map((k) => near(y, f * k) - one); }, mini = colour('mini-r53', 2.06 * 6), cat = colour('hellcat', 2.36 * 5);
  console.log(`# overtones 2, 3, 4 and the note at 1.5 against the note itself, dB: Mini ${mini.map((v) => v.toFixed(0))}, Hellcat ${cat.map((v) => v.toFixed(0))}`); assert.ok(mini[3] > -14 && mini[3] < -2, `the Mini's note between the two, ${mini[3].toFixed(0)} dB`); assert.ok(mini[0] - mini[2] > cat[0] - cat[2] + 6, 'the screws are strong in the high overtones, the Roots in the low ones');
});
test('the whine goes when you lift, because the vacuum opens the bypass, and comes back with the gas', () => {
  const whine = (c) => { const a = c.snap()[S.rpm], y = c.hear(N / RATE); return near(y, 2.06 * 6 * (a + c.snap()[S.rpm]) / 120); }, c = climb('mini-r53', {}, 0.7), pulling = whine(c); c.set(GAS, 0); c.hear(0.25); const lifted = whine(c); c.set(GAS, 1); c.hear(0.3); const again = whine(c);
  assert.ok(pulling - lifted > 8 && again - lifted > 8, `${pulling.toFixed(1)} dB pulling, ${lifted.toFixed(1)} lifted, ${again.toFixed(1)} back on the gas`);
});
test('a turbo spools up and runs on after you lift, and its note climbs and falls with the wheel', () => {
  for (const id of ['golf-gti', 'supra-mk4', 'nissan-gtr']) {
    const c = start(id, { flywheel: 8 }), idle = c.snap()[S.spool]; c.set(GAS, 1); c.until((s) => s[S.rpm] > c.e.redline * 0.9, 12); const full = c.snap()[S.spool]; c.set(GAS, 0); c.hear(0.5); const half = c.snap(); c.hear(1.5); const later = c.snap()[S.spool], low = start(id, { flywheel: 8 }), turns = []; low.set(MIC, 1); low.set(GAS, 1);
    for (const share of [0.6, 0.9]) { low.until((s) => s[S.rpm] > low.e.redline * share, 12); turns.push(low.snap()[S.wheel]); } low.set(GAS, 0); low.hear(0.5); turns.push(low.snap()[S.wheel]);
    assert.ok(turns[1] > turns[0] * 1.02 && turns[2] < turns[1] * 0.97 && turns[2] > turns[1] * 0.6, `${id}: ${turns.map((v) => v.toFixed(0))} turns a second at 60 % and 90 % of the redline, and half a second after the lift`);
    assert.ok(idle < 0.2 && full > 0.95 && half[S.spool] > 0.6 && half[S.spool] < full && later > 0.25 && later < half[S.spool], `${id}: ${[idle, full, half[S.spool], later].map((v) => v.toFixed(2))}`); assert.ok(half[S.boost] < 0.4 * c.e.tune.boost, `${id}: the boost is gone while the wheel still turns`);
  }
});
// The part of the sound between 8 and 16 kHz in 85 ms, dB.
const top = (y) => { const z = new Float32Array(N); z.set(y.subarray(0, 4096)); const p = spectrum(z.map((v, i) => (i < 4096 ? v * (0.5 - 0.5 * Math.cos(2 * Math.PI * i / 4096)) / Math.max(wave[i], 1e-3) : 0)), 0); let t = 0; for (let i = Math.floor(8000 / hz); i < 16000 / hz; i++) t += p[i]; return 10 * Math.log10(t + 1e-20); };
test('a blow-off valve bursts open, lingers and shuts', () => {
  for (const id of ['golf-gti', 'supra-mk4', 'nissan-gtr', 'vw-cc']) {
    const kit = id === 'vw-cc' ? engines.find((e) => e.id === id).kits[1].tune : {}, c = start(id, { flywheel: 8, ...kit }); c.set(GAS, 1); c.until((s) => s[S.rpm] > c.e.redline * 0.75, 12); const before = Math.max(...[0, 1, 2].map(() => top(c.hear(4096 / RATE)))); c.set(GAS, 0);
    const y = c.hear(1.3), at = (t) => top(y.subarray(Math.round(t * RATE))) - before, burst = Math.max(at(0.02), at(0.05), at(0.08)), held = at(0.2), linger = at(0.45), gone = at(1.1);
    console.log(`# blow-off of ${id}, 8 to 16 kHz against flat out, dB: ${burst.toFixed(0)}, ${held.toFixed(0)} after 0.2 s, ${linger.toFixed(0)} after 0.45 s, ${gone.toFixed(0)} after 1.1 s`); assert.ok(burst > 6 && held > burst - 9 && linger > burst - 16 && gone < burst - 12, `${id}: ${[burst, held, linger, gone].map((v) => v.toFixed(1))}`);
  }
});
test('full flutter has the pitch of light flutter, hits harder and lingers', () => {
  const kit = engines.find((e) => e.id === 'vw-cc').kits[1].tune, [light, full] = [3, 2].map((bov) => { const c = start('vw-cc', { flywheel: 8, ...kit, bov }); c.set(GAS, 1); c.until((s) => s[S.rpm] > c.e.redline * 0.75, 12); c.set(GAS, 0);
    const y = c.hear(1), p = spectrum(y, 3000), loud = (from) => { const q = spectrum(y, from * RATE); let t = 0; for (let i = Math.floor(3000 / hz); i < 16000 / hz; i++) t += q[i]; return 10 * Math.log10(t); };
    let a = 0, b = 0; for (let i = Math.floor(3000 / hz); i < 16000 / hz; i++) { a += p[i] * i * hz; b += p[i]; } return { pitch: a / b, early: loud(0.05), late: loud(0.45) }; });
  console.log(`# light and full flutter, 3 to 16 kHz: ${JSON.stringify([light, full], (k, v) => (typeof v === 'number' ? +v.toFixed(1) : v))}`); const more = (k) => full[k] - light[k];
  assert.ok(Math.abs(full.pitch / light.pitch - 1) < 0.1 && more('early') > 1 && more('early') < 5 && more('late') > more('early'));
});
