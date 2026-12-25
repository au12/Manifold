// Gets everything the iPhone and Android apps share with the web into build/phone/:
//   shaders.hpp  the web's own shaders, for the OpenGL ES side
//   levels.hpp   every engine's loudness and dyno scale, as measured by build-web.mjs
//   assets/phone.json   the engines and the garage's choices, in words: read by both apps, nothing in it is typed for them
//   node tools/build-phone.mjs          run npm run build first; it reads dist/engines.json
import { mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
globalThis.addEventListener ||= () => {};                  // the web files expect a window
const { SHADERS } = await import('../web/public/js/gl.js');
const { OPTIONS, TUNES, breathes, has, optionsFor, presetsFor } = await import('../web/public/js/garage.js');
const { PARTS, TUNE, numbers } = await import('../web/public/js/audio.js');
const { RANGE } = await import('../web/public/js/state.js');
const { layoutName, words } = await import('../web/public/js/picker.js');
const { PART } = await import('../web/public/js/model.js');

const root = join(dirname(fileURLToPath(import.meta.url)), '..'), out = join(root, 'build', 'phone');
mkdirSync(out, { recursive: true });
writeFileSync(join(out, 'shaders.hpp'), `// Written by tools/build-phone.mjs from web/public/js/gl.js. Do not edit.\n#pragma once\nnamespace draw::shader {\n${Object.entries(SHADERS).map(([k, v]) => `constexpr char ${k}[] = R"glsl(${v})glsl";`).join('\n')}\n}\n`);

const engines = JSON.parse(readFileSync(join(root, 'dist', 'engines.json')));
writeFileSync(join(out, 'levels.hpp'), `// Written by tools/build-phone.mjs from dist/engines.json. Do not edit.\n#pragma once\nconstexpr double LEVELS[][4] = {        // exhaust, intake, mechanical, dyno scale\n${engines.map((e) => `    {${[...e.levels, e.scale].join(', ')}},  // ${e.id}`).join('\n')}\n};\n`);

// ---- the garage as lists of rows -------------------------------------------------------------------------------
// A row changes one number of the build. kind: pick (cards), seg (a few words side by side), slide, flip (a switch).
// hide: the row is not shown while another number has one of these values.
const clean = (o) => Object.fromEntries(Object.entries(o).filter(([, v]) => v !== undefined && v !== null && v !== false));
const slide = (e, k, label, hint) => { const [min, max] = RANGE[k](e); return clean({ kind: 'slide', id: TUNE[k], label, hint, min, max }); };
const flip = (id, label, hint, on = 1) => clean({ kind: 'flip', id, label, hint, on });
const section = (title, rows, more = {}) => ({ title, rows: rows.filter(Boolean), ...more });
const OPEN = [[PARTS.exit, [2]]], NOPOPS = [[TUNE.crackle, [0]]];
const POINT = { manifold: [], cat: [PART.Cat], mid: [PART.Resonator], muffler: [PART.Muffler], exit: [PART.Tip] };   // which pipes to outline while a part is being chosen

function exhaust(e) {
  const h = has(e), out = [];
  for (const key of ['manifold', 'cat', 'mid', 'muffler', 'exit']) {
    const options = h[key] ? optionsFor(e, key) : []; if (options.length < 2) continue;
    out.push(section(OPTIONS[key].title, [clean({ kind: 'pick', id: PARTS[key], label: OPTIONS[key].title, options: options.map((o) => ({ v: o.value, name: o.name, text: o.text })) })], clean({ point: POINT[key].reduce((n, p) => n | 1 << p, 0), hide: ['cat', 'mid', 'muffler'].includes(key) ? OPEN : null })));
  }
  if (e.exhaust.valve) out.push(section('Exhaust valve', [{ kind: 'seg', id: PARTS.valve, label: 'Exhaust valve', hint: 'A flap in the muffler. Automatic opens it with the revs.', options: [{ v: 0, name: 'Automatic' }, { v: 1, name: 'Open' }, { v: 2, name: 'Closed' }] }], { point: 1 << PART.Muffler, hide: [...OPEN, [PARTS.muffler, [2, 3]]] }));
  out.push(section('Material', [{ kind: 'seg', id: PARTS.metal, label: 'Material', hint: 'The walls ring too. Thin titanium adds a metallic edge.', options: [{ v: 0, name: 'Stainless' }, { v: 1, name: 'Titanium' }, { v: 2, name: 'Mild steel' }] }], { point: 0 }));
  out.push(section('Sizes', [!e.exhaust.fixed && { kind: 'slide', id: PARTS.pipe, label: 'Pipe diameter', hint: 'Wider flows better and sounds deeper.', min: 0.7, max: 1.5, step: 0.05 }, { kind: 'slide', id: PARTS.tip, label: 'Tip diameter', hint: 'A wide tip lets more treble out.', min: 0.6, max: 1.6, step: 0.05 }], { point: 1 << PART.Tip | 1 << PART.Pipe }));
  return out;
}
function tune(e) {
  const S = (...a) => slide(e, ...a), out = [], T = TUNE, air = breathes(e);
  if (!e.diesel) {
    out.push(section('Pops and burble', [flip(T.crackle, 'Pops when you lift', 'Unburnt fuel lighting up in the hot exhaust.', Math.max(0.5, e.tune.crackle)), ...[S('crackle', 'How many', 'A catalyst swallows some of these. Take it out for more.'), S('popLoud', 'How loud'), S('popSharp', 'Character', 'From a round thud to a dry crack.'), S('popWindow', 'How long after you lift'), S('popFrom', 'Only above')].map((r) => ({ ...r, hide: NOPOPS }))]));
    out.push(section(e.gears ? 'Shifts and limiter' : 'Limiter', [e.gears && S('brap', 'Brap between gears', 'On quick shifts the charge is lit so late that it burns in the exhaust.'), e.gears && S('launch', 'Launch rpm', 'Hold brake and gas in first gear. It bounces off this until you let go of the brake.'), flip(T.fuelCut, 'Cut fuel when coasting', 'What road cars do. Off, it keeps burbling all the way down.'), flip(T.softLimit, 'Soft rev limiter', 'Closes the throttle instead of cutting the spark. Quieter, no stutter.')]));
  }
  if (e.blown === 'turbo') out.push(section('Turbo', [S('boost', 'Boost'), S('spool', 'Turbo size', 'A big one makes you wait.'), S('whistle', 'Whistle'), { kind: 'seg', id: T.bov, label: 'When you lift off', options: [{ v: 1, name: 'Blow-off' }, { v: 3, name: 'Light flutter' }, { v: 2, name: 'Flutter' }, { v: 0, name: 'Quiet' }] }, !e.diesel && flip(T.antiLag, 'Anti-lag', 'Burns fuel in the manifold to keep the turbo spinning. Rally-loud.')]));
  if (e.blown === 'roots') out.push(section('Supercharger', [S('boost', 'Boost', 'A smaller pulley.'), S('whistle', 'Whine')]));
  if (air) out.push(section('Air', [flip(PARTS.intake, 'Cold air intake', 'An open filter instead of the airbox, which was there to keep the intake quiet.'), e.blown !== 'none' && flip(T.water, 'Water-methanol injection', 'Sprayed in under boost. It cools the charge, so there is more of it and it can burn sooner.')]));
  out.push(section('Engine', [S('redline', 'Redline'), S('idle', 'Idle speed'), e.kind === 'four-stroke' && !e.diesel && S('lope', 'Cam', 'More overlap leaks exhaust into the intake, and the idle starts to lope.'), S('flywheel', 'Flywheel weight', 'Light ones snap up and down.'), e.gears && S('finalDrive', 'Final drive', 'Shorter gears pull harder and run out sooner.')]));
  return out;
}
const pairs = (o) => Object.entries(o).map(([k, v]) => [Number(k), v]);
const list = engines.map((e) => {
  const seen = new Set(), order = e.cyl.map((c) => c.num).filter((n) => !seen.has(n) && seen.add(n));
  return {
    id: e.id, name: e.name, short: e.short, code: e.code, years: e.years, blurb: e.blurb, note: e.note, family: e.family, layout: layoutName(e), words: words(e), order: order.length > 1 ? order.join('-') : '', hp: e.hp, litres: e.litres, redline: e.redline, gears: e.gears, turbo: e.blown !== 'none',
    stock: pairs({ ...numbers(PARTS, { manifold: 0, cat: 0, mid: 0, muffler: 0, exit: 0, valve: 0, metal: 0, pipe: 1, tip: 1, intake: 0 }), ...numbers(TUNE, e.tune) }),
    presets: presetsFor(e).map((p) => ({ name: p.name, set: pairs(numbers(PARTS, p.parts)) })),
    maps: TUNES(e).map(([name, text, t, p]) => ({ name, text, set: pairs({ ...numbers(TUNE, { ...e.tune, ...t }), ...(p && Object.keys(p).length ? numbers(PARTS, { manifold: 0, cat: 0, mid: 0, muffler: 0, exit: 0, valve: 0, metal: 0, pipe: 1, tip: 1, intake: 0, ...p }) : {}) }) })),
    exhaust: exhaust(e), tune: tune(e),
  };
});
mkdirSync(join(out, 'assets'), { recursive: true });
writeFileSync(join(out, 'assets/phone.json'), JSON.stringify({ engines: list }));
console.log(`build/phone/: ${list.length} engines, phone.json ${(JSON.stringify(list).length / 1024).toFixed(0)} KB`);
