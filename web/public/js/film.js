// The engine while the walk is on: where the camera flies, which parts leave and which come apart. core/shots.hpp says what each page wants; here everything only
// ever glides toward it, from where it is and with the speed it has. So a page can be left in the middle of a flight, in any direction, and nothing jumps.
// The phone apps do the same in apps/phone/film.hpp. Change both together.
import { S } from './audio.js';
import { camera } from './gl.js';
import { stockBuild } from './state.js';
import { RAD, clamp, cross, dot, mad, mix, norm } from './math.js';

const TURN = Math.PI * 2, TAN = Math.tan(13.5 * RAD), AWAY = 20, SNAP = 1404;            // AWAY: how many bores a part has gone when it need not be drawn any more
const [AT, YAW, PITCH, SECS, ORBIT, NEAR, WIDE, TALL, ASIDE, EXPLODE, OPEN, GLASS, DIAL, KEEP, FIT, CHAPTER, WAYS, AFTER, FLAP, TAG] = Array(20).keys(), N = TAG + 4, WHOLE = 0, PIPES = 1, CYLINDER = 2, TAGS = 4, POINTS = 24;      // the numbers of a Shot
const GROUPS = ['Rest', 'One', 'Train', 'Manifold', 'Down', 'Muffler', 'Filter', 'Air', 'Cover', 'Wheel', 'Core', 'Hot', 'HotWheel', 'Gate', 'Valve', 'Case', 'Lobes', 'Gears', 'Drive', 'Bypass'], BIT = Object.fromEntries(GROUPS.map((g, i) => [g, 1 << i])), ONE = BIT.One, MANIFOLD = BIT.Manifold;
// Where a name stands: the parts that may bear it, the first that this engine has. A number behind it is for a valve: 0 lets in, 1 lets out.
const SPOTS = ['', 'valve 0', 'valve 1', 'piston', 'rod', 'plug', 'crank', 'header log stub', 'cat', 'resonator', 'muffler can', 'compressor drum', 'wheel', 'core', 'turbine', 'hotwheel', 'shaft', 'actuator', 'diverter blowoff', 'throttle', 'plenum', 'charge', 'filter airbox', 'lobe', 'gear', 'snout', 'disc bypass', 'blower', 'belt', 'impeller', 'inport', 'outport', 'chamberpipe'].map((t) => { const [a, b] = t.split(' '); return b >= '0' && b <= '1' ? { names: [a], e: +b } : { names: t.split(' ') }; });
const SOLID = new Set(['compressor', 'core', 'turbine', 'blower', 'lobe', 'muffler', 'can', 'cat', 'resonator', 'crank', 'piston', 'flywheel', 'plenum', 'airbox', 'log']);      // what hides a name when it stands before it

// Three equal lags in a row: it starts softly, arrives softly and never overshoots from rest, and place, speed and pull run on when the goal changes. 98% of the way after 7.5 / w seconds.
class Glide {
  constructor(x = 0) { this.set(x); }
  set(x) { this.a = this.x = x; this.v = 0; }
  to(goal, w, dt) { const e = Math.exp(-w * dt); this.a = goal + (this.a - goal) * e; const d = this.x - this.a, q = (this.v + w * d) * dt; this.x = this.a + (d + q) * e; this.v = (this.v - w * q) * e; return this.x; }
}

export class Film {
  constructor(app) { this.app = app; this.on = false; this.shot = new Float64Array(N); }
  get able() { return !this.app.stage.r.none; }

