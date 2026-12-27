// The engine standing on its own rev counter: camera, floor, light, and what each part should be doing now.
// The phone apps have the same stage in apps/phone/stage.hpp. Change both together.
import { Renderer, camera } from './gl.js';
import { EngineModel } from './model.js';
import { Painter, rgba, tint, fade } from './paint.js';
import { S, FLAG } from './audio.js';
import { trace } from './debug.js';
import { RAD, clamp, heat as heatOf, mix, norm, cross, smooth } from './math.js';

const FOV = 27 * RAD, TURN = Math.PI * 2, ease = (dt, rate) => 1 - Math.exp(-dt * rate), CHALK = rgba(238, 235, 226);
const LEAST = 0.62, RIM = 1.20, UNDER = 16, LEVELS = [1, 0.8, 0.64, 0.5, 0.4], MOMENTS = [8, 6, 4, 3, 2];        // the smallest rev counter; where its numbers stand, from its middle; the space kept below them; how finely the canvas is drawn, and how many moments it shows at most
export const niceTop = (red) => { const s = red > 12000 ? 2000 : red <= 2400 ? 250 : red <= 4800 ? 500 : 1000; return Math.ceil(red * 1.06 / s) * s; };
// What the eye can follow: the real speed while it is low, and above that ever less of it.
export const follow = (v, from = 2.2, gain = 0.55) => (v < from ? v : from + gain * Math.log(v / from));

// How fast a turbo's wheel turns, in radians a second: 250 to 2,400 turns, as in core/engine.hpp. Under the timing light, slow enough to be seen turning.
const whirl = (rpm, spool, turns, pace, lamp) => { const r = 2 + 40 * spool; return lamp ? 3 + 1.4 * Math.log(Math.max(1, r / 3)) : TURN * Math.max(250 * clamp(rpm / 500), turns) * pace; };

// Without WebGL 2 the sound, the rev counter and everything else still work; only the engine is not drawn.
function blank(canvas) {
  const x = canvas.getContext('2d');
  return { gl: { getParameter: () => 'none' }, none: true, wipe: () => x?.clearRect(0, 0, canvas.width, canvas.height), mesh: () => ({ box: [1, 1, 1, 0, 0, 0], free() {} }), size(w, h) { if (canvas.width !== w || canvas.height !== h) { canvas.width = w; canvas.height = h; } }, draw(items, cam, o) { x?.setTransform(1, 0, 0, 1, 0, 0); x?.clearRect(0, 0, canvas.width, canvas.height); if (x) { o.under(null, x); o.over(null, x); } } };
}

let px = 0, py = 0, pw = 0;                                 // where project() leaves its answer
const project = (m, x, y, z) => { pw = m[3] * x + m[7] * y + m[11] * z + m[15]; px = (m[0] * x + m[4] * y + m[8] * z + m[12]) / pw; py = (m[1] * x + m[5] * y + m[9] * z + m[13]) / pw; };

export class Stage {
  constructor(canvas) {
    this.c = canvas; try { this.r = new Renderer(canvas); } catch (e) { trace('error', 'picture', String(e.message)); this.r = blank(canvas); }
    this.floor = new Painter(); this.over = new Painter(); if (this.r.none) for (const p of [this.floor, this.over]) p.flat = { over: [] }; this.view = 'engine'; this.area = null; this.W = this.H = 0;
    this.turn = { yaw: 0, pitch: 0, zoom: 1, to: 1 }; this.spin = 0; this.lean = [0, 0]; this.leanTo = [0, 0]; this.back = null; this.now = null; this.want = null; this.sparks = [];
    this.deg = 0; this.turned = 0; this.moved = 0; this.speed = 0; this.strobe = 1; this.spool = 0; this.explode = 0; this.reveal = 1; this.revealTo = 1; this.lit = 0; this.fuel = 0; this.late = 0; this.load = 0; this.heat = 0; this.glow = 0; this.flare = 0; this.road = 0; this.still(); this.rpm = 0;
    this.level = 0; this.fixed = 0; this.ceiling = 0; this.hold = 20; this.wait = 0; this.deaf = 0; this.shut = 300; this.tried = null; this.frames = 0; this.slowOnes = 0; this.time = 0; this.fps = 0; this.calm = false; this.secret = false; this.film = this.pointed = null;
    this.pose = { gas: null, pipe: null, by: 0, at: null }; this.at = []; this.dither = this.spooled = this.gone = this.lively = 0; this.shown = new Float32Array(0); this.next = new Float32Array(4096); this.lamp = false; this.opt = { ink: 0.85, pose: (k) => this.model.pose(k), under: (gl, x) => (gl ? this.floor.draw(gl) : this.floor.plain(x, this.scale)), over: (gl, x) => (gl ? this.over.draw(gl) : this.over.plain(x, this.scale)) };
    this.r.onRestore = () => { this.floor.lost(); this.over.lost(); if (this.spec) this.load3d(this.spec, this.sections, this.parts, this.cross); }; this.hands();
  }

