// The engine standing on its own rev counter: camera, floor, light, and what each part should be doing now.
import { Renderer, camera } from './gl.js';
import { EngineModel } from './model.js';
import { S, FLAG } from './audio.js';
import { trace } from './debug.js';
import { RAD, apply, clamp, mix, smooth, heatCss, css } from './math.js';

const VIEWS = { engine: { yaw: -0.62, pitch: 0.38, dist: 1.0, x: 0.22, y: -0.30 }, exhaust: { yaw: 0.42, pitch: 0.26, dist: 1.0, x: 0.92, y: -0.24 }, apart: { yaw: -0.66, pitch: 0.28, dist: 1.38, x: 0.30, y: 0.34 }, front: { yaw: -1.25, pitch: 0.16, dist: 0.95, x: 0, y: 0.05 } };

// Without WebGL 2 the sound, the rev counter and everything else still work; only the engine is not drawn.
const blank = () => ({ gl: { clear() {}, getParameter: () => 'none' }, none: true, mesh: () => ({ free() {} }), size() {}, draw() {} });

export class Stage {
  constructor(glCanvas, floorCanvas) {
    this.gl = glCanvas; this.floor = floorCanvas; this.f = floorCanvas.getContext('2d'); try { this.r = new Renderer(glCanvas); } catch (e) { trace('error', 'picture', String(e.message)); this.r = blank(); }
    this.view = 'engine'; this.cam = { ...VIEWS.engine }; this.turn = { yaw: 0, pitch: 0, zoom: 1, vy: 0 }; this.deg = 0; this.spool = 0; this.explode = 0; this.reveal = 1; this.revealTo = 1;
    this.fuel = 0; this.late = 0; this.load = 0; this.heat = 0; this.rock = 0; this.rockV = 0; this.glowNow = 0; this.quality = 1; this.slow = 0; this.shift = [0, 0]; this.area = null; this.calm = false; this.secret = false;
    this.frames = []; this.r.onRestore = () => this.spec && this.load3d(this.spec, this.sections, this.parts);
    this.drag();
  }
  drag() {
    const el = this.gl, pts = new Map(); let pinch = 0;
    el.addEventListener('pointerdown', (e) => { el.setPointerCapture(e.pointerId); pts.set(e.pointerId, [e.clientX, e.clientY]); });
    el.addEventListener('pointermove', (e) => {
      const p = pts.get(e.pointerId); if (!p) return;
      if (pts.size === 1) { this.turn.yaw -= (e.clientX - p[0]) * 0.0065; this.turn.pitch = clamp(this.turn.pitch + (e.clientY - p[1]) * 0.005, -0.45, 1.05); this.touched = performance.now(); }
      pts.set(e.pointerId, [e.clientX, e.clientY]);
      if (pts.size === 2) { const [a, b] = [...pts.values()], d = Math.hypot(a[0] - b[0], a[1] - b[1]); if (pinch) this.turn.zoom = clamp(this.turn.zoom * pinch / d, 0.45, 1.8); pinch = d; }
    });
    const up = (e) => { pts.delete(e.pointerId); pinch = 0; }; el.addEventListener('pointerup', up); el.addEventListener('pointercancel', up);
    el.addEventListener('wheel', (e) => { e.preventDefault(); this.turn.zoom = clamp(this.turn.zoom * Math.exp(e.deltaY * 0.001), 0.45, 1.8); }, { passive: false });
    el.addEventListener('dblclick', () => this.look(this.view));
  }
  look(view) { this.view = view; this.turn.zoom = 1; this.settle = { yaw: this.turn.yaw % (Math.PI * 2), pitch: this.turn.pitch, t: 0 }; }

  load3d(spec, sections, parts) {
    this.spec = spec; this.sections = sections; this.parts = parts; this.model?.free(); this.model = new EngineModel(this.r, spec); this.key = '';
    if (sections) this.fit(sections, parts, -1, true);
  }
  fit(sections, parts, cross, quiet) {
    this.sections = sections; this.parts = parts; this.cross = cross ?? this.cross; if (!this.model) return;
    this.model.crossAt = this.cross ?? -1; this.model.exhaust(sections, parts); if (quiet) for (const i of this.model.exhaustItems) i.fresh = 0;
  }
  resize() {
    const w = this.gl.clientWidth, h = this.gl.clientHeight, d = Math.min(window.devicePixelRatio || 1, 2), want = (d < 1.4 ? 1.35 : d) * this.quality; let sc = want; const max = 2600; if (Math.max(w, h) * sc > max) sc = max / Math.max(w, h);
    this.r.size(Math.max(2, Math.round(w * sc)), Math.max(2, Math.round(h * sc))); this.scale = sc;
    if (this.floor.width !== Math.round(w * d) || this.floor.height !== Math.round(h * d)) { this.floor.width = Math.round(w * d); this.floor.height = Math.round(h * d); }
    this.d = d; this.W = w; this.Hh = h;
  }

