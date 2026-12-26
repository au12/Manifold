// The sound: starts the simulation next to the audio hardware and talks to it.
import { trace } from './debug.js';

export const P = { throttle: 0, brake: 1, clutch: 2, volume: 3, mic: 4, pace: 5, tunnel: 6, automatic: 7, traction: 8, driver: 9, hold: 16, watch: 17, alone: 18 };
export const PARTS = { manifold: 20, cat: 21, mid: 22, muffler: 23, exit: 24, valve: 25, metal: 26, pipe: 27, tip: 28, intake: 29 };
export const TUNE = { idle: 40, redline: 41, boost: 42, spool: 43, whistle: 44, crackle: 45, popLoud: 46, popSharp: 47, popWindow: 48, popFrom: 49, brap: 50,
  launch: 51, lope: 52, flywheel: 53, finalDrive: 54, bov: 55, antiLag: 56, softLimit: 57, fuelCut: 58, water: 59 };
export const numbers = (map, obj) => { const o = {}; for (const k in obj) if (k in map) o[map[k]] = Number(obj[k]); return o; };

// A copy of the simulation that makes no sound: it says which pipes a build has before the engine was ever started, and draws the tour.
export async function bench(bytes) {
  const mod = await WebAssembly.compile(bytes), need = {}; for (const i of WebAssembly.Module.imports(mod)) (need[i.module] ||= {})[i.name] = () => 52; const x = (await WebAssembly.instantiate(mod, need)).exports; x._initialize?.();
  return Object.assign((index, engine, build) => { x.fo_select(index, ...engine.levels); const set = numbers(PARTS, build.parts); for (const k in set) x.fo_set(+k, set[k]); x.fo_fit(); return new Float32Array(x.memory.buffer, x.fo_snapshot(), S.pipe).slice(); }, { core: x });
}

export class Sound {
  constructor() { this.snap = null; this.mode = 'off'; this.sent = {}; this.onSnap = null; this.tape = null; this.gaps = 0; }

  // Must be called from a tap or key press: browsers keep pages silent until then.
  async start(wasm) {
    if (this.ctx) return this.resume();
    if (navigator.audioSession) { try { navigator.audioSession.type = 'playback'; } catch { /* older Safari */ } }   // plays with the iPhone's ring switch off
    const AC = window.AudioContext || window.webkitAudioContext;
    // A phone moves work between slow and fast cores, and a big engine on a slow one comes late now and then: there the browser holds 80 ms ready, or it would crackle. Without https the sound comes in chunks that are made ahead anyway.
    const latencyHint = window.isSecureContext && matchMedia('(pointer: coarse)').matches ? 0.08 : 'interactive';
    try { this.ctx = new AC({ sampleRate: 48000, latencyHint }); } catch { this.ctx = new AC(); }
    this.ctx.resume();
    this.gain = this.ctx.createGain(); this.scope = this.ctx.createAnalyser(); this.scope.fftSize = 8192; this.scope.smoothingTimeConstant = 0.55;
    this.gain.connect(this.scope); this.scope.connect(this.ctx.destination);
    await new Promise((ok, no) => {
      const hear = (e) => {
        const m = e.data;
        if (m.snap) { this.snap = m.snap; this.onSnap?.(m.snap); if (m.inside) this.onInside?.(m.inside); }
        else if (m.tape) this.tape?.push(m.tape);
        else if (m.recorded) this.saved?.();
        else if (m.chunk) this.queue(m.chunk);
        else if (m.ready) ok();
        else if (m.error) no(new Error(m.error));
      };
      if (this.ctx.audioWorklet) {
        this.mode = 'worklet';
        this.ctx.audioWorklet.addModule(new URL('./worklet.js', import.meta.url)).then(() => {
          this.node = new AudioWorkletNode(this.ctx, 'manifold', { numberOfInputs: 0, outputChannelCount: [2], processorOptions: { wasm } });
          this.node.onprocessorerror = () => { trace('audio', 'processor stopped', 'error'); this.onDead?.(); };
          this.node.port.onmessage = hear; this.port = this.node.port; this.node.connect(this.gain);
        }).catch(no);
      } else {
        this.mode = 'worker';
        this.port = new Worker(new URL('./worklet.js', import.meta.url)); this.port.onmessage = hear; this.port.onerror = (e) => { no(new Error(e.message)); if (this.going) { this.going = false; trace('audio', 'worker stopped', 'error'); this.onDead?.(); } };
        this.port.postMessage({ wasm });
      }
    });
    this.ctx.onstatechange = () => trace('audio', 'state', this.ctx.state);
    this.going = true; trace('audio', 'started', `${this.mode}, ${this.ctx.sampleRate} Hz`);
  }
  resume() { if (this.ctx && this.ctx.state !== 'running') return this.ctx.resume(); }
  get running() { return !!this.port; }

