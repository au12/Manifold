// Redraws every icon from icon.svg: npm run icons
import { chromium } from 'playwright';
import { copyFileSync, readFileSync, writeFileSync } from 'node:fs';
const at = (p) => new URL(`../${p}`, import.meta.url).pathname, svg = readFileSync(at('icon.svg'), 'utf8'), square = svg.replace(' rx="112"', '');
if (square === svg) throw new Error('icon.svg: the background has no rx="112" to square off');
const browser = await chromium.launch({ executablePath: process.env.CHROME || undefined }), page = await browser.newPage();
async function draw(size, art = svg) {
  await page.setViewportSize({ width: size, height: size });
  await page.setContent(`<style>*{margin:0}svg{display:block;width:${size}px;height:${size}px}</style>${art}`);
  return page.screenshot({ omitBackground: true });
}
const round = await draw(512);
for (const f of ['icon.png', 'web/public/icon-512.png', 'apps/mac/Resources/AppIcon.png']) writeFileSync(at(f), round);
writeFileSync(at('web/public/icon-192.png'), await draw(192, square));            // iPhones round the corners themselves
writeFileSync(at('web/public/icon-maskable-512.png'), await draw(512, square));
copyFileSync(at('icon.svg'), at('web/public/icon.svg'));

const sizes = [16, 24, 32, 48, 64, 128, 256], pngs = []; for (const s of sizes) pngs.push(await draw(s));
const head = Buffer.alloc(6 + 16 * sizes.length); head.writeUInt16LE(1, 2); head.writeUInt16LE(sizes.length, 4);
let from = head.length;
sizes.forEach((s, i) => { const o = 6 + 16 * i; head[o] = head[o + 1] = s % 256; head.writeUInt16LE(1, o + 4); head.writeUInt16LE(32, o + 6); head.writeUInt32LE(pngs[i].length, o + 8); head.writeUInt32LE(from, o + 12); from += pngs[i].length; });
writeFileSync(at('apps/windows/icon.ico'), Buffer.concat([head, ...pngs]));
await browser.close();
