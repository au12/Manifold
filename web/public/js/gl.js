// A small renderer for one kind of picture: a cutaway drawn in ink, lit from inside.
// Solid parts, ghosted casings and glowing gas are drawn separately, then inked and combined.
import { add, clamp, cross, dot, len, mad, mix, mix3, mul, norm, smooth, sub, times } from './math.js';

// ---- shapes ---------------------------------------------------------------------
export class Geo {
  constructor() { this.p = []; this.n = []; this.u = []; this.i = []; }
  get count() { return this.p.length / 3; }
  vert(p, n, u = 0) { this.p.push(...p); this.n.push(...n); this.u.push(u); return this.count - 1; }
  // Turned on a lathe about the y axis: profile is [radius, y] pairs, sharp where a pair repeats.
  lathe(profile, seg = 28, sweep = Math.PI * 2) {
    for (let k = 0; k + 1 < profile.length; k++) {
      const [r0, y0] = profile[k], [r1, y1] = profile[k + 1]; if (r0 === r1 && y0 === y1) continue;
      const l = Math.hypot(r1 - r0, y1 - y0), nr = (y1 - y0) / l, ny = (r0 - r1) / l, b = this.count;
      for (let s = 0; s <= seg; s++) {
        const a = s / seg * sweep, c = Math.cos(a), t = Math.sin(a);
        this.vert([r0 * c, y0, r0 * t], [nr * c, ny, nr * t], y0); this.vert([r1 * c, y1, r1 * t], [nr * c, ny, nr * t], y1);
      }
      for (let s = 0; s < seg; s++) { const q = b + s * 2; this.i.push(q, q + 1, q + 2, q + 2, q + 1, q + 3); }
    }
    return this;
  }
  box(cx, cy, cz, sx, sy, sz) {
    const f = [[1, 0, 0], [-1, 0, 0], [0, 1, 0], [0, -1, 0], [0, 0, 1], [0, 0, -1]];
    for (const n of f) {
      const a = [n[1], n[2], n[0]], b = cross(n, a), q = this.count;
      for (const [i, j] of [[-1, -1], [1, -1], [1, 1], [-1, 1]]) {
        const v = add(n, add(mul(a, i), mul(b, j))); this.vert([cx + v[0] * sx / 2, cy + v[1] * sy / 2, cz + v[2] * sz / 2], n);
      }
      this.i.push(q, q + 1, q + 2, q, q + 2, q + 3);
    }
    return this;
  }
  // A flat outline (counter-clockwise [x, y] points) pushed along z. mid: a point that sees every corner, for the ends of a bent outline.
  extrude(pts, z0, z1, caps = true, mid = null) {
    const n = pts.length, c = mid || pts.reduce((a, p) => [a[0] + p[0] / n, a[1] + p[1] / n], [0, 0]);
    for (let k = 0; k < n; k++) {
      const a = pts[k], b = pts[(k + 1) % n], m = norm([b[1] - a[1], a[0] - b[0], 0]), q = this.count; if (Math.hypot(b[0] - a[0], b[1] - a[1]) < 1e-9) continue;
      this.vert([a[0], a[1], z0], m); this.vert([b[0], b[1], z0], m); this.vert([b[0], b[1], z1], m); this.vert([a[0], a[1], z1], m);
      this.i.push(q, q + 1, q + 2, q, q + 2, q + 3);
    }
    if (caps) for (const [z, d] of [[z0, -1], [z1, 1]]) {
      const q = this.vert([c[0], c[1], z], [0, 0, d]); for (const p of pts) this.vert([p[0], p[1], z], [0, 0, d]);
      for (let k = 0; k < n; k++) this.i.push(q, q + 1 + k, q + 1 + (k + 1) % n);
    }
    return this;
  }
  // A flat band between two outlines of as many corners, from z0 to z1.
  band(outer, inner, z0, z1) {
    const n = outer.length, quad = (a, b, c, d, m) => { const q = this.vert(a, m); this.vert(b, m); this.vert(c, m); this.vert(d, m); this.i.push(q, q + 1, q + 2, q, q + 2, q + 3); };
    for (let k = 0; k < n; k++) {
      const j = (k + 1) % n, [a, b] = outer[k], [c, d] = outer[j], [e, f] = inner[k], [g, h] = inner[j], m = norm([d - b, a - c, 0]);
      quad([a, b, z0], [c, d, z0], [c, d, z1], [a, b, z1], m); quad([e, f, z0], [g, h, z0], [g, h, z1], [e, f, z1], mul(m, -1)); quad([a, b, z0], [c, d, z0], [g, h, z0], [e, f, z0], [0, 0, -1]); quad([a, b, z1], [c, d, z1], [g, h, z1], [e, f, z1], [0, 0, 1]);
    }
    return this;
  }
  // A pipe along a smooth curve through the points. radius may change along it (0..1).
  tube(points, radius, seg = 14, steps = 40) {
    const at = curve(points), rad = typeof radius === 'function' ? radius : () => radius;
    let up = null; const b = this.count;
    for (let k = 0; k <= steps; k++) {
      const t = k / steps, p = at(t), d = norm(sub(at(Math.min(1, t + 0.01)), at(Math.max(0, t - 0.01))));
      if (!up) up = Math.abs(d[1]) > 0.9 ? [1, 0, 0] : [0, 1, 0];
      const x = norm(cross(up, d)); up = norm(cross(d, x)); const r = rad(t);
      for (let s = 0; s <= seg; s++) { const a = s / seg * Math.PI * 2, n = add(mul(x, Math.cos(a)), mul(up, Math.sin(a))); this.vert(mad(p, n, r), n, t); }
    }
    for (let k = 0; k < steps; k++) for (let s = 0; s < seg; s++) { const q = b + k * (seg + 1) + s; this.i.push(q, q + 1, q + seg + 1, q + seg + 1, q + 1, q + seg + 2); }
    return this;
  }
  // Turned like a lathe, but about a way through space: profile is [radius, place] pairs, place running 0..1 from s0 to s1.
  along(way, s0, s1, profile, seg = 18) {
    for (let k = 0; k + 1 < profile.length; k++) {
      const [r0, t0] = profile[k], [r1, t1] = profile[k + 1], a = mix(s0, s1, t0), b = mix(s0, s1, t1), l = Math.hypot(r1 - r0, b - a); if (l < 1e-9) continue;
      const nr = (b - a) / l, nd = (r0 - r1) / l, rings = way.between(a, b), first = this.count;
      for (let j = 0; j < rings.length; j++) {
        const { p, d, x, y, s } = rings[j], f = Math.abs(b - a) < 1e-9 ? j : (s - a) / (b - a), r = mix(r0, r1, f), u = mix(t0, t1, f);
        for (let q = 0; q <= seg; q++) { const h = q / seg * Math.PI * 2, n = add(mul(x, Math.cos(h)), mul(y, Math.sin(h))); this.vert(mad(p, n, r), add(mul(n, nr), mul(d, nd)), u); }
      }
      for (let j = 0; j + 1 < rings.length; j++) for (let q = 0; q < seg; q++) { const c = first + j * (seg + 1) + q; this.i.push(c, c + 1, c + seg + 1, c + seg + 1, c + 1, c + seg + 2); }
    }
    return this;
  }
  // A pipe bent the way a real one is: straight pieces joined by round bends.
  pipe(points, r, bend, seg = 14) { const w = new Way(points, bend); return this.along(w, 0, w.length, [[r, 0], [r, 1]], seg); }
  // Pipes becoming one, from s0 to s1 along a way: a skin around the ends of all of them that closes in to radius r.
  merge(way, s0, s1, ends, small, r, seg = 24) {
    const o = way.at(s0), at = ends.map((e) => [dot(sub(e, o.p), o.x), dot(sub(e, o.p), o.y)]), first = this.count, N = 7, L = s1 - s0, edge = [];
    for (let q = 0; q <= seg; q++) { const h = q / seg * Math.PI * 2, c = Math.cos(h), t = Math.sin(h); let best = at[0], far = -1e9; for (const e of at) { const f = e[0] * c + e[1] * t; if (f > far + 1e-9) { far = f; best = e; } } edge.push([best[0] + c * small, best[1] + t * small, c, t, far + small - r]); }
    for (let j = 0; j <= N; j++) {
      const f = j / N, { p, d, x, y } = way.at(s0 + L * f), k = smooth(f), slope = 6 * f * (1 - f) / L;
      for (const [a, b, c, t, in_] of edge) { const n = add(mul(x, c), mul(y, t)); this.vert(add(p, add(mul(x, mix(a, c * r, k)), mul(y, mix(b, t * r, k)))), norm(mad(n, d, in_ * slope)), f); }
    }
    for (let j = 0; j < N; j++) for (let q = 0; q < seg; q++) { const c = first + j * (seg + 1) + q; this.i.push(c, c + 1, c + seg + 1, c + seg + 1, c + 1, c + seg + 2); }
    const mid = this.vert(o.p, mul(o.d, -1), 0), rim = this.count; for (const [a, b] of edge) this.vert(add(o.p, add(mul(o.x, a), mul(o.y, b))), mul(o.d, -1), 0); for (let q = 0; q < seg; q++) this.i.push(mid, rim + q, rim + q + 1);
    return this;
  }
  // Another shape, moved into place.
  put(g, m) {
    const b = this.count;
    for (let k = 0; k < g.count; k++) {
      const x = g.p[k * 3], y = g.p[k * 3 + 1], z = g.p[k * 3 + 2], a = g.n[k * 3], c = g.n[k * 3 + 1], d = g.n[k * 3 + 2];
      this.vert([m[0] * x + m[4] * y + m[8] * z + m[12], m[1] * x + m[5] * y + m[9] * z + m[13], m[2] * x + m[6] * y + m[10] * z + m[14]],
        norm([m[0] * a + m[4] * c + m[8] * d, m[1] * a + m[5] * c + m[9] * d, m[2] * a + m[6] * c + m[10] * d]), g.u[k]);
    }
    for (const i of g.i) this.i.push(b + i);
    return this;
  }
}
// A way through space: straight between its corners, round at them. The bend is smaller where the pieces are too short for it.
// Each place has a point p, the direction d, two axes across it (x, y) that never twist, and the length s so far.
export class Way {
  constructor(points, bend, up = null) {
    const n = points.length, to = (p, d) => {
      const q = this.list.at(-1); if (q && len(sub(p, q.p)) < 1e-7) return;
      if (!up) up = Math.abs(d[1]) > 0.9 ? [1, 0, 0] : [0, 1, 0]; const x = norm(cross(up, d)), y = cross(d, x); up = y; this.list.push({ p, d, x, y, s: q ? q.s + len(sub(p, q.p)) : 0 });
    };
    this.list = []; to(points[0], norm(sub(points[1], points[0])));
    for (let k = 1; k < n; k++) {
      const a = sub(points[k], points[k - 1]), la = len(a), d0 = mul(a, 1 / la); if (k === n - 1) { to(points[k], d0); break; }
      const b = sub(points[k + 1], points[k]), lb = len(b), d1 = mul(b, 1 / lb), c = clamp(dot(d0, d1), -1, 1), turn = Math.acos(c); if (turn < 0.01) { to(points[k], d0); continue; }
      const half = Math.tan(turn / 2), r = Math.min(bend, Math.min(la * (k === 1 ? 0.96 : 0.5), lb * (k === n - 2 ? 0.96 : 0.5)) / half), side = norm(mad(d1, d0, -c)), from = mad(points[k], d0, -r * half), m = Math.max(2, Math.ceil(turn / 0.22));
      for (let j = 0; j <= m; j++) { const t = turn * j / m, q = Math.sin(t), e = Math.cos(t); to(add(from, add(mul(d0, r * q), mul(side, r * (1 - e)))), add(mul(d0, e), mul(side, q))); }
    }
  }
  get length() { return this.list.at(-1).s; }
  at(s) {
    const l = this.list; let k = 0; while (k < l.length - 2 && l[k + 1].s <= s) k++; const a = l[k], b = l[k + 1], t = (s - a.s) / (b.s - a.s), on = clamp(t);
    return { p: mad(a.p, sub(b.p, a.p), t), d: norm(mix3(a.d, b.d, on)), x: norm(mix3(a.x, b.x, on)), y: norm(mix3(a.y, b.y, on)), s };
  }
  between(a, b) { const lo = Math.min(a, b), hi = Math.max(a, b), l = [this.at(lo), ...this.list.filter((q) => q.s > lo + 1e-6 && q.s < hi - 1e-6), this.at(hi)]; return a <= b ? l : l.reverse(); }
}
export function curve(p) {                                       // Catmull-Rom through the points
  const n = p.length - 1;
  return (t) => {
    const f = Math.min(n - 1e-6, Math.max(0, t * n)), k = Math.floor(f), u = f - k, a = p[Math.max(0, k - 1)], b = p[k], c = p[k + 1], d = p[Math.min(n, k + 2)];
    return [0, 1, 2].map((i) => 0.5 * (2 * b[i] + (c[i] - a[i]) * u + (2 * a[i] - 5 * b[i] + 4 * c[i] - d[i]) * u * u + (3 * b[i] - a[i] - 3 * c[i] + d[i]) * u * u * u));
  };
}
export const curveLength = (p) => { const f = curve(p); let l = 0, a = f(0); for (let k = 1; k <= 30; k++) { const b = f(k / 30); l += len(sub(b, a)); a = b; } return l; };

