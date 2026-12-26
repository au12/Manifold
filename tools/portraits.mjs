// Draws every engine for the garage's cards: its own model, the one you turn on the stage, seen from the corner that shows most of it.
// A small renderer of its own, because a build has no graphics card. build-web.mjs calls it; nothing here is drawn by hand.
import { deflateSync } from 'node:zlib';
globalThis.addEventListener ||= () => {};                  // the web files expect a window
const { S, PARTS, numbers } = await import('../web/public/js/audio.js'), { EngineModel } = await import('../web/public/js/model.js'), { STOCK } = await import('../web/public/js/state.js');

export const W = 360, H = 240;
const OVER = 2;                                            // samples each way
// The corner it is seen from: the front, exhaust side towards you. A rotary turns until you see its rotor and can count the housings, a star until it is one,
// and the Alfa from higher up, or its chrome pipes would hide behind the bank in front.
const corner = (e) => (e.kind === 'rotary' ? [-2.1, 0.30] : e.layout === 'radial' ? [-1.1, 0.25] : e.id === 'alfa-156-gta' ? [-0.5, 0.75] : [-0.70, 0.32]);
// Left out: what hangs behind an engine takes all the room, and a propeller hides it. A rotary shows its first rotor instead of the lid.
const BEHIND = new Set(['pipe', 'collector', 'cat', 'resonator', 'muffler', 'tip', 'crossover', 'flame', 'can', 'prop']), LID = (it) => it.cyl === 0 && it.name === 'housing';
const CAST = { block: [0.37, 0.41, 0.43], case: [0.27, 0.30, 0.32], head: [0.47, 0.50, 0.515], cover: [0.52, 0.55, 0.56], fins: [0.42, 0.45, 0.46], drum: [0.30, 0.33, 0.35], blower: [0.60, 0.62, 0.625], housing: [0.42, 0.455, 0.47], chamber: [0.60, 0.62, 0.62] };
// The paint some engines are known by, as you see it with the bonnet up. Only what is sure: an engine that isn't here is bare metal.
const RED = [0.54, 0.11, 0.10], BLUE = [0.13, 0.27, 0.50], GREEN = [0.17, 0.38, 0.17], SAGE = [0.27, 0.38, 0.31], ORANGE = [0.72, 0.29, 0.09], CHROME = [0.74, 0.76, 0.76], BLACK = [0.17, 0.18, 0.195];
export const PAINT = {
  'skyline-r34': { cover: RED }, 'audi-rs3': { cover: RED }, 'evo-ix': { cover: RED }, 'honda-s2000': { cover: RED }, 'integra-type-r': { cover: RED }, 'ferrari-458': { plenum: RED, cover: RED }, 'ferrari-f40': { cover: RED }, 'ferrari-812': { plenum: RED, cover: RED }, 'dodge-viper': { plenum: RED, cover: RED }, 'subaru-sti': { plenum: RED, runner: RED },
  hellcat: { block: ORANGE }, 'gasser-55': { block: ORANGE, head: ORANGE, case: ORANGE, cover: CHROME }, 'mustang-69': { block: BLUE, head: BLUE, case: BLUE, cover: CHROME }, 'john-deere-b': { block: GREEN, head: GREEN, case: GREEN, cover: GREEN },
  'bmw-435i': { cover: BLACK }, 'bmw-m3-e46': { cover: BLACK }, 'bmw-m3-e92': { cover: BLACK }, 'golf-gti': { cover: BLACK }, 'vw-cc': { cover: BLACK }, 'golf-tdi': { cover: BLACK }, 'mustang-gt': { cover: BLACK }, spitfire: { cover: BLACK, head: BLACK, block: BLACK, case: BLACK },
  'alfa-156-gta': { runner: CHROME }, 'volvo-fh': { block: SAGE, head: SAGE, case: SAGE }, 'detroit-8v71': { block: SAGE, head: SAGE, case: SAGE }, cummins: { block: BLACK, head: BLACK, case: BLACK },
};
const norm = (a) => { const l = Math.hypot(...a) || 1; return a.map((v) => v / l); }, cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];

