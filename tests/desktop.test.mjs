// The desktop apps are built only for a release, so what can be checked by reading them is checked here.
import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
const read = (f) => readFileSync(new URL(`../${f}`, import.meta.url), 'utf8'), mac = read('apps/mac/Sources/Manifold/main.swift'), app = read('web/public/js/app.js');

test('every item in the Mac menu is known to the page', () => {
  const asked = [...mac.matchAll(/pick\("(\w+)"\)/g)].map((m) => m[1]), from = app.indexOf('\n  menu(what'); assert.ok(asked.length >= 8); assert.ok(from > 0, 'app.js has no menu(what)');
  const knows = app.slice(from, app.indexOf('\n  },', from)); for (const w of asked) assert.match(knows, new RegExp(`\\b${w}: \\(\\) =>`), w);
});
test('the Mac and Windows apps start with the same checks', () => {
  const checks = (f) => { const s = read(f), a = s.indexOf('for (let i = 0; i < 200'), b = s.indexOf('} catch', a); assert.ok(a > 0 && b > a, f); return s.slice(a, b); };
  assert.equal(checks('apps/mac/Sources/Manifold/SelfTest.swift'), checks('apps/windows/src/main.rs'));
});