// ---- shaders ----------------------------------------------------------------------
const VS = `#version 300 es
layout(location=0) in vec3 p; layout(location=1) in vec3 n; layout(location=2) in float u;
uniform mat4 vp, model; out vec3 vn, vw; out float vu;
void main(){ vec4 w = model * vec4(p,1.); vw = w.xyz; vn = mat3(model) * n; vu = u; gl_Position = vp * w; }`;
const HEATGL = `vec3 heat(float t){ t = clamp(t,0.,1.);
  vec3 c = mix(vec3(0.), vec3(.52,.09,.03), smoothstep(.0,.34,t)); c = mix(c, vec3(.95,.34,.08), smoothstep(.30,.58,t));
  c = mix(c, vec3(1.,.70,.28), smoothstep(.55,.80,t)); return mix(c, vec3(1.,.96,.86), smoothstep(.78,1.,t)); }`;
const FS = `#version 300 es
precision highp float; precision highp sampler2D; in vec3 vn, vw; in float vu;
layout(location=0) out vec4 oC; layout(location=1) out vec4 oN; layout(location=2) out vec4 oE;
uniform vec3 color, eye, sun; uniform vec4 lamp[3]; uniform vec2 hot; uniform float id, wave[8], waveOn, cold, rough;
${HEATGL}
float w(float u){ float f = clamp(u,0.,.9999)*8.-.5; int i = int(floor(f)); float t = f-float(i); return mix(wave[clamp(i,0,7)], wave[clamp(i+1,0,7)], t); }
void main(){
  vec3 V = normalize(eye - vw), n = normalize(vn); if (dot(n,V) < 0.) n = -n;
  float l = dot(n, normalize(sun)) * .5 + .5, s = smoothstep(.18,.34,l)*.34 + smoothstep(.52,.70,l)*.36 + smoothstep(.86,.95,l)*.30;
  float spec = pow(max(dot(reflect(-normalize(sun),n),V),0.), mix(60.,14.,rough)) * mix(.55,.08,rough);
  vec3 c = color * (.34 + .74 * s) + spec * vec3(1.,.98,.94) * .5;
  c += vec3(.10,.13,.15) * pow(1.-max(dot(n,V),0.),3.);
  vec3 e = vec3(0.); float h = mix(hot.x,hot.y,clamp(vu,0.,1.));
  c *= 1. - .80 * smoothstep(.12,.55,h); if (h > .2) e += heat(h*.86) * smoothstep(.2,.62,h) * h * (.72 + .45*s);
  if (waveOn > .5) { float a = w(vu), k = max(a,0.) / (1. + .55*max(a,0.)); float r = clamp(-a,0.,1.); if (cold < .5) c *= 1. - .70*smoothstep(0.,.60,k);
    e += cold > .5 ? vec3(.40,.72,.86) * k * .8 : heat(.40 + .5*k) * k * 1.3; e += vec3(.10,.24,.34) * r * .8; }
  if (lamp[0].w > 0.) { vec3 k = lamp[1].xyz - vw; float q = dot(k,k), by = clamp(dot(n,k)/sqrt(q)*.65+.35,0.,1.) / (1.+q*lamp[0].w); e += lamp[0].rgb * (.25 + .75*color) * by; c *= 1. - lamp[2].x*min(1.,by*1.6); }   // the light of the fire beside it, or its shade: where the fire is in front of a part, daylight hardly gets there
  h = max(e.r,max(e.g,e.b)); if (h > 1.) e = mix(e/h, min(e,1.), .6);
  oC = vec4(c, 1.); oN = vec4(n * .5 + .5, id); oE = vec4(e, lamp[1].w);
}`;
const SHELL = `#version 300 es
precision highp float; precision highp sampler2D; in vec3 vn, vw; in float vu; layout(location=0) out vec4 oN; layout(location=1) out vec4 oF; uniform vec3 eye; uniform float id;
void main(){ vec3 V = normalize(eye - vw), n = normalize(vn); float f = 1. - abs(dot(n,V)); if (dot(n,V) < 0.) n = -n; oN = vec4(n*.5+.5, id); oF = vec4(vec3(.55,.66,.70) * (.035 + .16*f*f), 1.); }`;
const GLOW = `#version 300 es
precision highp float; precision highp sampler2D; in vec3 vn, vw; in float vu; layout(location=0) out vec4 c; layout(location=1) out vec4 n; layout(location=2) out vec4 o; uniform mat4 model; uniform vec3 color, eye; uniform float soft;
void main(){ c = n = vec4(0); vec3 V = normalize(eye - vw); float f = abs(dot(normalize(vn),V)); if (soft > 1.5) f = min(1., f / max(.2, length(cross(normalize(model[1].xyz), V)))); o = vec4(color * mix(1., pow(f,1.6), soft) * (soft > 1.5 ? (1.-clamp(vu,0.,1.)) : 1.), 1.); }`;
// The gas in a cylinder, in a port or in a rotary's chamber, and the spark: numbers from gas.js, turned into strands of light. A ray goes
// through the space and adds up what it meets, until it reaches something solid. Lengths are in radii of the bore; the roof is at 0.
const GAS = `#version 300 es
precision highp float; precision highp sampler2D; in vec3 vn, vw; in float vu; layout(location=0) out vec4 o;
uniform mat4 model; uniform vec3 eye; uniform vec4 g[8]; uniform sampler2D tD;
const vec3 BLUE = vec3(.30,.62,.86);
vec3 flame(float t){ t = clamp(t,0.,1.);
  vec3 c = mix(vec3(0.), vec3(.34,.07,.03), smoothstep(0.,.30,t)); c = mix(c, vec3(.86,.30,.11), smoothstep(.24,.54,t));
  c = mix(c, vec3(1.,.62,.24), smoothstep(.50,.80,t)); return mix(c, vec3(1.,.90,.64), smoothstep(.76,1.,t)); }
vec3 stir(vec3 q, float a, float t, int m){ vec3 f = vec3(1.7,1.9,2.3); for (int i = 0; i < m; i++) { q += a * sin(q.yzx * f + vec3(0.,2.1,4.2) + t); f *= 1.83; a *= .56; t *= 1.3; } return q; }
// The gas is folded into thin sheets. fold: how far a place is from the nearest, from -1 to 1, strand: how much it is in one, and sheets: how bright they are, one power or another of that, on
// average on the way from one step of a ray to the next, so that no sheet is missed in between and none is drawn as a row of lines.
float fold(vec3 q){ return (sin(q.x*3.1+q.z*.7)+sin(q.y*2.7-q.z*.9+1.3))*.5; }
float strand(vec3 q){ return 1. - abs(fold(q)); }
float sheets(float a, float b, float k){ float u = max(1.-abs(a),0.), v = max(1.-abs(b),0.); return abs(a) > 1.5 || abs(a-b) < .01 ? pow(v,k) : (sign(a)*(1.-pow(u,k+1.))-sign(b)*(1.-pow(v,k+1.)))/((k+1.)*(a-b)); }
vec2 spin(vec2 p, float a){ float c = cos(a), s = sin(a); return vec2(p.x*c-p.y*s, p.x*s+p.y*c); }
vec3 way(vec3 p, vec4 v){ vec3 d = p - v.xyz; if (v.w > 0.) d.x -= v.w*clamp(p.x/v.w*1.6,-1.,1.); else if (v.w < 0.) d.z += v.w*clamp(-p.z/v.w*1.6,-1.,1.); return d; }
vec2 turn(vec2 v){ return vec2(dot(v,g[7].zw), v.y*g[7].z-v.x*g[7].w); }
vec3 along(vec3 d, float s){ return d/length(d)*2.6 + vec3(.5,.9,.3)*(length(d)*.8 + s); }
// Where a bit of the charge was before it had turned over by a, or round the bore: x along the line it goes round, y and z across. It goes along its walls, not through them,
// and faster near the middle, so it winds up, by w at the most.
vec3 back(vec3 c, float a, float w){ vec3 p; if (g[7].y > .5) { p = c.yzx; p.yz = spin(p.yz, p.x*2.2); p.x *= 4.5; } else p = vec3(c.x, c.yz*sqrt(max(1.-.5*c.zy*c.zy,.1))); return vec3(p.x, spin(p.yz, -a - w*(1.-exp(-a*.4))*(exp(-1.6*dot(p.yz,p.yz))-.4))); }
void main(){
  vec4 air = g[0], fire = g[1], more = g[2], plug = g[5]; float kind = g[6].x, n = g[6].y, sharp = g[6].z, H = g[6].w; bool rotor = kind > 1.5; int fine = n > 8. ? 5 : 4;
  float far = 6. / (60. - 59.9 * texelFetch(tD, ivec2(gl_FragCoord.xy), 0).r) * gl_FragCoord.w;       // how far away the next solid part is, where this point is at 1
  vec3 e = vec3(0.); float bright = fire.x*pow(fire.y,4.)*.6;                     // how much of a flash it is: a spark that can be seen all of it, and gas the more the hotter it is
  if (kind > .5 && kind < 1.5) {
    if (far < 1.) discard; vec3 a = normalize(vn), V = normalize(eye - vw); float f = pow(abs(dot(a,V)),1.3) * smoothstep(0.,.15,vu);
    float v = .5; if (sharp > .01) v = mix(.5, strand(stir(vec3(a.x*1.2+a.y*.6, a.z*1.2-a.y*.5, vu*g[6].w) + vec3(0.,0.,air.z) + plug.w, .30, 0., 4)), sharp);
    e = (BLUE*air.x*(.16+1.5*v*v*v) + flame(fire.y*(.70+.35*v))*fire.x*(.22+1.6*v*v*v)) * f;
  } else if (kind > 2.5) {
    vec3 l = vw - eye, m = model[3].xyz - eye, a = normalize(l); float s = dot(m,l)/dot(l,l), free = smoothstep(0.,.6,(far-s)*length(l)/length(model[0].xyz)); if (s > 1.) discard;                  // the plane through the middle, seen straight on; free: not behind a part, and fading where it comes close to one, or it would end in a straight cut
    m = (l*s - m) / length(model[0].xyz); l = normalize(model[1].xyz - a*dot(model[1].xyz,a) + 1e-5); vec2 q = vec2(dot(m,cross(l,a)), dot(m,l)); float r = length(q), f = 0.;
    float now = floor(plug.w), go = plug.w - now;                        // six arcs, which writhe and give way to the next six
    for (float i = 0.; i < 12.; i++) { bool next = i > 5.5; float k = next ? i-6. : i, w = next ? (now > 95.5 ? 0. : now+1.) : now, t = next ? go-1. : go, h = w*7.1 + k*2.4, j = .35 + .6*fract(sin(w*12.9+k*78.2)*437.58); vec2 b = spin(q, h);
      if (b.x > 0. && b.x < j) f += min(1.,1.6*(1.-abs(t))) * .011 / (.010 + abs(b.y - b.x*(.26*sin(b.x*12.+h*3.+t*1.6)+.12*sin(b.x*31.+h*5.-t*2.3)))) * (1.-b.x/j); }
    e = ((vec3(.74,.70,1.)*min(f,1.4) + vec3(.95,.92,1.)*exp(-r*r*90.)*1.5)*free + vec3(.32,.24,.95)*exp(-r*r*7.)*(.30+.35*free)) * air.x * (1.-smoothstep(.7,1.,r)); bright = min(e.b,1.)*(.2+.8*free);
  } else {
    vec3 a = model[0].xyz, b = model[1].xyz, c = model[2].xyz, w = 1. / vec3(dot(a,a),dot(b,b),dot(c,c)), h = eye - model[3].xyz, l = vw - eye, q = vec3(dot(h,a),dot(h,b),dot(h,c))*w, d = vec3(dot(l,a),dot(l,b),dot(l,c))*w;
    if (abs(d.y) < 1e-5) d.y = 1e-5; float A = dot(d.xz,d.xz), B = dot(q.xz,d.xz), D = B*B - A*(dot(q.xz,q.xz)-1.); if (D <= 0.) discard; D = sqrt(D);
    vec2 y = (vec2(0.,1.)-q.y)/d.y; float t0 = max((-B-D)/A, min(y.x,y.y)), t1 = min((D-B)/A, max(y.x,y.y));
    if (rotor) { vec2 v = turn(q.xz - g[7].xy), w = turn(d.xz); vec3 a = vec3(1.7321*v.x+v.y, 1.7321*v.x-v.y, v.x-.41), b = vec3(1.7321*w.x+w.y, 1.7321*w.x-w.y, w.x), t = -a/b;                       // only the part in front of this face
      for (int i = 0; i < 3; i++) if (b[i] > 0.) t0 = max(t0, t[i]); else t1 = min(t1, t[i]); }
    t0 = max(t0, 0.); t1 = min(t1, far); if (t1 <= t0) discard; q.y = (q.y-1.)*H; d.y *= H; float L = length(d)*(t1-t0)/n, thin = 1., full = clamp((more.y-.6)/1.6,0.,1.);
    // the front of the flame, a sheet with a net of folds: the near side of it and the far one, each where the ray goes through
    vec3 sheet[2]; sheet[0] = sheet[1] = vec3(0.);
    if (fire.w > .004 && !rotor) { vec3 k = q - plug.xyz; float a = dot(d,d), b = dot(k,d), c = dot(k,k); for (int i = 0; i < 2; i++) { float R = more.x, v = 0., t = 0.; vec3 u;
      for (int j = 0; j < 2; j++) { float D = b*b - a*(c-R*R); if (D <= 0.) { R = 0.; break; } t = (-b + (i > 0 ? sqrt(D) : -sqrt(D)))/a; u = (k + d*t)/R; v = strand(stir(u*(1.1+R*1.9)+plug.w, .34, fire.z*1.4, 4)); R = more.x*(1.+.14*(v-.6)); }
      if (R > 0. && t > t0 && t < t1) { float z = v*v*v; sheet[i] = (vec3(.10,.36,1.)*(.22+.9*z) + vec3(.55,.80,1.)*z*z*z*.9) * fire.w / (.22 + abs(dot(normalize(d),u))); } } }
    vec3 last = vec3(9.), fold_ = last;
    for (float i = 0.; i < n; i++) {
      vec3 p = q + d*(t0+(i+.5)/n*(t1-t0)), em = vec3(0.), turned = p; float dim = 0., in_ = 1., core = .60+.46*exp(-1.6*dot(p.xz,p.xz));
      vec3 c = vec3(p.x, p.y/H*2.+1., p.z);                                // the charge fills its space, -1 to 1 each way, and goes round in it
      if (rotor) {                                                       // between the housing and one face of the rotor: p is up, along the shaft and out, turned the same as the rotor sees it. All rotors are drawn alike
        p.y += H*.5; vec2 v = turn(p.xz - g[7].xy); float s = v.y/1.4546, u = s*s/.0289, face = v.x - .8398*(.5+.235*cos(s*3.1416)-.05*exp(-u*u)), r = length(p.xz);
        in_ = smoothstep(0.,.02,face) * smoothstep(0.,.02,(7.21+(p.x*p.x-p.z*p.z)/(r*r))/8.21-r); if (in_ < .01) continue; turned = vec3(v.y,face,p.y)*1.9;
      }
      vec3 s = p - plug.xyz; float r = length(s); if (more.z > .003 && !rotor) { vec3 w = way(p,g[4]); float l = max(length(w),.05); c += w*vec3(1.,2./H,1.)*(pow(l*l*l+more.w*2.5, .33333)/l-1.); }   // what leaves is drawn toward its valve: a bit that is here now was further away, by as much as has gone since
      if (air.x > .003 && sharp < .01) em += BLUE*air.x*.42; else if (air.x > .003) {
        vec3 k; float shape = 1.; if (rotor) k = turned; else {
          vec3 z = back(vec3(c.x, c.y+.06+.1*c.x, c.z-.05+.1*c.x), air.w, 4.8); float u = length(z.yz); vec2 f = z.yz/max(u,.25); k = vec3(u*3., z.x*.9, 0.) + f.x*vec3(.9,.3,1.1) + f.y*vec3(-.3,1.1,.8); }
        vec3 m = stir(k + (rotor ? plug.w : g[7].x), .30, air.w*.35, fine); float v = fold(m), z = fold(m*2.1+2.), st = sheets(last.x,v,5.); last.x = v; v = 1.-abs(v);
        if (!rotor) { vec3 w = way(p, g[3]); shape = length(w); float in_ = exp(-shape*shape*1.6)*g[7].z, f = fold(along(w,-air.z) + m - k); st = mix(st, sheets(last.y,f,5.), in_); last.y = f; }                // near its valve it has just come in
        st *= .25+.75*sheets(fold_.x,z,1.); fold_.x = z; dim = 2.2*st*air.x;
        em += (BLUE + vec3(.22,.20,.10)*st)*air.x*(rotor ? 1. : smoothstep(0.,.35,air.y-shape*(1.+.25*(v-.5))))*mix(.42, .03+2.2*st, sharp)*(fire.w > .004 ? smoothstep(-.05,.10,r-more.x) : 1.);
      }
      if (fire.x > .003 && sharp < .01) { em += flame(fire.y*core)*(1.25*fire.x*(.75+.22/H)); dim = .45*fire.x; } else if (fire.x > .003 || abs(fire.w) > .003) {
        vec3 m = turned; float grow = 1.35*pow(r+.12, .75*(smoothstep(.2,1.6,more.y)-1.)); if (rotor) m *= grow; else { float tall = .25+.3*H; vec3 o = vec3(plug.x, (plug.y/H*2.+1.)*tall, plug.z);
          m = back(o + (vec3(c.x,c.y*tall,c.z)-o)*grow, fire.z, 1.6); if (g[7].y < .5) m.x *= mix(.9,.4,smoothstep(.2,1.4,H)); }
        float jet = fire.w < 0. ? mix(.15+1.1*pow(abs(cos(atan(s.z,s.x)*fire.w*.5)),3.), 1., full) : 1.;                                      // a diesel burns where its jets of fuel reach
        vec3 k = stir(m+plug.w, .55, fire.z*.8, fine); float f = fold(k), v = 1.-abs(f), z = fold(k*2.3+3.), front = more.x*(1.+.2*(v-.6)) - r, low = .5+.5*sin(k.x*1.2+1.)*sin(k.z*1.2+k.y*.4+plug.w);
        em += vec3(.10,.30,.85)*max(fire.w,0.)*((rotor ? 4.*exp(-front*front*180.) : 0.) + .14*smoothstep(0.,.3,front));
        float st = 1.6*sheets(last.z,f,6.)*(.30+.70*sheets(fold_.z,z,1.)), big = smoothstep(.16,.80,low), lit = smoothstep(0.,.25,more.y*(.75+.6*low)-r*.9)*fire.x*jet;
        em += flame(fire.y*mix(core, .46+.30*big+.44*st, sharp))*mix(1.25*(.75+.22/H), (.09+.91*big)*(.10+5.2*st)*(.55+.60/H), sharp)*lit; dim = (.1+6.*st)*big*lit; last.z = f; fold_.z = z;
      }
      e += em*L*in_*thin; thin *= exp(-L*in_*dim);
    }
    e += sheet[0] + sheet[1]*thin; e /= 1.+.7*max(e.r,max(e.g,e.b));
  }
  o = vec4(e, bright);
}`;
const QUAD = `#version 300 es
uniform vec2 part; out vec2 uv; void main(){ vec2 p = vec2(float((gl_VertexID<<1)&2), float(gl_VertexID&2)); uv = p * part; gl_Position = vec4(p*2.-1.,0.,1.); }`;
const BLUR = `#version 300 es
precision highp float; precision highp sampler2D; in vec2 uv; out vec4 o; uniform sampler2D t; uniform vec2 d;
void main(){ vec3 c = texture(t,uv).rgb*.227; c += (texture(t,uv+d*1.385).rgb+texture(t,uv-d*1.385).rgb)*.316; c += (texture(t,uv+d*3.231).rgb+texture(t,uv-d*3.231).rgb)*.0703; o = vec4(c,1.); }`;
// A line goes where one part ends and another begins, and within a part at a crease or a step in depth. It is as wide as the pixels on both sides of that place.
const INK = `#version 300 es
#define GET(t,p) texelFetch(t,p,0)
precision highp float; precision highp sampler2D; in vec2 uv;
uniform sampler2D tC, tN, tE, tD, sD; uniform float ink;
const vec3 LINE = vec3(.8556,.8464,.8096);
float near(sampler2D d, ivec2 p){ return 60. - GET(d,p).r * 59.9; }
float edge(sampler2D n, sampler2D d, ivec2 p, ivec2 h, ivec2 v, out float fill, inout float w){
  vec4 a = GET(n,p), r = GET(n,p+h) - a, t = GET(n,p+v) - a, l = GET(n,p-h) - a, b = GET(n,p-v) - a; fill = step(.002,a.a);
  if (max(max(abs(r.a),abs(t.a)),max(abs(l.a),abs(b.a))) >= .002) return 1.; if (a.a < .002) return 0.;
  if (w == 0.) w = near(d,p); vec4 z = abs(1. - w / vec4(near(d,p+h),near(d,p+v),near(d,p-h),near(d,p-v)));
  float bend = sqrt(max(max(dot(r.rgb,r.rgb),dot(t.rgb,t.rgb)),max(dot(l.rgb,l.rgb),dot(b.rgb,b.rgb))));
  return max(smoothstep(.275,.475,bend) * .8, smoothstep(.016667,.033333,max(max(z.x,z.y),max(z.z,z.w)))); }
#define HERE ivec2 p = ivec2(uv * vec2(textureSize(tN,0))), h = ivec2(1,0), v = ivec2(0,1);
`;
// One moment of a picture that is made of several: what turns with the crank, its light, and its outlines. share: how much of the picture it is;
// the moments are added up. o.a says how much of a pixel these parts cover, l.a how much of that is in front of the casing.
// A flash is far brighter than a screen can show. flash: how much brighter than the rest it is taken for; the light's own alpha says what is one.
const MOMENT = `${INK}layout(location=0) out vec4 o; layout(location=1) out vec4 l; layout(location=2) out vec4 i; uniform float share, flash;
void main(){
  HERE
  float f, w = 0., e = edge(tN,tD,p,h,v,f,w); vec4 g = GET(tE,p); vec3 c = vec3(0.); float front = 0.;
  if (f > 0.) { c = GET(tC,p).rgb; if (w == 0.) w = near(tD,p); front = step(6. / w + .015, 6. / near(sD,p)); }
  o = vec4(c, f) * share; l = vec4(g.rgb * mix(1., flash, min(g.a,1.)), front) * share; i = vec4(e * share); }`;