  // ---- turning it by hand ----------------------------------------------------------------------------------------
  hands() {
    const c = this.c, pts = new Map(), t = this.turn; let pinch = 0, at = 0, v = 0, far = 0;
    c.addEventListener('pointerdown', (e) => { c.setPointerCapture(e.pointerId); pts.set(e.pointerId, [e.clientX, e.clientY]); this.spin = v = far = 0; at = e.timeStamp; });
    c.addEventListener('pointermove', (e) => {
      const p = pts.get(e.pointerId); if (!p) { if (e.pointerType === 'mouse') { this.leanTo[0] = (e.clientX / this.W - 0.5) * -0.07; this.leanTo[1] = (e.clientY / this.H - 0.5) * 0.04; this.onHover?.(e.clientX, e.clientY); } return; }
      const dx = e.clientX - p[0], dy = e.clientY - p[1]; far += Math.abs(dx) + Math.abs(dy);
      if (pts.size === 1 && far > 4) { this.back = null; t.yaw -= dx * 0.007; t.pitch = clamp(t.pitch + dy * 0.005, -0.75, 0.95); const dt = Math.max(1, e.timeStamp - at) / 1000; v = mix(v, -dx * 0.007 / dt, 0.4); at = e.timeStamp; }
      p[0] = e.clientX; p[1] = e.clientY;
      if (pts.size === 2) { const [a, b] = [...pts.values()], d = Math.hypot(a[0] - b[0], a[1] - b[1]); if (pinch) { this.back = null; t.zoom = t.to = clamp(t.zoom * pinch / d, this.closest(), 1.7); } pinch = d; }
    });
    const up = (e) => { if (!pts.delete(e.pointerId)) return; pinch = 0; if (!pts.size && e.type === 'pointerup') { if (far <= 4) this.onTap?.(e.clientX, e.clientY); else if (e.timeStamp - at < 60) this.spin = clamp(v, -9, 9); } }; c.addEventListener('pointerup', up); c.addEventListener('pointercancel', up);
    c.addEventListener('pointerleave', () => { this.leanTo[0] = this.leanTo[1] = 0; this.onHover?.(-1, -1); });
    c.addEventListener('wheel', (e) => { e.preventDefault(); this.back = null; t.to = clamp(t.to * Math.exp(clamp(e.deltaY, -120, 120) * 0.0012), this.closest(), 1.7); }, { passive: false }); c.addEventListener('dblclick', () => this.look(this.view));
  }
  look(view) { this.view = view; const t = this.turn; this.spin = 0; this.back = { yaw: t.yaw - TURN * Math.round(t.yaw / TURN), pitch: t.pitch, zoom: t.zoom, t: 0 }; this.boxes = null; }

  // ---- which engine, which pipes ----------------------------------------------------------------------------------
  load3d(spec, sections, parts, cross) {
    this.spec = spec; this.sections = sections; this.parts = parts; this.model?.free(); this.model = new EngineModel(this.r, spec); this.engineAt = this.corners(this.model.items); this.pipesAt = []; this.boost = spec.tune.boost; this.sparks.length = 0; this.still(); this.boxes = null; this.now = null;
    this.fit(sections, parts, cross ?? -1, true);
  }
  fit(sections, parts, cross, quiet) {
    this.sections = sections; this.parts = parts; this.cross = cross ?? this.cross; this.shown = NOTHING; if (!this.model) return;
    this.model.crossAt = this.cross ?? -1; this.model.exhaust(sections, parts); this.pipesAt = this.corners(this.model.exhaustItems); if (quiet) for (const i of this.model.exhaustItems) i.fresh = 0; this.boxes = null;
  }
  pop(bank, size) {
    if (!this.model) return; this.model.pop(bank, size); this.flare = Math.min(1, this.flare + 0.35 + size * 0.3); if (this.calm) return;
    for (const t of this.model.tips) if (t.life >= 1 && this.sparks.length < 160) for (let k = 0, m = t.it.m; k < 3 + Math.floor(size * 5); k++) {
      const a = Math.random() * TURN, r = Math.sqrt(Math.random()) * 0.5, s = 1.2 + Math.random() * 2.6 * (0.6 + size), c = Math.cos(a) * r, q = Math.sin(a) * r, d = norm([t.y[0] + t.x[0] * c + t.z[0] * q, t.y[1] + t.x[1] * c + t.z[1] * q, t.y[2] + t.x[2] * c + t.z[2] * q]);
      this.sparks.push({ x: m[12], y: m[13], z: m[14], u: d[0] * s, v: d[1] * s, w: d[2] * s, life: 0.35 + Math.random() * 0.5, heat: 0.72 + Math.random() * 0.28 });
    }
  }
  // The page tells the size and the free space; nothing here ever asks the browser for it. When it gets another size, as when a phone is turned, the engine
  // starts from the size it had, as far from the middle as it was or in proportion on a smaller page, and glides to its new place. Otherwise it would jump to half or twice its size.
  size(w, h, density, area) {
    const n = this.now; if (n && this.W && this.H && w && h) { n.lens *= h / this.H; n.sx *= Math.min(1, this.W / w); n.sy *= Math.min(1, this.H / h); }
    this.W = w; this.H = h; this.density = density; this.area = area; this.want = null;
  }
  get quality() { return this.fixed || LEVELS[this.level]; }
  // How finely the engine is drawn, in pixels for each of the page: twice, or half finer than a coarse screen. And the canvas has the screen's own pixels, so the
  // browser never stretches it, unless the engine is drawn so coarsely that nobody would see them.
  get grain() { const d = this.density; return Math.min(d < 1.4 ? 1.5 : Math.min(d, 2), 2600 / Math.max(this.W, this.H, 1)) * this.quality; }
  get scale() { return Math.min(this.density, this.grain * 1.5); }

  still() { this.rock = this.rockTo = this.rockWas = this.rockV = this.rockIn = 0; }
  // The block rocks on its mounts, for t seconds of the engine's own time: in slow motion as slowly as everything else. It goes in steps of 8 ms, or a slow picture
  // would throw it off, and between two of them glides from one to the other. to: how far its torque leans it over; rough and lips: how hard an uneven idle and a cushion's lips knock on it.
  sway(t, to, rough, lips) {
    const h = 0.008; for (this.rockIn -= t; this.rockIn <= 0; this.rockIn += h) {
      this.rockWas = this.rockTo; this.rockV += ((to - this.rockTo) * 180 - this.rockV * 14) * h + (Math.random() - 0.5) * (rough + lips); this.rockTo = clamp(this.rockTo + this.rockV * h, -0.12, 0.12);
    }
    this.rock = mix(this.rockTo, this.rockWas, this.rockIn / h);
  }

