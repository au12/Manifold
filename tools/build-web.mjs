// Builds the web app into dist/: compiles the simulation to WebAssembly, measures every engine's
// level, writes the engine list, draws each engine's portrait, and lists the files the app keeps on the device for offline use.
//   node tools/build-web.mjs [--skip-wasm] [--docs]     --docs also rewrites docs/engines.md
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { cpSync, mkdirSync, readFileSync, readdirSync, rmSync, statSync, writeFileSync, existsSync } from 'node:fs';
import { dirname, join, relative } from 'node:path';
import { fileURLToPath } from 'node:url';
import { draw, H, W } from './portraits.mjs';

const root = join(dirname(fileURLToPath(import.meta.url)), '..');
const out = join(root, 'dist'), gen = join(root, 'build', 'web');
const version = process.env.VERSION || readFileSync(join(root, 'VERSION'), 'utf8').trim();
mkdirSync(gen, { recursive: true });
const wasmFile = join(gen, 'engine.wasm');

if (!process.argv.includes('--skip-wasm') || !existsSync(wasmFile)) {
  // Zig ships clang, libc and libc++ for WebAssembly in one download: pip install ziglang==0.17.1
  const [cmd, ...pre] = (process.env.ZIG || 'python3 -m ziglang').split(' ');
  console.log('Compiling the simulation to WebAssembly');
  execFileSync(cmd, [...pre, 'c++', '-target', 'wasm32-wasi', '-mexec-model=reactor', '-O3', '-std=c++17', '-fno-exceptions', '-fno-rtti',
    '-msimd128', '-mbulk-memory', '-Wall', '-Wextra', '-s', '-o', wasmFile, join(root, 'core', 'bridge.cpp')], { stdio: 'inherit' });
}

// Run the module here once to read the engines and set their levels, so the app never has to.
const stub = new Proxy({}, { get: (_, k) => (k === 'random_get' ? () => 0 : () => 52) });
const { instance } = await WebAssembly.instantiate(readFileSync(wasmFile), { wasi_snapshot_preview1: stub });
const x = instance.exports; x._initialize?.();
const text = (p) => { const m = new Uint8Array(x.memory.buffer); let e = p; while (m[e]) e++; return new TextDecoder().decode(m.subarray(p, e)); };
const engines = [];
for (let i = 0; i < x.fo_count(); i++) {
  const e = JSON.parse(text(x.fo_json(i)));
  x.fo_select(i, 0, 0, 0, 0);
  e.levels = [...new Float32Array(x.memory.buffer, x.fo_levels(), 4)].map((v) => Number(v.toPrecision(6)));
  e.scale = e.levels[3];                         // from the simulation's kilowatts to the ones on the car's papers
  engines.push(e);
}
if (new Set(engines.map((e) => e.id)).size !== engines.length) throw new Error('two engines share an id');

rmSync(out, { recursive: true, force: true });
cpSync(join(root, 'web', 'public'), out, { recursive: true });
cpSync(wasmFile, join(out, 'engine.wasm'));
writeFileSync(join(out, 'engines.json'), JSON.stringify(engines));
console.log(`Drawing ${engines.length} engines for the garage, ${W} by ${H}`); mkdirSync(join(out, 'portraits'));
engines.forEach((e, i) => writeFileSync(join(out, 'portraits', `${e.id}.png`), draw(x, i, e)));
writeFileSync(join(out, 'version.json'), JSON.stringify({ version }));

const files = [];
const walk = (d) => { for (const n of readdirSync(d)) { const p = join(d, n); if (statSync(p).isDirectory()) walk(p); else files.push(relative(out, p).replaceAll('\\', '/')); } };
walk(out);
const keep = files.filter((f) => f !== 'sw.js' && !f.startsWith('og')).sort();
const hash = createHash('sha256'); for (const f of keep) hash.update(f).update(readFileSync(join(out, f)));
const sw = readFileSync(join(out, 'sw.js'), 'utf8').replace('__CACHE__', `manifold-${version}-${hash.digest('hex').slice(0, 10)}`)
  .replace("['__FILES__']", JSON.stringify(['./', ...keep.filter((f) => f !== 'index.html')]));
writeFileSync(join(out, 'sw.js'), sw);
const size = files.reduce((n, f) => n + statSync(join(out, f)).size, 0);
console.log(`dist/: ${engines.length} engines, ${files.length} files, ${(size / 1024).toFixed(0)} KB, wasm ${(statSync(wasmFile).size / 1024).toFixed(0)} KB, version ${version}`);

if (process.argv.includes('--docs')) {
  const { comes, ownBuild, power } = await import('../web/public/js/state.js'), fam = new Map(); for (const e of engines) fam.set(e.family, [...(fam.get(e.family) || []), e]);
  let o = '# The engines\n\nSeventy-nine, in the order the app lists them. This page is written from `core/garage.hpp` by `npm run build -- --docs`.\n';
  for (const [f, es] of fam) { o += `\n## ${f}\n\n| Engine | Code | Years | Rated | Redline | Why it sounds like that |\n|---|---|---|---|---|---|\n`; for (const e of es) o += `| ${e.name} | ${e.code} | ${e.years} | ${power(e)} hp${comes(e) ? ', modded' : ''} | ${ownBuild(e).tune.redline.toLocaleString('en-US')} | ${e.note} |\n`; }
  writeFileSync(join(root, 'docs', 'engines.md'), o);
}