// Lets the light of the moments shine in the whole picture, and hides what stands still where they cover it.
const MERGE = `#version 300 es
precision highp float; precision highp sampler2D; in vec2 uv; out vec4 o; uniform sampler2D mC, mE; void main(){ o = vec4(texture(mE,uv).rgb, texture(mC,uv).a); }`;
// The last pass: puts the pictures together. MOVING: with the moments of what turns.
const FINAL = `${INK}out vec4 o; uniform sampler2D sN, sF, b1, b2, mC, mE, mI; uniform float ghost, reveal;
void main(){
  HERE
  float f, g = 0., s = 0., w = 0., y = 0., e = edge(tN,tD,p,h,v,f,w) * ink, a = max(f,e); vec3 c = vec3(0.), em = GET(tE,p).rgb, bl = textureLod(b1,uv,0.).rgb * .55 + textureLod(b2,uv,0.).rgb * .85;
  if (f > 0.) { c = GET(tC,p).rgb; if (w == 0.) w = near(tD,p); y = near(sD,p); }
  c = mix(c, LINE, e); float seen = f == 0. || 6. / y <= 6. / w + .015 ? 1. : 0.;
#ifdef MOVING
  vec4 m = GET(mC,p), l = GET(mE,p); c = c * (1. - m.a) + m.rgb * (1. - .7 * smoothstep(0.,.9,max(l.r,max(l.g,l.b)))); a = mix(a, 1., m.a); seen = mix(seen, 1., m.a) - l.a;
  e = pow(GET(mI,p).r, 1.5) * ink; c = mix(c, LINE, e); a = max(a, e);            // an outline that stays where it is, as a flywheel's, shows; one that sweeps by hardly does
#endif
  c = c * (1. - .7 * smoothstep(0.,.9,max(em.r,max(em.g,em.b)))) + em; if (seen > .004) s = edge(sN,sD,p,h,v,g,y) * ghost * seen;
  c = mix(c, vec3(.74,.80,.82), s * .55); a = max(a, s * .5); if (g > 0.) { vec3 fl = GET(sF,p).rgb * ghost * seen; c += fl; a = max(a, max(fl.r,fl.b)); }
  c += bl; a = max(a, max(max(bl.r,max(bl.g,bl.b)), max(em.r,max(em.g,em.b))));
  c = c / (1. + .18*max(c.r,max(c.g,c.b))); y = max(c.r,max(c.g,c.b)); if (y > 1.) c = mix(c/y, min(c,1.), .6);              // too bright for a screen: paler, but not of another color
  o = vec4(c, min(a,1.)) * reveal; }`;
