// Nothing on any engine goes through anything else: every pair of parts, with every exhaust the garage can fit, turned over in steps,
// and taken apart. solid.mjs does the measuring. Needs dist/. To look at a few engines only: ENGINES=golf-gti,harley node --test tests/clearance.test.mjs
import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { availableParallelism } from 'node:os';
import { Worker, isMainThread, parentPort } from 'node:worker_threads';
import { Solid, clash, crossing, outside, solid } from './solid.mjs';

globalThis.addEventListener ||= () => {};
const root = new URL('../', import.meta.url), js = (f) => import(new URL(`web/public/js/${f}`, root)), engines = JSON.parse(readFileSync(new URL('dist/engines.json', root)));
const STEPS = 20, NEED = 0.0125;                                                    // crank positions in a cycle; how far parts that touch may go in, in bores: about a millimeter

// ---- what belongs together, and so may touch ----------------------------------------------------------------------------
const pairs = (o) => new Set(Object.entries(o).flatMap(([a, l]) => l.split(' ').flatMap((b) => [`${a} ${b}`, `${b} ${a}`])));
// castings, drawn see-through, with what they hold for every cylinder
const HOLDS = pairs({ block: 'case liner piston rod crank camshaft pushrod valve spring', case: 'liner piston rod crank camshaft pushrod prop', head: 'liner valve spring plug pushrod', cover: 'valve spring plug pushrod rocker camshaft', drum: 'impeller trunk crank', blower: 'lobe runner snout gear blower bypass duct', bypass: 'disc', turbine: 'hotwheel shaft core gate', core: 'shaft', compressor: 'wheel backplate shaft diverter poppet actuator', diverter: 'poppet', wheel: 'shaft', hotwheel: 'shaft', backplate: 'core shaft', crank: 'housing chamber rotor', throttle: 'plate', scoop: 'plate' });
// the parts of one cylinder
const CYLINDER = pairs({ piston: 'rod', liner: 'piston rod valve', fins: 'liner piston rod valve', flange: 'header stub', housing: 'chamber rotor', chamber: 'rotor' });
// one bolted or welded to the next, on the same bank or between the two
const JOINED = pairs({ crank: 'flywheel pulley prop impeller', plenum: 'runner trunk throttle charge duct hose', blower: 'throttle scoop duct', throttle: 'hose charge', hose: 'filter airbox compressor', charge: 'compressor blowoff', header: 'log merge ring collector pipe', turbine: 'log merge join', gear: 'gear crank snout pulley', bypass: 'blower', gate: 'actuator', join: 'merge collector muffler pipe cat', compressor: 'impeller snout', snout: 'impeller', ring: 'pipe', bag: 'pipe neck', neck: 'lip' });
const SECTION = new Set(['pipe', 'collector', 'cat', 'resonator', 'muffler', 'tip', 'chamberpipe']);
function belong(a, b) {
  const p = `${a.name} ${b.name}`, bank = a.bank === undefined || b.bank === undefined || a.bank === b.bank, one = SECTION.has(a.name), two = SECTION.has(b.name);
  if (HOLDS.has(p) || (JOINED.has(p) && bank)) return true;
  if (CYLINDER.has(p)) return a.cyl === undefined || b.cyl === undefined || a.cyl === b.cyl;
  if (one && two) return bank && Math.abs(a.j - b.j) < 2;                           // the exhaust behind the engine, end to end
  if (one || two) { const other = one ? b.name : a.name; return other === 'crossover' || (other === 'can' && bank); }
  return false;
}

