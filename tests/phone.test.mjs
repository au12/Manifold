// The iPhone and Android apps' shared C++, compared with the web: the same engines drawn corner for corner, the
// same five questions a day, and the whole app driven through its C interface. Needs dist/, build/phone/ and a C++ compiler.
import test from 'node:test';
import assert from 'node:assert/strict';
import { execFile } from 'node:child_process';
import { existsSync, readFileSync, readdirSync } from 'node:fs';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { promisify } from 'node:util';
import { compareShaders } from './shaders.mjs';

globalThis.addEventListener ||= () => {};
const root = fileURLToPath(new URL('../', import.meta.url)), engines = JSON.parse(readFileSync(join(root, 'dist/engines.json'))), phone = JSON.parse(readFileSync(join(root, 'build/phone/assets/phone.json'))).engines, exe = join(root, 'build/phone/check');
const gl = existsSync('/usr/include/EGL/egl.h') && existsSync('/usr/include/GLES3/gl3.h');
const run = promisify(execFile), cxx = process.env.CXX || 'c++', obj = (f) => join(root, 'build/phone', f.replace('.cpp', '.o'));
// Compiled side by side, then every part of the check runs at once.
await Promise.all(['check.cpp', 'manifold.cpp'].map((f) => run(cxx, ['-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror', ...(gl ? ['-DMANIFOLD_GL'] : []), '-I', join(root, 'build/phone'), '-c', join(root, 'apps/phone', f), '-o', obj(f)])));
await run(cxx, [obj('check.cpp'), obj('manifold.cpp'), '-o', exe, ...(gl ? ['-lEGL', '-lGLESv2'] : []), '-lpthread']);
const check = (...a) => run(exe, a, { maxBuffer: 1 << 28 }).then((r) => r.stdout), DAYS = ['2026-01-31', '2026-12-25', '2027-02-28', '2028-02-29', '2030-07-04'];
const model = check('model'), stand = check('stand'), turn = check('turn'), film = check('film'), sway = check('sway'), app = check('app'), sound = check('sound'), order = check('order'), days = DAYS.map((d) => check('quiz', d)), shots = gl ? ['vw-cc', 'mazda-787b'].map((e) => check('shot', '--engine', e, '--d', '1', '--secs', '2')) : []; for (const p of [model, stand, turn, film, sway, app, sound, order, ...days, ...shots]) p.catch(() => {});

