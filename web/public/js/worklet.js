// Runs the simulation. The same file works as an audio worklet (normal) and as a plain worker
// (on http:// addresses, where browsers switch worklets off). Parameter numbers match core/bridge.cpp.
const SNAP = 1404, INSIDE = 2168, WATCH = 17;

class Sim {
  constructor(bytes, post) {
    this.post = post;
    const mod = new WebAssembly.Module(bytes);
    const need = {};
    for (const i of WebAssembly.Module.imports(mod)) (need[i.module] ||= {})[i.name] = () => 52;
    this.x = new WebAssembly.Instance(mod, need).exports;
    if (this.x._initialize) this.x._initialize();
    this.ready = false; this.recording = false; this.count = 0; this.busy = 0; this.late = 0; this.tape = [];
  }
  on(m) {
    const x = this.x;
    if (m.select) {
      const { index, levels, set, start } = m.select;
      x.fo_select(index, ...levels);
      this.ready = true;
      this.apply(set);
      if (start === 'warm') x.fo_start(1); else if (start === 'cold') x.fo_start(0);
    }
    if (m.set) this.apply(m.set);
    if (!this.ready) return;
    if (m.shift) x.fo_shift(m.shift);
    if (m.neutral) x.fo_neutral();
    if (m.ignition) x.fo_ignition();
    if (m.start) x.fo_start(0);
    if (m.warm) x.fo_start(1);
    if (m.record !== undefined) { this.recording = m.record; if (!m.record) { this.flush(); this.post({ recorded: true }); } }
  }
  apply(set) {
    let parts = false, tune = false;
    for (const k in set) { const id = +k; if (id === WATCH) this.watch = !!set[k]; this.x.fo_set(id, set[k]); if (id >= 40) tune = true; else if (id >= 20) parts = true; }
    if (this.ready) { if (parts) this.x.fo_fit(); if (tune) this.x.fo_retune(); }
  }
  render(n) {
    const p = this.x.fo_render(n);
    if (!this.mem || this.mem.buffer !== this.x.memory.buffer) this.mem = new Float32Array(this.x.memory.buffer);
    const a = this.mem.subarray(p >> 2, (p >> 2) + n * 2);
    if (this.recording) { this.tape.push(a.slice()); if (this.tape.length >= 64) this.flush(); }
    return a;
  }
  flush() {
    if (!this.tape.length) return;
    let n = 0; for (const t of this.tape) n += t.length;
    const all = new Float32Array(n); n = 0; for (const t of this.tape) { all.set(t, n); n += t.length; }
    this.tape = []; this.post({ tape: all }, [all.buffer]);
  }
  snapshot(load) {
    const p = this.x.fo_snapshot(); const s = new Float32Array(this.x.memory.buffer, p, SNAP).slice(); s[28] = load;
    if (!this.watch) return this.post({ snap: s }, [s.buffer]);
    const inside = new Float32Array(this.x.memory.buffer, this.x.fo_inside(), INSIDE).slice(); this.post({ snap: s, inside }, [s.buffer, inside.buffer]);
  }
}

// For a browser that insists on another rate than the simulation's 48 kHz: reads between its samples, on a curve through the four around each place. Without it everything would sound lower.
class Rate {
  constructor(from, to, make) { this.step = from / to; this.make = make; this.a = new Float32Array(0); this.at = 1; }
  read(n) {
    const last = Math.floor(this.at + (n - 1) * this.step) + 3;
    while (this.a.length / 2 < last) { const x = this.make(128), b = new Float32Array(this.a.length + x.length); b.set(this.a); b.set(x, this.a.length); this.a = b; }
    const o = new Float32Array(n * 2), a = this.a;
    for (let i = 0; i < n; i++) {
      const p = this.at + i * this.step, k = Math.floor(p), f = p - k;
      for (let c = 0; c < 2; c++) { const y = (j) => a[(k + j) * 2 + c], u = y(-1), v = y(0), w = y(1), z = y(2); o[2 * i + c] = v + 0.5 * f * (w - u + f * (2 * u - 5 * v + 4 * w - z + f * (3 * (v - w) + z - u))); }
    }
    this.at += n * this.step; const gone = Math.floor(this.at) - 1; this.a = a.slice(gone * 2); this.at -= gone; return o;
  }
}

if (typeof registerProcessor === 'function') {
  registerProcessor('manifold', class extends AudioWorkletProcessor {
    constructor(o) {
      super();
      try { this.sim = new Sim(o.processorOptions.wasm, (m, t) => this.port.postMessage(m, t)); this.port.postMessage({ ready: true }); }
      catch (e) { this.port.postMessage({ error: String(e && e.message || e) }); }
      this.port.onmessage = (e) => { if (e.data.stop) this.stop = true; else if (this.sim) this.sim.on(e.data); };
      if (sampleRate !== 48000 && this.sim) this.rate = new Rate(48000, sampleRate, (n) => this.sim.render(n));
      this.n = 0; this.spent = 0; this.clock = typeof performance !== 'undefined' ? () => performance.now() : () => Date.now();
      this.span = 0; this.t0 = 0; this.load = 0;
    }
    process(_, outs) {
      if (this.stop) return false;
      const L = outs[0][0], R = outs[0][1] || L, n = L.length;
      if (this.sim && this.sim.ready) {
        const a = this.clock(), x = this.rate ? this.rate.read(n) : this.sim.render(n);
        for (let i = 0; i < n; i++) { L[i] = x[2 * i]; R[i] = x[2 * i + 1]; }
        this.spent += this.clock() - a; this.span += n;
        // Averaged over a second, because some browsers only give this clock whole milliseconds.
        if (this.span >= sampleRate) { this.load = this.spent / (this.span / sampleRate * 1000); this.spent = 0; this.span = 0; }
      }
      this.n += n;
      if (this.n >= 750) { this.n = 0; if (this.sim && this.sim.ready) this.sim.snapshot(this.load); }
      return true;
    }
  });
} else {
  let sim; const CHUNK = 1024;
  onmessage = (e) => {
    const m = e.data;
    if (m.wasm) { try { sim = new Sim(m.wasm, (d, t) => postMessage(d, t)); postMessage({ ready: true }); } catch (err) { postMessage({ error: String(err) }); } return; }
    if (m.pull) {
      if (!sim || !sim.ready) return;
      const a = performance.now(), out = new Float32Array(CHUNK * 2);
      for (let i = 0; i < CHUNK; i += 128) out.set(sim.render(128), i * 2);
      const load = (performance.now() - a) / (CHUNK / 48);
      postMessage({ chunk: out }, [out.buffer]); sim.snapshot(load);
      return;
    }
    if (sim) sim.on(m);
  };
}