  // ---- one frame ---------------------------------------------------------------------------------------------------
  // snap: the latest snapshot or null. pace: 1 normal, small in slow motion. age: seconds since the snapshot.
  frame(dt, snap, pace, age) {
    if (!this.model || !this.W) return; const m = this.model, spec = this.spec, flags = snap ? snap[S.flags] : 0, on = !!(flags & FLAG.running), slow = pace < 0.3, k = ease(dt, 10), cyc = snap ? snap[S.cycle] : 720;
    this.rpm = snap ? mix(this.rpm, snap[S.rpm], ease(dt, 38)) : 0; const rpm = snap ? snap[S.rpm] : 0, rps = rpm / 60 * pace;      // the needle glides between two snapshots
    // The crank turns as fast as the simulation's. With the timing light on (a setting), only a few times a second, still in step with itself.
    const lamp = this.lamp && !slow, seen = lamp ? follow(rps) : rps; this.strobe = seen > 0.1 ? rps / seen : 1; this.moved = seen * 360 * dt;
    // Its angle is the simulation's own. It is approached, not jumped to, so messages that come early or late do not shake it. In slow motion it hurries on to it, because waiting for it would look like an engine that stands still.
    const film = this.film; if (snap && !lamp && !film?.loose) { const back = slow ? cyc / 16 : cyc / 2; let e = ((film?.angle ?? snap[S.crank] + rpm * 6 * pace * Math.min(age, 0.05)) - this.deg - this.moved) % cyc; if (e > cyc - back) e -= cyc; else if (e < -back) e += cyc; this.moved = Math.max(0, this.moved + e * ease(dt, 6)); }
    this.deg = (this.deg + this.moved) % (cyc * 6); this.turned += this.moved; this.speed = seen * 360; this.spool += dt * (snap ? whirl(rpm, snap[S.spool], snap[S.wheel], pace, lamp) : 0);
    this.load = mix(this.load, on ? Math.max(0.08, clamp((snap[S.map] - 0.25) / (0.8 + this.boost))) : 0, k); this.heat = mix(this.heat, snap ? clamp(snap[S.heat] * 0.95 + (on ? 0.06 : 0)) : 0, ease(dt, 1.6));
    const torque = snap ? clamp(snap[S.nm] / (spec.liters * 100 * (1 + this.boost)), -1, 1.4) : 0;
    this.sway(Math.min(dt, 0.1) * pace, torque * 0.045, on ? 0.11 * (1 - clamp(rpm / 3000)) : 0, spec.flap && snap ? 0.6 * snap[S.lips] : 0); if (this.calm || film?.still) this.still();
    // The light over the engine comes up as it catches, and flickers with every compression while the starter turns it.
    this.lit = mix(this.lit, on ? 1 : rpm > 20 ? 0.35 + 0.35 * Math.sin(this.deg * RAD * 1.5) ** 2 : 0, ease(dt, on ? 5 : 9)); this.flare = Math.max(0, this.flare - dt * 5);
    this.explode = film ? film.explode : clamp(this.explode + (this.view === 'apart' ? dt : -dt) / 1.1); this.reveal = mix(this.reveal, this.revealTo, ease(dt, 7)); this.aim(dt);
    if (this.reveal > 0.004) {
      const st = this.pose; st.deg = this.deg; st.vents = this.vents; st.heat = this.heat; st.load = this.load; st.fuel = this.fuel; st.late = this.late; st.spool = this.spool; st.explode = this.explode; st.rock = this.rock; st.calm = this.calm || !!film?.steady; st.open = film ? film.opened : 0; st.close = film ? film.glass : 0; st.flap = film ? film.flap : 0; st.throttle = snap ? snap[S.throttle] : 0; st.pulley = snap ? snap[S.pulley] || 1 : 1; st.vent = snap ? snap[S.vent] : 0; st.blow = snap ? snap[S.spool] : 0;
      st.gas = snap; st.pipe = snap && slow && !film?.loose ? snap.subarray(S.pipe, S.pipe + 96) : null; st.by = this.moved; st.at = this.moments(dt); st.fresh = this.opt.fresh; m.update(st, Math.min(dt, 0.05));      // the simulation's own gas, and in slow motion its own waves
      let g = 0; for (const f of m.flash) if (f > g) g = f; this.glow = mix(this.glow, Math.min(1, g), ease(dt, 22));
    } else this.glow *= 0.9;
    const cam = this.cam, u = 1 / this.scale; this.floor.begin(this.W, this.H, u); this.over.begin(this.W, this.H, u); this.drawFloor(cam, dt, flags, snap, pace); this.drawOver(cam, dt, flags);
    this.r.size(Math.max(2, Math.round(this.W * this.scale)), Math.max(2, Math.round(this.H * this.scale)));
    const o = this.opt, l = this.lit; o.ghost = this.secret ? 0 : (1 - this.explode * 0.35) * (0.55 + 0.45 * l); o.fine = this.grain / this.scale; o.light = 0.42 + 0.58 * l; o.reveal = this.reveal; o.moments = this.pose.at.length; if (this.moved > 1e-5 || dt >= 0.1) { this.shown = NOTHING; this.r.draw(m.items, cam, o); } else if (this.changed(m.items, cam, o)) this.r.draw(m.items, cam, o); this.measure(dt);
  }
  // An engine that stands still looks the same in every picture. Then the last one stays, which costs nothing. Everything a picture is made of is compared with what the last one was made of,
  // to a part of a pixel, so whatever moves, cools or fades is drawn, and nobody has to say so here.
  changed(items, cam, o) {
    let a = this.next, n = 0; const was = this.shown, put = (v) => { a[n++] = v; }, all = (l) => { for (let k = 0; k < l.length; k++) a[n++] = l[k]; }, most = 64 + items.length * 90 + (this.floor.n + this.over.n) * 6; if (a.length < most) a = this.next = new Float32Array(most);
    put(this.r.w); put(this.r.h); put(o.ghost); put(o.fine); put(o.light); put(o.reveal); put(o.moments); put(o.ink); all(cam.vp);
    for (const it of items) { put(it.hide ? 1 : 0); if (it.hide) continue; put(it.mesh.n); put(it.layer === 'shell' ? 1 : 0); all(it.m); all(it.color); put(it.rough ?? 0); put(it.soft ?? 0); if (it.hot) all(it.hot); if (it.wave) all(it.wave); if (it.lamp) all(it.lamp); if (it.g) all(it.g); }
    for (const p of [this.floor, this.over]) { put(p.n); for (let k = 0; k < p.n * 4; k += 4) { put(p.f[k]); put(p.f[k + 1]); const c = p.i[k + 3]; put((c & 255) / 255); put((c >>> 8 & 255) / 255); put((c >>> 16 & 255) / 255); put((c >>> 24) / 255); } }
    let same = was.length === n; for (let k = 0; same && k < n; k++) same = Math.abs(a[k] - was[k]) < 1e-3; if (same) return false; this.shown = a.slice(0, n); return true;
  }
  // At speed the crank turns more than once from one picture to the next. So the picture is made of several moments, as a camera with its shutter
  // open makes it. Here they are, as parts of the way the crank came since the last picture; 1 is where it is now.
  moments(dt) {
    const o = this.opt, by = this.moved, fast = by / dt / 360, blur = this.model.wheels.length ? this.spool - this.spooled : 0, most = Math.max(2, Math.ceil(MOMENTS[this.fixed ? (this.fixed < 1 ? 3 : 0) : this.level] * clamp(dt * 60, 0.5, 1))), n = clamp(Math.ceil(Math.max(by / 26, Math.min(blur * 4, 3))), 1, most), at = this.at[n] ||= new Float32Array(n); this.spooled = this.spool;
    // Steps too wide to look smooth never fall on the same places twice.
    const off = by / n > 20 ? this.dither = (this.dither + 0.618034) % 1 : 0; for (let k = 0; k < n; k++) at[k] = (k + 1 - off) / n;
    // An eye sees the last thirtieth of a second as one, unless you turn the engine meanwhile. In a calm picture the light hardly flickers at any speed.
    const eye = this.calm || this.film?.steady ? 0.16 * smooth((fast - 2) / 6) : 0.034 * smooth((fast - 14) / 40);
    o.fresh = eye ? Math.max(1 - Math.exp(-dt / eye), clamp(this.gone * 40)) : 1;
    // A flash is far brighter than a screen can show. So the shorter it is, the more it counts, and the cylinders glow at any speed.
    this.model.gain = o.flash = n > 1 ? clamp(by / 18 * (0.5 + 0.5 / o.fresh), 1, 9) : 1; return at;
  }

