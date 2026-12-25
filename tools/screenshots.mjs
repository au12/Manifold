// Retakes every picture in docs/screenshots and the link preview. Needs dist/ and Go.
//   npm run build && npm run shots
import { chromium } from 'playwright';
import { spawn } from 'node:child_process';
const port = 18498, base = `http://127.0.0.1:${port}`, out = new URL('../docs/screenshots/', import.meta.url).pathname, only = process.argv[2];
const browser = await chromium.launch({ executablePath: process.env.CHROME || undefined, args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist', '--autoplay-policy=no-user-gesture-required'] });
const server = spawn('go', ['run', '.', '-dir', '../dist', '-port', String(port)], { cwd: new URL('../server', import.meta.url), detached: true }); const nap = (ms) => new Promise((r) => setTimeout(r, ms)); for (let i = 0; i < 100; i++) { try { if ((await fetch(`${base}/healthz`)).ok) break; } catch { /* not up yet */ } await nap(300); }
async function shot(name, { w = 1440, h = 900, phone = false, id, act, wait = 3500, until, scale, path, workers = 'block' }) {
  if (only && !name.includes(only)) return;
  const c = await browser.newContext({ viewport: { width: w, height: h }, isMobile: phone, hasTouch: phone, deviceScaleFactor: scale || (phone ? 2 : 1), serviceWorkers: workers });
  await c.addInitScript(() => { localStorage.setItem('fo.settings', JSON.stringify({ detail: 'high', units: 'mph', shake: false })); localStorage.setItem('fo.toured', 'true'); });
  const p = await c.newPage(); p.setDefaultTimeout(60000); await p.goto(base); await p.waitForSelector('#go:enabled'); if (id) await p.evaluate((i) => window.manifold.choose(i), id); await p.click('#go'); await p.waitForFunction(() => window.manifold.on); await nap(900); await act?.(p); await nap(wait); if (until) await p.waitForFunction(until);
  await p.screenshot({ path: path || `${out}${name}.jpg`, type: 'jpeg', quality: 86 }); console.log(name); await c.close();
}
const gas = (v) => (p) => p.evaluate((g) => { const a = window.manifold; a.ped.gas = g; a.revved = true; }, v), js = (f) => (p) => p.evaluate(f), press = (...s) => async (p) => { for (const q of s) await p.click(q); await p.mouse.move(p.viewportSize().width / 2, 8); };
const all = (...f) => async (p) => { for (const g of f) await g(p); };
await shot('desktop-drive', { id: 'ferrari-458', scale: 2, act: all(js(() => window.manifold.setLever(1)), gas(1)), wait: 5200 });       // the one shown at full width
await shot('desktop-exhaust', { id: 'corvette-c6', act: all(press('#b-garage', '#drawer .chip:has-text("Full sport")'), js(() => window.manifold.setPace(0.1)), gas(0.7)), wait: 9000 });
await shot('desktop-tune', { id: 'golf-gti', act: all(press('#b-garage', '#drawer .seg >> text=Engine', '#drawer >> text=Pops and bangs'), gas(0.8)), wait: 4500 });
await shot('desktop-apart', { id: 'bmw-435i', act: all(js(() => window.manifold.view('apart')), gas(0.5)), wait: 5500 });
await shot('desktop-quiz', { w: 1280, h: 800, act: press('#tab-quiz', 'text=Easy ten'), wait: 6000 });
await shot('desktop-engines', { w: 1280, h: 800, act: press('#name'), wait: 900 });
await shot('desktop-settings', { w: 1280, h: 800, workers: 'allow', act: all((p) => p.waitForFunction(() => navigator.serviceWorker.controller), press('#b-settings')), wait: 700 });
await shot('desktop-tour', { w: 1280, h: 800, id: 'ferrari-458', act: js(() => { const a = window.manifold; a.tour.open(); a.tour.go(3); }), wait: 0, until: () => { const s = window.manifold.tour.told; return s && s[10] > 0.25 && s[10] < 0.5; } });
await shot('mobile-drive', { w: 390, h: 844, phone: true, id: 'porsche-gt3', act: all(js(() => window.manifold.setLever(1)), gas(1)), wait: 5200 });
await shot('mobile-exhaust', { w: 390, h: 844, phone: true, id: 'subaru-sti', act: all((p) => p.click('#b-garage'), gas(0.6)), wait: 4000 });
await shot('mobile-quiz', { w: 390, h: 844, phone: true, act: all((p) => p.click('#tab-quiz'), (p) => p.click('text=Hard ten')), wait: 5000 });
await shot('mobile-radial', { w: 390, h: 844, phone: true, id: 'wright-cyclone', act: gas(0.7), wait: 5000 });
await shot('og', { w: 1200, h: 630, id: 'aventador', act: all(js(() => { document.body.insertAdjacentHTML('beforeend', '<style>#app{display:none}</style>'); window.manifold.area = () => ({ x: 60, y: 30, w: 1080, h: 540 }); window.manifold.layout(); }), gas(1)), wait: 4500, path: new URL('../web/public/og.jpg', import.meta.url).pathname });
await browser.close(); process.kill(-server.pid); process.exit(0);