  // Borrows the stage. Whatever is changed here is given back in close(). Without WebGL there is only the rev counter to draw, and it would stay behind the words, so it is wiped away.
  open(tour) {
    const a = this.app, st = a.stage; if (this.on) return; if (!this.able) { st.r.wipe(); st.shown = new Float32Array(0); return; } this.on = true; this.tour = tour; this.have = { engine: a.engine, build: a.stock || a.build, off: false }; this.want = null; this.view = st.view; const t = st.turn; this.hand = st.back ? { yaw: 0, pitch: 0, zoom: 1, to: 1 } : { yaw: t.yaw, pitch: t.pitch, zoom: t.to, to: t.to }; this.start(st);
    a.area = () => this.area; st.film = this; st.view = 'engine'; st.words = null; st.lamp = false; st.back = null; st.spin = 0; Object.assign(st.turn, { yaw: 0, pitch: 0, zoom: 1, to: 1 }); st.boxes = null; st.reveal = 0;
  }
  start(st) { this.c = {}; for (const k of ['x', 'y', 'z', 'yaw', 'pitch', 'roll', 'far', 'sx', 'sy', 'low', 'radius', 'dial', 'explode', 'open', 'turnYaw', 'turnPitch', 'zoom']) this.c[k] = new Glide(); this.gone = GROUPS.map(() => new Glide()); this.slip = new Glide(); this.fresh = true; this.via = this.since = this.shade = 0; this.page = -1; this.key = this.chapter = null; this.drawn = [0, 0, 1]; this.model = null; this.area = this.area || { x: 0, y: 0, w: st.W, h: st.H }; this.swap = 0; this.glass = 0; this.speed = 9; }
  close() {
    if (!this.on) return; const a = this.app, st = a.stage, c = this.c, n = st.now; this.on = false; st.film = st.pointed = null; st.view = this.view; a.area = null; st.reveal = 1; st.revealTo = 1;
    for (const it of st.model?.items || []) { if (it.off) it.hide = false; it.off = false; it.go = null; } a.applySettings();
    const { engine, build, off } = this.have, now = a.stock || a.build; if (engine !== a.engine || off || JSON.stringify(build.parts) !== JSON.stringify(now.parts)) a.show(); else a.tuned(now);
    // From here the stage's own camera flies home, to where a person had turned the engine and how near they were. It needs a number for everything it steers by (fire and bore too), or it is lost for good.
    const t = Object.assign(st.turn, this.hand), yaw = c.yaw.x + c.turnYaw.x - t.yaw; if (n && st.model && !this.fresh && engine === a.engine) { Object.assign(n, { x: c.x.x, y: c.y.x, z: c.z.x, yaw: yaw - TURN * Math.round(yaw / TURN), pitch: clamp(c.pitch.x + c.turnPitch.x - t.pitch, -0.95, 1.45), dist: Math.exp(c.far.x + c.zoom.x) / t.zoom, sx: c.sx.x, sy: c.sy.x, low: c.low.x, radius: c.radius.x, fire: 0, bore: 0, lens: 1 }); } else st.now = null; st.boxes = st.want = null; this.tour = this.model = null;
  }
  // The engine a page is about, with these parts. off: without its muffler, which slides off its pipe first. The change is made in frame(), where nobody sees it.
  load(engine, build, off = Number(build.parts?.muffler) === 3) { const stock = stockBuild(engine); this.want = { engine, build: { parts: { ...stock.parts, ...build.parts }, tune: { ...stock.tune, ...build.tune } }, off }; }

  drag(dx, dy) { if (this.on) { this.drawn[0] = clamp(this.drawn[0] - dx * 0.007, -3.1, 3.1); this.drawn[1] = clamp(this.drawn[1] + dy * 0.005, -0.7, 0.9); } }
  pinch(k) { if (this.on) this.drawn[2] = clamp(this.drawn[2] / k, 0.55, 1.6); }