  // ---- the camera ---------------------------------------------------------------------------------------------------
  // Where to stand. On a tall screen you look down on the engine from behind, so the pipes and their flames come toward you.
  shot() {
    if (this.pointed) return this.pointed; const a = this.area, tall = a.h > a.w * 0.86, rotary = this.spec.kind === 'rotary';
    if (this.view === 'exhaust') return tall ? [1.05, 0.32] : [0.50, 0.30]; if (this.view === 'apart') return tall ? [1.08, 0.34] : [-0.62, 0.26];
    return rotary ? (tall ? [0.86, 0.42] : [0.80, 0.26]) : tall ? [0.96, 0.50] : [0.62, 0.32];
  }
  // The corners of every part's box as it was built, and which way the part goes when the engine is taken apart. A propeller may reach over the edge.
  corners(items) {
    const out = [];
    for (const it of items) {
      const b = it.mesh.box, h = it.home; if (it.layer === 'glow' || it.layer === 'gas' || it.name === 'prop' || b[0] > b[3]) continue;
      for (let c = 0; c < 8; c++) { const x = b[c & 1 ? 3 : 0], y = b[c & 2 ? 4 : 1], z = b[c & 4 ? 5 : 2]; out.push(h[0] * x + h[4] * y + h[8] * z + h[12], h[1] * x + h[5] * y + h[9] * z + h[13], h[2] * x + h[6] * y + h[10] * z + h[14], ...it.out); }
    }
    return out;
  }
  collect() {
    const e = this.view === 'apart' ? 1 : 0, out = [], all = this.engineAt.concat(this.pipesAt); for (let k = 0; k < all.length; k += 6) out.push(all[k] + all[k + 3] * e, all[k + 1] + all[k + 4] * e, all[k + 2] + all[k + 5] * e);
    this.solid = out.length; if (this.view === 'exhaust') for (const { p, y } of this.model.tips) out.push(p[0] + y[0] * 0.7, p[1] + y[1] * 0.7, p[2] + y[2] * 0.7);      // and room for a flame at the end of each pipe
    this.boxes = out.length ? out : [0, 1, 2, 3, 4, 5, 6, 7].flatMap((c) => [c & 1 ? 0.9 : -0.9, c & 2 ? 0.7 : -0.5, c & 4 ? 0.6 : -0.6]); this.want = null;
  }
  // The place from which the engine fills the free space, with room for a small rev counter on the floor in front of it, and how wide that can be. Worked out once for each view, engine and window.
  solve() {
    const a = this.area, { W, H, boxes: B } = this, [yaw, pitch] = this.shot(), tan = Math.tan(FOV / 2), dial = this.view !== 'apart' && !this.secret, main = dial && this.view === 'engine', px2 = tan * 2 / H, fillX = a.w * px2 * (main ? 0.88 : 0.94), fillY = a.h * px2 * (main ? 0.80 : 0.90);
    const cp = Math.cos(pitch), sp = Math.sin(pitch), back = [Math.sin(yaw) * cp, sp, Math.cos(yaw) * cp], right = norm(cross([0, 1, 0], back)), up = cross(back, right), n = B.length / 3, U = new Float32Array(n), V = new Float32Array(n), Z = new Float32Array(n); let u0 = Infinity, u1 = -Infinity, v0 = Infinity, v1 = -Infinity, z0 = Infinity, z1 = -Infinity, d = 5;
    for (let k = 0; k < n; k++) { const x = B[k * 3], y = B[k * 3 + 1], z = B[k * 3 + 2], u = U[k] = x * right[0] + y * right[1] + z * right[2], v = V[k] = x * up[0] + y * up[1] + z * up[2], q = Z[k] = x * back[0] + y * back[1] + z * back[2]; u0 = Math.min(u0, u); u1 = Math.max(u1, u); v0 = Math.min(v0, v); v1 = Math.max(v1, v); z0 = Math.min(z0, q); z1 = Math.max(z1, q); }
    // The dial lies on the floor right below the point you look at, so it stays in the middle however you turn. Seen from t away, foot is how far down its front reaches at its smallest, and side how far out.
    const low = Math.min(-0.50, this.model.low - 0.06), ring = LEAST * RIM, wide = (a.w / 2 - (niceTop(this.redline || this.spec.redline) <= 5000 ? 34 : 14)) * px2, whole = (a.h - UNDER - 4) * px2;
    let mu = (u0 + u1) / 2, mv = (v0 + v1) / 2; const mz = (z0 + z1) / 2, drop = () => low - cp * mv - sp * mz, foot = (t) => (drop() * cp - ring * sp) / (t - drop() * sp - ring * cp), side = (t) => ring / (t - drop() * sp);
    for (let turn = 0; turn < 3; turn++) {                                       // each time from a better middle
      let near = dial ? 1.2 : 0.5, far = 30, cx = 0, cy = 0;
      for (let k = 0; k < 20; k++) {
        const t = (near + far) / 2; let a0 = Infinity, a1 = -Infinity, b0 = Infinity, b1 = -Infinity; for (let j = 0; j < n; j++) { const z = t - (Z[j] - mz); if (z < 0.3) { a0 = -1e9; a1 = 1e9; break; } const u = (U[j] - mu) / z, v = (V[j] - mv) / z; if (u < a0) a0 = u; if (u > a1) a1 = u; if (v < b0) b0 = v; if (v > b1) b1 = v; }
        if (a1 - a0 < fillX && b1 - b0 < fillY && (!dial || (b1 - foot(t) < whole && side(t) < wide))) far = t; else near = t; cx = (a0 + a1) / 2; cy = (b0 + b1) / 2;
      }
      d = far; if (Math.abs(cx) < 10) { mu += cx * d; mv += cy * d; }
    }
    const at = [0, 1, 2].map((k) => right[k] * mu + up[k] * mv + back[k] * mz), sx = (a.x + a.w / 2) / W * 2 - 1, end = 1 - (a.y + a.h - UNDER) / H * 2;
    const high = (d) => { const y = 1 - (a.y + a.h * (main ? 0.46 : 0.5)) / H * 2; return dial ? Math.max(y, end - foot(d) / tan) : y; }, from = (d) => camera(at, yaw, pitch, d, FOV, W / H, [sx, high(d)]);
    // Words may stand in a corner of the space. The whole engine makes itself up to a tenth smaller to leave them alone. If that is not enough, crowded says that they have to go.
    let cam = from(d); this.crowded = !!this.words && this.covers(cam, this.words); if (this.crowded && main) for (const more of [1.03, 1.06, 1.1]) { const c = from(d * more); if (!this.covers(c, this.words)) { cam = c; d *= more; this.crowded = false; break; } }
    // The dial is as wide as the space allows, whatever the engine.
    const sy = high(d), most = wide / tan * H / W; let r0 = LEAST, r1 = 1.5;
    for (let k = 0; k < 12; k++) { const r = (r0 + r1) / 2; let ok = true; for (let j = 0; j < 24 && ok; j++) { const t = j / 24 * TURN; project(cam.vp, at[0] + Math.cos(t) * r * RIM, low, at[2] + Math.sin(t) * r * RIM); ok = pw > 0.2 && Math.abs(px - sx) < most && py > end; } if (ok) r0 = r; else r1 = r; }
    this.want = { yaw, pitch, x: at[0], y: at[1], z: at[2], dist: d, sx, sy, low, radius: r0, fire: main ? 1 : 0, bore: this.model.B / (Math.min(a.w, a.h) * px2) };
  }
  // How far you can zoom in: until a cylinder fills the space, but not into the engine. A rotor is as large as that already.
  closest() { const w = this.want || this.now; return w && w.fire && this.spec.kind !== 'rotary' ? Math.min(0.38, Math.max(1.05, w.bore * 1.25) / w.dist) : 0.38; }
  // Zooming in goes to the fire: to the middle of the cylinders, and of those most of all to the ones that face you.
  fire(b) { let x = 0, y = 0, z = 0, sum = 0; for (const p of this.model.fires) { const w = Math.exp(2.5 * (p[0] * b[0] + p[1] * b[1] + p[2] * b[2])); x += p[0] * w; y += p[1] * w; z += p[2] * w; sum += w; } return [x / sum, y / sum, z / sum]; }
  // Whether a part of the engine is drawn over a place on the page.
  covers(cam, r) {
    const B = this.boxes, { W, H } = this; for (let k = 0; k < this.solid; k += 24) {
      let x0 = Infinity, x1 = -Infinity, y0 = Infinity, y1 = -Infinity; for (let j = k; j < k + 24; j += 3) { project(cam.vp, B[j], B[j + 1], B[j + 2]); const x = (px * 0.5 + 0.5) * W, y = (0.5 - py * 0.5) * H; x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); }
      if (x0 < r.right + 10 && x1 > r.left - 10 && y0 < r.bottom + 6 && y1 > r.top - 6) return true;
    } return false;
  }
  aim(dt) {
    const was = this.cam?.vp; if (this.film) this.cam = this.film.cam; else this.roam(dt);      // the walk has the camera: film.js
    // How far that takes the picture. While it is turned, or on its way, you see every picture the display can show (rhythm.js); an engine that only runs is blurred as it moves.
    this.gone = 0; if (was) for (let k = 0; k < 16; k++) this.gone = Math.max(this.gone, Math.abs(this.cam.vp[k] - was[k])); this.lively = this.gone > 0.5 * dt || (this.explode > 0 && this.explode < 1) || this.film?.busy ? 0.3 : Math.max(0, this.lively - dt);
  }
  roam(dt) {
    if (!this.boxes) this.collect(); if (!this.want) this.solve(); const w = this.want, n = this.now ||= { ...w, lens: 1 }, q = ease(dt, 4.2), t = this.turn, far = mix(n.lens * n.dist, w.dist, q); for (const k in w) n[k] = mix(n[k], w[k], q);
    n.lens = far / n.dist;                                                       // how much wider it sees than FOV. Eased this way, the engine only grows or only shrinks
    if (this.back) { const s = this.back; s.t = Math.min(1, s.t + dt * 1.6); const f = smooth(s.t); t.yaw = mix(s.yaw, 0, f); t.pitch = mix(s.pitch, 0, f); t.zoom = t.to = mix(s.zoom, 1, f); if (s.t >= 1) this.back = null; }
    if (this.spin) { t.yaw += this.spin * dt; this.spin *= Math.exp(-dt * 3.2); if (Math.abs(this.spin) < 0.02) this.spin = 0; }
    t.to = Math.max(t.to, this.closest()); t.zoom = mix(t.zoom, t.to, ease(dt, 14)); for (let k = 0; k < 2; k++) this.lean[k] = mix(this.lean[k], this.calm ? 0 : this.leanTo[k], ease(dt, 5));
    const yaw = n.yaw + t.yaw + this.lean[0], pitch = clamp(n.pitch + t.pitch + this.lean[1], -0.05, 1.45), near = n.fire * smooth((1 - t.zoom) / 0.45), f = this.fire([Math.sin(yaw) * Math.cos(pitch), Math.sin(pitch), Math.cos(yaw) * Math.cos(pitch)]);
    this.cam = camera([mix(n.x, f[0], near), mix(n.y, f[1], near), mix(n.z, f[2], near)], yaw, pitch, n.dist * t.zoom, 2 * Math.atan(Math.tan(FOV / 2) * n.lens), this.W / this.H, [n.sx, n.sy]);
  }

  // ---- the floor ------------------------------------------------------------------------------------------------------
  // The rev counter lies under the engine and always faces you.
  drawFloor(cam, dt, flags, snap, pace) {
    const x = this.floor, { W, H, rpm, spec, lit } = this, { radius: R, x: mx, z: mz, low } = this.now, vp = cam.vp, turned = Math.atan2(cam.right[2], cam.right[0]); let X = 0, Y = 0;
    const ground = (gx, gz) => { project(vp, gx, low, gz); X = (px * 0.5 + 0.5) * W; Y = (0.5 - py * 0.5) * H; }, at = (r, a) => ground(mx + Math.cos(turned + a) * r, mz + Math.sin(turned + a) * r);      // 0: screen right, 90 degrees: toward you
    // light from the engine pooling on the floor. Close up, its near side would come behind you, and the dial's too. Both fade before that
    at(R, 0); const xr = X; at(R, Math.PI); const half = Math.abs(xr - X) / 2, rad = half * 1.32; at(0, 0); const depth = pw, ahead = clamp((depth - R * RIM * Math.hypot(cam.back[0], cam.back[2]) - 0.25) * 2), g = this.glow * 0.35 + this.heat * 0.28, dial = this.film ? this.film.dial : 1, on = (0.45 + 0.55 * lit) * ahead * dial;
    if (ahead) x.pool(X, Y, rad, rad * Math.max(0.30, Math.abs(cam.back[1]) * 0.95), rgba(70 + 150 * g, 80 + 40 * g, 86 - 30 * g, (0.24 + g * 0.36) * on), rgba(50 + 90 * g, 60 + 10 * g, 66, (0.12 + g * 0.10) * on), 0);

    // The road under a moving car. Its marks are drawn as long as the way they have come since the last picture, and that much fainter.
    const gap = 2.6, v = snap ? snap[S.kmh] / 3.6 * pace * 2.4 : 0, fast = clamp(v / 24), way = (this.lamp && pace >= 0.3 ? follow(v, 3, 1.7) : v) * dt, l = 0.35 + 1.1 * fast, m = Math.min(l, way), far = clamp(way / gap), tail = mix(0.15, 1, far), whole = way >= gap, long = whole ? 6 * gap : l + way; this.road = (this.road + way) % (6 * gap);
    if (fast > 0.01 && !this.secret && !this.calm) for (let lane = -5; lane <= 5; lane++) for (let k = 0; k < (whole ? 1 : 6); k++) {
      if (!lane) continue; const z = lane * 0.62 + (lane > 0 ? -0.1 : 0.1), wide = 0.016 + 0.004 * Math.abs(lane), x1 = whole ? mx + 3 * gap : (this.road + k * gap + lane * 1.37 + 60 * gap) % (6 * gap) - 3 * gap + mx + l, x0 = x1 - long; let n = 0, clear = true;
      const put = (q, a) => { ground(q, z - wide); if (pw < 0.4) clear = false; P[n * 2] = X; P[n * 2 + 1] = Y; ground(q, z + wide); if (pw < 0.4) clear = false; Q[n * 2] = X; Q[n * 2 + 1] = Y; C[n++] = rgba(212, 218, 219, 0.34 * fast * Math.exp(-((q - mx) ** 2 + z * z) / 11) * a); };
      const run = (a, b, s, t) => { const N = Math.ceil((b - a) / 0.9); for (let j = 1; j <= N; j++) { const u = j / N, q = mix(a, b, u); put(q, mix(s, t, u) * mix(tail, 1, (q - x0) / long)); } };        // from a to b, as bright as s there and t here
      if (whole) { put(x0, l / gap); run(x0, x1, l / gap, l / gap); } else { const e = m / Math.max(way, 1e-6), soft = way > 0.02; put(x0, soft ? 0 : tail); if (soft) run(x0, x0 + m, 0, e); run(x0 + (soft ? m : 0), x1 - (soft ? m : 0), e, e); if (soft) run(x1 - m, x1, e, 0); } if (clear) x.band(P, Q, C, n);
    }
    const show = this.secret ? 0 : clamp(1.4 - this.explode * 2.4) * ahead * dial; if (show <= 0) return;                                // it leaves while the engine is taken apart

    const a0 = 206 * RAD, a1 = -26 * RAD, red = this.redline || spec.redline, top = this.top = niceTop(red), f = clamp(rpm / top, 0, 1.02), dim = (0.72 + 0.28 * lit) * show, lim = flags & FLAG.limiter, ang = (t) => a0 + (a1 - a0) * t;
    const arc = (r0, r1, f0, f1, color) => { const n = clamp(Math.ceil(Math.abs(f1 - f0) * 90), 2, 94); for (let k = 0; k <= n; k++) { const t = mix(f0, f1, k / n), a = ang(t); at(r0, a); P[k * 2] = X; P[k * 2 + 1] = Y; at(r1, a); Q[k * 2] = X; Q[k * 2 + 1] = Y; C[k] = color(t); } x.band(P, Q, C, n + 1); };
    const gray = rgba(150, 170, 176, 0.13 * show), late = rgba(214, 66, 34, 0.55 * dim); arc(R * 0.955, R, 0, 1, () => gray); arc(R * 0.955, R, red / top, 1, () => late);
    if (f > 0.002) arc(R * 0.955, R, 0, f, (t) => { const u = t * top / red; return tint(heatOf(lim ? 0.95 : 0.24 + 0.68 * u ** 1.4), Math.min(1, 0.55 + 0.45 * u) * show); });
    const step = top > 12000 ? 2000 : top <= 2600 ? 250 : top <= 5000 ? 500 : 1000, minor = step / 5, every = half < 26 ? 4 : half < 48 ? 2 : 1, hotLine = rgba(226, 84, 44, 0.95 * dim), past = fade(CHALK, 0.95 * show), next = rgba(168, 182, 186, 0.5 * show);
    for (let j = 0; j * minor <= top + 1; j++) {
      const r = j * minor, a = ang(r / top), major = j % 5 === 0, hot = r >= red - 1, was = r <= rpm, c = hot ? hotLine : was ? past : next; at(R * 1.025, a); const x0 = X, y0 = Y; at(R * (major ? 1.10 : 1.06), a); x.line(x0, y0, X, Y, major ? 2 : 1, c);
      if (!major || j / 5 % every) continue;                                      // its number stands just past the line, by its own size, so the two never touch however small or flat the dial is. On a very small one only some have a number
      const l = Math.hypot(X - x0, Y - y0) || 1, dx = (X - x0) / l, dy = (Y - y0) / l, says = String(top <= 5000 ? r : r / 1000), size = clamp(6 + half * 0.066, 10, 30) * depth / Math.max(pw, 0.2), far = 3 + half * (0.016 + 0.024 * Math.abs(dx)) + size * (Math.abs(dx) * says.length * 0.22 + Math.abs(dy) * 0.36);
      x.number(says, X + dx * far, Y + dy * far, size, hot ? rgba(232, 92, 50, dim) : was ? fade(CHALK, show) : rgba(168, 182, 186, 0.75 * show));
    }
    // the needle: a beam across the floor
    const a = ang(f), h = tint(heatOf(lim ? 1 : 0.5 + 0.45 * (rpm / red)), show); at(R * 0.42, a); const nx = X, ny = Y; at(R * 1.08, a); x.line(nx, ny, X, Y, 9, 0, fade(h, 0.20)); x.line(nx, ny, X, Y, 2.6, 0, h);
    if (snap && spec.camRpm) { const t = ang(spec.camRpm / top); at(R * 0.93, t); const cx = X, cy = Y; at(R * 0.88, t); x.line(cx, cy, X, Y, 3, flags & FLAG.cam2 ? rgba(143, 204, 230, show) : rgba(143, 195, 217, 0.45 * show)); }
  }

  // Sparks from the tips, and heat creeping in from the edges of the screen when the engine is near its limit.
  drawOver(cam, dt, flags) {
    const { W, H, over: x, sparks: s, now, area: a } = this; let n = 0;
    // Zoomed in, the engine runs on behind the words and the instruments. There it fades into the floor, or they couldn't be read on it.
    const dark = x.flat ? 0 : this.film ? 0.94 : 0.84 * this.reveal * smooth((0.9 - this.turn.zoom) / 0.4);
    if (dark > 0.01) { const c = rgba(15, 19, 21, dark), y = a.y + a.h, y0 = Math.max(0, a.y - 44), y1 = Math.min(H, y + 40); x.quad(0, 0, W, 0, W, y0, 0, y0, c, c, c, c); x.quad(0, y0, W, y0, W, a.y + 36, 0, a.y + 36, c, c, 0, 0); x.quad(0, y - 52, W, y - 52, W, y1, 0, y1, 0, 0, c, c); x.quad(0, y1, W, y1, W, H, 0, H, c, c, c, c);
      if (this.film) for (const [e, d] of [[a.x, 1], [a.x + a.w, -1]]) { const far = d > 0 ? 0 : W, i = e + d * 30, o = e - d * 6; if ((e - far) * d < 8) continue; x.quad(far, 0, o, 0, o, H, far, H, c, c, c, c); x.quad(o, 0, i, 0, i, H, o, H, c, 0, 0, c); } }      // beside it as well, in the walk
    for (const q of s) {
      q.life -= dt * 1.5; if (q.life <= 0) continue; s[n++] = q; const k = Math.exp(-dt * 1.7); q.u *= k; q.v = q.v * k - 2.6 * dt; q.w *= k; q.x += q.u * dt; q.y += q.v * dt; q.z += q.w * dt; if (q.y < now.low) { q.y = now.low; q.v *= -0.35; }
      project(cam.vp, q.x, q.y, q.z); if (pw < 0.3) continue; const ax = (px * 0.5 + 0.5) * W, ay = (0.5 - py * 0.5) * H; project(cam.vp, q.x - q.u * 0.022, q.y - q.v * 0.022, q.z - q.w * 0.022); if (pw < 0.3) continue; const l = clamp(q.life * 2.2); x.line((px * 0.5 + 0.5) * W, (0.5 - py * 0.5) * H, ax, ay, 1.9, 0, tint(heatOf(q.heat * (0.55 + 0.45 * l)), l * this.reveal));
    }
    s.length = n; if (this.calm || this.secret) return;
    const red = this.redline || this.spec.redline, near = smooth((this.rpm / Math.max(1, red) - 0.86) / 0.14), k = clamp(near * 0.40 + (flags & FLAG.limiter ? 0.30 : 0) + this.flare * 0.30); this.edge = mix(this.edge || 0, k, ease(dt, 16)); if (this.edge < 0.01) return;
    const e = this.edge, d = Math.min(W, H) * (0.07 + 0.09 * e), c = tint(heatOf(0.40 + 0.24 * e), e * 0.40), m = fade(c, 0.30), D = d * 0.3;
    x.quad(0, 0, 0, H, D, H, D, 0, c, c, m, m); x.quad(D, 0, D, H, d, H, d, 0, m, m, 0, 0); x.quad(W, 0, W, H, W - D, H, W - D, 0, c, c, m, m); x.quad(W - D, 0, W - D, H, W - d, H, W - d, 0, m, m, 0, 0); x.quad(0, H, W, H, W, H - D, 0, H - D, c, c, m, m); x.quad(0, H - D, W, H - D, W, H - d, 0, H - d, m, m, 0, 0);
  }

  // Too many pictures come late (rhythm.js): draw on a coarser canvas, which the browser smooths. A level that turned out too much is not tried again for a while, and then for longer.
  // Where fewer pixels don't help, something else holds the rate back, like a laptop saving its battery. Then the detail comes back.
  lighter() {
    if (this.fixed || this.deaf > 0) return; const was = this.tried ||= { fps: this.fps, level: this.level }, last = LEVELS.length - 1;
    if (this.level > was.level + 1 && this.fps < was.fps * 1.12) { this.level = was.level; this.tried = null; this.deaf = this.shut; this.shut *= 2; }
    else if (this.level < last) { this.ceiling = this.level; this.level = Math.min(last, this.level + (this.fps < 40 ? 2 : 1)); this.wait = this.hold; this.hold = Math.min(600, this.hold * 2); }
    this.frames = this.slowOnes = this.time = 0;
  }
  // How many pictures a second, and more detail again after a second without a late one.
  measure(dt) {
    this.frames++; this.time += dt; if (dt > 0.0225) this.slowOnes++; this.wait = Math.max(0, this.wait - dt); this.deaf = Math.max(0, this.deaf - dt); if (this.frames < 60 && this.time < 1.4) return;
    if (this.slowOnes < 2) { this.tried = null; if (this.level && (this.level - 1 > this.ceiling || !this.wait)) this.level--; } this.fps = this.frames / this.time; this.frames = this.slowOnes = this.time = 0;
  }
}
const NOTHING = new Float32Array(0), P = new Float32Array(200), Q = new Float32Array(200), C = new Uint32Array(100);       // rows of points and their colors, used again for every band