// Takes the steps out of the edges of the finished picture. Where light and dark meet, it follows the edge both ways to where it moves on by a pixel, and so
// knows how much of this pixel lies on the other side: that much of the neighbor is let in. The idea is FXAA's, by Timothy Lottes. px: one pixel
const SMOOTH = `#version 300 es
precision highp float; precision highp sampler2D; in vec2 uv; out vec4 o; uniform sampler2D t; uniform vec2 px;
float lum(vec4 c){ return dot(c.rgb, vec3(.299,.587,.114)); }
void main(){
  vec4 c = textureLod(t,uv,0.); vec2 X = vec2(px.x,0.), Y = vec2(0.,px.y);
  float m = lum(c), n = lum(textureLod(t,uv+Y,0.)), s = lum(textureLod(t,uv-Y,0.)), e = lum(textureLod(t,uv+X,0.)), w = lum(textureLod(t,uv-X,0.)), hi = max(m,max(max(n,s),max(e,w))), range = hi - min(m,min(min(n,s),min(e,w)));
  if (range < max(.03, hi*.1)) { o = c; return; }
  float ne = lum(textureLod(t,uv+px,0.)), sw = lum(textureLod(t,uv-px,0.)), nw = lum(textureLod(t,uv+Y-X,0.)), se = lum(textureLod(t,uv+X-Y,0.));
  bool flat_ = abs(nw+sw-2.*w) + 2.*abs(n+s-2.*m) + abs(ne+se-2.*e) >= abs(nw+ne-2.*n) + 2.*abs(w+e-2.*m) + abs(sw+se-2.*s);                 // the edge runs level rather than upright
  vec2 out_ = flat_ ? Y : X, on = flat_ ? X : Y; float a = flat_ ? n : e, b = flat_ ? s : w; if (abs(b-m) > abs(a-m)) { a = b; out_ = out_ * -1.; }
  float mid = (a+m)*.5, least = abs(a-m)*.25, i = 0., j = 0., p = 0., q = 0.; vec2 at = uv + out_*.5; bool more = true, rest = true;
  for (int k = 0; k < 12; k++) {
    float go = k < 5 ? 1. : k < 6 ? 1.5 : k < 10 ? 2. : k < 11 ? 4. : 8.;
    if (more) { i += go; p = lum(textureLod(t,at-on*i,0.)) - mid; more = abs(p) < least; }
    if (rest) { j += go; q = lum(textureLod(t,at+on*j,0.)) - mid; rest = abs(q) < least; }
    if (!more && !rest) break;
  }
  float by = ((i < j ? p : q) < 0.) != (m < mid) ? .5 - min(i,j)/(i+j) : 0., one = clamp(abs((2.*(n+s+e+w)+ne+nw+se+sw)/12.-m)/range,0.,1.); one = one*one*(3.-2.*one);      // one: a pixel that stands out by itself
  o = textureLod(t,uv+out_*max(by,one*one*.75),0.); }`;
