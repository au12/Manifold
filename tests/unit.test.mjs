// The parts that can be checked without a browser: the simulation module, links, the quiz.
// Needs dist/ (node tools/build-web.mjs).
import test from 'node:test';
import assert from 'node:assert/strict';
import { existsSync, readdirSync, readFileSync } from 'node:fs';
globalThis.addEventListener ||= () => {};
const root = new URL('../', import.meta.url), engines = JSON.parse(readFileSync(new URL('dist/engines.json', root))), bytes = readFileSync(new URL('dist/engine.wasm', root));
const js = (f) => import(new URL(`web/public/js/${f}`, root));
const mod = new WebAssembly.Module(bytes), need = {}; for (const i of WebAssembly.Module.imports(mod)) (need[i.module] ||= {})[i.name] = () => 52;
const fresh = () => { const x = new WebAssembly.Instance(mod, need).exports; x._initialize?.(); return x; };
const at = (id) => engines.findIndex((e) => e.id === id);
const { S, FLAG, PARTS, TUNE } = await js('audio.js'), { EngineModel } = await js('model.js');
const snap = (x) => new Float32Array(x.memory.buffer, x.fo_snapshot(), 709).slice();
const run = (x, secs) => { let peak = 0; for (let i = 0; i < secs * 375; i++) { const p = x.fo_render(128), a = new Float32Array(x.memory.buffer, p, 256); for (const v of a) { assert.ok(Number.isFinite(v)); peak = Math.max(peak, Math.abs(v)); } } return peak; };
// The drawing of engine i, with the exhaust that the simulation x has for it.
const all = (x) => new Float32Array(x.memory.buffer, x.fo_snapshot(), 1404).slice();
const drawing = (x, i) => { const f = all(x), m = new EngineModel({ mesh: (g) => ({ g, free() {} }) }, engines[i]); m.crossAt = f[S.cross]; m.exhaust(Array.from({ length: f[S.sections] }, (_, k) => { const [len, dia, part, valved] = f.subarray(S.section + k * 4); return { len, dia, part, valved }; }), { pipe: 1, tip: 1 }); return m; };