// ---- the exhausts: the simulation says which pipes each choice of parts makes --------------------------------------------
const mod = new WebAssembly.Module(readFileSync(new URL('dist/engine.wasm', root))), need = {}; for (const i of WebAssembly.Module.imports(mod)) (need[i.module] ||= {})[i.name] = () => 52;
const { S, PARTS } = await js('audio.js'), { EngineModel } = await js('model.js'), STOCK = { manifold: 0, cat: 0, mid: 0, muffler: 0, exit: 0, valve: 0, metal: 0, pipe: 1, tip: 1, intake: 0 };
function choices(e) {
  const banks = new Set(e.cyl.map((c) => c.bank)).size, headers = e.layout !== 'radial' && banks < 3 && e.cyl.length > 1, long = headers && e.blown === 'none', o = { stock: {} };
  if (headers) o['equal headers'] = { manifold: 1 }; if (long) o['long headers'] = { manifold: 2 };
  if (e.exhaust.fixed) { if (e.exhaust.muffler) { o.race = { muffler: 2, manifold: headers ? 1 : 0, tip: 1.6 }; o['no muffler'] = { muffler: 3, intake: 1 }; } else o['open filter'] = { intake: 1 }; if (e.flap) { o['wide neck'] = { tip: 1.6 }; o['narrow neck'] = { tip: 0.6 }; } return o; }
  Object.assign(o, { open: { exit: 2 }, race: { manifold: long ? 2 : headers ? 1 : 0, cat: 2, mid: 1, muffler: 2, pipe: 1.4, tip: 1.6, intake: 1 }, side: { exit: 1, cat: 1, muffler: 1 }, straight: { cat: 2, mid: 1, muffler: 3, tip: 1.6, intake: 1 } });
  if (banks === 2) Object.assign(o, { 'X-pipe': { mid: 2 }, 'H-pipe': { mid: 3, manifold: 1 } }); if (long) o['open long headers'] = { manifold: 2, exit: 2 }; return o;
}
let sim, chosen; const mesher = { mesh: (g) => ({ g, free() {} }) };
function build(i, choice) {
  if (chosen !== i) { sim ||= new WebAssembly.Instance(mod, need).exports; if (chosen === undefined) sim._initialize?.(); sim.fo_select(i, ...engines[i].levels); chosen = i; }
  const parts = { ...STOCK, ...choice }; for (const k in parts) sim.fo_set(PARTS[k], parts[k]); sim.fo_fit();
  const s = new Float32Array(sim.memory.buffer, sim.fo_snapshot(), S.intake), pipes = Array.from({ length: s[S.sections] }, (_, k) => { const [len, dia, part, valved] = s.subarray(S.section + k * 4); return { len, dia, part, valved }; });
  const m = new EngineModel(mesher, engines[i]); m.crossAt = s[S.cross]; m.exhaust(pipes, parts); for (const it of m.items) it.fresh = 0; return m;
}
const stand = (m, deg, explode = 0, gas = null, open = 0) => m.update({ deg, explode, open, gas, heat: 0, load: 0, fuel: 0, late: 0, spool: 0, rock: 0 }, 0.016);