// Onto a screen with finer pixels than the picture has.
const COPY = `#version 300 es
precision highp float; precision highp sampler2D; in vec2 uv; out vec4 o; uniform sampler2D t; void main(){ o = textureLod(t,uv,0.); }`;

export const SHADERS = { VS, FS, SHELL, GLOW, GAS, QUAD, BLUR, MOMENT, MERGE, FINAL, SMOOTH, COPY };       // the Android app draws with these too, see apps/phone/gles.hpp

const prog = (gl, vs, fs) => {
  const p = gl.createProgram();
  for (const [t, s] of [[gl.VERTEX_SHADER, vs], [gl.FRAGMENT_SHADER, fs]]) { const h = gl.createShader(t); gl.shaderSource(h, s); gl.compileShader(h); gl.attachShader(p, h); }
  gl.linkProgram(p);
  if (!gl.getProgramParameter(p, gl.LINK_STATUS)) throw new Error(gl.getProgramInfoLog(p) || gl.getAttachedShaders(p).map((h) => gl.getShaderInfoLog(h)).join('\n'));
  const u = {}; for (let i = 0; i < gl.getProgramParameter(p, gl.ACTIVE_UNIFORMS); i++) { const n = gl.getActiveUniform(p, i).name; u[n.replace('[0]', '')] = gl.getUniformLocation(p, n); }
  return { p, u };
};

