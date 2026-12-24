// A small renderer for one kind of picture: a cutaway drawn in ink, lit from inside.
// Solid parts, ghosted casings and glowing gas are drawn separately, then inked and combined.
import { add, cross, norm, sub, mul, times, len, mad } from './math.js';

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
  // A flat outline (counter-clockwise [x, y] points) pushed along z.
  extrude(pts, z0, z1, caps = true) {
    const n = pts.length, c = pts.reduce((a, p) => [a[0] + p[0] / n, a[1] + p[1] / n], [0, 0]);
    for (let k = 0; k < n; k++) {
      const a = pts[k], b = pts[(k + 1) % n], m = norm([b[1] - a[1], a[0] - b[0], 0]), q = this.count;
      this.vert([a[0], a[1], z0], m); this.vert([b[0], b[1], z0], m); this.vert([b[0], b[1], z1], m); this.vert([a[0], a[1], z1], m);
      this.i.push(q, q + 1, q + 2, q, q + 2, q + 3);
    }
    if (caps) for (const [z, d] of [[z0, -1], [z1, 1]]) {
      const q = this.vert([c[0], c[1], z], [0, 0, d]); for (const p of pts) this.vert([p[0], p[1], z], [0, 0, d]);
      for (let k = 0; k < n; k++) this.i.push(q, q + 1 + k, q + 1 + (k + 1) % n);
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
uniform vec3 color, emit, eye, sun; uniform vec2 hot; uniform float id, wave[8], waveOn, cold, rough;
${HEATGL}
float w(float u){ float f = clamp(u,0.,.9999)*8.-.5; int i = int(floor(f)); float t = f-float(i); return mix(wave[clamp(i,0,7)], wave[clamp(i+1,0,7)], t); }
void main(){
  vec3 V = normalize(eye - vw), n = normalize(vn); if (dot(n,V) < 0.) n = -n;
  float l = dot(n, normalize(sun)) * .5 + .5, s = smoothstep(.18,.34,l)*.34 + smoothstep(.52,.70,l)*.36 + smoothstep(.86,.95,l)*.30;
  float spec = pow(max(dot(reflect(-normalize(sun),n),V),0.), mix(60.,14.,rough)) * mix(.55,.08,rough);
  vec3 c = color * (.34 + .74 * s) + spec * vec3(1.,.98,.94) * .5;
  c += vec3(.10,.13,.15) * pow(1.-max(dot(n,V),0.),3.);
  vec3 e = emit; float h = mix(hot.x,hot.y,clamp(vu,0.,1.));
  c *= 1. - .80 * smoothstep(.12,.55,h); if (h > .2) e += heat(h*.86) * smoothstep(.2,.62,h) * h * (.72 + .45*s);
  if (waveOn > .5) { float a = w(vu), k = max(a,0.) / (1. + .55*max(a,0.)); float r = clamp(-a,0.,1.);
    e += cold > .5 ? vec3(.40,.72,.86) * k * .8 : heat(.40 + .5*k) * k * 1.3; e += vec3(.10,.24,.34) * r * .8; }
  oC = vec4(c, 1.); oN = vec4(n * .5 + .5, id); oE = vec4(e, 1.);
}`;
const SHELL = `#version 300 es
precision highp float; precision highp sampler2D; in vec3 vn, vw; in float vu; layout(location=0) out vec4 oN; layout(location=1) out vec4 oF; uniform vec3 eye; uniform float id;
void main(){ vec3 V = normalize(eye - vw), n = normalize(vn); float f = 1. - abs(dot(n,V)); if (dot(n,V) < 0.) n = -n; oN = vec4(n*.5+.5, id); oF = vec4(vec3(.55,.66,.70) * (.035 + .16*f*f), 1.); }`;
const GLOW = `#version 300 es
precision highp float; precision highp sampler2D; in vec3 vn, vw; in float vu; layout(location=0) out vec4 o; uniform vec3 color, eye; uniform float soft;
void main(){ vec3 V = normalize(eye - vw); float f = abs(dot(normalize(vn),V)); o = vec4(color * mix(1., pow(f,1.6), soft) * (soft > 1.5 ? (1.-clamp(vu,0.,1.)) : 1.), 1.); }`;
const QUAD = `#version 300 es
out vec2 uv; void main(){ vec2 p = vec2(float((gl_VertexID<<1)&2), float(gl_VertexID&2)); uv = p; gl_Position = vec4(p*2.-1.,0.,1.); }`;
const BLUR = `#version 300 es
precision highp float; precision highp sampler2D; in vec2 uv; out vec4 o; uniform sampler2D t; uniform vec2 d;
void main(){ vec3 c = texture(t,uv).rgb*.227; c += (texture(t,uv+d*1.385).rgb+texture(t,uv-d*1.385).rgb)*.316; c += (texture(t,uv+d*3.231).rgb+texture(t,uv-d*3.231).rgb)*.0703; o = vec4(c,1.); }`;
const FINAL = `#version 300 es
precision highp float; precision highp sampler2D; in vec2 uv; out vec4 o;
uniform sampler2D tC, tN, tE, tD, sN, sF, sD, b1, b2; uniform vec2 px; uniform float ink, ghost, reveal;
float lin(float z){ return .1*60./(60. - z*(60.-.1)); }
float edge(sampler2D n, sampler2D d, vec2 p, vec2 q, out float fill){
  vec4 a = texture(n,p); float da = lin(texture(d,p).r), e = 0.; fill = step(.002,a.a);
  vec2 k[4]; k[0]=vec2(q.x,0.); k[1]=vec2(0.,q.y); k[2]=-k[0]; k[3]=-k[1];
  for(int i=0;i<4;i++){ vec4 b = texture(n,p+k[i]); float db = lin(texture(d,p+k[i]).r);
    e = max(e, step(.002, abs(a.a-b.a)) ); e = max(e, smoothstep(.55,.95, distance(a.rgb,b.rgb)*2.) * step(.002,a.a) * .8);
    e = max(e, smoothstep(.05,.10, abs(da-db)/da*3.) * step(.002,a.a)); }
  return e; }
void main(){
  float f, g; float e = edge(tN,tD,uv,px,f), s = edge(sN,sD,uv,px,g);
  float zd = texture(tD,uv).r, zs = texture(sD,uv).r, infront = step(zs, zd + .0004);
  vec3 c = texture(tC,uv).rgb * f, line = vec3(.93,.92,.88);
  float a = f;
  c = mix(c, line * .92, e * ink); a = max(a, e * ink);
  vec3 em = texture(tE,uv).rgb; c += em;
  float gh = s * infront * ghost; c = mix(c, vec3(.74,.80,.82), gh * .55); a = max(a, gh * .5);
  vec3 fl = texture(sF,uv).rgb * g * infront * ghost; c += fl; a = max(a, max(fl.r,fl.b));
  vec3 bl = texture(b1,uv).rgb * .55 + texture(b2,uv).rgb * .85; c += bl; a = max(a, clamp(max(bl.r,max(bl.g,bl.b)),0.,1.));
  a = max(a, clamp(max(em.r,max(em.g,em.b)),0.,1.));
  c = c / (1. + .18*max(c.r,max(c.g,c.b)));
  o = vec4(c, clamp(a,0.,1.)) * reveal; }`;

export const SHADERS = { VS, FS, SHELL, GLOW, QUAD, BLUR, FINAL };       // the Android app draws with these too, see apps/phone/gles.hpp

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
    canvas.addEventListener('webglcontextrestored', () => { this.make(); this.lost = false; this.w = 0; this.onRestore?.(); });
  }
  make() {
    const gl = this.gl;
    this.solid = prog(gl, VS, FS); this.shell = prog(gl, VS, SHELL); this.glow = prog(gl, VS, GLOW); this.blur = prog(gl, QUAD, BLUR); this.final = prog(gl, QUAD, FINAL);
    this.empty = gl.createVertexArray(); this.w = 0;
  }
  mesh(g) {
    const gl = this.gl, a = gl.createVertexArray(); gl.bindVertexArray(a); const bufs = [];
    const buf = (loc, data, size) => { const b = gl.createBuffer(); bufs.push(b); gl.bindBuffer(gl.ARRAY_BUFFER, b); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(data), gl.STATIC_DRAW); gl.enableVertexAttribArray(loc); gl.vertexAttribPointer(loc, size, gl.FLOAT, false, 0, 0); };
    buf(0, g.p, 3); buf(1, g.n, 3); buf(2, g.u, 1);
    const i = gl.createBuffer(); bufs.push(i); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, i); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, new Uint32Array(g.i), gl.STATIC_DRAW); gl.bindVertexArray(null);
    return { a, n: g.i.length, free: () => { bufs.forEach((b) => gl.deleteBuffer(b)); gl.deleteVertexArray(a); } };
  }
  size(w, h) {
    if (w === this.w && h === this.h) return; this.w = w; this.h = h; const gl = this.gl;
    this.canvas.width = w; this.canvas.height = h;
    for (const t of this.tex || []) gl.deleteTexture(t); for (const f of this.fbs || []) gl.deleteFramebuffer(f); this.tex = []; this.fbs = [];
    const tex = (W, H, f, depth) => {
      const t = gl.createTexture(); this.tex.push(t); gl.bindTexture(gl.TEXTURE_2D, t); gl.texStorage2D(gl.TEXTURE_2D, 1, f, Math.max(1, W), Math.max(1, H));
      const q = depth ? gl.NEAREST : gl.LINEAR; gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, q); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, q);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE); return t;
    };
    const fb = (cols, d) => {
      const f = gl.createFramebuffer(); this.fbs.push(f); gl.bindFramebuffer(gl.FRAMEBUFFER, f);
      cols.forEach((c, i) => gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0 + i, gl.TEXTURE_2D, c, 0));
      if (d) gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, d, 0);
      gl.drawBuffers(cols.map((_, i) => gl.COLOR_ATTACHMENT0 + i)); return f;
    };
    const T = this.t = { c: tex(w, h, gl.RGBA8), n: tex(w, h, gl.RGBA8), e: tex(w, h, gl.RGBA8), d: tex(w, h, gl.DEPTH_COMPONENT24, 1), sn: tex(w, h, gl.RGBA8), sf: tex(w, h, gl.RGBA8), sd: tex(w, h, gl.DEPTH_COMPONENT24, 1) };
    const q = [w >> 2, h >> 2], r = [w >> 3, h >> 3];
    Object.assign(T, { q0: tex(...q, gl.RGBA8), q1: tex(...q, gl.RGBA8), r0: tex(...r, gl.RGBA8), r1: tex(...r, gl.RGBA8), q, r });
    this.f = { solid: fb([T.c, T.n, T.e], T.d), glow: fb([T.e], T.d), shell: fb([T.sn, T.sf], T.sd), q0: fb([T.q0]), q1: fb([T.q1]), r0: fb([T.r0]), r1: fb([T.r1]) };
    gl.bindFramebuffer(gl.FRAMEBUFFER, null);
  }
  // items: { mesh, m, color, emit?, hot?, wave?, cold?, rough?, layer: 'solid' | 'shell' | 'glow', soft? }
  draw(items, view, opt) {
    if (this.lost) return; const gl = this.gl, { solid, shell, glow } = this;
    gl.viewport(0, 0, this.w, this.h); gl.disable(gl.BLEND); gl.enable(gl.DEPTH_TEST); gl.depthMask(true);
    const zero = [0, 0, 0, 0], clear = (f, n) => { gl.bindFramebuffer(gl.FRAMEBUFFER, f); for (let i = 0; i < n; i++) gl.clearBufferfv(gl.COLOR, i, zero); gl.clearBufferfv(gl.DEPTH, 0, [1]); };
    clear(this.f.solid, 3); gl.useProgram(solid.p); let u = solid.u;
    gl.uniformMatrix4fv(u.vp, false, view.vp); gl.uniform3fv(u.eye, view.eye); gl.uniform3fv(u.sun, view.sun);
    let id = 0;
    for (const it of items) if (it.layer === 'solid' && !it.hide) {
      id = id % 250 + 1; gl.uniformMatrix4fv(u.model, false, it.m); gl.uniform3fv(u.color, it.color); gl.uniform3fv(u.emit, it.emit || zero.slice(1)); gl.uniform2fv(u.hot, it.hot || [0, 0]);
      gl.uniform1f(u.id, id / 255); gl.uniform1f(u.rough, it.rough ?? 0.6); gl.uniform1f(u.waveOn, it.wave ? 1 : 0); gl.uniform1f(u.cold, it.cold ? 1 : 0); if (it.wave) gl.uniform1fv(u.wave, it.wave);
      gl.bindVertexArray(it.mesh.a); gl.drawElements(gl.TRIANGLES, it.mesh.n, gl.UNSIGNED_INT, 0);
    }
    gl.bindFramebuffer(gl.FRAMEBUFFER, this.f.glow); gl.useProgram(glow.p); u = glow.u; gl.depthMask(false); gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE);
    gl.uniformMatrix4fv(u.vp, false, view.vp); gl.uniform3fv(u.eye, view.eye);
    for (const it of items) if (it.layer === 'glow' && !it.hide) { gl.uniformMatrix4fv(u.model, false, it.m); gl.uniform3fv(u.color, it.color); gl.uniform1f(u.soft, it.soft ?? 1); gl.bindVertexArray(it.mesh.a); gl.drawElements(gl.TRIANGLES, it.mesh.n, gl.UNSIGNED_INT, 0); }
    gl.disable(gl.BLEND); gl.depthMask(true);
    clear(this.f.shell, 2); gl.useProgram(shell.p); u = shell.u; gl.uniformMatrix4fv(u.vp, false, view.vp); gl.uniform3fv(u.eye, view.eye); id = 0;
    if (opt.ghost > 0.01) for (const it of items) if (it.layer === 'shell' && !it.hide) { id = id % 250 + 1; gl.uniformMatrix4fv(u.model, false, it.m); gl.uniform1f(u.id, id / 255); gl.bindVertexArray(it.mesh.a); gl.drawElements(gl.TRIANGLES, it.mesh.n, gl.UNSIGNED_INT, 0); }

    gl.disable(gl.DEPTH_TEST); gl.bindVertexArray(this.empty);
    const T = this.t, pass = (f, src, W, H, dx, dy) => { gl.bindFramebuffer(gl.FRAMEBUFFER, f); gl.viewport(0, 0, W, H); gl.bindTexture(gl.TEXTURE_2D, src); gl.uniform2f(this.blur.u.d, dx / W, dy / H); gl.drawArrays(gl.TRIANGLES, 0, 3); };
    gl.useProgram(this.blur.p); gl.activeTexture(gl.TEXTURE0); gl.uniform1i(this.blur.u.t, 0); const [qw, qh] = T.q, [rw, rh] = T.r;
    pass(this.f.q0, T.e, qw, qh, 1, 0); pass(this.f.q1, T.q0, qw, qh, 0, 1); pass(this.f.q0, T.q1, qw, qh, 1.6, 0); pass(this.f.q1, T.q0, qw, qh, 0, 1.6);
    pass(this.f.r0, T.q1, rw, rh, 1.5, 0); pass(this.f.r1, T.r0, rw, rh, 0, 1.5); pass(this.f.r0, T.r1, rw, rh, 2.8, 0); pass(this.f.r1, T.r0, rw, rh, 0, 2.8);
    gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.viewport(0, 0, this.w, this.h); gl.clearColor(0, 0, 0, 0); gl.clear(gl.COLOR_BUFFER_BIT); gl.useProgram(this.final.p); u = this.final.u;
    [['tC', T.c], ['tN', T.n], ['tE', T.e], ['tD', T.d], ['sN', T.sn], ['sF', T.sf], ['sD', T.sd], ['b1', T.q1], ['b2', T.r1]].forEach(([k, t], i) => { gl.activeTexture(gl.TEXTURE0 + i); gl.bindTexture(gl.TEXTURE_2D, t); gl.uniform1i(u[k], i); });
    gl.uniform2f(u.px, opt.line / this.w, opt.line / this.h); gl.uniform1f(u.ink, opt.ink); gl.uniform1f(u.ghost, opt.ghost); gl.uniform1f(u.reveal, opt.reveal ?? 1);
    gl.drawArrays(gl.TRIANGLES, 0, 3); gl.bindVertexArray(null);
  }
}

export function camera(target, yaw, pitch, dist, fov, aspect, shift) {
  const c = Math.cos(pitch), back = [Math.sin(yaw) * c, Math.sin(pitch), Math.cos(yaw) * c], eye = mad(target, back, dist);
  const x = norm(cross([0, 1, 0], back)), y = cross(back, x), d = (a) => -(a[0] * eye[0] + a[1] * eye[1] + a[2] * eye[2]);
  const v = new Float32Array([x[0], y[0], back[0], 0, x[1], y[1], back[1], 0, x[2], y[2], back[2], 0, d(x), d(y), d(back), 1]);
  const f = 1 / Math.tan(fov / 2), n = 0.1, r = 60;
  const p = new Float32Array([f / aspect, 0, 0, 0, 0, f, 0, 0, -shift[0], -shift[1], (r + n) / (n - r), -1, 0, 0, 2 * r * n / (n - r), 0]);
  return { eye, right: x, up: y, back, vp: times(p, v), sun: norm([back[0] * 0.5 - x[0] * 0.75, 1.0, back[2] * 0.5 - x[2] * 0.75]) };
}