// sim: the simulation, compiled and started. i: the number of engine e in it.
export const draw = (sim, i, e) => png(portrait(model(sim, i, e)));
export function model(sim, i, e) {
  sim.fo_select(i, ...e.levels); for (const [k, v] of Object.entries(numbers(PARTS, STOCK))) sim.fo_set(Number(k), v); sim.fo_fit();
  const s = new Float32Array(sim.memory.buffer, sim.fo_snapshot(), S.intake), pipes = Array.from({ length: s[S.sections] }, (_, k) => { const [len, dia, part, valved] = s.subarray(S.section + k * 4); return { len, dia, part, valved }; });
  const m = new EngineModel({ mesh: (g) => ({ g, free() {} }) }, e); m.crossAt = s[S.cross]; m.exhaust(pipes, STOCK); for (const it of m.items) it.fresh = 0;
  m.update({ deg: 20, explode: 0, heat: 0, load: 0, fuel: 0, late: 0, spool: 0, rock: 0 }, 0.016); return m;
}
// The picture as W by H dots, RGBA, with nothing behind the engine. paint: false leaves it bare.
export function portrait(m, paint = PAINT[m.spec.id]) {
  const [YAW, PITCH] = corner(m.spec), w = W * OVER, h = H * OVER, cp = Math.cos(PITCH), bx = Math.sin(YAW) * cp, by = Math.sin(PITCH), bz = Math.cos(YAW) * cp, [rx, , rz] = norm(cross([0, 1, 0], [bx, by, bz])), [ux, uy, uz] = cross([bx, by, bz], [rx, 0, rz]);
  const light = norm([rx * -0.35 + ux * 0.85 + bx * 0.6, uy * 0.85 + by * 0.6, rz * -0.35 + uz * 0.85 + bz * 0.6]), parts = m.items.filter((it) => (it.layer === 'solid' || it.layer === 'shell') && !BEHIND.has(it.name) && !LID(it)), seen = []; let x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
  for (const it of parts) {
    const { p, n } = it.mesh.g, M = it.m, P = new Float32Array(p.length), N = new Float32Array(p.length);
    for (let q = 0; q < p.length; q += 3) {
      const x = M[0] * p[q] + M[4] * p[q + 1] + M[8] * p[q + 2] + M[12], y = M[1] * p[q] + M[5] * p[q + 1] + M[9] * p[q + 2] + M[13], z = M[2] * p[q] + M[6] * p[q + 1] + M[10] * p[q + 2] + M[14], d = x * bx + y * by + z * bz, f = 6 / (6 - d), u = (x * rx + z * rz) * f, v = (x * ux + y * uy + z * uz) * f;
      P[q] = u; P[q + 1] = v; P[q + 2] = f; if (u < x0) x0 = u; if (u > x1) x1 = u; if (v < y0) y0 = v; if (v > y1) y1 = v;
      const a = M[0] * n[q] + M[4] * n[q + 1] + M[8] * n[q + 2], b = M[1] * n[q] + M[5] * n[q + 1] + M[9] * n[q + 2], c = M[2] * n[q] + M[6] * n[q + 1] + M[10] * n[q + 2], l = Math.hypot(a, b, c) || 1; N[q] = a / l; N[q + 1] = b / l; N[q + 2] = c / l;
    }
    seen.push({ P, N, I: it.mesh.g.i, color: paint?.[it.name] || (it.layer === 'shell' && CAST[it.name]) || it.color });
  }
  const k = Math.min((w - 4 * OVER) / (x1 - x0), (h - 4 * OVER) / (y1 - y0)), ox = w / 2 - (x0 + x1) / 2 * k, oy = h / 2 + (y0 + y1) / 2 * k, Z = new Float32Array(w * h).fill(-1e9), id = new Uint16Array(w * h), C = new Float32Array(w * h * 3), F = new Float32Array(w * h * 3);
  seen.forEach(({ P, N, I, color }, part) => {
    for (let q = 0; q < I.length; q += 3) {
      const a = I[q] * 3, b = I[q + 1] * 3, c = I[q + 2] * 3, ax = P[a] * k + ox, ay = oy - P[a + 1] * k, ex = P[b] * k + ox - ax, ey = oy - P[b + 1] * k - ay, gx = P[c] * k + ox - ax, gy = oy - P[c + 1] * k - ay, area = ex * gy - ey * gx; if (Math.abs(area) < 1e-9) continue;
      const lx = Math.max(0, Math.ceil(ax + Math.min(0, ex, gx) - 0.5)), hx = Math.min(w - 1, Math.floor(ax + Math.max(0, ex, gx) - 0.5)), ly = Math.max(0, Math.ceil(ay + Math.min(0, ey, gy) - 0.5)), hy = Math.min(h - 1, Math.floor(ay + Math.max(0, ey, gy) - 0.5));
      for (let y = ly; y <= hy; y++) for (let x = lx; x <= hx; x++) {
        const X = x + 0.5 - ax, Y = y + 0.5 - ay, u = (X * gy - Y * gx) / area, v = (ex * Y - ey * X) / area, t = 1 - u - v; if (u < 0 || v < 0 || t < 0) continue;
        const z = 6 - 6 / (P[a + 2] * t + P[b + 2] * u + P[c + 2] * v), at = y * w + x; if (z <= Z[at]) continue; Z[at] = z; id[at] = part + 1;
        let i = N[a] * t + N[b] * u + N[c] * v, j = N[a + 1] * t + N[b + 1] * u + N[c + 1] * v, o = N[a + 2] * t + N[b + 2] * u + N[c + 2] * v; const s = (i * bx + j * by + o * bz < 0 ? -1 : 1) / (Math.hypot(i, j, o) || 1); i *= s; j *= s; o *= s;
        const lit = Math.max(0, i * light[0] + j * light[1] + o * light[2]), rim = (1 - (i * bx + j * by + o * bz)) ** 3, f = 0.34 + 0.86 * lit + 0.22 * rim, shine = lit ** 24 * 0.16;
        for (let r = 0; r < 3; r++) C[at * 3 + r] = color[r] * f + shine; F[at * 3] = i; F[at * 3 + 1] = j; F[at * 3 + 2] = o;
      }
    }
  });
  // Ink, as on the stage: a light line where a part ends, and a fainter one where a face bends.
  const deep = 14 / k, ink = (at) => { let v = 0; for (const d of [1, w, -1, -w]) { const b = at + d; if (!id[b]) return 0.85; if (Z[at] - Z[b] > deep) v = Math.max(v, 0.6); else if (d > 0 && id[at] !== id[b]) v = Math.max(v, 0.35); else if (d > 0 && F[at * 3] * F[b * 3] + F[at * 3 + 1] * F[b * 3 + 1] + F[at * 3 + 2] * F[b * 3 + 2] < 0.6) v = Math.max(v, 0.35); } return v; };
  const out = new Uint8Array(W * H * 4), CHALK = [0.93, 0.92, 0.88], c = [0, 0, 0];
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
    let n = 0; c.fill(0); for (let j = 0; j < OVER; j++) for (let i = 0; i < OVER; i++) { const at = (y * OVER + j) * w + x * OVER + i; if (!id[at]) continue; n++; const v = ink(at); for (let r = 0; r < 3; r++) c[r] += C[at * 3 + r] * (1 - v) + CHALK[r] * v; }
    const q = (y * W + x) * 4; if (n) { for (let r = 0; r < 3; r++) out[q + r] = Math.max(0, Math.min(255, Math.round(c[r] / n * 255))); out[q + 3] = Math.round(n / OVER / OVER * 255); }
  }
  return out;
}

