// The dyno: a second copy of the simulation in the background, held at one speed after another.
let x, cache = {};
onmessage = (e) => {
  const m = e.data;
  if (m.wasm) { const mod = new WebAssembly.Module(m.wasm), need = {}; for (const i of WebAssembly.Module.imports(mod)) (need[i.module] ||= {})[i.name] = () => 52; x = new WebAssembly.Instance(mod, need).exports; x._initialize?.(); return; }
  const run = (set) => {
    x.fo_select(m.index, ...m.levels); for (const k in set) x.fo_set(+k, set[k]); x.fo_fit(); x.fo_retune(); const red = set[41] || m.redline, out = [];
    for (let k = 0; k < 9; k++) { const rpm = red * (0.24 + 0.76 * k / 8), p = x.fo_dyno(rpm), v = new Float32Array(x.memory.buffer, p, 2); out.push([rpm, v[0], v[1]]); } return out;
  };
  const stock = cache[m.index] ||= run({}); postMessage({ id: m.id, index: m.index, stock, now: m.same ? stock : run(m.set) });
};