test('seventy-nine engines, each with what the screen needs', () => {
  assert.equal(engines.length, 79);
  for (const e of engines) { assert.match(e.id, /^[a-z0-9-]+$/); assert.ok(e.name && e.code && e.years && e.note && e.hp > 0 && e.scale > 0, e.id); assert.ok(e.levels.every((l) => l > 0 && Number.isFinite(l)), e.id); assert.ok(e.note.length < 190, `${e.id} note is ${e.note.length} long`); assert.doesNotMatch(e.note, /—/); }
});
test('the list goes by family, and in each from the smallest engine to the largest', () => {
  assert.deepEqual([...new Set(engines.map((e) => e.family))], ['Threes', 'Fours', 'Fives', 'Sixes', 'V8', 'V10', 'V12 and up', 'Boxers', 'Racing', 'Rotary', 'Bikes', 'Heavy and odd']);
  engines.slice(1).forEach((e, i) => { const was = engines[i]; if (e.family === was.family) assert.ok(was.liters <= e.liters, `${was.id} before ${e.id}`); else assert.ok(!engines.slice(0, i + 1).some((o) => o.family === e.family), `${e.family} stands in one place`); });
});
test('every engine has a portrait of its own, and the image is built with the tool that draws it', async () => {
  const { PAINT, draw } = await import(new URL('tools/portraits.mjs', root)), seen = new Set(), read = (f) => readFileSync(new URL(f, root), 'utf8');
  for (const e of engines) { const b = readFileSync(new URL(`dist/portraits/${e.id}.png`, root)); assert.equal(b.toString('latin1', 1, 4), 'PNG', e.id); assert.deepEqual([b.readUInt32BE(16), b.readUInt32BE(20)], [360, 240], e.id); assert.ok(b.length > 3000 && b.length < 30000, `${e.id}: ${b.length} bytes`); seen.add(b.toString('latin1')); }
  assert.ok(seen.size > engines.length - 6, `only ${seen.size} different ones`); for (const id in PAINT) assert.ok(at(id) >= 0, `paint for ${id}, which is not an engine`);
  for (const id of ['mazda-787b', 'alfa-156-gta', 'fart']) assert.ok(draw(fresh(), at(id), engines[at(id)]).equals(readFileSync(new URL(`dist/portraits/${id}.png`, root))), `${id} has another engine's picture`);
  for (const [, files] of read('Dockerfile').matchAll(/^COPY (tools\/.*) tools\/$/gm)) for (const f of files.split(' ')) assert.ok(read('.dockerignore').includes(`!${f}\n`), `.dockerignore keeps ${f} out`);
});
test('pistons, crank pins and firing order agree', () => {
  for (const e of engines) { const nums = [...new Set(e.cyl.map((c) => c.num))]; assert.equal(nums.length, e.kind === 'rotary' ? e.cyl.length / 3 : e.cyl.length, e.id); assert.equal(e.cyl[0].fire, 0, e.id); }
});
test('it starts, idles, revs and stays within bounds', () => {
  for (const id of ['bmw-435i', 'corvette-c6', 'rx7-fd', 'ktm-200']) {
    const x = fresh(), i = at(id), e = engines[i]; x.fo_select(i, ...e.levels); x.fo_start(0); run(x, 9); let s = snap(x); assert.ok(Math.abs(s[S.rpm] - e.idle) < e.idle * 0.2, `${id} idles at ${s[S.rpm]}`); assert.ok(s[S.flags] & FLAG.running);
    x.fo_set(0, 1); const peak = run(x, 3); s = snap(x); assert.ok(peak > 0.2 && peak <= 1, `${id} peak ${peak}`); assert.ok(s[S.rpm] > e.redline * 0.85, `${id} reached ${s[S.rpm]}`);
  }
});
test('an engine counts as running once, from when the starter lets go', () => {
  for (const id of ['golf-tdi', 'john-deere-b', 'model-t', 'corvette-c6', 'mazda-787b', 'ktm-200']) {
    const x = fresh(), i = at(id); x.fo_select(i, ...engines[i].levels); x.fo_start(0); let was = 0, turns = 0; for (let k = 0; k < 250; k++) { run(x, 0.016); const f = snap(x)[S.flags], on = f & FLAG.running; assert.ok(on ? !(f & FLAG.cranking) : f & FLAG.cranking, `${id} is either cranked or runs`); if (on !== was) turns++; was = on; } assert.equal(turns, 1, `${id} switched ${turns} times`); assert.ok(was, id);
    x.fo_ignition(); run(x, 0.05); const s = snap(x); assert.ok(s[S.rpm] > 20 && !(s[S.flags] & (FLAG.running | FLAG.cranking)), `${id} runs down once it is switched off`);
  }
});
test('a stopped engine rests: silent, with nothing to work out, until you touch something', () => {
  for (const id of ['vw-cc', 'corvette-c6', 'rx7-fd']) {
    const x = fresh(), i = at(id); x.fo_select(i, ...engines[i].levels); x.fo_start(1); run(x, 1); x.fo_ignition(); run(x, 80); assert.equal(run(x, 1), 0, `${id} is silent`); const a = all(x); run(x, 5); assert.deepEqual(all(x), a, `${id}: nothing moves`); assert.ok(a[S.rpm] === 0 && a[S.spool] === 0 && a[S.heat] === 0, id);
    x.fo_set(0, 1); run(x, 0.5); assert.ok(all(x)[S.pedal] > 0.9, `${id}: its pedal still moves`); x.fo_set(0, 0); run(x, 3); x.fo_start(0); assert.ok(run(x, 6) > 0.1 && snap(x)[S.flags] & FLAG.running, `${id} starts again`);
  }
});
test('a freer exhaust is louder, step by step', () => {
  for (const id of ['bmw-435i', 'corvette-c6', 'ferrari-458', 'golf-gti']) {
    const x = fresh(), i = at(id), e = engines[i], loud = (set) => { let t = 0; for (const f of [0.35, 0.6, 0.85]) { x.fo_select(i, ...e.levels); for (const k in set) x.fo_set(PARTS[k], set[k]); x.fo_fit(); t += new Float32Array(x.memory.buffer, x.fo_dyno(e.redline * f), 2)[1]; } return t / 3; };
    const stock = loud({}), sport = loud({ cat: 1, mid: 1, muffler: 1 }), straight = loud({ cat: 2, mid: 1, muffler: 3 }), open = loud({ exit: 2 }); assert.ok(stock + 2 < sport && sport + 1 < straight && straight - 3 < open, `${id}: ${[stock, sport, straight, open].map((v) => v.toFixed(1))}`);
  }
});
test('pops can be turned off, and up', () => {
  const pops = (crackle) => { const x = fresh(), i = at('golf-gti'); x.fo_select(i, ...engines[i].levels); x.fo_set(PARTS.cat, 2); x.fo_fit(); x.fo_set(TUNE.crackle, crackle); x.fo_set(TUNE.popWindow, 5); x.fo_retune(); x.fo_start(1); run(x, 1); let n = 0; for (let k = 0; k < 4; k++) { x.fo_set(0, 1); run(x, 1.2); const a = snap(x)[S.events]; x.fo_set(0, 0); run(x, 0.8); const s = snap(x); for (let q = 0; q < Math.min(32, s[S.events] - a); q++) if (s[S.event + q * 3 + 2] % 2) n++; } return n; };
  const none = pops(0), many = pops(1.4); assert.ok(many > none * 3 + 5, `${none} then ${many}`);
});
test('the K04 is offered on the first-generation EA888 and on nothing else', async () => {
  const { TUNES, exhaustRows, presetsFor, tuneRows } = await js('garage.js'), K04 = /\bK0?4\b/i;
  for (const e of engines) {
    const maps = TUNES(e).map(([name, text]) => `${name}: ${text}`).filter((t) => K04.test(t)).length, said = K04.test(JSON.stringify([e, presetsFor(e), exhaustRows(e), tuneRows(e)]));
    if (/EA888/.test(e.code) && e.code !== 'EA888 Gen 1') assert.equal(e.kits.length, 0, `${e.id} has a kit, whatever it is called`);
    assert.equal(maps, e.code === 'EA888 Gen 1' ? 2 : 0, `${e.id}, ${e.code}: ${maps} K04 maps`); assert.equal(said, e.code === 'EA888 Gen 1', `${e.id}, ${e.code}`);
  }
  assert.ok(engines.some((e) => e.code === 'EA888 Gen 1') && engines.some((e) => e.code === 'EA888 Gen 3'), 'both generations are in the list');
});
test('the CC with its K04 kits makes the power its owner measured', () => {
  const i = at('vw-cc'), e = engines[i], [k04, extreme] = e.kits;
  const set = (x, tune, parts = {}) => { x.fo_select(i, ...e.levels); for (const k in parts) { assert.ok(k in PARTS, k); x.fo_set(PARTS[k], parts[k]); } x.fo_fit(); for (const k in tune) { assert.ok(k in TUNE && k in e.tune, k); x.fo_set(TUNE[k], tune[k]); } x.fo_retune(); };
  const peak = (tune, parts) => { const x = fresh(); let hp = 0, lbft = 0; for (let r = 2500; r <= 7000; r += 500) { set(x, tune, parts); const q = new Float32Array(x.memory.buffer, x.fo_dyno(r), 1)[0] * e.scale; hp = Math.max(hp, q * r / 7127); lbft = Math.max(lbft, q * 0.7376); } return [hp, lbft]; };
  const wait = (tune) => { const x = fresh(); set(x, tune); x.fo_start(1); run(x, 2); x.fo_set(0, 1); for (let k = 1; k < 400; k++) { run(x, 0.01); if (snap(x)[S.spool] > 0.6) return k; } return 400; };
  const a = peak({}), b = peak(k04.tune), c = peak(extreme.tune, extreme.parts), text = JSON.stringify([a, b, c].map((v) => v.map(Math.round)));
  assert.ok(Math.abs(a[0] - 200) < 15, text); assert.ok(b[0] > 260 && b[0] < 340, text); assert.ok(Math.abs(c[0] - 420) < 25 && Math.abs(c[1] - 450) < 25, text);
  assert.ok(wait(k04.tune) > wait({}) * 1.15, 'spool'); console.log(`# CC, K04, K04 Extreme: ${text}`);
  const dry = peak({ ...extreme.tune, water: 0 }, extreme.parts); assert.ok(dry[0] < c[0] * 0.98, `without water ${dry}`);
});
test('the CC comes modded, as its owner has it, and stock is remembered', async () => {
  const { built, comes, forgetBuilds, loadBuild, ownBuild, power, saveBuild, stockBuild } = await js('state.js'), e = engines[at('vw-cc')], [, extreme] = e.kits;
  assert.deepEqual(engines.filter(comes).map((q) => q.id), ['vw-cc']); assert.equal(power(e), 420); assert.equal(power(engines[at('golf-gti')]), 220); assert.match(e.note, /420 hp and 450 lb-ft/);
  const own = loadBuild(e); assert.deepEqual(own, ownBuild(e)); for (const k in extreme.tune) assert.equal(own.tune[k], extreme.tune[k]); for (const k in extreme.parts) assert.equal(own.parts[k], extreme.parts[k]); assert.deepEqual(built(engines), ['vw-cc']);
  saveBuild(e, stockBuild(e)); assert.deepEqual(loadBuild(e), stockBuild(e)); assert.deepEqual(built(engines), []); saveBuild(e, own); assert.deepEqual(loadBuild(e), own); forgetBuilds(engines); assert.deepEqual(loadBuild(e), stockBuild(e));
});
test('the roadside mic hears the Doppler shift, and slow motion is slow', () => {
  const x = fresh(), i = at('bmw-435i'); x.fo_select(i, ...engines[i].levels); x.fo_start(1); x.fo_set(4, 3); x.fo_set(9, 2); let hi = 0, lo = 2; for (let k = 0; k < 120; k++) { run(x, 0.25); const s = snap(x); if (s[S.distance] < 150) { hi = Math.max(hi, s[S.doppler]); lo = Math.min(lo, s[S.doppler]); } } assert.ok(hi > 1.03 && lo < 0.97, `${hi} ${lo}`);
  x.fo_set(9, 3); run(x, 0.3); assert.ok(snap(x)[S.gear] > 0, 'whoever takes over in D or M stays in gear'); x.fo_set(9, 1); x.fo_set(9, 0); run(x, 0.5); assert.equal(snap(x)[S.gear], 0, 'and in N it goes out of gear'); x.fo_set(4, 0); for (const pace of [0.02, 0.001]) { x.fo_set(5, pace); const a = snap(x)[S.seconds]; run(x, 2); const d = snap(x)[S.seconds] - a; assert.ok(Math.abs(d / pace - 2) < 0.25, `two seconds, ${1 / pace} times slower, took ${d}`); }
});
test('in slow motion the spark comes first and then the flame, and a rotary keeps its air blue while it burns', () => {
  for (const id of ['ktm-450', 'corvette-c6', 'ktm-200', 'rx7-fd']) {
    const x = fresh(), i = at(id); x.fo_select(i, ...engines[i].levels); x.fo_start(1); run(x, 2); const m = drawing(x, i); x.fo_set(0, 0.4); run(x, 0.6);
    let was = all(x)[S.crank], deg = was, early = 0, before = 0, blue = 9, fire = 0, flames = 0; const lit = []; x.fo_set(5, Math.max(0.004, 100 / all(x)[S.rpm] / 6));
    // the picture may be a few degrees behind the simulation
    for (let k = 0; k < 900; k++) {
      run(x, 1 / 60); const s = all(x), by = (s[S.crank] - was + m.cycle) % m.cycle; deg += by; was = s[S.crank]; m.update({ deg: deg - 4, by, fresh: 1, heat: 0.5, load: 0.8, fuel: 1, late: 0, spool: 0, vent: 0, explode: 0, rock: 0, gas: s, pipe: s.subarray(S.pipe, S.pipe + 96) }, 1 / 60); assert.ok(m.own);
      for (const q of m.gas) if (k > 60 && (720 - q.a) * m.cycle / 720 > 54 && (720 - q.a) * m.cycle / 720 < 73) { early++; before = Math.max(before, q.space.g[7], q.space.g[4] * q.space.g[5]); }
      m.gas.forEach((q, n) => { const on = q.space.g[7] > 0; if (on && lit[n] === false && k > 60) { flames++; assert.ok(Math.max(...q.sparks.map((it) => it.g[0])) > 0.4, `${id}: a flame without a spark, ${q.a.toFixed(1)} degrees`); } lit[n] = on; });
      if (id === 'rx7-fd' && k > 60) m.gas.forEach((q, n) => { const f = m.flash[Math.floor(n / 3)]; if (q.a > 500 && q.a < 560 && f > 0.4) { blue = Math.min(blue, q.space.g[0]); fire = Math.max(fire, f); } });
    }
    assert.ok(early > 20 && before < 0.05, `${id}: ${before.toFixed(3)} before the spark, in ${early} pictures`); assert.ok(flames > 1, `${id}: ${flames} flames`); if (id === 'rx7-fd') assert.ok(fire > 0.4 && blue > 0.6, `${blue.toFixed(2)} of blue while it burns ${fire.toFixed(2)}`);
  }
});
test('the charge keeps turning over while the piston stands still at the bottom, and never jumps', () => {
  const x = fresh(); let slowest = 9, fastest = 0;
  for (const [i, e] of engines.entries()) if (e.kind !== 'rotary') {
    x.fo_select(i, ...e.levels); const m = drawing(x, i), c = m.cycle, two = c === 360, s = new Float32Array(1404); s[S.rpm] = 900; s[S.cycle] = c; s[S.spark] = two ? 350 : 700; e.cyl.forEach((_, k) => s.set([1, 350, 1, 0, 0.2, 0.2, -1], S.gas + k * 7));
    // from when most of it is in until it burns, a degree at a time: how far it turns, in radians
    let was; for (let deg = two ? 165 : 450; deg < c + 40; deg++) {
      s[S.crank] = deg % c; m.update({ deg, by: 1, fresh: 1, heat: 0, load: 0.8, fuel: 1, late: 0, spool: 0, vent: 0, explode: 0, rock: 0, gas: s }, 1 / 60); const { g } = m.gas[0].space, now = deg < c ? g[3] : g[6];
      if (was !== undefined && deg !== c) { const by = now - was; slowest = Math.min(slowest, by); fastest = Math.max(fastest, by); assert.ok(by > 0.006 && by < 0.08, `${e.id}, ${deg} degrees after it fired: ${by.toFixed(4)}`); } was = now;
    }
  }
  console.log(`# ${slowest.toFixed(4)} to ${fastest.toFixed(4)} for each degree of the crank`);
});
test('boost: what the walk shows and lets you hear is what the simulation does', () => {
  const ALONE = 18, BOOST = 2152, rms = (x, seconds) => { let e = 0, n = 0; for (let k = 0; k < seconds * 48000 / 1024; k++) { const y = new Float32Array(x.memory.buffer, x.fo_render(1024), 2048); for (const v of y) e += v * v; n += 2048; } return 10 * Math.log10(e / n + 1e-12); };
  const now = (x) => { const v = new Float32Array(x.memory.buffer, x.fo_inside(), 2168), [spin, turns, , , vent, shut, behind, loud] = v.subarray(BOOST); return { spin, turns, vent, shut, behind, loud: 20 * Math.log10(loud + 1e-6), boost: v[19] }; };
  const held = (id, rpm, set = {}) => { const x = fresh(), i = at(id); x.fo_select(i, ...engines[i].levels); for (const k in set) x.fo_set(+k, set[k]); x.fo_retune(); x.fo_start(1); x.fo_set(17, 1); x.fo_set(16, rpm); x.fo_set(0, 1); run(x, 2.5); return x; };
  // At the same revs, a foot off the gas opens the Mini's bypass: a vacuum, no boost, and a whine at least 15 dB down though the rotors turn as fast.
  let x = held('mini-r53', 4000); const on = now(x); x.fo_set(0, 0); run(x, 1); const off = now(x); assert.ok(on.shut > 0.98 && on.boost > 0.6 && off.shut < 0.02 && off.boost < 0.02 && off.behind < 0.4 && Math.abs(on.turns - off.turns) < 1 && on.loud - off.loud > 15, JSON.stringify([on, off])); assert.ok(Math.abs(on.turns - 4000 / 60 * 2.06) < 1.5, `${on.turns} turns`);
  // The turbo runs on when you lift, and lets the air out through the valve, which a flutter nearly shuts again and again.
  for (const bov of [1, 2, 3]) { x = held('vw-cc', 3500, { 55: bov }); const full = now(x); x.fo_set(0, 0); let vent = 0, dips = 0, a = 0, b = 0; for (let k = 0; k < 45; k++) { run(x, 0.0213); const { vent: v } = now(x); vent = Math.max(vent, v); if (b < a && b < v) dips++; a = b; b = v; } const after = now(x); assert.ok(full.boost > 0.5 && full.turns > 1500 && after.boost < 0.2 && after.spin > 0.4 * full.spin, JSON.stringify([full, after])); assert.ok(vent > 0.2 && (bov === 1 ? dips === 0 : dips > 5), `valve ${bov}: ${vent}, ${dips} dips`); }
  // By itself it is quieter than with the engine, and not silent. An engine without boost is silent then. Switched off again, all of it is back.
  x = held('vw-cc', 4000, { 4: 1 }); const all = rms(x, 1); x.fo_set(ALONE, 1); run(x, 1); const alone = rms(x, 1); x.fo_set(ALONE, 0); run(x, 1); const back = rms(x, 1); assert.ok(alone > -40 && alone < all - 1 && Math.abs(back - all) < 1.5, `${all}, ${alone}, ${back} dB`); console.log(`# engine bay, whole engine ${all.toFixed(1)} dB, only the turbo ${alone.toFixed(1)} dB`);
  x = held('ferrari-458', 4000, { 18: 1 }); run(x, 1); assert.ok(rms(x, 1) < -60);
});
test('the tour shows the simulation, and every page draws', () => {
  const x = fresh(), text = (p) => { const b = new Uint8Array(x.memory.buffer); return new TextDecoder().decode(b.subarray(p, b.indexOf(0, p))); }, last = { 1: 7, 2: 7, 3: 9, 5: 8, 6: 8 };
  // It opens with a Golf GTI, and a Mini for the supercharger. Any engine can be chosen but a rotary and the cushion, and on the pages about boost only one that has that kind.
  const now = () => [0, 9, 13].map((page) => engines[x.fo_show_shows(page)].id), can = (page) => engines.filter((e, k) => x.fo_show_offers(k, page)); assert.deepEqual(now(), ['golf-gti', 'golf-gti', 'mini-r53']);
  assert.deepEqual(engines.filter((e) => !can(4).includes(e)).map((e) => e.id).sort(), ['fart', 'mazda-787b', 'rx3-peripheral', 'rx7-fd']); assert.ok([9, 10, 11, 12].every((p) => can(p).length > 15 && can(p).every((e) => e.blown === 'turbo')) && [13, 14, 15].every((p) => can(p).length > 8 && can(p).every((e) => e.blown === 'roots')));
  const pick = (id, page) => { x.fo_show_pick(at(id), page); return now(); }; assert.deepEqual(pick('rx7-fd', 2), ['golf-gti', 'golf-gti', 'mini-r53'], 'not yet'); assert.deepEqual(pick('evo-ix', 2), ['evo-ix', 'evo-ix', 'mini-r53']); assert.deepEqual(pick('hellcat', 10), ['evo-ix', 'evo-ix', 'mini-r53'], 'it has no turbo'); assert.deepEqual(pick('hellcat', 5), ['hellcat', 'golf-gti', 'hellcat']);
  assert.deepEqual(pick('ferrari-f40', 9), ['hellcat', 'ferrari-f40', 'hellcat']); assert.deepEqual(pick('ninja-h2', 14), ['hellcat', 'ferrari-f40', 'ninja-h2']); assert.deepEqual(pick('vw-cc', 0), ['vw-cc', 'ferrari-f40', 'ninja-h2'], 'each keeps its own');
  // Held at a speed, the numbers it draws from are those of a real cycle: air goes in, is squeezed about as much as the engine squeezes, burns, and leaves.
  const i = at('ferrari-458'), e = engines[i]; x.fo_select(i, ...e.levels); x.fo_start(1); x.fo_set(17, 1); x.fo_set(16, 1500); x.fo_set(0, 1); run(x, 2); let top = 0, hot = 0, flow = 0, small = 1e9, big = 0; for (let k = 0; k < 400; k++) { x.fo_render(32); const v = new Float32Array(x.memory.buffer, x.fo_inside(), 2168); assert.ok(v.every(Number.isFinite)); assert.ok(Math.abs(v[2] - 1500) < 5, `held at ${v[2]}`); top = Math.max(top, v[5]); hot = Math.max(hot, v[6]); flow = Math.max(flow, v[17]); small = Math.min(small, v[7]); big = Math.max(big, v[7]); }
  assert.ok(top > 30 && top < 120 && hot > 1900 && hot < 3200 && flow > 20, `${top} bar, ${hot} K, ${flow} l/s`); assert.ok(Math.abs(big / small - 12.5) < 1.5, `squeezes ${big / small} times`); x.fo_set(16, 0); x.fo_set(17, 0); x.fo_set(0, 0); run(x, 4); assert.ok(Math.abs(snap(x)[S.rpm] - e.idle) < e.idle * 0.25, `let go, it idles at ${snap(x)[S.rpm]}`);
  for (const [id, turbo, blower] of [['golf-gti', 'golf-gti', 'mini-r53'], ['ferrari-458', 'golf-tdi', 'hellcat'], ['ktm-200', 'f1-v6-hybrid', 'spitfire'], ['detroit-8v71', 'nissan-gtr', 'detroit-8v71']]) { x.fo_show_pick(at(id), 0); x.fo_show_pick(at(turbo), 9); x.fo_show_pick(at(blower), 13); for (let page = 0; page < 16; page++) { const seen = x.fo_show_shows(page); if (!page || page === 9 || page === 13) x.fo_show_open(seen, ...engines[seen].levels, page);
    const says = [0, 1, 2, 3].map((w) => text(x.fo_show_say(seen, page, w))); assert.ok(says[0].length > 5 && says[1].length < 235 && says[3].length > 3 && !/bang|explo/i.test(says.join()), says.join()); let n = 0; for (let f = 0; f < 90; f++) { const step = x.fo_show_step(page, 1 / 60, 390, 420), [pace, hold, , gas, look, slid, over, X, Y, W, H] = new Float64Array(x.memory.buffer, step, 11), drawn = x.fo_show_draw(), [count, where] = new Float64Array(x.memory.buffer, drawn, 2), o = new Float32Array(x.memory.buffer, where, count); assert.ok(o.every(Number.isFinite) && pace > 0 && pace <= 1 && hold >= 0 && gas >= 0 && gas <= 1 && look > 0 && look <= 1 && slid >= 0 && slid <= 1 && over <= 1 && X >= 0 && Y >= 0 && W > 200 && H > 200 && Y + H <= 420); for (n = 0; n < o.length;) n += o[n] === 4 ? 10 + o[n + 9] : last[o[n]] + (o[n] < 3 ? 2 * o[n + 6] : 0); assert.equal(n, count, `orders of page ${page}`); }
    assert.ok(n > 20, `${id} draws page ${page}`); } x.fo_show_close(); }
  assert.deepEqual([2, 3, 4, 5].map((page) => text(x.fo_show_say(at('vw-cc'), page, 0))), ['Intake', 'Compression', 'Combustion', 'Exhaust']);
  // The wave it draws is the one that goes to the speakers: the last second, whatever the volume.
  x.fo_select(i, ...e.levels); x.fo_start(1); x.fo_set(17, 1); x.fo_set(3, 0.5); run(x, 2); let low = 9, high = -9; for (let k = 0; k < 750; k++) { const p = x.fo_render(64), a = new Float32Array(x.memory.buffer, p, 128); for (let n = 0; n < 64; n++) { const y = (a[2 * n] + a[2 * n + 1]) / 2; low = Math.min(low, y); high = Math.max(high, y); } } const h = new Float32Array(x.memory.buffer, x.fo_inside(), 2168).slice(1128 + 24, 2152); assert.ok(high > 0.01 && Math.abs(Math.max(...h) - high * 2) < 0.02 * high && Math.abs(Math.min(...h) - low * 2) < 0.02 * -low, `${Math.min(...h)} to ${Math.max(...h)}, played ${low} to ${high}`); x.fo_set(17, 0);
});
test('links carry a build, and nonsense in them is ignored', async () => {
  const { link, fromLink, stockBuild } = await js('state.js'), e = engines[at('bmw-435i')], b = stockBuild(e); b.parts.cat = 2; b.parts.pipe = 1.2; b.tune.crackle = 1.1; const r = fromLink(link(e, b), engines); assert.equal(r.engine.id, e.id); assert.deepEqual(r.build.parts, b.parts); assert.ok(Math.abs(r.build.tune.crackle - 1.1) < 1e-6);
  assert.equal(fromLink('#e=vw-cc&bov=3', engines).build.tune.bov, 3); assert.equal(fromLink('#e=nope', engines), null); assert.equal(fromLink('', engines), null); const w = fromLink('#e=bmw-435i&muffler=99&redline=1e9&boost=-4&idle=abc&__proto__=1', engines).build; assert.equal(w.parts.muffler, 3); assert.ok(w.tune.redline <= e.tune.redline * 1.25 && w.tune.boost >= 0 && w.tune.idle === e.tune.idle);
});
test('quiz rounds are fair', async () => {
  const { makeRound, alike } = await js('quiz.js'); let easy = 0, hard = 0;
  for (let k = 0; k < 40; k++) for (const h of [false, true]) for (const q of makeRound(engines, 10, h, Math.random)) { assert.equal(q.options.length, 6); assert.equal(new Set(q.options.map((o) => o.id)).size, 6); assert.ok(q.options.includes(q.answer)); const a = q.options.filter((o) => o !== q.answer).reduce((t, o) => t + alike(q.answer, o), 0); if (h) hard += a; else easy += a; } assert.ok(hard > easy * 1.4, `${hard} against ${easy}`);
});
test('the report leaves out addresses and names', async () => {
  const { scrub } = await js('debug.js'); const s = scrub('http://10.0.10.4:18436/js/app.js by me@example.com in /Users/sam/x and C:\\Users\\sam\\y at 192.168.1.9'); for (const bad of ['10.0.10.4', 'example.com', 'sam', '192.168']) assert.ok(!s.includes(bad), s);
});