  // One frame. snap: the latest snapshot or null. pace: 1 normal, small in slow motion. age: seconds since the snapshot.
  frame(dt, snap, pace, age) {
    if (!this.model) return; this.resize(); const m = this.model, spec = this.spec;
    const rpm = snap ? snap[S.rpm] : 0, flags = snap ? snap[S.flags] : 0, on = flags & FLAG.running, rps = rpm / 60 * pace, k = 1 - Math.exp(-dt * 10);
    this.slow = mix(this.slow, pace < 0.3 ? 1 : 0, 1 - Math.exp(-dt * 6));

    // At speed the eye cannot follow: show the engine as a timing light would, a few turns a second, still in step with itself.
    const seen = rps < 3 ? rps : 3 + 1.7 * Math.log(rps / 3); this.strobe = rps > 3 ? rps / seen : 1;
    if (snap && pace < 0.3) this.deg = snap[S.crank] + rpm * 6 * pace * age; else this.deg = (this.deg + seen * 360 * dt) % (snap ? snap[S.cycle] * 6 : 4320);
    this.spool = (this.spool + dt * (snap ? 2 + snap[S.spool] * 40 : 0) * (pace < 0.3 ? 0.15 : 1)) % (Math.PI * 200);
    const load = snap ? clamp((snap[S.map] - 0.25) / (0.8 + spec.tune.boost)) : 0; this.load = mix(this.load, on ? Math.max(0.08, load) : 0, k);
    this.heat = mix(this.heat, snap ? clamp(snap[S.heat] * 0.95 + (on ? 0.06 : 0)) : 0, 1 - Math.exp(-dt * 1.6));
    const torque = snap ? clamp(snap[S.nm] / (spec.litres * 100 * (1 + spec.tune.boost)), -1, 1.4) : 0;
    for (let left = Math.min(dt, 0.1); left > 0; left -= 0.008) {             // small steps, or a slow frame would throw the engine off its mounts
      const h = Math.min(left, 0.008); this.rockV += ((torque * 0.045 - this.rock) * 180 - this.rockV * 14) * h + (on ? (Math.random() - 0.5) * 0.11 * (1 - clamp(rpm / 3000)) : 0); this.rock = clamp(this.rock + this.rockV * h, -0.12, 0.12);
    }
    if (this.calm) this.rock = this.rockV = 0;
    this.explode = mix(this.explode, this.view === 'apart' ? 1 : 0, 1 - Math.exp(-dt * 5)); this.reveal = mix(this.reveal, this.revealTo, 1 - Math.exp(-dt * 7));
    const st = { deg: this.deg, heat: this.heat, load: this.load, fuel: this.fuel, late: this.late, spool: this.spool, explode: this.explode, rock: this.rock, glow: null, pipe: null };
    if (snap && pace < 0.3) {
      st.glow = []; for (let i = 0; i < snap[S.cyls]; i++) st.glow[i] = snap[S.cyl + i * 4 + 2]; st.pipe = snap.subarray(S.pipe, S.pipe + 96);
    }
    m.update(st, Math.min(dt, 0.05));
    if (st.pipe) for (let h = 0; h < Math.min(m.pulse.length, snap[S.headers]); h++) for (let q = 0; q < 8; q++) m.pulse[h][q] = snap[S.header + h * 8 + q] * 2.6;   // the simulation's own waves
    let g = 0; for (const f of m.flash) g = Math.max(g, f); this.glowNow = mix(this.glowNow, g, 1 - Math.exp(-dt * 22));

    // ---- camera
    if (this.settle) { const s = this.settle; s.t = Math.min(1, s.t + dt * 1.6); const f = smooth(s.t); this.turn.yaw = mix(s.yaw, 0, f); this.turn.pitch = mix(s.pitch, 0, f); if (s.t >= 1) this.settle = null; }
    const v = this.view === 'engine' && spec.kind === 'rotary' ? { ...VIEWS.engine, yaw: -0.98, pitch: 0.24 } : VIEWS[this.view], q = 1 - Math.exp(-dt * 4.2), c = this.cam; for (const n in v) c[n] = mix(c[n], v[n], q);
    const area = this.area || { x: 0, y: 0, w: this.W, h: this.Hh }, aspect = this.W / this.Hh, fov = 27 * RAD;
    const fitW = (this.view === 'exhaust' ? 3.6 : 3.6) / (area.w / this.Hh), fitH = 2.45 / (area.h / this.Hh), need = Math.max(fitW, fitH) / 2 / Math.tan(fov / 2);
    this.shift[0] = mix(this.shift[0], ((area.x + area.w / 2) / this.W) * 2 - 1, q); this.shift[1] = mix(this.shift[1], 1 - ((area.y + area.h / 2) / this.Hh) * 2, q);
    this.dist = this.dist ? mix(this.dist, need, q) : need;
    const cam = this.now = camera([c.x, c.y, 0], c.yaw + this.turn.yaw, clamp(c.pitch + this.turn.pitch, -0.05, 1.45), this.dist * c.dist * this.turn.zoom, fov, aspect, this.shift);
    this.drawFloor(cam, rpm, flags, snap);
    this.r.draw(m.items, cam, { ink: 0.85, ghost: this.secret ? 0 : 1 - this.explode * 0.35, line: Math.max(1, this.scale * 0.62), reveal: this.reveal });
    this.pace(dt);
  }
  pace(dt) {                                                                  // keep it smooth: draw fewer pixels on slower devices
    this.frames.push(dt); if (this.frames.length < 50) return;
    const a = this.frames.sort((x, y) => x - y)[25]; this.frames = []; this.fps = 1 / a;
    if (this.fixed) { this.quality = this.fixed; return; }
    if (a > 0.0235 && this.quality > 0.5) this.quality = Math.max(0.5, this.quality * 0.82); else if (a < 0.0172 && this.quality < 1 && !this.dropped) this.quality = Math.min(1, this.quality * 1.08);
    if (a > 0.0235) { this.dropped = true; clearTimeout(this.dt); this.dt = setTimeout(() => { this.dropped = false; }, 20000); }
  }

