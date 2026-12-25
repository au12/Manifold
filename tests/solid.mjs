// Do two drawn parts go into each other, and how deep? Works on the triangles that are drawn and nothing else.
// A part is an item of the model: a mesh, and m, the place it is drawn at now, turned but never stretched.
const RAY = [0.5773, 0.6117, 0.5408], STACK = new Int32Array(4096), PAIRS = [new Int32Array(65536), new Int32Array(65536)], TRI = new Float64Array(9), solids = new WeakMap();
export const solid = (mesh) => { let s = solids.get(mesh); if (!s) solids.set(mesh, s = new Solid(mesh.g)); return s; };

// A mesh as closed pieces, with its triangles in a tree of boxes. lids: close the open ends of pipes.
export class Solid {
  constructor({ p, i }, lids = true) {
    // corners in the same place are one corner, and triangles that share one belong to the same piece
    const P = [], T = [], piece = [], spots = new Map(), names = new Map(), id = new Int32Array(p.length / 3);
    for (let k = 0; k < id.length; k++) {
      const at = `${Math.round(p[k * 3] * 2e4)},${Math.round(p[k * 3 + 1] * 2e4)},${Math.round(p[k * 3 + 2] * 2e4)}`; let q = spots.get(at);
      if (q === undefined) { spots.set(at, q = P.length / 3); P.push(p[k * 3], p[k * 3 + 1], p[k * 3 + 2]); } id[k] = q;
    }
    const n = P.length / 3, up = Int32Array.from({ length: n }, (_, k) => k), root = (a) => { while (up[a] !== a) a = up[a] = up[up[a]]; return a; };
    for (let k = 0; k < i.length; k += 3) { const a = id[i[k]], b = id[i[k + 1]], c = id[i[k + 2]]; if (a === b || b === c || a === c) continue; T.push(a, b, c); up[root(a)] = root(b); up[root(b)] = root(c); }
    for (let k = 0; k < T.length; k += 3) { const r = root(T[k]); if (!names.has(r)) names.set(r, names.size); piece.push(names.get(r)); }
    if (lids) this.close(P, T, piece, n, (a) => names.get(root(a)));
    this.count = names.size; this.odd = new Uint8Array(this.count); this.plant(P, T, piece);
    this.first = []; for (let k = 0; k < this.n; k++) this.first[this.piece[k]] ||= [...this.v.subarray(k * 9, k * 9 + 3)];
  }
  // An edge used once is the rim of an opening. Each rim gets a fan of triangles from its middle.
  close(P, T, piece, n, name) {
    const used = new Map(), next = new Map(), seen = new Set(); for (let k = 0; k < T.length; k++) { const a = T[k], b = T[k % 3 === 2 ? k - 2 : k + 1], e = a < b ? a * n + b : b * n + a; used.set(e, (used.get(e) || 0) + 1); }
    for (const [e, times] of used) if (times % 2) { const a = Math.floor(e / n), b = e % n; for (const [x, y] of [[a, b], [b, a]]) { if (!next.has(x)) next.set(x, []); next.get(x).push(y); } }
    for (const s of next.keys()) {
      const rim = []; for (let a = s; a !== undefined && !seen.has(a); a = next.get(a).find((q) => !seen.has(q))) { seen.add(a); rim.push(a); } if (rim.length < 3) continue;
      const mid = P.length / 3; for (let c = 0; c < 3; c++) P.push(rim.reduce((t, k) => t + P[k * 3 + c], 0) / rim.length);
      rim.forEach((a, k) => { T.push(mid, a, rim[(k + 1) % rim.length]); piece.push(name(s)); });
    }
  }
  // The tree: box k holds triangles from[k] to to[k], and is split into boxes k + 1 and kid[k] unless kid[k] is 0.
  plant(P, T, piece) {
    const n = this.n = T.length / 3, v = new Float64Array(n * 9), mid = new Float64Array(n * 3), order = Int32Array.from({ length: n }, (_, k) => k), box = this.box = new Float64Array((2 * n + 2) * 6), kid = this.kid = new Int32Array(2 * n + 2), from = this.from = new Int32Array(2 * n + 2), to = this.to = new Int32Array(2 * n + 2); let boxes = 0;
    for (let k = 0; k < T.length; k++) for (let c = 0; c < 3; c++) { v[k * 3 + c] = P[T[k] * 3 + c]; mid[Math.floor(k / 3) * 3 + c] += P[T[k] * 3 + c] / 3; }
    const split = (a, b) => {
      const me = boxes++, o = me * 6; from[me] = a; to[me] = b; box.fill(1e9, o, o + 3); box.fill(-1e9, o + 3, o + 6);
      for (let k = a; k < b; k++) for (let q = 0, t = order[k] * 9; q < 9; q++) { const c = q % 3, x = v[t + q]; if (x < box[o + c]) box[o + c] = x; if (x > box[o + 3 + c]) box[o + 3 + c] = x; }
      if (b - a <= 4) return; let c = 0; for (let q = 1; q < 3; q++) if (box[o + 3 + q] - box[o + q] > box[o + 3 + c] - box[o + c]) c = q;
      order.subarray(a, b).sort((x, y) => mid[x * 3 + c] - mid[y * 3 + c]); const half = (a + b) >> 1; split(a, half); kid[me] = boxes; split(half, b);
    };
    split(0, n); this.boxes = boxes; this.v = new Float64Array(n * 9); this.piece = Int32Array.from(order, (k) => piece[k]); order.forEach((t, k) => this.v.set(v.subarray(t * 9, t * 9 + 9), k * 9));
  }
  // Is the point inside? A ray from it leaves a closed piece an odd number of times. Marks the pieces that hold it.
  holds(p) {
    const { v, box, kid, from, to, odd, piece } = this, d = RAY, st = STACK; odd.fill(0); let top = 1; st[0] = 0;
    while (top) {
      const k = st[--top], o = k * 6; let near = 0, far = 1e9; for (let c = 0; c < 3; c++) { const a = (box[o + c] - p[c]) / d[c], b = (box[o + 3 + c] - p[c]) / d[c]; if (a > near) near = a; if (b < far) far = b; } if (near > far) continue;
      if (kid[k]) { st[top++] = k + 1; st[top++] = kid[k]; continue; }
      for (let q = from[k]; q < to[k]; q++) if (meets(p[0], p[1], p[2], d[0], d[1], d[2], v, q * 9) > 1e-12) odd[piece[q]] ^= 1;
    }
    return odd.includes(1);
  }
  // How deep a point lies in the pieces marked by holds.
  depth(p) { let best = 0; for (let k = 0; k < this.count; k++) if (this.odd[k]) best = Math.max(best, this.dist(p, k)); return best; }
  // How far the point is from the surface, or from one piece of it.
  dist(p, only = -1) {
    const { v, box, kid, from, to, piece } = this, st = STACK; let best = 1e18, top = 1; st[0] = 0; const gap = (o) => { let s = 0; for (let c = 0; c < 3; c++) { const q = Math.max(box[o + c] - p[c], p[c] - box[o + 3 + c], 0); s += q * q; } return s; };
    while (top) {
      const k = st[--top]; if (gap(k * 6) >= best) continue;
      if (kid[k]) { const swap = gap((k + 1) * 6) < gap(kid[k] * 6); st[top++] = swap ? kid[k] : k + 1; st[top++] = swap ? k + 1 : kid[k]; continue; }
      for (let q = from[k]; q < to[k]; q++) if (only < 0 || piece[q] === only) best = Math.min(best, away(p, v, q * 9));
    }
    return Math.sqrt(best);
  }
  // Points spread over the surface, no further apart than step, in bunches with a ball round each.
  skin(step) {
    this.skins ||= new Map(); if (this.skins.has(step)) return this.skins.get(step); const { v } = this, out = [], used = new Set();
    for (let k = 0; k < this.boxes; k++) {
      if (this.kid[k]) continue; const pts = [];
      for (let t = this.from[k]; t < this.to[k]; t++) {
        const [a, b, c] = [0, 3, 6].map((q) => v.subarray(t * 9 + q, t * 9 + q + 3)), long = (x, y) => Math.hypot(x[0] - y[0], x[1] - y[1], x[2] - y[2]), n = Math.min(60, Math.ceil(Math.max(long(a, b), long(b, c), long(a, c)) / step));
        for (const e of [a, b, c]) { const s = `${e[0].toFixed(5)},${e[1].toFixed(5)},${e[2].toFixed(5)}`; if (!used.has(s)) { used.add(s); pts.push(...e); } }
        if (n > 1) for (let x = 0; x <= n; x++) for (let y = 0; x + y <= n; y++) if ((x || y) && x < n && y < n) for (let e = 0; e < 3; e++) pts.push(a[e] + (b[e] - a[e]) * x / n + (c[e] - a[e]) * y / n);
      }
      for (let s = 0; s < pts.length; s += 96) {
        const p = Float64Array.from(pts.slice(s, s + 96)), lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9]; p.forEach((x, q) => { lo[q % 3] = Math.min(lo[q % 3], x); hi[q % 3] = Math.max(hi[q % 3], x); });
        const m = lo.map((x, c) => (x + hi[c]) / 2); let r = 0; for (let q = 0; q < p.length; q += 3) r = Math.max(r, Math.hypot(p[q] - m[0], p[q + 1] - m[1], p[q + 2] - m[2])); out.push({ p, m, r });
      }
    }
    this.skins.set(step, out); return out;
  }
}
// How far along a line from s in the direction d the triangle at v[j] lies, or -1 where it misses.
function meets(sx, sy, sz, dx, dy, dz, v, j) {
  const ax = v[j + 3] - v[j], ay = v[j + 4] - v[j + 1], az = v[j + 5] - v[j + 2], bx = v[j + 6] - v[j], by = v[j + 7] - v[j + 1], bz = v[j + 8] - v[j + 2], hx = dy * bz - dz * by, hy = dz * bx - dx * bz, hz = dx * by - dy * bx, q = ax * hx + ay * hy + az * hz; if (Math.abs(q) < 1e-16) return -1;
  const f = 1 / q, x = sx - v[j], y = sy - v[j + 1], z = sz - v[j + 2], s = f * (x * hx + y * hy + z * hz); if (s < 0 || s > 1) return -1;
  const qx = y * az - z * ay, qy = z * ax - x * az, qz = x * ay - y * ax, t = f * (dx * qx + dy * qy + dz * qz); return t < 0 || s + t > 1 ? -1 : f * (bx * qx + by * qy + bz * qz);
}
// The square of the distance from a point to the triangle at v[o].
function away(p, v, o) {
  const ax = v[o], ay = v[o + 1], az = v[o + 2], bx = v[o + 3] - ax, by = v[o + 4] - ay, bz = v[o + 5] - az, cx = v[o + 6] - ax, cy = v[o + 7] - ay, cz = v[o + 8] - az, x = p[0] - ax, y = p[1] - ay, z = p[2] - az, to = (s, t) => (x - bx * s - cx * t) ** 2 + (y - by * s - cy * t) ** 2 + (z - bz * s - cz * t) ** 2;
  const d1 = bx * x + by * y + bz * z, d2 = cx * x + cy * y + cz * z; if (d1 <= 0 && d2 <= 0) return to(0, 0);
  const bb = bx * bx + by * by + bz * bz, cc = cx * cx + cy * cy + cz * cz, bc = bx * cx + by * cy + bz * cz, d3 = d1 - bb, d4 = d2 - bc, d5 = d1 - bc, d6 = d2 - cc; if (d3 >= 0 && d4 <= d3) return to(1, 0); if (d6 >= 0 && d5 <= d6) return to(0, 1);
  const vc = d1 * d4 - d3 * d2; if (vc <= 0 && d1 >= 0 && d3 <= 0) return to(d1 / (d1 - d3), 0);
  const vb = d5 * d2 - d1 * d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) return to(0, d2 / (d2 - d6));
  const va = d3 * d6 - d5 * d4; if (va <= 0 && d4 >= d3 && d5 >= d6) { const t = (d4 - d3) / (d4 - d3 + d5 - d6); return to(1 - t, t); }
  const f = 1 / (va + vb + vc); return to(vb * f, vc * f);
}
// Where a point of one part lies in another: three rows of turning, then the shift.
function seen(M, N) {
  const R = new Float64Array(12), x = M[12] - N[12], y = M[13] - N[13], z = M[14] - N[14];
  for (let r = 0; r < 3; r++) { for (let c = 0; c < 3; c++) R[r * 3 + c] = N[r * 4] * M[c * 4] + N[r * 4 + 1] * M[c * 4 + 1] + N[r * 4 + 2] * M[c * 4 + 2]; R[9 + r] = N[r * 4] * x + N[r * 4 + 1] * y + N[r * 4 + 2] * z; } return R;
}
const put = (R, x, y, z, o, k = 0) => { o[k] = R[0] * x + R[1] * y + R[2] * z + R[9]; o[k + 1] = R[3] * x + R[4] * y + R[5] * z + R[10]; o[k + 2] = R[6] * x + R[7] * y + R[8] * z + R[11]; return o; };
// Does a side of the triangle at u[i] pass through the one at v[j]?
const cut = (u, i, v, j) => { for (let k = 0; k < 3; k++) { const a = i + k * 3, b = i + (k + 1) % 3 * 3, t = meets(u[a], u[a + 1], u[a + 2], u[b] - u[a], u[b + 1] - u[a + 1], u[b + 2] - u[a + 2], v, j); if (t >= 0 && t <= 1) return true; } return false; };
// Does one surface cut the other? Both trees at once. slack shrinks the boxes a little, so that parts which only touch are passed quickly.
function cross(A, B, R, slack) {
  const Q = R.subarray(0, 9).map(Math.abs), a = A.box, b = B.box, [PA, PB] = PAIRS; let top = 1; PA[0] = PB[0] = 0;
  while (top) {
    const i = PA[--top], j = PB[top], p = i * 6, q = j * 6, hx = (a[p + 3] - a[p]) / 2, hy = (a[p + 4] - a[p + 1]) / 2, hz = (a[p + 5] - a[p + 2]) / 2, x = a[p] + hx, y = a[p + 1] + hy, z = a[p + 2] + hz; let far = false;
    for (let r = 0; r < 3 && !far; r++) { const m = R[r * 3] * x + R[r * 3 + 1] * y + R[r * 3 + 2] * z + R[9 + r], h = Q[r * 3] * hx + Q[r * 3 + 1] * hy + Q[r * 3 + 2] * hz - slack; far = m - h > b[q + 3 + r] || m + h < b[q + r]; } if (far) continue;
    const ka = A.kid[i], kb = B.kid[j]; if (ka && (!kb || hx + hy + hz > (b[q + 3] - b[q] + b[q + 4] - b[q + 1] + b[q + 5] - b[q + 2]) / 2)) { PA[top] = i + 1; PB[top++] = j; PA[top] = ka; PB[top++] = j; continue; }
    if (kb) { PA[top] = i; PB[top++] = j + 1; PA[top] = i; PB[top++] = kb; continue; }
    for (let s = A.from[i]; s < A.to[i]; s++) { for (let c = 0; c < 9; c += 3) put(R, A.v[s * 9 + c], A.v[s * 9 + c + 1], A.v[s * 9 + c + 2], TRI, c); for (let t = B.from[j]; t < B.to[j]; t++) if (cut(TRI, 0, B.v, t * 9) || cut(B.v, t * 9, TRI, 0)) return true; }
  }
  return false;
}
export const crossing = (a, b, slack = 0, B = solid(b.mesh)) => cross(solid(a.mesh), B, seen(a.m, b.m), slack);
// The deepest that a's surface goes into b, if more than need, and where in the world.
function into(a, b, step, need) {
  const B = solid(b.mesh), N = b.m, R = seen(a.m, N), box = B.box, p = new Float64Array(3); let best = null, d = need; const clear = (r) => p[0] < box[0] + d - r || p[0] > box[3] - d + r || p[1] < box[1] + d - r || p[1] > box[4] - d + r || p[2] < box[2] + d - r || p[2] > box[5] - d + r;
  for (const { p: pts, m, r } of solid(a.mesh).skin(step)) {
    put(R, m[0], m[1], m[2], p); if (clear(r)) continue;
    for (let k = 0; k < pts.length; k += 3) { put(R, pts[k], pts[k + 1], pts[k + 2], p); if (clear(0) || !B.holds(p)) continue; const deep = B.depth(p); if (deep > d) { d = deep; best = { d, at: [0, 1, 2].map((c) => N[c] * p[0] + N[4 + c] * p[1] + N[8 + c] * p[2] + N[12 + c]) }; } }
  }
  return best;
}
const swallows = (a, b, need) => { const A = solid(a.mesh), B = solid(b.mesh), R = seen(a.m, b.m), p = new Float64Array(3); return A.first.some((q) => B.holds(put(R, q[0], q[1], q[2], p)) && B.depth(p) > need); };
// Two parts: null if they are clear of each other, or how deep they go and where. need: what is let pass.
export function clash(a, b, step, need) {
  if (!crossing(a, b, need / 2) && !swallows(a, b, need) && !swallows(b, a, need)) return null;
  const x = into(a, b, step, need); return into(b, a, step, x ? x.d : need) || x;
}
// How far a point of the world lies outside all of these parts: 0 inside any of them.
export function outside(list, w) {
  const at = list.map(({ m: M, mesh }) => { const x = w[0] - M[12], y = w[1] - M[13], z = w[2] - M[14]; return [solid(mesh), Float64Array.of(M[0] * x + M[1] * y + M[2] * z, M[4] * x + M[5] * y + M[6] * z, M[8] * x + M[9] * y + M[10] * z)]; });
  return at.some(([s, p]) => s.holds(p)) ? 0 : Math.min(...at.map(([s, p]) => s.dist(p)));
}