// ---- one engine, with one exhaust or all of them ---------------------------------------------------------------------------
const MOVES = new Set(['piston', 'rod', 'valve', 'crank', 'camshaft', 'rotor', 'prop', 'spring', 'lobe', 'pushrod', 'rocker', 'impeller', 'snout', 'gear']), CASTINGS = new Set(['liner', 'head', 'cover', 'block', 'case', 'fins']);
const box = (it) => { const s = solid(it.mesh).box, M = it.m, o = []; for (let r = 0; r < 3; r++) { let c = M[12 + r], h = 0; for (let k = 0; k < 3; k++) { c += M[k * 4 + r] * (s[k] + s[k + 3]) / 2; h += Math.abs(M[k * 4 + r]) * (s[k + 3] - s[k]) / 2; } o.push(c - h, c + h); } return o; };
function look(i, list = Object.entries(choices(engines[i])), spoil = null) {
  const found = [], named = (it) => (it.cyl === undefined ? it.name : `${it.name} ${it.cyl + 1}`);
  for (const [name, choice] of list) {
    const m = build(i, choice), { B } = m, worst = new Map(), fitted = new Set(m.exhaustItems), all = m.items.filter((it) => it.layer !== 'glow' && it.layer !== 'gas'), still = all.filter((it) => !MOVES.has(it.name)), moves = all.filter((it) => MOVES.has(it.name)), gas = still.filter((it) => fitted.has(it)), rest = still.filter((it) => !fitted.has(it)); spoil?.(m);
    const note = (a, b, d, at, how) => { const key = `${named(a)} and ${b}, ${how}`; if (!worst.has(key) || worst.get(key).d < d) worst.set(key, { d, at }); };
    // every part of one list against every part of another, or of the same list
    const check = (list, others, how) => {
      const boxes = new Map([...list, ...(others || [])].map((it) => [it, box(it)]));
      list.forEach((a, k) => { for (const b of others || list.slice(k + 1)) {
        const p = boxes.get(a), q = boxes.get(b); if (p[0] > q[1] || q[0] > p[1] || p[2] > q[3] || q[2] > p[3] || p[4] > q[5] || q[4] > p[5] || belong(a, b)) continue;
        const r = clash(a, b, B * 0.1, NEED * B); if (r) note(a, named(b), r.d / B, r.at, how);
      } });
    };
    stand(m, 7); check(gas, null, 'standing still'); check(gas, [...rest, ...moves.filter((it) => it.name !== 'prop')], 'standing still'); if (name === 'stock') check(rest, null, 'standing still');
    stand(m, 7, 1); if (name === 'stock') check(all, null, 'taken apart'); else check(gas, null, 'taken apart');
    if (name === 'stock') {
      const shells = all.filter((it) => CASTINGS.has(it.name)), walls = new Map(all.filter((it) => it.name === 'liner').map((it) => [it, new Solid(it.mesh.g, false)])), inside = moves.filter((it) => ['piston', 'rod', 'valve', 'crank', 'camshaft', 'spring', 'rocker'].includes(it.name));
      for (let k = 0; k < STEPS; k++) {
        stand(m, (k + 0.37) * m.cycle / STEPS); check(moves, null, 'turning'); check(moves, rest, 'turning');
        for (const [w, wall] of walls) for (const it of moves) if (['piston', 'rod', 'crank'].includes(it.name) && (it.cyl === undefined || it.cyl === w.cyl) && crossing(it, w, 0, wall)) note(it, `the wall of cylinder ${w.cyl + 1}`, 0, w.m.slice(12, 15), 'turning');
        // what turns stays inside the castings, except where the crank comes out at its ends
        if (shells.length && k % 3 === 0) for (const it of inside) for (const { p } of solid(it.mesh).skin(B * 0.3)) for (let q = 0; q < p.length; q += 3) {
          const w = [0, 1, 2].map((r) => it.m[r] * p[q] + it.m[4 + r] * p[q + 1] + it.m[8 + r] * p[q + 2] + it.m[12 + r]); if (it.name === 'crank' && Math.abs(w[0] * m.A[0] + w[2] * m.A[2]) > m.long - B * 0.02) continue;
          const d = outside(shells, w); if (d > NEED * B) note(it, 'the outside of the engine', d / B, w, 'turning');
        }
      }
    }
    // the turbo or the supercharger taken apart on its own, as in the walk
    if (name === 'stock' && m.ways) { stand(m, 7, 0, null, 1); check(all, null, 'its booster taken apart'); }
    // the fart engine's cushion, empty and with its lips wide open
    if (m.cushion) { const s = new Float32Array(1404); s.fill(1, S.lips, S.lips + 33); stand(m, 7, 0, s); check(gas, null, 'its cushion empty'); check(gas, rest, 'its cushion empty'); }
    // taken apart, flames and air still come out of a pipe
    stand(m, 7, 1); for (const t of [...m.tips, ...m.breath]) {
      let near = Infinity; for (const it of m.exhaustItems) if (it.layer === 'solid') { const { p } = it.mesh.g, M = it.m; for (let k = 0; k < p.length; k += 3) near = Math.min(near, Math.hypot(...[0, 1, 2].map((r) => M[r] * p[k] + M[4 + r] * p[k + 1] + M[8 + r] * p[k + 2] + M[12 + r] - t.it.m[12 + r]))); }
      if (near > Math.max(B * 0.5, t.r || 0)) note(t.it, 'its pipe, which it has left', near / B, t.it.m.slice(12, 15), 'taken apart');      // a wide tip is itself more than half a bore away
    }
    for (const [key, { d, at }] of worst) found.push(`${engines[i].id}, ${name}: ${key}: ${d.toFixed(3)} bores, at ${[...at].map((x) => (x / B).toFixed(2)).join(' ')}`);
  }
  return found;
}

if (!isMainThread) parentPort.on('message', (i) => parentPort.postMessage(look(i)));
else {
  test('no part goes through another, on any engine, with any exhaust', async () => {
    const only = process.env.ENGINES?.split(','), queue = engines.map((_, i) => i).filter((i) => !only || only.includes(engines[i].id)).sort((a, b) => engines[b].cyl.length - engines[a].cyl.length), found = [], many = queue.length; assert.ok(many);
    await Promise.all(Array.from({ length: Math.min(4, many, availableParallelism()) }, () => new Promise((done, fail) => {
      const w = new Worker(new URL(import.meta.url)), next = () => { if (queue.length) w.postMessage(queue.shift()); else { w.terminate(); done(); } }; w.on('message', (l) => { found.push(...l); next(); }); w.on('error', fail); next();
    })));
    assert.equal(found.length, 0, `${found.length} places on ${many} engines:\n${found.slice(0, 40).join('\n')}`);
  });
  test('a part in the wrong place is noticed', () => {
    const shift = (name, cyl, v) => (m) => { const { home } = m.items.find((q) => q.name === name && q.cyl === cyl); v.forEach((x, c) => { home[12 + c] += x * m.B; }); };
    const says = (id, spoil, what) => { const l = look(engines.findIndex((e) => e.id === id), [['stock', {}]], spoil); assert.ok(l.some((s) => what.test(s)), `${id}: ${what} not in\n${l.slice(0, 9).join('\n')}`); };
    says('golf-gti', shift('header', 1, [0, 0, -0.5]), /header 2 and (block|head|liner 2)/); says('corvette-c6', shift('header', 0, [0.4, 0, 0]), /header 1 and header \d/);
    says('harley', (m) => { m.turning.find((t) => t.it.name === 'camshaft').at[1] -= 0.4 * m.B; }, /camshaft/);
  });
}
