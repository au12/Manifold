// Gets everything the iPhone and Android apps share with the web into build/phone/:
//   shaders.hpp  the web's own shaders, for the OpenGL ES side
//   levels.hpp   every engine's loudness and dyno scale, as measured by build-web.mjs
//   assets/phone.json   the engines and the garage's choices, in words: read by both apps, nothing in it is typed for them
//   assets/portraits/    the picture of each engine on its card, drawn by build-web.mjs
//   node tools/build-phone.mjs          run npm run build first; it reads dist/engines.json
import { cpSync, mkdirSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
globalThis.addEventListener ||= () => {};                  // the web files expect a window
const { SHADERS } = await import('../web/public/js/gl.js');
const { TUNES, exhaustRows, presetsFor, tuneRows } = await import('../web/public/js/garage.js');
const { PARTS, TUNE, numbers } = await import('../web/public/js/audio.js');
const { layoutName, words } = await import('../web/public/js/picker.js');
const { comes, ownBuild, power } = await import('../web/public/js/state.js');

const root = join(dirname(fileURLToPath(import.meta.url)), '..'), out = join(root, 'build', 'phone');
mkdirSync(out, { recursive: true });
writeFileSync(join(out, 'shaders.hpp'), `// Written by tools/build-phone.mjs from web/public/js/gl.js. Do not edit.\n#pragma once\nnamespace draw::shader {\n${Object.entries(SHADERS).map(([k, v]) => `constexpr char ${k}[] = R"glsl(${v})glsl";`).join('\n')}\n}\n`);

const engines = JSON.parse(readFileSync(join(root, 'dist', 'engines.json')));
if (engines.some((e) => e.levels.length !== 4)) throw new Error('dist/ is from an older simulation. Run npm run build first, and wait for it to end.');
writeFileSync(join(out, 'levels.hpp'), `// Written by tools/build-phone.mjs from dist/engines.json. Do not edit.\n#pragma once\nconstexpr double LEVELS[][4] = {        // exhaust, intake, mechanical, power\n${engines.map((e) => `    {${e.levels.join(', ')}},  // ${e.id}`).join('\n')}\n};\n`);

// ---- the engines and the garage's rows, in words -----------------------------------------------------------------
const pairs = (o) => Object.entries(o).map(([k, v]) => [Number(k), v]);
const list = engines.map((e) => {
  const seen = new Set(), order = e.cyl.map((c) => c.num).filter((n) => !seen.has(n) && seen.add(n));
  return {
    id: e.id, name: e.name, short: e.short, code: e.code, years: e.years, blurb: e.blurb, note: e.note, family: e.family, layout: layoutName(e), words: words(e), order: order.length > 1 ? order.join('-') : '', hp: power(e), ...(comes(e) ? { modded: true, own: pairs({ ...numbers(PARTS, ownBuild(e).parts), ...numbers(TUNE, ownBuild(e).tune) }) } : {}), liters: e.liters, redline: e.redline, gears: e.gears, turbo: e.blown !== 'none',
    stock: pairs({ ...numbers(PARTS, { manifold: 0, cat: 0, mid: 0, muffler: 0, exit: 0, valve: 0, metal: 0, pipe: 1, tip: 1, intake: 0 }), ...numbers(TUNE, e.tune) }),
    presets: presetsFor(e).map((p) => ({ name: p.name, set: pairs(numbers(PARTS, p.parts)) })),
    maps: TUNES(e).map(([name, text, t, p]) => ({ name, text, set: pairs({ ...numbers(TUNE, { ...e.tune, ...t }), ...(p && Object.keys(p).length ? numbers(PARTS, { manifold: 0, cat: 0, mid: 0, muffler: 0, exit: 0, valve: 0, metal: 0, pipe: 1, tip: 1, intake: 0, ...p }) : {}) }) })),
    exhaust: exhaustRows(e), tune: tuneRows(e),
  };
});
mkdirSync(join(out, 'assets'), { recursive: true });
rmSync(join(out, 'assets/portraits'), { recursive: true, force: true }); cpSync(join(root, 'dist', 'portraits'), join(out, 'assets/portraits'), { recursive: true });
writeFileSync(join(out, 'assets/phone.json'), JSON.stringify({ engines: list }));
console.log(`build/phone/: ${list.length} engines, phone.json ${(JSON.stringify(list).length / 1024).toFixed(0)} KB`);
