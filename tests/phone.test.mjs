// The iPhone and Android apps' shared C++, compared with the web: the same engines drawn corner for corner, the
// same five questions a day, and the whole app driven through its C interface. Needs dist/, build/phone/ and a C++ compiler.
import test from 'node:test';
import assert from 'node:assert/strict';
import { execFile } from 'node:child_process';
import { existsSync, readFileSync } from 'node:fs';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { promisify } from 'node:util';

globalThis.addEventListener ||= () => {};
const root = fileURLToPath(new URL('../', import.meta.url)), engines = JSON.parse(readFileSync(join(root, 'dist/engines.json'))), phone = JSON.parse(readFileSync(join(root, 'build/phone/assets/phone.json'))).engines, exe = join(root, 'build/phone/check');
const gl = existsSync('/usr/include/EGL/egl.h') && existsSync('/usr/include/GLES3/gl3.h');
const run = promisify(execFile), cxx = process.env.CXX || 'c++', obj = (f) => join(root, 'build/phone', f.replace('.cpp', '.o'));
// Compiled side by side, then every part of the check runs at once.
await Promise.all(['check.cpp', 'manifold.cpp'].map((f) => run(cxx, ['-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror', ...(gl ? ['-DMANIFOLD_GL'] : []), '-I', join(root, 'build/phone'), '-c', join(root, 'apps/phone', f), '-o', obj(f)])));
await run(cxx, [obj('check.cpp'), obj('manifold.cpp'), '-o', exe, ...(gl ? ['-lEGL', '-lGLESv2'] : []), '-lpthread']);
const check = (...a) => run(exe, a, { maxBuffer: 1 << 28 }).then((r) => r.stdout), DAYS = ['2026-01-31', '2026-12-25', '2027-02-28', '2028-02-29', '2030-07-04'];
const model = check('model'), app = check('app'), days = DAYS.map((d) => check('quiz', d)), shots = gl ? ['vw-cc', 'mazda-787b'].map((e) => check('shot', '--engine', e, '--d', '1', '--secs', '2')) : []; for (const p of [model, app, ...days, ...shots]) p.catch(() => {});

test('every engine is drawn as on the web, corner for corner', async () => {
  const { EngineModel } = await import('../web/public/js/model.js'), r = { mesh: (g) => ({ g, free() {} }) }, models = {}, all = (a) => (a || []).reduce((t, v) => t + v, 0), far = (a, b) => Math.abs(a - b) / Math.max(1, Math.abs(a)); let worst = 0, n = 0;
  for (const row of (await model).trim().split('\n').map((l) => JSON.parse(l))) {
    const m = models[row.id] ||= new EngineModel(r, engines.find((e) => e.id === row.id)); m.crossAt = row.cross; m.exhaust(row.pipes, row.parts); for (const it of m.items) it.fresh = 0;
    const bad = []; let parts = 'none at 37.5 degrees';
    [0, 37.5, 251.25, 500.5, 1433.25].forEach((deg, i) => {
      m.update({ deg, heat: 0.7, load: 0.8, fuel: 0.9, late: 0, spool: 1.5 + i * 0.4, explode: 0.3, rock: 0.02 }, 0.016); let pos = 0, nor = 0, look = 0, corners = 0; const named = {};
      for (const it of m.items) if (!it.hide) {
        const M = it.m, { p, n: q } = it.mesh.g, before = pos; corners += p.length / 3; for (let k = 0; k < p.length; k += 3) for (let c = 0; c < 3; c++) { pos += (c + 1) * Math.abs(M[c] * p[k] + M[4 + c] * p[k + 1] + M[8 + c] * p[k + 2] + M[12 + c]); nor += (c + 1) * Math.abs(M[c] * q[k] + M[4 + c] * q[k + 1] + M[8 + c] * q[k + 2]); }
        look += all(it.hot) + all(it.emit) + all(it.color) + (it.wave ? all([...it.wave]) : 0); const w = named[it.name] ||= [0, 0]; w[0] += pos - before; w[1] += p.length / 3;
      }
      const at = row.at[i], off = [pos, nor, look].map((v, k) => far(v, at[k])); worst = Math.max(worst, ...off); n++; if (corners !== at[3] || Math.max(...off) >= 2e-4) bad.push(`at ${deg} degrees ${corners} corners on the web, ${at[3]} here, off by ${off.map((x) => x.toExponential(1)).join(', ')}`);
      if (i === 1) { const other = Object.keys({ ...named, ...row.named }).filter((k) => { const a = named[k] || [0, 0], b = row.named[k] || [0, 0]; return a[1] !== b[1] || far(a[0], b[0]) >= 1e-4; }); if (other.length) parts = other.join(', '); }
    });
    assert.equal(bad.length, 0, `${row.id} with ${JSON.stringify(row.parts)}: ${bad.join('; ')}. Parts that differ: ${parts}`);
  }
  assert.equal(n, engines.length * 4 * 5); console.log(`# ${n} poses, largest difference ${worst.toExponential(1)}`);
});
test('today\'s five are the same five', async () => {
  const { makeRound } = await import('../web/public/js/quiz.js');
  const seedOf = (s) => { let h = 2166136261; for (const c of s) h = Math.imul(h ^ c.charCodeAt(0), 16777619); return h; }, rng = (s) => () => { s |= 0; s = s + 0x6D2B79F5 | 0; let t = Math.imul(s ^ s >>> 15, 1 | s); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
  for (const [i, day] of DAYS.entries()) assert.equal((await days[i]).trim(), makeRound(engines, 5, false, rng(seedOf(`firing-order ${day}`))).map((q) => [q.answer, ...q.options].map((e) => e.id).join(' ')).join('\n'), day);
});
test('the app starts, drives, records, measures and plays the quiz', async () => { const out = await app; assert.match(out, /\nok\n$/, out); });
test('it draws a picture with OpenGL ES', { skip: !gl && 'no EGL here' }, async () => { for (const p of shots) assert.match(await p, /bright pixels/); });
test('the iPhone\'s shaders have the web\'s numbers', async () => {
  const { SHADERS } = await import('../web/public/js/gl.js'), msl = readFileSync(join(root, 'apps/ios/Manifold/Sources/Shaders.h'), 'utf8'), numbers = (t) => t.replace(/#version.*/, '').match(/(?<![\w.])(?:\d*\.\d+|\d+\.(?!\d))/g).map(Number);
  for (const name of ['FS', 'SHELL', 'GLOW', 'BLUR', 'FINAL']) { const at = msl.indexOf(`//${name}\n`); assert.ok(at > 0, name); const body = msl.slice(at + name.length + 3), end = body.search(/\n\/\/[A-Z]+\n/); assert.deepEqual(numbers(body.slice(0, end)), numbers(SHADERS[name]), name); }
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