test('a browser that insists on 44.1 kHz hears the same pitch', () => {
  const Rate = new Function('onmessage', `${readFileSync(new URL('../web/public/js/worklet.js', import.meta.url), 'utf8')}; return Rate;`)(); let k = 0;
  const r = new Rate(48000, 44100, (n) => { const a = new Float32Array(n * 2); for (let i = 0; i < n; i++, k++) { a[2 * i] = Math.sin(k * 2 * Math.PI * 1000 / 48000); a[2 * i + 1] = -a[2 * i]; } return a; });
  let worst = 0; for (let b = 0, i = 0; b < 400; b++) { const x = r.read(128); for (let j = 0; j < 128; j++, i++) { const y = Math.sin((i * 48000 / 44100 + 1) * 2 * Math.PI * 1000 / 48000); worst = Math.max(worst, Math.abs(x[2 * j] - y), Math.abs(x[2 * j + 1] + y)); } }
  assert.ok(worst < 0.001, `off by ${worst}`); assert.ok(r.a.length < 1024, 'and nothing piles up');
});
// Adam's rule for every app on every platform. The list holds the words an engine toy is likely to need.
test('everything is spelled as in the US', () => {
  const british = new RegExp(['(col|fav|flav|neighb|behavi|hon|lab|harb|rum|vap|hum|od|arm)our(?!y)', 'tyre', 'kerb', '\\b(kilo|centi|milli)?metre', 'litre', 'centr(e|ing)', 'theatre', 'fibre', 'calibre', '\\bgrey', 'alumini', 'sulph', 'mould', 'plough', 'cheque', 'draught', 'licence', 'defence', 'offence', 'pretence', 'programme\\b',
    '(cata|dia|ana)logue', 'carburett', 'manoeuv', 'silencer', 'petrol', 'bonnet', 'saloon', 'windscreen', 'spanner', 'gearstick', 'motorway', 'lorry', 'whilst', 'learnt', 'burnt', '(to|for|back|after|out|in|up|down)wards\\b', '(mode|labe|trave|cance|fue|signa|leve|tunne|channe|dia|tota|equa|riva|peda|counse)ll(ed|ing)', '(fulfil|instal|enrol|skilful)\\b',
    '(optim|organ|recogn|real|normal|initial|synchron|minim|maxim|summar|custom|equal|special|visual|author|stabil|memor|util|general|local|neutral|standard|anal|paral)[iy]s(e|ed|er|ers|ing|ation)\\b'].join('|'), 'gi');
  // Names that others chose, and the key under which the phones have always kept the stars.
  const theirs = /isCancelled|cancelled\(\)|createAnalyser|"favourites"/g, found = [], text = /\.(md|mjs|js|css|html|webmanifest|hpp|cpp|h|mm|kt|kts|swift|xml|yml|json|plist|sh|ps1|py|rs|toml|go|txt|svg)$/, skip = /^(node_modules|dist|build|target|\.git|\.gradle|\.kotlin|\.cxx|DerivedData|package-lock\.json)$/;
  const walk = (dir) => { for (const f of readdirSync(new URL(dir || './', root), { withFileTypes: true })) { const at = dir + f.name; if (skip.test(f.name) || at === 'tests/unit.test.mjs') continue; if (f.isDirectory()) walk(`${at}/`); else if (text.test(f.name)) readFileSync(new URL(at, root), 'utf8').split('\n').forEach((l, i) => { for (const [w] of l.replace(theirs, '').replace(/([a-z])([A-Z])/g, '$1 $2').matchAll(british)) found.push(`${at}:${i + 1} ${w}`); }); } };
  walk(''); for (const f of ['dist/engines.json', 'build/phone/assets/phone.json']) if (existsSync(new URL(f, root))) for (const [w] of readFileSync(new URL(f, root), 'utf8').matchAll(british)) found.push(`${f} ${w}`);
  assert.deepEqual(found, []);
});
// The walk as tour.js plays it: one engine that is heard, one copy that draws.
const walk = (id, set = {}) => {
  const heard = fresh(), x = fresh(), mine = at(id), sound = []; let index = -1, on = false, fed = null, since = 0; const text = new TextDecoder(); x.fo_show_pick(mine, 0);
  const w = { page: -1, gas: 0, flipped: false, heard, sound,
    go(i) {
      const starts = i === 1 && this.page === 0, k = x.fo_show_shows(i), other = k !== index; this.page = i; this.gas = 0; this.flipped = false; if (other) { index = k; fed = null; x.fo_show_open(k, ...engines[k].levels, i); }
      if (i && (other || starts || !on)) { heard.fo_select(k, ...engines[k].levels); if (k === mine) { for (const q in set) heard.fo_set(+q, set[q]); heard.fo_fit(); heard.fo_retune(); } heard.fo_start(starts ? 0 : 1); heard.fo_set(17, 1); on = true; } heard.fo_set(4, x.fo_show_mic(i)); this.ear();
    },
    ear() { heard.fo_set(18, x.fo_show_alone(this.page, this.flipped ? 1 : 0)); },
    // so many pictures at 60 a second. Returns the words in the last one.
    play(n) {
      let o; for (; n > 0; n--) {
        if (fed) { new Float32Array(x.memory.buffer, x.fo_show_news(), 2168).set(fed); fed = null; x.fo_show_feed(); } x.fo_show_press(this.gas, this.flipped ? 1 : 0, this.slide ?? -1, this.still ? 1 : 0); const step = x.fo_show_step(this.page, 1 / 60, 700, 600), [pace, hold, silent, gas] = this.told = [...new Float64Array(x.memory.buffer, step, 11)], drawn = x.fo_show_draw(), [count, where] = new Float64Array(x.memory.buffer, drawn, 2); o = new Float32Array(x.memory.buffer, where, count).slice(); this.pace = pace; if (!on) continue;
        for (const [q, v] of [[5, pace], [16, hold], [3, silent ? 0 : 0.8], [0, gas]]) heard.fo_set(q, v); for (let k = 0; k < 800; k += 160) { const a = new Float32Array(heard.memory.buffer, heard.fo_render(160), 320); for (let j = 0; j < 160; j++) sound.push(a[2 * j]); if ((since += 160) >= 750) { since = 0; fed = new Float32Array(heard.memory.buffer, heard.fo_inside(), 2168).slice(); } }
      }
      const last = { 1: 7, 2: 7, 3: 9, 5: 8, 6: 8 }, words = []; for (let i = 0; i < o.length; i += o[i] === 4 ? 10 + o[i + 9] : last[o[i]] + (o[i] < 3 ? 2 * o[i + 6] : 0)) if (o[i] === 4) words.push(text.decode(Uint8Array.from(o.subarray(i + 10, i + 10 + o[i + 9])))); return words;
    } }; return w;
};
test('the walk goes from page to page without a crack in the sound', () => {
  // the biggest step in the tenth of a second after a page is turned that stands far above everything around it: a turbo's own treble does not
  const w = walk('ferrari-458'), said = [], crack = (from) => { const d = []; for (let i = from - 960; i < from + 5760; i++) d.push(w.sound[i] - 2 * w.sound[i - 1] + w.sound[i - 2]); let most = 0; const around = (a, b) => { let e = 0; for (let i = a; i < b; i++) e += d[i] * d[i]; return Math.sqrt(e / (b - a)); }; for (let i = 966; i < 5760; i++) { const v = Math.abs(d[i]); if (v > most && v > 20 * Math.max(around(i - 960, i - 5), around(i + 6, i + 960))) most = v; } return most; };
  // to another speed, to another engine, out of slow motion and into it, there and back
  w.go(0); w.play(10); w.go(1); w.play(150); for (const page of [2, 7, 8, 7, 9, 10, 11, 12, 13, 15, 14, 13, 12, 8, 15, 2]) { const from = w.sound.length; w.go(page); w.play(90); const most = crack(from); said.push(`${page}: ${most.toFixed(3)}`); assert.ok(most < 0.055, `page ${page}: a step of ${most}`); }
  assert.ok(w.sound.every(Number.isFinite)); console.log(`# ${said.join(', ')}`);
});
test('the walk: a speed and a silence come in the time of the one who listens, however slow the engine', () => {
  const x = fresh(), i = at('ferrari-458'), loud = () => { let e = 0; for (let k = 0; k < 40; k++) for (const v of new Float32Array(x.memory.buffer, x.fo_render(1024), 2048)) e += v * v; return 10 * Math.log10(e / 81920 + 1e-12); };
  x.fo_select(i, ...engines[i].levels); x.fo_start(1); x.fo_set(17, 1); x.fo_set(0, 1); x.fo_set(16, 4000); run(x, 1); x.fo_set(16, 1500); x.fo_render(128); assert.ok(snap(x)[S.rpm] > 3500, 'a crank does not jump'); run(x, 1); assert.ok(Math.abs(snap(x)[S.rpm] - 1500) < 5);
  x.fo_set(5, 1 / 300); x.fo_set(16, 3000); run(x, 1); assert.ok(Math.abs(snap(x)[S.rpm] - 3000) < 20, `in slow motion ${snap(x)[S.rpm]}`); const all = loud(); x.fo_set(18, 1); run(x, 1); const alone = loud(); assert.ok(all > -50 && alone < -70, `${all}, then only the turbo it hasn't got: ${alone} dB`);
});
test('the walk: terms are explained, a page turns by itself only when it was seen, and time can be held and slid', () => {
  const x = fresh(), text = (page, what, k = x.fo_show_shows(page)) => { const p = x.fo_show_say(k, page, what), b = new Uint8Array(x.memory.buffer); return new TextDecoder().decode(b.subarray(p, b.indexOf(0, p))); };
  // For every engine a page can be about, in both units.
  const told1 = new Set(); for (const us of [1, 0]) { x.fo_show_units(us); for (let page = 0; page < 16; page++) engines.forEach((e, k) => { if (!x.fo_show_offers(k, page)) return; const said = [0, 1, 3, 8, 12].map((w) => text(page, w, k)), key = said.join('|'); if (told1.has(key)) return; told1.add(key); const [head, body, , all] = said, terms = [...body.matchAll(/\[(.+?)\]/g)].map((m) => m[1]), told = all.split('\n').filter(Boolean).map((l) => l.split('|')), who = `${e.id}, page ${page}: `;
    assert.ok(head.length > 5 && body.length > 80 && body.length < 240 && !/%\d|bang|explo/i.test(key), who + body); assert.deepEqual(told.map((t) => t[0]), terms, who); for (const t of told) assert.ok(t[1].length > 40 && t[1].length < 190 && /^[A-Z].*\.$/.test(t[1]), who + t[1]); }); } assert.ok(told1.size > 40);
  for (const [id, page, has, not] of [['golf-tdi', 4, /injector/, /spark plug/], ['golf-tdi', 12, /no \[throttle/, /valve.* lets it out/], ['ktm-200', 2, /transfer ports/, /intake valve/], ['ktm-200', 5, /exhaust port/, /exhaust valve/], ['detroit-8v71', 2, /intake ports/, /intake valve/], ['hellcat', 13, /twin-screw/, /Roots/], ['spitfire', 13, /centrifugal/, /belt/], ['bugatti-35b', 13, /gears/, /belt/], ['top-fuel', 15, /draw-through/, /bypass/], ['mini-r53', 15, /bypass valve/, /draw/]]) { const t = text(page, 1, at(id)); assert.ok(has.test(t) && !not.test(t), `${id}: ${t}`); }
  for (let page = 0; page < 16; page++) { const terms = [...text(page, 1).matchAll(/\[(.+?)\]/g)].map((m) => m[1]), told = text(page, 8).split('\n').filter(Boolean).map((l) => l.split('|')); assert.deepEqual(told.map((t) => t[0]), terms, `page ${page}`); for (const t of told) assert.ok(t[1].length > 40 && t[1].length < 190 && /^[A-Z].*\.$/.test(t[1]), t[1]); assert.ok(!/%\d/.test(text(page, 1) + text(page, 8)) && text(page, 11).length > 3 && text(page, 12).length > 15); }
  assert.deepEqual([0, 1, 2, 5, 6, 8, 9, 12, 13, 15].map((p) => x.fo_show_chapter(p)), [0, 0, 1, 1, 2, 2, 3, 3, 4, 4]); assert.deepEqual([0, 1, 2, 3, 4].map((c) => x.fo_show_first(c)), [0, 2, 6, 9, 13]);
  const w = walk('vw-cc'); w.go(1); w.play(60); for (const page of [2, 3, 4, 5, 6]) { w.go(page); w.play(570); assert.ok(w.told[6] > 0 && w.told[6] < 1, `page ${page} is over too soon: ${w.told[6]}`); let more = 570; while (w.told[6] < 1 && more < 1300) { w.play(10); more += 10; } assert.ok(w.told[6] === 1, `page ${page} never ends`); }
  w.go(4); w.play(200); w.still = true; w.play(60); const [held, , , , , , over] = w.told; assert.ok(held <= 0.0011); w.play(120); assert.equal(w.told[6], over); w.still = false; w.play(60); assert.ok(w.told[0] > 0.0015);
  w.go(7); w.slide = 0; w.play(90); assert.ok(Math.abs(w.told[0] - 0.04) < 0.002, `${w.told[0]}`); w.slide = 1; w.play(60); assert.equal(w.told[0], 1); w.slide = undefined;
});