  // One picture. told: Show::Step.
  frame(dt, told, page) {
    const a = this.app, x = a.core, tour = this.tour; if (!this.on) return; const st = a.stage, places = x.fo_show_places(), at = x.fo_show_film(); this.shot.set(new Float64Array(x.memory.buffer, at, N)); const v = this.shot;
    if (this.page !== page) { this.page = page; this.since = 0; this.drawn = [0, 0, 1]; } this.since += dt;
    this.place(told); this.change(dt); const own = !!x.fo_show_quiet(), snapAt = own && x.fo_show_snapshot(), mine = this.have.engine === tour.engine && !this.swap && (own || a.whose === a.engines.indexOf(this.have.engine)), snap = !mine ? null : own ? new Float32Array(x.memory.buffer, snapAt, SNAP) : a.snap;
    this.loose = told[4] < told[0] * 0.5; this.angle = v[AFTER] >= 0 && !this.loose ? this.have.engine.cyl[0].fire + v[AFTER] : null; this.steady = snap && snap[S.rpm] * told[4] > 180; this.calm = !a.settings.shake || matchMedia('(prefers-reduced-motion: reduce)').matches; st.calm = this.calm; st.reveal = st.revealTo = this.shade;
    if (a.rhythm.heavy) st.lighter(); this.cam = this.aim(st, dt); st.frame(dt, snap, told[4], own ? 0 : (performance.now() - a.snapAt) / 1000); this.note(new Float32Array(x.memory.buffer, places, TAGS * 3 + 2 * (POINTS * 2 + 1)), v);
  }
  // The free part of the sheet, on the page. Only when one of them has another size is it measured.
  place(told) {
    const st = this.app.stage, c = this.tour.canvas, key = `${st.W} ${st.H} ${c.clientWidth} ${c.clientHeight}`; if (key !== this.measured) { this.measured = key; const r = c.getBoundingClientRect(); this.sheet = [r.x, r.y]; }
    const [x, y] = this.sheet; st.area = this.area = { x: x + told[7], y: y + told[8], w: Math.max(60, told[9]), h: Math.max(60, told[10]) };
  }
  // Another engine flies apart and fades, and the new one comes together. For another exhaust only the pipes change.
  change(dt) {
    const a = this.app, st = a.stage, w = this.want, h = this.have, quick = this.calm ? 8 : 4; let up = 1; if (!w || w.engine === h.engine) this.swap = 0;      // also when somebody turned back before the other one came: it still has its own news
    if (w && w.engine !== h.engine) { up = 0; this.swap += dt; if (this.shade < 0.02) { this.have = w; this.want = null; this.fit(w); this.start(st); this.page = -2; this.swap = 0; up = 1; } }
    else if (w) { const bare = w.off && !h.off; if (!bare || this.slip.x > 0.97) { const same = JSON.stringify(w.build.parts) === JSON.stringify(h.build.parts); this.have = w; this.want = null; if (!same) this.fit(w, true); a.tuned(w.build); if (!w.off && h.off && !this.calm) { this.slip.set(1); for (const it of st.model.exhaustItems) if (it.part === 'Muffler') it.fresh = 0; } } else if (this.calm) this.slip.set(1); }
    if (this.calm && this.shot[EXPLODE]) up = 0;                                      // without flights it is there in one piece from the start
    if (this.blink) { up = 0; if (this.shade < 0.02) { this.blink = false; this.fresh = true; } } this.shade = clamp(this.shade + (up ? dt : -dt) * quick);
  }
  fit({ engine, build }, same) {
    const a = this.app, s = a.bench?.(a.engines.indexOf(engine), engine, build), pipes = s ? a.pipes(s) : []; if (same) { a.stage.fit(pipes, build.parts, s?.[S.cross], this.calm); } else { a.stage.load3d(engine, pipes, build.parts, s?.[S.cross]); a.tuned(build); }
  }