export class Renderer {
  constructor(canvas) {
    this.canvas = canvas;
    const gl = this.gl = canvas.getContext('webgl2', { alpha: true, premultipliedAlpha: true, antialias: false, depth: false, powerPreference: 'high-performance' });
    if (!gl) throw new Error('This browser has no WebGL 2');
    this.make();
    canvas.addEventListener('webglcontextlost', (e) => { e.preventDefault(); this.lost = true; });
    canvas.addEventListener('webglcontextrestored', () => { this.make(); this.lost = false; this.onRestore?.(); });
  }
  make() {
    const gl = this.gl;
    this.solid = prog(gl, VS, FS); this.shell = prog(gl, VS, SHELL); this.glow = prog(gl, VS, GLOW); this.mist = prog(gl, VS, GAS); this.blur = prog(gl, QUAD, BLUR); this.merge = prog(gl, QUAD, MERGE); this.smooth = prog(gl, QUAD, SMOOTH); this.copy = prog(gl, QUAD, COPY); this.last = {};
    this.deep = gl.getExtension('EXT_color_buffer_float') || gl.getExtension('EXT_color_buffer_half_float') ? gl.RGBA16F : gl.RGBA8;
    this.empty = gl.createVertexArray(); this.tex = this.fbs = this.rect = null; this.tw = this.th = this.iw = this.ih = 0;
  }
  mesh(g) {
    const gl = this.gl, a = gl.createVertexArray(); gl.bindVertexArray(a); const bufs = [], box = [Infinity, Infinity, Infinity, -Infinity, -Infinity, -Infinity];
    for (let k = 0; k < g.p.length; k++) { const v = g.p[k], c = k % 3; if (v < box[c]) box[c] = v; if (v > box[c + 3]) box[c + 3] = v; }
    const buf = (loc, data, size) => { const b = gl.createBuffer(); bufs.push(b); gl.bindBuffer(gl.ARRAY_BUFFER, b); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(data), gl.STATIC_DRAW); gl.enableVertexAttribArray(loc); gl.vertexAttribPointer(loc, size, gl.FLOAT, false, 0, 0); };
    buf(0, g.p, 3); buf(1, g.n, 3); buf(2, g.u, 1);
    const i = gl.createBuffer(); bufs.push(i); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, i); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, new Uint32Array(g.i), gl.STATIC_DRAW); gl.bindVertexArray(null);
    return { a, n: g.i.length, box, free: () => { bufs.forEach((b) => gl.deleteBuffer(b)); gl.deleteVertexArray(a); } };
  }
  size(w, h) { if (w !== this.w || h !== this.h) { this.w = this.canvas.width = w; this.h = this.canvas.height = h; this.rect = null; } }

  // How far some items reach on the screen, from -1 to 1 each way: left, bottom, right, top. moving: only those that move while this picture lasts.
  reach(items, vp, moving) {
    let x0 = Infinity, y0 = Infinity, x1 = -Infinity, y1 = -Infinity;
    for (const it of items) {
      if (it.hide || (moving && !it.moves)) continue; const b = it.mesh.box, m = it.m; if (b[0] > b[3]) continue;
      for (let c = 0; c < 8; c++) {
        const u = b[c & 1 ? 3 : 0], v = b[c & 2 ? 4 : 1], n = b[c & 4 ? 5 : 2], x = m[0] * u + m[4] * v + m[8] * n + m[12], y = m[1] * u + m[5] * v + m[9] * n + m[13], z = m[2] * u + m[6] * v + m[10] * n + m[14], w = vp[3] * x + vp[7] * y + vp[11] * z + vp[15];
        if (w < 0.1) { x0 = y0 = -1; x1 = y1 = 1; break; }                       // behind the eye: take it all
        const px = (vp[0] * x + vp[4] * y + vp[8] * z + vp[12]) / w, py = (vp[1] * x + vp[5] * y + vp[9] * z + vp[13]) / w; if (px < x0) x0 = px; if (px > x1) x1 = px; if (py < y0) y0 = py; if (py > y1) y1 = py;
      }
    }
    return [x0, y0, x1, y1];
  }
  // Where on the canvas the engine is, with room for its glow. Only this part is drawn, so an empty background costs nothing.
  // The place is kept until the engine leaves it or needs far less.
  // q: how finely the engine is drawn, 1 for every pixel of the canvas.
  place(items, vp, q) {
    const { w: W, h: H } = this, room = 72 / q; let [x0, y0, x1, y1] = this.reach(items, vp);
    // to pixels, and a little over the edge of the canvas so that no outline runs along it
    x0 = Math.max(-8, (x0 * 0.5 + 0.5) * W - room); x1 = Math.min(W + 8, (x1 * 0.5 + 0.5) * W + room); y0 = Math.max(-8, (y0 * 0.5 + 0.5) * H - room); y1 = Math.min(H + 8, (y1 * 0.5 + 0.5) * H + room); if (!(x1 > x0 + 1 && y1 > y0 + 1)) return null;
    const r = this.rect; if (r && r.q === q && x0 >= r.x && y0 >= r.y && x1 <= r.x + r.w && y1 <= r.y + r.h && r.w * r.h < 1.5 * (x1 - x0 + 64) * (y1 - y0 + 64)) return r;
    x0 = Math.max(-8, Math.floor(x0 - 24)); y0 = Math.max(-8, Math.floor(y0 - 24)); const w = up8(Math.min(W + 8, x1 + 24) - x0), h = up8(Math.min(H + 8, y1 + 24) - y0); return this.rect = { q, x: x0, y: y0, w, h, iw: up8(w * q), ih: up8(h * q) };
  }
  // Textures for the inner pictures. They grow in quarters of the canvas and are kept, since making them takes time.
  room(iw, ih) {
    const gl = this.gl;
    if (iw > this.tw || ih > this.th) {
      for (const t of this.tex || []) gl.deleteTexture(t); for (const f of this.fbs || []) gl.deleteFramebuffer(f); this.tex = []; this.fbs = [];
      const step = (n, all) => { const part = up8(up8(all + 16) / 4); return Math.ceil(n / part) * part; }, w = this.tw = Math.max(this.tw, step(iw, this.w)), h = this.th = Math.max(this.th, step(ih, this.h));
      const tex = (W, H, f, depth) => {
        const t = gl.createTexture(); this.tex.push(t); gl.bindTexture(gl.TEXTURE_2D, t); gl.texStorage2D(gl.TEXTURE_2D, 1, f, W, H);
        const q = depth ? gl.NEAREST : gl.LINEAR; gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, q); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, q);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE); return t;
      };
      const fb = (cols, d) => {
        const f = gl.createFramebuffer(); this.fbs.push(f); gl.bindFramebuffer(gl.FRAMEBUFFER, f);
        cols.forEach((c, i) => gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0 + i, gl.TEXTURE_2D, c, 0));
        if (d) gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, d, 0);
        gl.drawBuffers(cols.map((_, i) => gl.COLOR_ATTACHMENT0 + i)); return f;
      };
      const C = gl.RGBA8, D = gl.DEPTH_COMPONENT24, M = this.deep, T = this.t = { c: tex(w, h, C), n: tex(w, h, C), e: tex(w, h, C), d: tex(w, h, D, 1), sn: tex(w, h, C), sf: tex(w, h, C), sd: tex(w, h, D, 1), kc: tex(w, h, C), kn: tex(w, h, C), ke: tex(w, h, C), kd: tex(w, h, D, 1), mc: tex(w, h, M), me: tex(w, h, M), o0: tex(w, h, C), o1: tex(w, h, C), mi: tex(w, h, M === C ? gl.R8 : gl.R16F) }; for (const k of ['q0', 'q1']) T[k] = tex(w >> 2, h >> 2, C); for (const k of ['r0', 'r1']) T[k] = tex(w >> 3, h >> 3, C);
      this.f = { solid: fb([T.c, T.n, T.e], T.d), light: fb([T.e]), shell: fb([T.sn, T.sf], T.sd), kept: fb([T.kc, T.kn, T.ke], T.kd), keptLight: fb([T.ke]), sum: fb([T.mc, T.me, T.mi]) }; for (const k of INNER) this.f[k] = fb([T[k]]); this.iw = 0;
    }
    if (iw !== this.iw || ih !== this.ih) { this.iw = iw; this.ih = ih; gl.clearColor(0, 0, 0, 0); for (const k of INNER) { gl.bindFramebuffer(gl.FRAMEBUFFER, this.f[k]); gl.clear(gl.COLOR_BUFFER_BIT); } }   // or old light would leak in from the sides
  }

  // items: { mesh, m, color, hot?, wave?, cold?, rough?, layer: 'solid' | 'shell' | 'glow' | 'gas', soft?, g?, hide?, quick? }; what glows never turns, and the gas always does
  // opt: ink and ghost, how strongly outlines and casings show; fine, how finely the engine is drawn, 1 for every pixel of the canvas; light and reveal, 0 to 1;
  //      under(gl) and over(gl) draw on the canvas before and after the engine, colors multiplied by alpha. They may leave any state behind.
  //      moments: how many moments the picture is made of. Before each, pose(k) puts the quick items where they were. flash: how much brighter than
  //      iron a flash is; fresh: how much of what turns is from this picture, 1 is all of it, less leaves a trace of the ones before.
  draw(items, view, opt) {
    if (this.lost) return; const gl = this.gl, { w: W, h: H } = this, reveal = opt.reveal ?? 1, r = reveal > 0.004 ? this.place(items, view.vp, opt.fine ?? 1) : null, many = opt.moments > 1;
    if (r) this.engine(items, view, opt, r);
    const onto = () => { gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.viewport(0, 0, W, H); gl.disable(gl.DEPTH_TEST); gl.disable(gl.SCISSOR_TEST); gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE_MINUS_SRC_ALPHA); };
    onto(); gl.clearColor(...FLOOR, 1); gl.clear(gl.COLOR_BUFFER_BIT); if (opt.under) { opt.under(gl); onto(); }
    if (r) {
      gl.viewport(r.x, r.y, r.w, r.h); if (r.q !== 1) this.flat(this.copy, this.t.o1, r); else this.flat(this.smooth, this.t.o0, r); if (opt.over) onto();
    }
    opt.over?.(gl); gl.disable(gl.BLEND); gl.bindVertexArray(null);
  }
  // One finished picture, smoothed or as it is.
  flat({ p, u }, from, r) { const gl = this.gl; gl.useProgram(p); gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, from); gl.uniform1i(u.t, 0); gl.uniform2f(u.part, r.iw / this.tw, r.ih / this.th); if (u.px) gl.uniform2f(u.px, 1 / this.tw, 1 / this.th); gl.bindVertexArray(this.empty); gl.drawArrays(gl.TRIANGLES, 0, 3); }
  // A program that draws outlines, with its pictures.
  inked(text, opt, r, many, pictures) {
    const gl = this.gl, { p, u } = this.last[`${text === FINAL}${many}`] ||= prog(gl, QUAD, many ? text.replace('\n', '\n#define MOVING\n') : text); gl.useProgram(p);
    Object.entries(pictures).forEach(([k, t], i) => { gl.activeTexture(gl.TEXTURE0 + i); gl.bindTexture(gl.TEXTURE_2D, t); gl.uniform1i(u[k], i); });
    gl.uniform2f(u.part, r.iw / this.tw, r.ih / this.th); gl.uniform1f(u.ink, opt.ink); return u;
  }
  engine(items, view, opt, r) {
    const gl = this.gl, { solid, shell, glow, w: W, h: H } = this, { iw, ih } = r, light = opt.light ?? 1, n = opt.moments || 1, many = n > 1; this.room(iw, ih); if (many) this.sort(items, opt, n);
    // the camera, looking only at the place the engine is in
    const sx = W / r.w, sy = H / r.h, tx = (W - 2 * r.x) / r.w - 1, ty = (H - 2 * r.y) / r.h - 1, vp = this.vp ||= new Float32Array(16); for (let c = 0; c < 16; c += 4) { vp[c] = view.vp[c] * sx + view.vp[c + 3] * tx; vp[c + 1] = view.vp[c + 1] * sy + view.vp[c + 3] * ty; vp[c + 2] = view.vp[c + 2]; vp[c + 3] = view.vp[c + 3]; }
    const clear = (f, k) => { gl.bindFramebuffer(gl.FRAMEBUFFER, f); for (let i = 0; i < k; i++) gl.clearBufferfv(gl.COLOR, i, NONE); gl.clearBufferfv(gl.DEPTH, 0, FAR); };
    const start = () => { gl.disable(gl.BLEND); gl.enable(gl.DEPTH_TEST); gl.depthFunc(gl.LESS); gl.depthMask(true); };
    // the solid parts: all, or only those that move while this picture lasts, or only the others
    const solids = (moving) => {
      const u = solid.u; gl.useProgram(solid.p); gl.uniformMatrix4fv(u.vp, false, vp); gl.uniform3fv(u.eye, view.eye); gl.uniform3fv(u.sun, view.sun); let id = 0, lamp = null;
      for (const it of items) if (it.layer === 'solid' && !it.hide) {
        id = id % 250 + 1; if (many && !!it.moves !== moving) continue; const c = it.color; gl.uniformMatrix4fv(u.model, false, it.m); gl.uniform3f(u.color, c[0] * light, c[1] * light, c[2] * light); gl.uniform2fv(u.hot, it.hot || COLD);
        gl.uniform1f(u.id, id / 255); gl.uniform1f(u.rough, it.rough ?? 0.6); gl.uniform1f(u.waveOn, it.wave ? 1 : 0); if (it.wave) { gl.uniform1f(u.cold, it.cold ? 1 : 0); gl.uniform1fv(u.wave, it.wave); } const l = (many && !moving ? it.sum : it.lamp) || DARK; if (l !== lamp) gl.uniform4fv(u.lamp, lamp = l);
        gl.bindVertexArray(it.mesh.a); gl.drawElements(gl.TRIANGLES, it.mesh.n, gl.UNSIGNED_INT, 0);
      }
    };
    gl.viewport(0, 0, iw, ih); gl.disable(gl.SCISSOR_TEST); start(); clear(this.f.solid, 3); solids(false);
    gl.useProgram(glow.p); let u = glow.u; gl.depthMask(false); gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE); gl.uniformMatrix4fv(u.vp, false, vp); gl.uniform3fv(u.eye, view.eye);
    for (const it of items) if (it.layer === 'glow' && !it.hide) { gl.uniformMatrix4fv(u.model, false, it.m); gl.uniform3fv(u.color, it.color); gl.uniform1f(u.soft, it.soft ?? 1); gl.bindVertexArray(it.mesh.a); gl.drawElements(gl.TRIANGLES, it.mesh.n, gl.UNSIGNED_INT, 0); }
    if (!many) this.gas(items, view, vp, this.f.light, this.t.d);
    start(); clear(this.f.shell, 2); let id = 0; gl.useProgram(shell.p); u = shell.u; gl.uniformMatrix4fv(u.vp, false, vp); gl.uniform3fv(u.eye, view.eye);
    if (opt.ghost > 0.01) for (const it of items) if (it.layer === 'shell' && !it.hide) { id = id % 250 + 1; gl.uniformMatrix4fv(u.model, false, it.m); gl.uniform1f(u.id, id / 255); gl.bindVertexArray(it.mesh.a); gl.drawElements(gl.TRIANGLES, it.mesh.n, gl.UNSIGNED_INT, 0); }
    const T = this.t, quad = () => { gl.bindVertexArray(this.empty); gl.drawArrays(gl.TRIANGLES, 0, 3); };

    // What turns, at each of the picture's moments, inked and added up
    if (many) {
      const fresh = this.old === r && this.deep !== gl.RGBA8 ? opt.fresh ?? 1 : 1, kept = 1 - fresh; this.old = r; gl.blendColor(kept, kept, kept, kept);
      // After the first moment only the place where something turns is touched. An outline is worked out from the pixels round it, so a wider rim is drawn than is added up.
      const rim = 2, part = vp.slice(); let at; const only = (m) => { const [x0, y0, x1, y1] = at, l = Math.max(0, Math.floor((x0 * 0.5 + 0.5) * iw) - m), b = Math.max(0, Math.floor((y0 * 0.5 + 0.5) * ih) - m); gl.scissor(l, b, Math.max(0, Math.min(iw, Math.ceil((x1 * 0.5 + 0.5) * iw) + m) - l), Math.max(0, Math.min(ih, Math.ceil((y1 * 0.5 + 0.5) * ih) + m) - b)); };
      for (let k = 0; k < n; k++) {
        // Each moment is drawn a part of a pixel further on, so what turns gets as many steps in its edges as there are moments.
        const x = ((k + 0.5) / n - 0.5) * 2 / iw, y = ((k * 0.618034 + 0.5 / n) % 1 - 0.5) * 2 / ih; for (let c = 0; c < 16; c += 4) { vp[c] = part[c] + part[c + 3] * x; vp[c + 1] = part[c + 1] + part[c + 3] * y; }
        opt.pose(k); start();
        if (k) { at = this.reach(items, vp, true); gl.enable(gl.SCISSOR_TEST); only(rim * 2); }
        clear(this.f.kept, 3); gl.bindFramebuffer(gl.READ_FRAMEBUFFER, this.f.solid); gl.blitFramebuffer(0, 0, iw, ih, 0, 0, iw, ih, gl.DEPTH_BUFFER_BIT, gl.NEAREST);
        gl.bindFramebuffer(gl.FRAMEBUFFER, this.f.kept); solids(true); this.gas(items, view, vp, this.f.keptLight, T.kd);
        gl.bindFramebuffer(gl.FRAMEBUFFER, this.f.sum); if (k) only(rim); gl.disable(gl.DEPTH_TEST); if (k || kept) gl.enable(gl.BLEND); else gl.disable(gl.BLEND); gl.blendFunc(gl.ONE, k ? gl.ONE : gl.CONSTANT_COLOR); u = this.inked(MOMENT, opt, r, false, { tC: T.kc, tN: T.kn, tE: T.ke, tD: T.kd, sD: T.sd }); gl.uniform1f(u.share, fresh / n); gl.uniform1f(u.flash, opt.flash ?? 1); quad();
      }
      gl.disable(gl.SCISSOR_TEST); gl.bindFramebuffer(gl.FRAMEBUFFER, this.f.light); gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE_MINUS_SRC_ALPHA); gl.useProgram(this.merge.p); u = this.merge.u; gl.uniform2f(u.part, iw / this.tw, ih / this.th); [T.mc, T.me].forEach((t, i) => { gl.activeTexture(gl.TEXTURE0 + i); gl.bindTexture(gl.TEXTURE_2D, t); }); gl.uniform1i(u.mC, 0); gl.uniform1i(u.mE, 1); quad();
    } else this.old = null;

    // glow, smeared at a quarter and an eighth of the size
    gl.disable(gl.BLEND); gl.disable(gl.DEPTH_TEST); gl.depthMask(true); gl.bindVertexArray(this.empty); gl.useProgram(this.blur.p); gl.activeTexture(gl.TEXTURE0); gl.uniform1i(this.blur.u.t, 0); gl.uniform2f(this.blur.u.part, iw / this.tw, ih / this.th);
    const pass = (to, from, by, dx, dy) => { gl.bindFramebuffer(gl.FRAMEBUFFER, this.f[to]); gl.viewport(0, 0, iw >> by, ih >> by); gl.bindTexture(gl.TEXTURE_2D, T[from]); gl.uniform2f(this.blur.u.d, dx / (this.tw >> by), dy / (this.th >> by)); gl.drawArrays(gl.TRIANGLES, 0, 3); };
    pass('q0', 'e', 2, 1, 0); pass('q1', 'q0', 2, 0, 1); pass('q0', 'q1', 2, 1.6, 0); pass('q1', 'q0', 2, 0, 1.6);
    pass('r0', 'q1', 3, 1.5, 0); pass('r1', 'r0', 3, 0, 1.5); pass('r0', 'r1', 3, 2.8, 0); pass('r1', 'r0', 3, 0, 2.8);

    // all of it put together, and where the canvas has finer pixels than that, smoothed before it is enlarged
    gl.viewport(0, 0, iw, ih); gl.bindFramebuffer(gl.FRAMEBUFFER, this.f.o0); u = this.inked(FINAL, opt, r, many, { tC: T.c, tN: T.n, tE: T.e, tD: T.d, sN: T.sn, sF: T.sf, sD: T.sd, b1: T.q1, b2: T.r1, ...(many && { mC: T.mc, mE: T.me, mI: T.mi }) });
    gl.uniform1f(u.ghost, opt.ghost); gl.uniform1f(u.reveal, opt.reveal ?? 1); quad(); if (r.q !== 1) { gl.bindFramebuffer(gl.FRAMEBUFFER, this.f.o1); this.flat(this.smooth, T.o0, r); }
  }
  // Which parts move while this picture lasts. The others are drawn once and not at every moment: also a valve that is shut, its spring and a spark plug. They get the light of
  // all the moments, and as much of the pictures before as those do.
  sort(items, opt, n) {
    const fresh = opt.fresh ?? 1, flash = (opt.flash ?? 1) - 1; for (const it of items) { it.moves = !!it.quick && it.layer !== 'solid'; if (it.lamp) { if (it.sum) for (const j of LIGHT) it.sum[j] *= 1 - fresh; else it.sum = new Float32Array(12); } }
    for (let k = 0; k < n; k++) {
      opt.pose(k); for (const it of items) {
        if (!it.quick || it.layer !== 'solid') continue; const { m, lamp: l, sum: s } = it;
        if (!k) (it.at ||= new Float32Array(16)).set(m); else if (!it.moves) for (let j = 0; j < 16; j++) if (Math.abs(m[j] - it.at[j]) > 4e-4) { it.moves = true; break; }
        if (l && l[3] > 0) { const g = (1 + flash * Math.min(1, l[7])) * fresh / n; for (let j = 3; j < 8; j++) s[j] = l[j]; for (const j of LIGHT) s[j] += l[j] * (j < 3 ? g : fresh / n); }
      }
    }
  }
  // The gas adds its light to what is there (to). It reads how far away the solid parts are (deep), so that picture can't be written to meanwhile.
  // Of a space only the far side is drawn, once for each ray through it, and of the skin of a port both.
  gas(items, view, vp, to, deep) {
    const gl = this.gl, { p, u } = this.mist; let on = false;
    for (const it of items) if (it.layer === 'gas' && !it.hide) {
      if (!on) { on = true; gl.bindFramebuffer(gl.FRAMEBUFFER, to); gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE); gl.useProgram(p); gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, deep); gl.uniform1i(u.tD, 0); gl.uniformMatrix4fv(u.vp, false, vp); gl.uniform3fv(u.eye, view.eye); gl.cullFace(gl.FRONT); }
      gl.uniformMatrix4fv(u.model, false, it.m); gl.uniform4fv(u.g, it.g); if (it.g[24] === 1) gl.disable(gl.CULL_FACE); else { gl.enable(gl.CULL_FACE); gl.frontFace(it.flip ? gl.CW : gl.CCW); } gl.bindVertexArray(it.mesh.a); gl.drawElements(gl.TRIANGLES, it.mesh.n, gl.UNSIGNED_INT, 0);
    }
    gl.disable(gl.CULL_FACE);
  }
}
const INNER = ['q0', 'q1', 'r0', 'r1', 'o0', 'o1'], FLOOR = [0x0f / 255, 0x13 / 255, 0x15 / 255], NONE = new Float32Array(4), DARK = new Float32Array(12), FAR = new Float32Array([1]), COLD = new Float32Array(2), LIGHT = [0, 1, 2, 8], up8 = (n) => 8 * Math.ceil(n / 8 - 1e-6);

export function camera(target, yaw, pitch, dist, fov, aspect, shift) {
  const c = Math.cos(pitch), back = [Math.sin(yaw) * c, Math.sin(pitch), Math.cos(yaw) * c], eye = mad(target, back, dist);
  const x = norm(cross([0, 1, 0], back)), y = cross(back, x), d = (a) => -(a[0] * eye[0] + a[1] * eye[1] + a[2] * eye[2]);
  const v = new Float32Array([x[0], y[0], back[0], 0, x[1], y[1], back[1], 0, x[2], y[2], back[2], 0, d(x), d(y), d(back), 1]);
  const f = 1 / Math.tan(fov / 2), n = 0.1, r = 60;
  const p = new Float32Array([f / aspect, 0, 0, 0, 0, f, 0, 0, -shift[0], -shift[1], (r + n) / (n - r), -1, 0, 0, 2 * r * n / (n - r), 0]);
  return { eye, right: x, up: y, back, vp: times(p, v), sun: norm([back[0] * 0.5 - x[0] * 0.75, 1.0, back[2] * 0.5 - x[2] * 0.75]) };
}