// ---- as a PNG of at most 64 colours: a quarter of the size, and nobody can tell at this one ---------------------------------
// The colours come from halving the box that is spread widest, until there are enough.
function reduce(rgba, most) {
  const count = new Map(), px = new Uint32Array(rgba.buffer, rgba.byteOffset, rgba.length / 4), near = (v) => ((v & 255) >> 2 << 2 | (v >> 8 & 255) >> 2 << 10 | (v >> 16 & 255) >> 2 << 18 | (v >>> 24) << 24) >>> 0;
  for (const v of px) { const q = v >>> 24 ? near(v) : 0; count.set(q, (count.get(q) || 0) + 1); } count.delete(0);
  const part = (v, c) => v >>> c * 8 & 255, sort = (list) => { let c = 0, wide = -1; for (let j = 0; j < 4; j++) { let a = 255, b = 0; for (const [v] of list) { const q = part(v, j); if (q < a) a = q; if (q > b) b = q; } if (b - a > wide) { wide = b - a; c = j; } } return { list, c, wide: list.length > 1 ? wide * Math.sqrt(list.reduce((t, q) => t + q[1], 0)) : 0 }; };
  const boxes = [sort([...count])]; while (boxes.length < most - 1) { boxes.sort((a, b) => b.wide - a.wide); const { list, c, wide } = boxes[0]; if (!wide) break; list.sort((a, b) => part(a[0], c) - part(b[0], c)); let half = list.reduce((t, q) => t + q[1], 0) / 2, i = 0; while (i < list.length - 1 && (half -= list[i][1]) > 0) i++; i = Math.max(1, i); boxes.splice(0, 1, sort(list.slice(0, i)), sort(list.slice(i))); }
  const at = new Map([[0, 0]]), colors = [[0, 0, 0, 0]]; for (const { list } of boxes) { const all = list.reduce((t, q) => t + q[1], 0); for (const [v] of list) at.set(v, colors.length); colors.push([0, 1, 2, 3].map((c) => Math.round(list.reduce((t, [v, n]) => t + part(v, c) * n, 0) / all))); }
  return { colors, index: Uint8Array.from(px, (v) => at.get(v >>> 24 ? near(v) : 0)) };
}
const CRC = Array.from({ length: 256 }, (_, n) => { for (let k = 0; k < 8; k++) n = n & 1 ? 0xedb88320 ^ (n >>> 1) : n >>> 1; return n >>> 0; });
export function png(rgba) {
  const chunk = (t, d) => { const b = Buffer.concat([Buffer.from(t), Buffer.from(d)]); let c = 0xffffffff; for (const v of b) c = CRC[(c ^ v) & 255] ^ (c >>> 8); const o = Buffer.alloc(8 + b.length); o.writeUInt32BE(d.length, 0); b.copy(o, 4); o.writeUInt32BE((c ^ 0xffffffff) >>> 0, 4 + b.length); return o; };
  const { colors, index } = reduce(rgba, 64), head = Buffer.alloc(13), raw = Buffer.alloc((W + 1) * H); head.writeUInt32BE(W, 0); head.writeUInt32BE(H, 4); head.set([8, 3, 0, 0, 0], 8); for (let y = 0; y < H; y++) raw.set(index.subarray(y * W, (y + 1) * W), y * (W + 1) + 1);
  return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', head), chunk('PLTE', colors.flatMap((c) => c.slice(0, 3))), chunk('tRNS', colors.map((c) => c[3])), chunk('IDAT', deflateSync(raw, { level: 9 })), chunk('IEND', [])]);
}