  // ---- where to stand ------------------------------------------------------------------------------------------------------
  // What a shot wants: the middle of what it is about, and how far away that fills the free space, whatever the engine and the screen. open: with the parts it has pulled this far from each other.
  goal(st, v, open) {
    const m = st.model, { B, D } = m, a = st.area, at = v[AT], g = { x: 0, y: 0, z: 0, yaw: v[YAW], pitch: v[PITCH], roll: 0, far: 0, sx: (a.x + a.w / 2) / st.W * 2 - 1, sy: 1 - (a.y + a.h / 2) / st.H * 2 };
    if (at === CYLINDER && m.place?.length) {                                   // from the end where the exhaust is on the right, with the bore upright, however it stands in the engine
      const c = m.place[0], b = cross(c.ex, c.u), cp = Math.cos(g.pitch), k = [0, 1, 2].map((i) => (b[i] * Math.cos(g.yaw) + c.ex[i] * Math.sin(g.yaw)) * cp + c.u[i] * Math.sin(g.pitch)), right = norm(cross([0, 1, 0], k)), up = cross(k, right);
      g.yaw = Math.atan2(k[0], k[2]); g.pitch = Math.asin(clamp(k[1], -1, 1)); g.roll = Math.atan2(-dot(c.u, right), dot(c.u, up)); [g.x, g.y, g.z] = mad(mad(c.o, c.u, D - B * 0.16), c.ex, B * v[ASIDE]); g.far = Math.max(v[TALL] * B / 2 / (TAN * a.h / st.H), v[WIDE] * B / 2 / (TAN * a.w / st.H));
    } else {
      const box = at > CYLINDER ? this.boxes(m, v[FIT], open) : null, view = st.view, boxes = st.boxes; const free = st.area; if (box) { const w = Math.min(100, a.w * 0.13); st.area = { ...a, x: a.x + w, w: a.w - 2 * w }; } st.pointed = [v[YAW], v[PITCH]];        // with room at the sides for the names
      st.view = box ? 'apart' : at === PIPES ? 'exhaust' : 'engine'; if (box?.length) { st.boxes = box; st.solid = 0; } else st.collect(); st.solve(); const w = st.want; st.pointed = st.want = null; st.area = free; st.view = view; st.boxes = box ? boxes : null;
      Object.assign(g, { x: w.x, y: w.y, z: w.z, yaw: w.yaw, pitch: w.pitch, far: w.dist, sx: w.sx, sy: w.sy }); if (!box) { g.low = w.low; g.radius = w.radius; }
    }
    g.far = Math.log(g.far * v[NEAR]); return g;
  }
  // The corners of the boxes of some groups. Of two turbos only the one on your side counts, and of four the outer one there.
  boxes(m, fit, open) {
    const out = []; for (const it of m.items) {
      if (!(BIT[it.part] & fit) || it.layer === 'glow' || it.layer === 'gas' || (it.bank ?? m.near) !== m.near || it.inner) continue; const b = it.mesh.box, h = it.home, o = it.apart || ZERO; if (b[0] > b[3]) continue;
      for (let c = 0; c < 8; c++) { const x = b[c & 1 ? 3 : 0], y = b[c & 2 ? 4 : 1], z = b[c & 4 ? 5 : 2]; for (let k = 0; k < 3; k++) out.push(h[k] * x + h[4 + k] * y + h[8 + k] * z + h[12 + k] + o[k] * open); }
    } return out;
  }
  aim(st, dt) {
    const v = this.shot, c = this.c, m = st.model, a = st.area;
    // On a page of another size, as when a phone is turned, it starts from the size and the place it had: see size() in stage.js.
    if (this.wide && (this.wide !== st.W || this.tall !== st.H) && !this.fresh) { const by = Math.log(st.H / this.tall); c.far.a += by; c.far.x += by; for (const [k, q] of [['sx', this.wide / st.W], ['sy', this.tall / st.H]]) { c[k].a *= Math.min(1, q); c[k].x *= Math.min(1, q); } } this.wide = st.W; this.tall = st.H;
    if (this.model !== m) { this.model = m; this.key = null; this.back = [0, 0, 1]; }
    // From one chapter to another it draws back over the whole engine first, while that comes together again. Straight there it would fly past nothing.
    if (this.chapter !== v[CHAPTER]) { const far = this.chapter !== null && v[AT] > PIPES && this.at > PIPES; this.via = this.calm || !(far || (this.fresh && v[AT] > PIPES)) ? 0 : this.fresh ? 0.5 : 0.75; if (this.calm && !this.fresh) this.blink = true; this.chapter = v[CHAPTER]; } else if (this.calm && !this.fresh && this.seen !== this.page) this.blink = true;
    this.seen = this.page; if (!this.blink) this.at = v[AT]; if (this.blink && this.g0) return this.look(st);
    let s = v; if (this.via > 0) { this.via -= dt; s = this.over ||= new Float64Array(N); s.set(v); s[AT] = WHOLE; s[YAW] = mix(v[YAW] > 2.4 ? v[YAW] - TURN : v[YAW], 0.62, 0.5); s[PITCH] = 0.24; s[SECS] = 1.7; s[KEEP] = -1; s[OPEN] = 0; s[NEAR] = 1; }
    const key = `${s[AT]} ${s[YAW]} ${s[PITCH]} ${s[NEAR]} ${s[WIDE]} ${s[TALL]} ${s[ASIDE]} ${s[FIT]} ${a.x} ${a.y} ${a.w} ${a.h} ${st.W} ${st.H} ${m.exhaustItems.length} ${st.redline}`;
    if (key !== this.key) { this.key = key; this.g0 = this.goal(st, s, 0); this.g1 = s[AT] > CYLINDER ? this.goal(st, s, 1) : this.g0; const g = this.g0, p = Math.cos(g.pitch); this.back = [Math.sin(g.yaw) * p, Math.sin(g.pitch), Math.cos(g.yaw) * p]; this.turned = 0; }
    const w = 7.5 / s[SECS], cut = this.fresh, to = (k, x, q = w) => (cut ? c[k].set(x) : c[k].to(x, q, dt)), { g0, g1 } = this, o = s[OPEN]; this.turned += this.calm ? 0 : s[ORBIT] * dt;
    const yaw = g0.yaw + this.turned; to('yaw', yaw + TURN * Math.round((c.yaw.a - yaw) / TURN)); to('dial', s[DIAL], w * 1.3); to('open', o, 9); to('explode', s[EXPLODE], 3.6); this.glass = s[GLASS]; for (const k of ['x', 'y', 'z', 'pitch', 'roll', 'far', 'sx', 'sy']) to(k, mix(g0[k], g1[k], o)); for (const k of ['low', 'radius']) if (g0[k] !== undefined) to(k, g0[k]);
    to('turnYaw', this.drawn[0], 12); to('turnPitch', this.drawn[1], 12); to('zoom', Math.log(this.drawn[2]), 12); if (cut) { if (s[AT] === WHOLE && this.page === 0 && !this.calm) c.explode.set(1); this.fresh = this.calm && s[EXPLODE] > 0; }
    this.speed = Math.abs(c.far.v) + Math.abs(c.yaw.v) + Math.abs(c.pitch.v) + Math.abs(c.open.v); this.part(st, s, cut, dt); return this.look(st);
  }
  look(st) { const c = this.c, n = st.now ||= {}; Object.assign(n, { low: c.low.x, radius: c.radius.x, x: c.x.x, y: c.y.x, z: c.z.x, lens: 1, dist: Math.exp(c.far.x) }); return rolled([c.x.x, c.y.x, c.z.x], c.yaw.x + c.turnYaw.x, clamp(c.pitch.x + c.turnPitch.x, -1.4, 1.45), Math.exp(c.far.x + c.zoom.x), st.W / st.H, [c.sx.x, c.sy.x], c.roll.x); }
  get busy() { return this.speed > 0.1 || Math.abs(this.slip.v) > 0.05 || this.gone.some((q) => Math.abs(q.v) > 0.05); }        // a part is on its way: every picture the display can show
  get explode() { return clamp(this.c.explode.x); }
  get opened() { return this.c.open.x; }
  get flap() { return this.shot[FLAP]; }
  get still() { return this.shot[AT] > PIPES; }
  get dial() { return clamp(this.c.dial.x); }

