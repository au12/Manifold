// Retakes every picture in docs/screenshots and the link preview. Needs dist/ and Go.
//   npm run build && npm run shots
import { chromium } from 'playwright';
import { spawn } from 'node:child_process';
const port = 18498, base = `http://127.0.0.1:${port}`, out = new URL('../docs/screenshots/', import.meta.url).pathname, only = process.argv[2];
const browser = await chromium.launch({ executablePath: process.env.CHROME || undefined, args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist', '--autoplay-policy=no-user-gesture-required'] });
const server = spawn('go', ['run', '.', '-dir', '../dist', '-port', String(port)], { cwd: new URL('../server', import.meta.url), detached: true }); const nap = (ms) => new Promise((r) => setTimeout(r, ms)); for (let i = 0; i < 100; i++) { try { if ((await fetch(`${base}/healthz`)).ok) break; } catch { /* not up yet */ } await nap(300); }
// A screen shows sixty pictures a second. This computer, without a graphics card, shows a few, and each has far more of a turn in it. So the
// last ones are drawn here, a sixtieth of a second apart, and then the engine keeps still. In slow motion they are all of one moment, because the
// gas in the cylinders is what the simulation has there now. The instruments follow the engine in the picture, so they get three more turns.
const still = async () => {
  const { S } = await import('/js/audio.js'), a = window.manifold, st = a.stage, s = Float32Array.from(a.snap), slow = a.pace < 0.05, pace = a.quiz.on ? 1 : slow ? 0.0005 : a.pace, draw = st.frame.bind(st), n = slow ? 60 : 10; if (a.tour.on) return; st.frame = () => {};
  for (let k = 0; k < n; k++) { if (k < n - 10) st.r.draw = () => {}; else delete st.r.draw; s[S.crank] = (s[S.crank] + s[S.rpm] * 0.1 * pace) % s[S.cycle]; draw(1 / 60, s, pace, 0); }
  for (let k = 0; k < 3; k++) await new Promise((r) => { requestAnimationFrame(r); });
};
async function shot(name, { w = 1440, h = 900, phone = false, id, act, wait = 3500, until, scale, path, workers = 'block' }) {
  if (only && !name.includes(only)) return;
  const c = await browser.newContext({ viewport: { width: w, height: h }, isMobile: phone, hasTouch: phone, deviceScaleFactor: scale || (phone ? 2 : 1), serviceWorkers: workers });
  await c.addInitScript(() => { localStorage.setItem('fo.settings', JSON.stringify({ detail: 'high', units: 'mph' })); localStorage.setItem('fo.toured', 'true'); });
  const p = await c.newPage(); p.setDefaultTimeout(60000); await p.goto(base); await p.waitForSelector('body:not(.loading) #go:enabled'); if (id) await p.evaluate((i) => window.manifold.choose(i), id); await p.click('#go'); await p.waitForFunction(() => window.manifold.on); await nap(900); await act?.(p); await nap(wait); if (until) await p.waitForFunction(until, null, { polling: 5 }); await p.evaluate(still);
  await p.screenshot({ path: path || `${out}${name}.jpg`, type: 'jpeg', quality: 86 }); console.log(name); await c.close();
}
const gas = (v) => (p) => p.evaluate((g) => { const a = window.manifold; a.ped.gas = g; a.revved = true; }, v), js = (f) => (p) => p.evaluate(f), press = (...s) => async (p) => { for (const q of s) await p.click(q); await p.mouse.move(p.viewportSize().width / 2, 8); };
const all = (...f) => async (p) => { for (const g of f) await g(p); };
await shot('desktop-drive', { id: 'ferrari-458', scale: 2, act: all(js(() => window.manifold.setLever(1)), gas(1)), wait: 5200 });       // the one shown at full width
await shot('desktop-exhaust', { id: 'corvette-c6', act: all(press('#b-garage', '#drawer .chip:has-text("Full sport")'), js(() => window.manifold.setPace(0.1)), gas(0.7)), wait: 9000 });
// Nothing is drawn until the third cylinder to fire is half burned: here one picture takes longer than that flame.
await shot('desktop-fire', { id: 'integra-type-r', scale: 2, act: all(js(async () => { const a = window.manifold; window.gasAt = (await import('/js/audio.js')).S.gas; a.setPace(0.005); Object.assign(a.stage.turn, { yaw: 0.1, pitch: 0.2, zoom: 0.2, to: 0.2 }); a.stage.r.draw = () => {}; }), gas(0.5)), wait: 3000, until: () => { const s = window.manifold.snap, q = window.gasAt + 2 * 7; return s[q + 3] > 0.45 && s[q + 3] < 0.8 && s[q + 6] >= 0; } });
await shot('desktop-tune', { id: 'golf-gti', act: all(press('#b-garage', '#drawer .seg >> text=Engine', '#drawer >> text=Pops and bangs'), gas(0.8)), wait: 4500 });
await shot('desktop-apart', { id: 'bmw-435i', act: all(js(() => window.manifold.view('apart')), gas(0.5)), wait: 5500 });
await shot('desktop-quiz', { w: 1280, h: 800, act: press('#tab-quiz', 'text=Easy ten'), wait: 6000 });
await shot('desktop-engines', { w: 1280, h: 800, id: 'ferrari-458', act: press('#name'), wait: 900 });
await shot('desktop-settings', { w: 1280, h: 800, workers: 'allow', act: all((p) => p.waitForFunction(() => navigator.serviceWorker.controller), press('#b-settings')), wait: 700 });
// Held still while it burns. Until then the picture is small, or a computer without a graphics chip never catches up with the walk.
await shot('desktop-tour', { w: 330, h: 480, act: async (p) => {
  await p.evaluate(() => new Promise((done) => { const a = window.manifold, t = a.tour, look = () => { const at = t.film.angle; if (t.page === 4 && t.o?.[0] < 0.004 && at > 14 && at < 30) { t.still(true); done(); } else requestAnimationFrame(look); }; a.stage.fixed = 0; a.stage.level = 4; t.open(4); look(); }));
  await nap(1500); await p.setViewportSize({ width: 1280, height: 800 }); await p.evaluate(() => { window.manifold.stage.fixed = 1; });
}, wait: 4000 });
await shot('mobile-drive', { w: 390, h: 844, phone: true, id: 'porsche-gt3', act: all(js(() => window.manifold.setLever(1)), gas(1)), wait: 5200 });
await shot('mobile-exhaust', { w: 390, h: 844, phone: true, id: 'subaru-sti', act: all((p) => p.click('#b-garage'), gas(0.6)), wait: 4000 });
await shot('mobile-quiz', { w: 390, h: 844, phone: true, act: all((p) => p.click('#tab-quiz'), (p) => p.click('text=Hard ten')), wait: 5000 });
await shot('mobile-radial', { w: 390, h: 844, phone: true, id: 'wright-cyclone', act: gas(0.7), wait: 5000 });
await shot('og', { w: 1200, h: 630, id: 'aventador', act: all(js(() => { document.body.insertAdjacentHTML('beforeend', '<style>#app{display:none}</style>'); window.manifold.area = () => ({ x: 60, y: 30, w: 1080, h: 540 }); window.manifold.layout(); }), gas(1)), wait: 4500, path: new URL('../web/public/og.jpg', import.meta.url).pathname });
await browser.close(); process.kill(-server.pid); process.exit(0);