  // The rev counter lies on the floor under the engine and always faces you.
  drawFloor(cam, rpm, flags, snap) {
    const x = this.f, d = this.d, W = this.W, H = this.Hh; x.setTransform(d, 0, 0, d, 0, 0); x.clearRect(0, 0, W, H);
    const low = Math.min(-0.50, this.model.low - 0.06); this.lowNow = this.lowNow === undefined ? low : mix(this.lowNow, low, 0.12);
    const cx = this.cam.x * 0.85, R = 1.42, right = Math.atan2(cam.right[2], cam.right[0]);
    const at = (r, a, y = 0) => { const t = right + a, p = apply(cam.vp, [cx + Math.cos(t) * r, this.lowNow + y, Math.sin(t) * r]); return [(p[0] * 0.5 + 0.5) * W, (0.5 - p[1] * 0.5) * H, p[3]]; };
    // a: 0 = screen right, 90 degrees = towards you
    const a0 = 206 * RAD, a1 = -26 * RAD, spec = this.spec, red = this.redline || spec.redline, top = this.top = niceTop(red), ang = (f) => a0 + (a1 - a0) * f, f = clamp(rpm / top, 0, 1.02), hide = this.secret;
    const arc = (r, f0, f1, back) => { const n = Math.max(2, Math.ceil(Math.abs(f1 - f0) * 90)); for (let i = 0; i <= n; i++) { const p = at(r, ang(mix(f0, f1, i / n))); if (i || back) x.lineTo(p[0], p[1]); else x.moveTo(p[0], p[1]); } };
    const band = (r0, r1, f0, f1) => { x.beginPath(); arc(r0, f0, f1); arc(r1, f1, f0, true); x.closePath(); };
    x.globalAlpha = 1;
    // light from the engine pooling on the floor
    const mid = at(0, 0), g = this.glowNow * 0.35 + this.heat * 0.28, rad = Math.abs(at(R, 0)[0] - at(R, Math.PI)[0]) * 0.62;
    x.save(); x.translate(mid[0], mid[1]); x.scale(1, 0.42); const gr = x.createRadialGradient(0, 0, 0, 0, 0, Math.max(1, rad)); gr.addColorStop(0, `rgba(${Math.round(70 + 150 * g)},${Math.round(80 + 40 * g)},${Math.round(86 - 30 * g)},${0.20 + g * 0.34})`); gr.addColorStop(0.55, `rgba(${Math.round(50 + 90 * g)},${Math.round(60 + 10 * g)},66,${0.10 + g * 0.09})`); gr.addColorStop(1, 'rgba(20,26,28,0)');
    x.fillStyle = gr; x.beginPath(); x.arc(0, 0, Math.max(1, rad), 0, 7); x.fill(); x.restore();
    if (hide) return;
    band(R * 0.955, R * 1.0, 0, 1); x.fillStyle = 'rgba(150,170,176,0.10)'; x.fill();
    band(R * 0.955, R * 1.0, red / top, 1); x.fillStyle = 'rgba(214,66,34,0.55)'; x.fill();
    const lim = flags & FLAG.limiter;
    if (f > 0.002) { const n = 40; for (let i = 0; i < n; i++) { const p = i / n * f, q = Math.min(f, (i + 1.15) / n * f), t = p * top / red; band(R * 0.955, R * 1.0, p, q); x.fillStyle = heatCss(lim ? 0.95 : 0.24 + 0.68 * t ** 1.4, 0.55 + 0.45 * t); x.fill(); } }
    const step = top > 12000 ? 2000 : top <= 2600 ? 250 : top <= 5000 ? 500 : 1000, minor = step / 5, small = W < 700; x.lineCap = 'round';
    for (let r = 0; r <= top + 1; r += minor) {
      const major = Math.round(r / minor) % 5 === 0, t = r / top, a = ang(t), p = at(R * 1.025, a), q = at(R * (major ? 1.10 : 1.06), a), hot = r >= red - 1;
      x.strokeStyle = hot ? 'rgba(226,84,44,0.95)' : r <= rpm ? 'rgba(238,235,226,0.95)' : 'rgba(168,182,186,0.5)'; x.lineWidth = major ? 2 : 1; x.beginPath(); x.moveTo(p[0], p[1]); x.lineTo(q[0], q[1]); x.stroke();
      if (major) { const l = at(R * 1.20, a), s = clamp(l[2] ? 118 / l[2] : 16, 12, small ? 19 : 30); x.font = `600 ${s}px "Barlow Condensed"`; x.textAlign = 'center'; x.textBaseline = 'middle'; x.fillStyle = hot ? 'rgb(232,92,50)' : r <= rpm ? 'rgb(238,235,226)' : 'rgba(168,182,186,0.75)'; x.fillText(top <= 5000 ? String(r) : String(r / 1000), l[0], l[1]); }
    }
    // the needle: a beam across the floor
    const a = ang(f), p = at(R * 0.42, a), q = at(R * 1.08, a), h = heatCss(lim ? 1 : 0.5 + 0.45 * (rpm / red), 1), b = x.createLinearGradient(p[0], p[1], q[0], q[1]); b.addColorStop(0, 'rgba(255,140,60,0)'); b.addColorStop(1, h);
    x.strokeStyle = b; x.lineWidth = 9; x.globalAlpha = 0.20; x.beginPath(); x.moveTo(p[0], p[1]); x.lineTo(q[0], q[1]); x.stroke(); x.globalAlpha = 1; x.lineWidth = 2.6; x.stroke();
    const c = snap && this.spec.camRpm; if (c) { const t = ang(c / top), u = at(R * 0.93, t), w = at(R * 0.88, t); x.strokeStyle = flags & FLAG.cam2 ? css([0.56, 0.80, 0.90]) : 'rgba(143,195,217,0.45)'; x.lineWidth = 3; x.beginPath(); x.moveTo(u[0], u[1]); x.lineTo(w[0], w[1]); x.stroke(); }
  }
}
export const niceTop = (red) => { const s = red > 12000 ? 2000 : red <= 2400 ? 250 : red <= 4800 ? 500 : 1000; return Math.ceil(red * 1.06 / s) * s; };