  // Which parts leave: to the side, out of the picture, and away from you. Each has a way of its own, chosen when it sets out, and all of a group go together.
  part(st, s, cut, dt) {
    const m = st.model, B = m.B, keep = s[KEEP], one = s[AT] === CYLINDER, g = this.g0, aim = [g.x, g.y, g.z], b = this.back, slip = this.have.off || (this.want?.off && !this.want.engine.off && this.want.engine === this.have.engine) ? 1 : 0; this.slip.to(slip, 5.5, dt);
    GROUPS.forEach((k, i) => { const q = this.gone[i], to = keep < 0 || keep & (1 << i) ? 0 : 1; if (cut) q.set(to); else q.to(to, to ? 4.2 : 5, dt); });
    for (const it of m.items) {
      const own = s[AT] > CYLINDER && !s[WAYS] ? (it.bank !== undefined && it.bank !== m.near) || it.inner : one && (it.part === 'Manifold' ? it.cyl !== 0 : it.name === 'camshaft' && this.other(m, it)), q = this.gone[own ? 0 : GROUPS.indexOf(it.part)], f = q.x; let off = false; if (f < 0.0005) it.way = null;
      else { if (!it.way) { const x = it.mesh.box, h = it.home, p = [0, 1, 2].map((k) => h[12 + k] + (h[k] * (x[0] + x[3]) + h[4 + k] * (x[1] + x[4]) + h[8 + k] * (x[2] + x[5])) / 2 - aim[k]), deep = dot(p, b); let side = mad(p, b, -deep), l = Math.hypot(...side); if (l < B * 0.1) { side = mad(it.out, b, -dot(it.out, b)); l = Math.hypot(...side); } const far = l < 0.01 ? 0 : 26 * B / l; it.way = mad([side[0] * far, side[1] * far, side[2] * far], b, deep > B ? 0 : -28 * B); } off = f * Math.hypot(...it.way) > AWAY * B; }
      const go = it.go ||= [0, 0, 0]; for (let k = 0; k < 3; k++) go[k] = it.way ? it.way[k] * f : 0; if (it.part === 'Muffler' && this.slip.x > 0.0005) { const d = this.pipe(m), l = this.slip.x * 9 * B; for (let k = 0; k < 3; k++) go[k] += d[k] * l; off ||= this.slip.x > 0.97; } if (it.off && !off) it.hide = false; it.off = off;
    }
  }
  other(m, { mesh: { box: b }, home: h }) { const c = m.place[0], p = [0, 1, 2].map((k) => h[12 + k] + (h[k] * (b[0] + b[3]) + h[4 + k] * (b[1] + b[4]) + h[8 + k] * (b[2] + b[5])) / 2 - c.o[k]); return Math.abs(dot(p, c.ex)) > m.B * 1.3; }       // a camshaft over the other row
  pipe(m) { const t = m.tips[0]; return t ? t.y : [1, 0, 0]; }        // the way a muffler comes off: on along its tailpipe