  // The fallback for http:// pages: chunks made in a worker, played one after another.
  pump() {
    if (this.mode !== 'worker' || this.pumping) return;
    this.pumping = true; this.at = 0; this.asked = 0;
    this.timer = setInterval(() => this.ask(), 12); this.ask();
  }
  ask() {
    const ahead = Math.max(0, this.at - this.ctx.currentTime) + this.asked * 1024 / 48000;
    if (ahead < 0.09 && this.asked < 5) { this.asked++; this.port.postMessage({ pull: true }); }
  }
  queue(x) {
    this.asked = Math.max(0, this.asked - 1);
    const n = x.length / 2, b = this.ctx.createBuffer(2, n, 48000), L = b.getChannelData(0), R = b.getChannelData(1);
    for (let i = 0; i < n; i++) { L[i] = x[2 * i]; R[i] = x[2 * i + 1]; }
    const s = this.ctx.createBufferSource(); s.buffer = b; s.connect(this.gain);
    const now = this.ctx.currentTime; if (this.at < now + 0.005) { if (this.at) this.gaps++; this.at = now + 0.045; }
    s.start(this.at); this.at += n / 48000; this.ask();
  }

  send(m) { this.port?.postMessage(m); }
  set(name, value) { if (this.sent[name] === value) return; this.sent[name] = value; this.send({ set: { [P[name]]: Number(value) } }); }
  select(index, engine, build, start) {
    this.send({ select: { index, levels: engine.levels, start, set: { ...numbers(PARTS, build.parts), ...numbers(TUNE, build.tune) } } });
    this.sent.throttle = this.sent.brake = this.sent.clutch = 0;
    this.pump();
  }
  parts(p) { this.send({ set: numbers(PARTS, p) }); }
  tune(t) { this.send({ set: numbers(TUNE, t) }); }

  record() { this.tape = []; this.send({ record: true }); }
  async stopRecording() {
    await new Promise((ok) => { this.saved = ok; this.send({ record: false }); setTimeout(ok, 1500); });
    const t = this.tape || []; this.tape = null; return wav(t);
  }
}

function wav(chunks) {
  let n = 0; for (const c of chunks) n += c.length;
  const b = new DataView(new ArrayBuffer(44 + n * 2)); const s = (o, t) => { for (let i = 0; i < t.length; i++) b.setUint8(o + i, t.charCodeAt(i)); };
  s(0, 'RIFF'); b.setUint32(4, 36 + n * 2, true); s(8, 'WAVEfmt '); b.setUint32(16, 16, true); b.setUint16(20, 1, true); b.setUint16(22, 2, true);
  b.setUint32(24, 48000, true); b.setUint32(28, 192000, true); b.setUint16(32, 4, true); b.setUint16(34, 16, true); s(36, 'data'); b.setUint32(40, n * 2, true);
  let o = 44; for (const c of chunks) for (const x of c) { b.setInt16(o, Math.max(-1, Math.min(1, x)) * 32767, true); o += 2; }
  return new Blob([b], { type: 'audio/wav' });
}

// Named places in a snapshot, see fo_snapshot().
export const S = { rpm: 0, throttle: 1, pedal: 2, brake: 3, clutch: 4, map: 5, boost: 6, kmh: 7, kw: 8, nm: 9, slip: 10, g: 11, gear: 12, flags: 13, valve: 14, egt: 15,
  crank: 16, cycle: 17, seconds: 18, carX: 19, distance: 20, doppler: 21, cyls: 22, headers: 23, banks: 24, sections: 25, cross: 26, events: 27, load: 28, heat: 29, spool: 30, redline: 31,
  cyl: 32, header: 96, section: 224, pipe: 272, pv: 368, event: 548, intake: 644, vent: 708, spark: 709, bag: 710, lips: 711, wheel: 744, pulley: 745, propped: 746, gas: 752, notes: 864 };
export const FLAG = { running: 1, limiter: 2, shifting: 4, slipping: 8, traction: 16, launch: 32, automatic: 64, tc: 128, cam2: 256, tooFast: 512, tunnel: 1024, cranking: 2048 };