// A snapshot made up in the same way as in check.cpp, with a cylinder's gas at its most varied.
const madeUp = (S, crank, cyc) => {
  const s = new Float32Array(1404), u = (k) => k * 0.6180339887 % 1, gas = (at, k) => s.set([0.2 + 6 * u(k), 300 + 2200 * u(k + 1), u(k + 2), u(k + 3), 1.2 * u(k + 4) - 0.1, 1.5 * u(k + 5) - 0.1], at);
  s[S.rpm] = 900; s[S.cycle] = cyc; s[S.crank] = crank; s[S.spark] = 700; s[S.propped] = crank > 100 ? 1 : 0; for (let k = 0; k < 128; k++) s[S.header + k] = u(k * 3) - 0.3; for (let k = 0; k < 96; k++) s[S.pipe + k] = u(k * 5) - 0.4;
  for (let k = 0; k < 34; k++) s[S.bag + k] = u(k * 7 + 2); for (let i = 0; i < 16; i++) { gas(S.gas + i * 7, i * 11); s[S.gas + i * 7 + 6] = i % 3 ? 2.4 * u(i) : -1; } for (let p = 0; p < 90; p++) gas(S.notes + p * 6, p * 13 + 5);
  return s;
};
test('every engine is drawn as on the web, corner for corner, and its gas number for number', async () => {
  const { EngineModel } = await import('../web/public/js/model.js'), { S } = await import('../web/public/js/audio.js'), r = { mesh: (g) => { const box = [1e9, 1e9, 1e9, -1e9, -1e9, -1e9]; g.p.forEach((v, k) => { box[k % 3] = Math.min(box[k % 3], v); box[k % 3 + 3] = Math.max(box[k % 3 + 3], v); }); return { g, box, free() {} }; } }, models = {}, all = (a) => (a || []).reduce((t, v) => t + v, 0), far = (a, b) => Math.abs(a - b) / Math.max(1, Math.abs(a)); let worst = 0, n = 0, most = 0, numbers = 0;
  for (const row of (await model).trim().split('\n').map((l) => JSON.parse(l))) {
    const m = models[row.id] ||= new EngineModel(r, engines.find((e) => e.id === row.id)); m.crossAt = row.cross; m.exhaust(row.pipes, row.parts);
    const bad = []; let parts = 'none at 37.5 degrees', i = 0;
    const compare = (when) => {
      let pos = 0, nor = 0, look = 0, corners = 0; const named = {};
      for (const it of m.items) if (!it.hide) {
        const M = it.m, { p, n: q } = it.mesh.g, before = pos; corners += p.length / 3; for (let k = 0; k < p.length; k += 3) for (let c = 0; c < 3; c++) { pos += (c + 1) * Math.abs(M[c] * p[k] + M[4 + c] * p[k + 1] + M[8 + c] * p[k + 2] + M[12 + c]); nor += (c + 1) * Math.abs(M[c] * q[k] + M[4 + c] * q[k + 1] + M[8 + c] * q[k + 2]); }
        look += all(it.hot) + all(it.color) + (it.wave ? all([...it.wave]) : 0); const w = named[it.name] ||= [0, 0]; w[0] += pos - before; w[1] += p.length / 3;
      }
      const at = row.at[i], off = [pos, nor, look].map((v, k) => far(v, at[k])); worst = Math.max(worst, ...off); n++; if (corners !== at[3] || Math.max(...off) >= 2e-4) bad.push(`${when} ${corners} corners on the web, ${at[3]} here, off by ${off.map((x) => x.toExponential(1)).join(', ')}`);
      if (i++ === 1) { const other = Object.keys({ ...named, ...row.named }).filter((k) => { const a = named[k] || [0, 0], b = row.named[k] || [0, 0]; return a[1] !== b[1] || far(a[0], b[0]) >= 1e-4; }); if (other.length) parts = other.join(', '); }
    };
    // Two pictures of an engine that hardly turns, then three made of several moments, and the first moment of the last.
    [[0], [37.5], [251.25, 130, 1, 2, [0.2, 0.6, 1]], [500.5, 249.25, 0.6, 3, [0.25, 0.5, 0.75, 1]], [1433.25, 900, 0.5, 4, [0.4, 0.9]]].forEach(([deg, by, fresh, gain = 1, at], k) => {
      for (const t of m.tips) { t.life = 1; t.size = 0.5; } m.gain = gain; m.update({ deg, by, fresh, at, heat: 0.7, load: 0.8, fuel: 0.9, late: 0.2, spool: 1.5 + k * 0.4, vent: deg / 1500, blow: deg / 1500, explode: 0.3, open: deg / 3000, rock: 0.02, gas: madeUp(S, deg, m.cycle) }, 0.016); compare(`at ${deg} degrees`);
    });
    m.pose(0); compare('at the first moment of the last picture');
    assert.equal(bad.length, 0, `${row.id} with ${JSON.stringify(row.parts)}: ${bad.join('; ')}. Parts that differ: ${parts}`);
    // the groups, how a turbo or a supercharger comes apart, the middle of each of its parts and the ways of the air
    const same = (what, a, b) => { assert.equal(a.length, b.length, `${row.id}: ${what}`); a.forEach((v, k) => assert.ok(typeof v === 'string' ? v === b[k] : Math.abs(v - b[k]) < 1e-4, `${row.id}, ${what}: ${v} on the web, ${b[k]} here, after ${a.slice(0, k).findLast((q) => typeof q === 'string')}`)); }, { ways: w } = m;
    same('groups', m.items.flatMap((it) => [`${it.name} ${it.part}${it.opens ? ' opens' : ''}`, ...(it.apart || [0, 0, 0])]), row.groups);
    same('ways', [...(w ? [...w.air, ...(w.gas || []), ...(w.pair || [])].flat() : []), ...['Rest', 'One', 'Train', 'Manifold', 'Down', 'Muffler', 'Filter', 'Air', 'Cover', 'Wheel', 'Core', 'Hot', 'HotWheel', 'Gate', 'Valve', 'Case', 'Lobes', 'Gears', 'Drive', 'Bypass'].flatMap((p) => m.anchor(p) || [])], row.ways);
    row.gas.forEach((there, i) => {
      const [deg, ahead, slow, calm, on, by, at] = [[1437, 4, 1, 0, 1], [1441.5, -40, 1, 0, 1], [1441.5, -40, 1, 0, 1], [1456, 0, 0, 0, 1], [1490, 0, 0, 0, 1], [1600, 0, 0, 0, 1], [1700, 0, 0, 1, 1], [1704, 0, 0, 0, 0], [1904, 0, 0, 0, 1, 200, [0.3, 0.65, 1]], [2304, 0, 0, 1, 1, 400, [0.5, 1]]][i], s = madeUp(S, deg + ahead, m.cycle), here = [];
      m.gain = at ? 3 : 1; m.update({ deg, by, at, fresh: at ? 0.6 : 1, heat: 0, load: 0.8, fuel: 0.9, late: 0, spool: 0, vent: 0, explode: 0, rock: 0, gas: on ? s : null, pipe: slow ? s.subarray(S.pipe, S.pipe + 96) : null, calm: !!calm }, 0.016);
      (at || [1]).forEach((_, t) => { m.pose(t); m.items.filter((it) => it.layer === 'gas' || it.lamp).forEach((it, k) => { if (it.lamp) { it.lamp.forEach((v, j) => here.push([v, `the ${it.name}'s lamp ${j} at moment ${t}`])); return; } here.push([+it.hide, `item ${k} hidden`]); if (!it.hide) [...it.g, ...it.m].forEach((v, j) => here.push([v, `item ${k} of kind ${it.g[24]}: ${j < 32 ? `g[${j}]` : `m[${j - 32}]`} at moment ${t}`])); }); }); m.pulse.forEach((w, h) => w.forEach((v, j) => here.push([v, `header ${h} at ${j}`]))); m.flash.forEach((v, h) => here.push([v, `flash ${h}`]));
      here.forEach(([v, what], k) => { const d = far(v, there[k]); most = Math.max(most, d); assert.ok(d < 1e-3, `${row.id}, step ${i} to ${deg} degrees, ${what}: ${v} on the web, ${there[k]} here`); }); assert.equal(here.length, there.length, row.id); numbers += here.length;
    });
  }
  assert.equal(n, engines.length * 4 * 6); assert.ok(numbers > 1e5); console.log(`# ${n} poses, largest difference ${worst.toExponential(1)}. ${numbers} numbers of the gas, largest difference ${most.toExponential(1)}`);
});
test('the camera stands where the web\'s does, and every engine and its rev counter fit the space they have', async () => {
  globalThis.addEventListener ||= () => {}; const { Stage } = await import('../web/public/js/stage.js'), { Painter } = await import('../web/public/js/paint.js'), { EngineModel } = await import('../web/public/js/model.js'); let worst = 0, n = 0, m = null, id = '', at = null;
  const r = { mesh: (g) => { const box = [1e9, 1e9, 1e9, -1e9, -1e9, -1e9]; g.p.forEach((v, k) => { box[k % 3] = Math.min(box[k % 3], v); box[k % 3 + 3] = Math.max(box[k % 3 + 3], v); }); return { g, box, free() {} }; } };
  for (const row of (await stand).trim().split('\n').map((l) => JSON.parse(l))) {
    const spec = engines.find((e) => e.id === row.id), [W, H, x, y, w, h] = row.screen, area = { x, y, w, h }, view = ['engine', 'exhaust', 'apart'][row.view], key = `${row.id}, ${view}, ${W} by ${H}`;
    if (id !== row.id) { m = new EngineModel(r, spec); m.crossAt = row.cross; m.exhaust(row.pipes, { manifold: 0, cat: 0, mid: 0, muffler: 0, exit: 0, metal: 0 }); for (const it of m.exhaustItems) it.fresh = 0; id = row.id; at = { engineAt: Stage.prototype.corners(m.items), pipesAt: [] }; }
    const s = Object.assign(Object.create(Stage.prototype), at, { model: m, spec, view, area, W, H, redline: row.redline, secret: false, calm: false, turn: { yaw: 0, pitch: 0, zoom: 1, to: 1 }, lean: [0, 0], leanTo: [0, 0] }); s.collect(); s.aim(0.016);
    const q = s.want; [q.yaw, q.pitch, q.x, q.y, q.z, q.dist, q.sx, q.sy, q.low, q.radius, q.fire, q.bore].forEach((v, k) => { worst = Math.max(worst, Math.abs(v - row.stand[k])); assert.ok(Math.abs(v - row.stand[k]) < 2e-3, `${key}: number ${k} is ${v} on the web, ${row.stand[k]} here`); });
    // turned, and as close as it goes: then the fire is in the middle of the free space
    const all = s.cam, z = s.closest(); Object.assign(s.turn, { yaw: 2.25, pitch: 0.22, zoom: z, to: z }); s.aim(0); [...s.cam.eye, ...s.cam.back].forEach((v, k) => assert.ok(Math.abs(v - row.near[k]) < 2e-3, `${key}, close up: number ${k} is ${v} on the web, ${row.near[k]} here`));
    // the engine is behind the instruments then, and hardly shows there
    s.over = new Painter(); s.over.begin(W, H, 1); s.sparks = []; s.reveal = 1; s.calm = true; s.drawOver(s.cam, 0.016, 0); s.calm = false; assert.equal(s.over.n, row.over.length); row.over.forEach((c, k) => { const { f, i } = s.over, a = i[k * 4 + 3]; [f[k * 4], f[k * 4 + 1]].forEach((v, j) => assert.ok(Math.abs(v - c[j]) < 1e-4)); [a & 255, a >>> 8 & 255, a >>> 16 & 255, a >>> 24].forEach((v, j) => assert.ok(Math.abs(v - c[2 + j]) < 2, `${key}, close up: a corner over the engine is ${v} on the web, ${c[2 + j]} here`)); });
    assert.ok(row.over.filter((c) => c[1] <= -0.999 && c[5] > 200).length >= 3 && row.over.every((c) => c[5] === 0 || c[1] > 1 - 2 * y / H || c[1] < 1 - 2 * (y + h) / H), `${key}: it fades out below and above the free space, and nowhere in it`); s.cam = all;
    if (view === 'engine') assert.ok(q.fire && z <= 0.38 && q.dist * z > 1, `${key}: ${(q.dist * z).toFixed(2)} away is too close`);
    const vp = s.cam.vp, over = (X, Y, Z) => { const d = vp[3] * X + vp[7] * Y + vp[11] * Z + vp[15], a = ((vp[0] * X + vp[4] * Y + vp[8] * Z + vp[12]) / d * 0.5 + 0.5) * W, b = (0.5 - (vp[1] * X + vp[5] * Y + vp[9] * Z + vp[13]) / d * 0.5) * H; return Math.max(x - a, a - x - w, y - b, b - y - h); };
    m.update({ deg: 40, heat: 0.5, load: 0.5, fuel: 0.5, late: 0, spool: 1, explode: view === 'apart' ? 1 : 0, rock: 0 }, 0.016);
    for (const it of m.items) if (!it.hide && it.layer !== 'glow' && it.layer !== 'gas' && it.name !== 'prop') { const M = it.m, p = it.mesh.g.p; for (let k = 0; k < p.length; k += 21) { const o = over(M[0] * p[k] + M[4] * p[k + 1] + M[8] * p[k + 2] + M[12], M[1] * p[k] + M[5] * p[k + 1] + M[9] * p[k + 2] + M[13], M[2] * p[k] + M[6] * p[k + 1] + M[10] * p[k + 2] + M[14]); assert.ok(o < 1, `${key}: the ${it.name} is ${o.toFixed(0)} points over the edge`); } }
    if (view !== 'apart') for (let k = 0; k < 24; k++) { const o = over(q.x + Math.cos(k * Math.PI / 12) * q.radius * 1.2, q.low, q.z + Math.sin(k * Math.PI / 12) * q.radius * 1.2); assert.ok(o < -8, `${key}: a number of the rev counter is ${(-o).toFixed(0)} points from the edge`); } n++;
  }
  assert.equal(n, engines.length * 12); console.log(`# ${n} places, at most ${worst.toExponential(1)} apart`);
});
test('when a phone is turned, the engine keeps its size and glides to its new place, on the web and on the phones alike', async () => {
  const { Stage } = await import('../web/public/js/stage.js'), { EngineModel } = await import('../web/public/js/model.js'); let worst = 0, n = 0;
  const r = { mesh: (g) => { const box = [1e9, 1e9, 1e9, -1e9, -1e9, -1e9]; g.p.forEach((v, k) => { box[k % 3] = Math.min(box[k % 3], v); box[k % 3 + 3] = Math.max(box[k % 3 + 3], v); }); return { g, box, free() {} }; } }, up = [390, 844, 2, { x: 0, y: 72, w: 390, h: 430 }], flat = [844, 390, 2, { x: 168, y: 60, w: 508, h: 210 }];
  for (const row of (await turn).trim().split('\n').map((l) => JSON.parse(l))) {
    const spec = engines.find((e) => e.id === row.id), m = new EngineModel(r, spec); m.crossAt = row.cross; m.exhaust(row.pipes, { manifold: 0, cat: 0, mid: 0, muffler: 0, exit: 0, metal: 0 });
    const fresh = () => Object.assign(Object.create(Stage.prototype), { engineAt: Stage.prototype.corners(m.items), pipesAt: [], model: m, spec, view: 'engine', redline: row.redline, secret: false, calm: false, turn: { yaw: 0, pitch: 0, zoom: 1, to: 1 }, lean: [0, 0], leanTo: [0, 0] });
    const s = fresh(); [up, flat, up].forEach((screen, k) => { s.size(...screen); [0.016, 0.1, 0.1, 0.3].forEach((dt, j) => { s.aim(dt); s.cam.vp.forEach((v, i) => { const d = Math.abs(v - row.vp[k * 4 + j][i]) / Math.max(1, Math.abs(v)); worst = Math.max(worst, d); assert.ok(d < 2e-3, `${row.id}, turn ${k}, picture ${j}: number ${i} of the camera is ${v} on the web, ${row.vp[k * 4 + j][i]} here`); }); n++; }); });
    // How wide and high the engine is on the page.
    const seen = (q) => { const { vp } = q.cam, b = [1e9, -1e9, 1e9, -1e9]; for (let k = 0; k < q.boxes.length; k += 3) { const [x, y, z] = q.boxes.slice(k, k + 3), w = vp[3] * x + vp[7] * y + vp[11] * z + vp[15], a = (vp[0] * x + vp[4] * y + vp[8] * z + vp[12]) / w * q.W / 2, c = (vp[1] * x + vp[5] * y + vp[9] * z + vp[13]) / w * q.H / 2; b[0] = Math.min(b[0], a); b[1] = Math.max(b[1], a); b[2] = Math.min(b[2], c); b[3] = Math.max(b[3], c); } return [b[1] - b[0], b[3] - b[2]]; };
    for (const [from, to] of [[up, flat], [flat, up]]) {
      const a = fresh(), b = fresh(); a.size(...from); a.aim(0.016); const was = seen(a); a.size(...to); a.aim(1e-4); const then = seen(a); b.size(...to); b.aim(0.016); const goal = seen(b); let least = 1e9, most = 0; for (let k = 0; k < 120; k++) { a.aim(1 / 60); const [w] = seen(a); least = Math.min(least, w); most = Math.max(most, w); }
      const key = `${row.id}, ${from[0]} to ${to[0]}: ${was.map(Math.round)}, then ${then.map(Math.round)}, ${Math.round(least)} to ${Math.round(most)} wide on the way to ${goal.map(Math.round)}`; for (const k of [0, 1]) { assert.ok(Math.abs(then[k] - was[k]) < 1, key); assert.ok(Math.abs(seen(a)[k] - goal[k]) < 1, key); } assert.ok(least > Math.min(was[0], goal[0]) * 0.95 && most < Math.max(was[0], goal[0]) * 1.05, key);
    }
  }
  assert.equal(n, 36); console.log(`# ${n} pictures of a turn, at most ${worst.toExponential(1)} apart`);
});
test('in the walk the camera flies the same way as on the web, the same parts leave, and names stand at the same places', async () => {
  globalThis.matchMedia ||= () => ({ matches: false }); const { Stage } = await import('../web/public/js/stage.js'), { EngineModel } = await import('../web/public/js/model.js'), { Film } = await import('../web/public/js/film.js'); let n = 0, worst = 0, names = 0;
  const r = { mesh: (g) => { const box = [1e9, 1e9, 1e9, -1e9, -1e9, -1e9]; g.p.forEach((v, k) => { box[k % 3] = Math.min(box[k % 3], v); box[k % 3 + 3] = Math.max(box[k % 3 + 3], v); }); return { g, box, free() {} }; } };
  for (const row of (await film).trim().split('\n').map((l) => JSON.parse(l))) {
    const spec = engines.find((e) => e.id === row.id), m = new EngineModel(r, spec); m.crossAt = row.cross; m.exhaust(row.pipes, { manifold: 0, cat: 0, mid: 0, muffler: 0, exit: 0, metal: 0 }); for (const it of m.exhaustItems) it.fresh = 0;
    const st = Object.assign(Object.create(Stage.prototype), { engineAt: Stage.prototype.corners(m.items), model: m, spec, view: 'engine', redline: row.redline, secret: false, calm: false, turn: { yaw: 0, pitch: 0, zoom: 1, to: 1 }, lean: [0, 0], leanTo: [0, 0] }); st.pipesAt = Stage.prototype.corners(m.exhaustItems);
    const f = new Film({ stage: st }), to = new Float32Array(110); f.on = true; f.have = { engine: spec }; f.sheet = [12, 8]; f.area = {}; f.start(st); st.film = f;
    row.at.forEach((q, k) => {
      const where = `${row.id}, picture ${k}, page ${q.page}`, near = (a, b, most, what) => { const d = Math.abs(a - b) / Math.max(1, Math.abs(a)); worst = Math.max(worst, d); assert.ok(d < most, `${where}: ${what} is ${a} on the web, ${b} here`); };
      f.area = q.flat ? { x: 330, y: 60, w: 500, h: 270 } : { x: 12, y: 90, w: 366, h: 380 }; st.size(...(q.flat ? [844, 390] : [390, 844]), 2, f.area); f.shot.set(q.shot); f.have.off = !!q.bare; if (f.page !== q.page) { f.page = q.page; f.drawn = [0, 0, 1]; } if (q.drag) f.drag(-30, 10); f.calm = false; f.shade = Math.min(1, f.shade + q.dt * 4);
      f.cam = f.aim(st, q.dt); m.update({ deg: 0, heat: 0, load: 0, fuel: 0, late: 0, spool: 0, vent: 0, blow: 0, rock: 0, explode: f.explode, open: f.opened, close: f.glass, flap: f.flap }, q.dt); f.note(to, f.shot);
      f.cam.vp.forEach((v, i) => near(v, q.vp[i], 2e-3, `number ${i} of the camera`)); assert.equal(m.items.filter((it) => it.off).length, q.off, `${where}: parts out of sight`); near(m.items.reduce((t, { go: g }) => t + (g ? Math.abs(g[0]) + 2 * Math.abs(g[1]) + 3 * Math.abs(g[2]) : 0), 0), q.gone, 1e-3, 'how far the parts have gone');
      to.forEach((v, i) => { const s = i < 12 ? i % 3 === 2 : (i - 12) % 49 === 48; if (i > 11 && !s && !to[i < 61 ? 60 : 109]) return; near(v, q.to[i], s ? 0.02 : 5e-3, `number ${i} of the places`); if (s && i < 12) names += v; }); n++;
    });
  }
  assert.ok(n > 300 && names > 100, `${n} pictures, ${names} names`); console.log(`# ${n} pictures of flights with ${names} names, at most ${worst.toExponential(1)} apart`);
});
test('the block rocks in the engine\'s own time: in slow motion the same way, only slower, on the web and on the phones alike', async () => {
  const { Stage } = await import('../web/public/js/stage.js'), real = Math.random, rocks = (steps) => { let s = 0x9E3779B9; Math.random = () => { s ^= s << 13; s ^= s >>> 17; s ^= s << 5; s >>>= 0; return s / 4294967296; }; const st = Object.create(Stage.prototype); st.still(); try { return steps.map(([t, lips]) => { st.sway(t, 0.02, 0.1, lips); return st.rock; }); } finally { Math.random = real; } };
  const phone = (await sway).trim().split('\n').map(Number), web = rocks(phone.map((_, k) => [k < 200 ? 0.01 : 0.0001, k < 100 ? 0 : 0.2])); assert.equal(phone.length, 400); web.forEach((v, k) => assert.ok(Math.abs(v - phone[k]) < 1e-7, `step ${k}: ${v} on the web, ${phone[k]} here`));
  // A second of it, and the same second 50 times slower: every 50th picture is one of the fast ones, and between two pictures it hardly moves.
  const fast = rocks(Array(60).fill([1 / 60, 0])), slow = rocks(Array(3000).fill([1 / 3000, 0])), most = (a) => Math.max(...a.slice(1).map((v, k) => Math.abs(v - a[k])));
  fast.forEach((v, k) => assert.ok(Math.abs(v - slow[k * 50 + 49]) < 1e-6)); assert.ok(most(fast) > 0.001 && most(slow) < most(fast) / 20, `${most(slow)} a picture in slow motion, ${most(fast)} at full speed`);
});
test('the firing order is the web\'s, mark for mark', async () => {
  globalThis.ResizeObserver ||= class { observe() {} }; globalThis.devicePixelRatio ||= 1; const { Order, cycleOf } = await import('../web/public/js/panels.js'), { S } = await import('../web/public/js/audio.js');
  const color = (c) => { const h = /^#(..)(..)(..)$/.exec(c); return h ? [...h.slice(1).map((v) => parseInt(v, 16) / 255), 1] : c.match(/[\d.]+/g).map(Number).map((v, i) => (i < 3 ? v / 255 : v)); }, runs = {}; let n = 0, worst = 0;
  for (const row of (await order).trim().split('\n').map((l) => JSON.parse(l))) {
    const e = engines.find((q) => q.id === row.id), key = `${row.id} at ${row.rpm}`, out = []; let path = [];
    // What the web puts on its canvas: every line, every disc with its colors from the middle out, every word.
    const paint = (c) => (typeof c === 'string' ? [[0, color(c)]] : c.stops.map(([t, q]) => [t, color(q)]));
    const pen = { setTransform() {}, clearRect() {}, beginPath() { path = []; }, moveTo(x, y) { path.push([x, y]); }, lineTo(x, y) { path.push([x, y]); }, arc(x, y, r) { path = { x, y, r }; }, createRadialGradient: () => { const stops = []; return { stops, addColorStop: (...s) => stops.push(s) }; }, fillText(t, x, y) { out.push([`word ${t}`, [x, y, parseFloat(this.font.slice(4))], [[0, color(this.fillStyle)]]]); },
      fill() { out.push(['disc', [path.x, path.y, path.r], paint(this.fillStyle)]); }, stroke() { out.push([path.r ? 'ring' : 'line', path.r ? [path.x, path.y, path.r, this.lineWidth] : [...path.flat(), this.lineWidth], paint(this.strokeStyle)]); } };
    const snap = new Float32Array(1404); snap[S.rpm] = row.rpm; snap[S.cycle] = cycleOf(e); snap[S.seconds] = 5; snap[S.events] = 0; const t = runs[key] ||= new Order({ getContext: () => null }); if (t.n === undefined) { t.take(snap); const news = []; e.cyl.forEach((_, c) => { if (c !== 5) news.unshift([0.004 * (c % 4), c, c % 7 === 3 ? 2 : c % 4 === 2 ? 1 : 0]); }); news.forEach((q, i) => snap.set(q, S.event + i * 3)); snap[S.events] = news.length; t.take(snap); }
    t.b.x = pen; t.b.w = row.w; t.b.h = row.h; t.b.fresh = true; t.draw(e, snap, row.turned, row.rpm * 6, 0.5);
    const mine = [], v = row.v; for (let i = 0; i < v.length;) {
      const op = v[i]; assert.ok([1, 4, 6, 7].includes(op), `${key}: order ${op}`);
      if (op === 1) { const m = v[i + 6], p = v.slice(i + 7, i + 7 + m * 2), c = [[0, v.slice(i + 2, i + 6)]]; if (m > 2) { const x = (p[0] + p[(m >> 1) * 2]) / 2, y = (p[1] + p[(m >> 1) * 2 + 1]) / 2; mine.push(['ring', [x, y, Math.hypot(p[0] - x, p[1] - y), v[i + 1]], c]); } else mine.push(['line', [...p, v[i + 1]], c]); i += 7 + m * 2; }
      else if (op === 6) { mine.push(['disc', v.slice(i + 1, i + 4), [[0, v.slice(i + 4, i + 8)]]]); i += 8; }
      else if (op === 7) { const m = v[i + 4], c = []; for (let k = 0; k < m; k++) c.push([v[i + 5 + k * 5], v.slice(i + 6 + k * 5, i + 10 + k * 5)]); mine.push(['disc', [v[i + 1], v[i + 2], v[i + 3]], c]); i += 5 + m * 5; } else { const m = v[i + 9]; assert.equal(v[i + 4], 2); mine.push([`word ${String.fromCharCode(...v.slice(i + 10, i + 10 + m))}`, [v[i + 1], v[i + 2], v[i + 3]], [[0, v.slice(i + 5, i + 9)]]]); i += 10 + m; }
    }
    const where = `${key}, ${row.w} by ${row.h}, ${row.turned} degrees`; assert.deepEqual(mine.map((q) => q[0]), out.map((q) => q[0]), `${where}: the same marks in the same order`);
    mine.forEach((q, i) => { const w = out[i]; q[1].forEach((x, k) => { worst = Math.max(worst, Math.abs(x - w[1][k])); assert.ok(Math.abs(x - w[1][k]) < 0.05, `${where}, ${q[0]} ${i}: ${q[1]} here, ${w[1]} on the web`); }); assert.equal(q[2].length, w[2].length, where); q[2].forEach(([t, c], k) => { assert.ok(Math.abs(t - w[2][k][0]) < 1e-3, where); c.forEach((x, j) => assert.ok(c[3] < 0.004 || Math.abs(x - w[2][k][1][j]) < 0.02, `${where}, ${q[0]} ${i}: color ${c} here, ${w[2][k][1]} on the web`)); }); n++; });
  }
  assert.ok(n > 5000, `${n}`); console.log(`# ${n} marks, at most ${worst.toFixed(3)} of a point apart`);
});
test('a browser that is late draws fewer pictures, and all of them in time', async () => {
  const { Rhythm } = await import('../web/public/js/rhythm.js');
  // Half a minute on a display with so many pictures a second, where drawing one takes so many seconds. The browser starts the next one when the last is drawn.
  // While the engine only runs, about 60 a second are enough.
  for (const [hz, needs, least, most, lively = true] of [[60, 0.010, 598, 602], [120, 0.004, 1196, 1204], [120, 0.010, 590, 602], [144, 0.009, 710, 722], [60, 0.024, 580, 602], [60, 0.09, 580, 602], [240, 0.006, 1190, 1204], [60, 0.004, 598, 602, false], [90, 0.004, 896, 904, false], [120, 0.004, 598, 602, false], [240, 0.004, 598, 602, false]]) {
    const r = new Rhythm(), steps = []; let at = 10, need = needs; for (let k = 0; at < 70; k++) { const dt = r.beat(at, lively); if (r.heavy) need *= 0.8; if (dt && at > 60) steps.push(dt); at += Math.max(1, Math.ceil((dt ? need * (0.95 + k % 7 / 60) : 0) * hz - 1e-6)) / hz; }
    const mid = [...steps].sort((a, b) => a - b)[steps.length >> 1], late = steps.filter((d) => d > mid * 1.4).length; assert.ok(steps.length >= least && steps.length <= most && late * 20 <= steps.length, `${hz} Hz, ${needs * 1000} ms: ${steps.length} in ten seconds, ${late} late`);
  }
});
test('today\'s five are the same five', async () => {
  const { makeRound } = await import('../web/public/js/quiz.js');
  const seedOf = (s) => { let h = 2166136261; for (const c of s) h = Math.imul(h ^ c.charCodeAt(0), 16777619); return h; }, rng = (s) => () => { s |= 0; s = s + 0x6D2B79F5 | 0; let t = Math.imul(s ^ s >>> 15, 1 | s); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
  for (const [i, day] of DAYS.entries()) assert.equal((await days[i]).trim(), makeRound(engines, 5, false, rng(seedOf(`firing-order ${day}`))).map((q) => [q.answer, ...q.options].map((e) => e.id).join(' ')).join('\n'), day);
});
test('the app starts, drives, records, measures and plays the quiz', async () => { const out = await app; assert.match(out, /\nok\n$/, out); });
test('a phone that is late with the sound fades instead of cracking, and its own loudspeaker gets the overtones of what it can\'t play', async () => { const out = await sound; assert.match(out, /^ok\n$/, out); });
test('it draws a picture with OpenGL ES', { skip: !gl && 'no EGL here' }, async () => { for (const p of shots) assert.match(await p, /bright pixels/); });
test('the iPhone\'s shaders have the web\'s numbers', async () => {
  const { SHADERS } = await import('../web/public/js/gl.js'), msl = readFileSync(join(root, 'apps/ios/Manifold/Sources/Shaders.h'), 'utf8'), numbers = (t) => (t.replace(/#version.*/, '').match(/(?<![\w.])(?:\d*\.\d+|\d+\.(?!\d))/g) || []).map(Number);
  const part = (name) => { const at = msl.indexOf(`//${name}\n`); assert.ok(at > 0, name); const body = msl.slice(at + name.length + 3); return numbers(body.slice(0, body.search(/\n\/\/[A-Z]+\n/))); };
  for (const name of ['FS', 'SHELL', 'GLOW', 'GAS', 'BLUR', 'MERGE', 'SMOOTH', 'COPY']) assert.deepEqual(part(name), numbers(SHADERS[name]), name); for (const name of ['MOMENT', 'FINAL']) assert.deepEqual([...part('LINES'), ...part(name)], numbers(SHADERS[name]), name);        // these two begin with how a line is found
});
// Only a Mac compiles that file, and the engine's code is included in it: a name that both have stops the build there.
test('the iPhone\'s picture has no name the engine\'s code has too', async () => {
    const names = (text) => [...text.matchAll(/^(?:struct|class|enum(?: class)?) (\w+)[^;\n]*\{/gm)].map((m) => m[1]), files = ['core', 'apps/phone'].flatMap((d) => readdirSync(join(root, d)).filter((f) => f.endsWith('.hpp')).map((f) => join(d, f)));
    const theirs = new Set(files.flatMap((f) => names(readFileSync(join(root, f), 'utf8')))), own = names(readFileSync(join(root, 'apps/ios/Manifold/Sources/Picture.mm'), 'utf8'));
    assert.ok(own.length > 3 && theirs.has('Engine')); assert.deepEqual(own.filter((n) => theirs.has(n)), []);
});
test('and give the web\'s colors, wherever the light falls', async () => {
  const { SHADERS } = await import('../web/public/js/gl.js'), rows = await compareShaders(SHADERS, readFileSync(join(root, 'apps/ios/Manifold/Sources/Shaders.h'), 'utf8'), join(root, 'build/phone'), cxx);
  for (const { name, lit, worst } of rows) { assert.ok(lit > 10000, `${name}: only ${lit} points are lit`); assert.ok(worst < 1e-4, `${name} is off by up to ${worst}`); }
});
test('the phones offer the K04 on the first-generation EA888 and on nothing else', () => {
  for (const p of phone) assert.deepEqual([p.maps.filter((m) => /\bK0?4\b/i.test(m.name)).length, /\bK0?4\b/i.test(JSON.stringify(p))], p.code === 'EA888 Gen 1' ? [2, true] : [0, false], `${p.id}, ${p.code}`);
});
test('the garage lists fit every engine', () => {
  assert.equal(phone.length, engines.length);
  phone.forEach((p, i) => {
    assert.equal(p.id, engines[i].id); const stock = new Map(p.stock); assert.equal(stock.size, 30, p.id);
    for (const s of [...p.exhaust, ...p.tune]) for (const r of s.rows) { assert.ok(stock.has(r.id), `${p.id} ${r.label}`); const v = stock.get(r.id); if (r.kind === 'slide') assert.ok(r.min <= v + 1e-9 && v <= r.max + 1e-9 && r.min < r.max, `${p.id} ${r.label}: ${v} in ${r.min}..${r.max}`); if (r.options) assert.ok(r.options.some((o) => o.v === v) || p.exhaust.includes(s) === false, `${p.id} ${r.label}`); }
    for (const m of [...p.presets, ...p.maps]) for (const [id, v] of m.set) assert.ok(stock.has(id) && Number.isFinite(v), `${p.id} ${m.name}`);
    assert.ok(p.maps.length >= 4 && p.words.includes(p.short.toLowerCase()) && p.layout, p.id);
  });
});