  // ---- what is drawn over it ------------------------------------------------------------------------------------------------------
  // Where the named parts and the ways of the gas are on the sheet. A name goes when its part has left, is behind another, or is still on its way.
  note(to, v) {
    // Names and specks wait until the last part of the page is there. apart: how far that still has to go.
    const apart = this.gone.reduce((t, q, i) => (v[KEEP] < 0 || v[KEEP] & (1 << i) ? Math.max(t, q.x) : t), 0);
    const st = this.app.stage, m = st.model, { vp, eye } = this.cam, [X, Y] = this.sheet, a = st.area, still = this.via <= 0 && !this.blink && !this.swap && this.speed < 0.3 && apart < 0.012 && this.shade > 0.9, on = (p, k) => { const w = vp[3] * p[0] + vp[7] * p[1] + vp[11] * p[2] + vp[15]; to[k] = ((vp[0] * p[0] + vp[4] * p[1] + vp[8] * p[2] + vp[12]) / w * 0.5 + 0.5) * st.W - X; to[k + 1] = (0.5 - (vp[1] * p[0] + vp[5] * p[1] + vp[9] * p[2] + vp[13]) / w * 0.5) * st.H - Y; return w > 0.1; };
    for (let i = 0; i < TAGS; i++) {
      const spot = SPOTS[v[TAG + i]], list = spot?.names[0] && this.find(m, spot); if (!list) { to.fill(0, i * 3, i * 3 + 3); continue; } const head = list[0].name === 'header' && m.port?.[0], p = head ? mad(head.p, head.d, m.B * 0.3) : middle(list[0]);        // a bent pipe has nothing in its middle
      const seen = on(p, i * 3), x = to[i * 3] + X - a.x, y = to[i * 3 + 1] + Y - a.y; to[i * 3 + 2] = still && seen && x > 0 && y > 0 && x < a.w && y < a.h && !this.behind(m, eye, p, list) ? 1 : 0;
    }
    const bits = v[WAYS], l = m.ways || {}, ways = [bits & 1 && l.air, bits & 4 ? l.loop : bits & 2 ? l.gas : bits & 1 && l.pair]; for (let q = 0; q < 2; q++) { const k = TAGS * 3 + q * (POINTS * 2 + 1), w = ways[q]; to[k + POINTS * 2] = 0; if (!w) continue; let ok = true; for (let j = 0; j < POINTS; j++) ok = on(w[j], k + j * 2) && ok; to[k + POINTS * 2] = ok ? clamp(1.4 - this.speed) * clamp(1 - this.c.open.x * 5) * clamp(1.5 - apart * 80) * this.shade * (this.via > 0 ? 0 : 1) * (q && bits & 4 ? this.flap : 1) : 0; }
  }
  find(m, { names, e }) { const port = names[0] === 'inport' ? m.lets?.[0] : names[0] === 'outport' && m.port?.[0]?.p; if (port) return [{ name: names[0], layer: 'shell', m: FIXED, mesh: { box: [...port, ...port] } }]; for (const n of names) { const l = m.items.filter((it) => it.name === n && !it.off && (it.cyl ?? 0) === 0 && (e === undefined || it.e === e) && (it.bank ?? m.near) === m.near && !it.inner); if (l.length) return l; } return null; }
  // The line from the eye to the part, against the boxes of the parts that nobody can see through.
  behind(m, eye, p, list) {
    const into = list[0].name === 'wheel' && this.back[0] < -0.75;        // you can see a compressor's wheel through its mouth
    for (const it of m.items) {
      if (!SOLID.has(it.name) || (into && it.name === 'compressor') || it.off || it.layer !== 'solid' || list.includes(it) || (list[0].name === 'core' && it.name === 'compressor')) continue; const h = it.m, b = it.mesh.box; let t0 = 0, t1 = 0.985;
      for (let k = 0; k < 3 && t0 < t1; k++) { const x = h[k * 4], y = h[k * 4 + 1], z = h[k * 4 + 2], n = x * x + y * y + z * z, in_ = (q) => ((q[0] - h[12]) * x + (q[1] - h[13]) * y + (q[2] - h[14]) * z) / n, s = in_(eye), d = in_(p) - s, mid = (b[k] + b[k + 3]) / 2, half = (b[k + 3] - b[k]) * 0.43; if (Math.abs(d) < 1e-9) { if (Math.abs(s - mid) > half) t0 = 2; continue; } const u = (mid - half - s) / d, w = (mid + half - s) / d; t0 = Math.max(t0, Math.min(u, w)); t1 = Math.min(t1, Math.max(u, w)); }
      if (t0 < t1) return true;
    } return false;
  }
}
const ZERO = [0, 0, 0], FIXED = [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1];
// The middle of a part where it is now. A belt has nothing there: it is named where it runs round the crankshaft's pulley. And a compressor or a turbine has its wheel there, so they are named at the mouth and at the volute.
function middle({ name, m, mesh: { box: b } }) { const p = [(b[0] + b[3]) / 2, (b[1] + b[4]) / 2, (b[2] + b[5]) / 2]; if (name === 'belt') { p[0] = 0; p[1] = b[1]; } else if (name === 'shaft') p[0] = mix(b[0], b[3], 0.05); else if (name === 'core') p[0] = mix(b[0], b[3], 0.8); else if (name === 'actuator') p[0] = mix(b[0], b[3], 0.2); else if (name === 'compressor') { p[0] = mix(b[0], b[3], 0.6); p[1] = mix(p[1], b[4], 0.34); } else if (name === 'turbine') p[1] = mix(p[1], b[4], 0.75); return [0, 1, 2].map((k) => m[12 + k] + m[k] * p[0] + m[4 + k] * p[1] + m[8 + k] * p[2]); }
// The stage's camera with its head to one side, so that a bore that leans stands upright.
function rolled(p, yaw, pitch, dist, aspect, shift, roll) {
  const c = camera(p, yaw, pitch, dist, 27 * RAD, aspect, shift); if (Math.abs(roll) < 1e-6) return c; const C = Math.cos(roll), D = Math.sin(roll), { vp, right: r, up: u, back: b } = c;
  for (let k = 0; k < 16; k += 4) { const w = vp[k + 3], x = vp[k] - shift[0] * w, y = vp[k + 1] - shift[1] * w; vp[k] = shift[0] * w + x * C + y * D / aspect; vp[k + 1] = shift[1] * w + y * C - x * D * aspect; }
  c.right = [0, 1, 2].map((k) => r[k] * C + u[k] * D); c.up = [0, 1, 2].map((k) => u[k] * C - r[k] * D); c.sun = norm([0, 1, 2].map((k) => b[k] * 0.5 - c.right[k] * 0.75 + c.up[k])); return c;
}
