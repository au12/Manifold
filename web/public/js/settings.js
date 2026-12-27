// Settings, laid out like the other au12 apps: a short list, a page behind each row.
import { $, el, portrait, icon, sheet, toggle, toast, saveFile } from './ui.js';
import { toured, settings, saveSettings, built, loadBuild, diff, forgetBuilds } from './state.js';
import { volume } from './deck.js';
import { checkup, report, debugOn, debugUntil, setDebug, mark, logLines, clearLog, trace } from './debug.js';

const REPO = 'https://github.com/au12/Manifold', dot = (s) => el('i', { class: `dot ${s}` });
const row = (ic, title, status, on) => el('button', { class: 'set', onclick: on }, el('span', { class: 'ic', html: icon[ic] }), el('span', {}, el('b', {}, title), el('small', {}, status)), el('span', { class: 'go', html: icon.right }));
const group = (name, ...rows) => el('section', { class: 'group' }, el('h3', {}, name), el('div', { class: 'rows' }, ...rows));
const card = (...rows) => el('div', { class: 'rows' }, ...rows);
const state = (light, title, text) => el('div', { class: 'state' }, dot(light), el('div', {}, el('b', {}, title), el('p', {}, text)));
const says = (t) => el('p', { class: 'says' }, t);
const more = (title, ...text) => el('details', { class: 'more' }, el('summary', {}, el('i', { html: icon.info }), title), ...text.map((t) => el('p', {}, t)));
const link = (ic, title, status, url) => el('a', { class: 'set', href: url, target: '_blank', rel: 'noopener' }, el('span', { class: 'ic', html: icon[ic] }), el('span', {}, el('b', {}, title), el('small', {}, status)), el('span', { class: 'go', html: icon.right }));
const day = (t) => new Date(t).toLocaleDateString(undefined, { month: 'short', day: 'numeric' });

export function openSettings(app) {
  const save = (k, v, quiet) => { settings[k] = v; saveSettings(); app.applySettings(); if (!quiet) toast('Saved'); };
  // A choice between a few things opens in place.
  const choose = (title, k, options, hint) => { const s = el('select', { 'aria-label': title, onchange: () => { const v = options[s.selectedIndex][0]; now.textContent = options[s.selectedIndex][1]; save(k, v); app.layout(); } }, ...options.map(([v, t]) => el('option', { selected: settings[k] === v }, t))), now = el('small', {}, options.find(([v]) => v === settings[k])?.[1] || options[0][1]); return el('label', { class: 'set pickone' }, el('span', {}, el('b', {}, title), now, hint && el('small', { class: 'hint' }, hint)), el('span', { class: 'go', html: icon.updown }), s); };
  const flip = (label, hint, k, not) => toggle({ label, hint, value: not ? !settings[k] : settings[k], on: (v) => save(k, not ? !v : v) });
  // The list is as you left it when you come back from a page, and the row you came from has the focus.
  const box = $('#sheet'); let top = 0; const page = (title, ...body) => { if (!$('.head [title="Back to settings"]', box)) top = $('.body', box).scrollTop; return sheet([el('button', { class: 'tile', 'aria-label': 'Back to settings', title: 'Back to settings', html: icon.left, onclick: back }), title], el('div', {}, ...body), 'narrow'); };
  const back = () => { const from = $('.head h2', box).textContent, key = box.contains(document.activeElement); main(); $('.body', box).scrollTop = top; if (key) [...box.querySelectorAll('.set')].find((n) => $('b', n)?.textContent === from)?.focus({ preventScroll: true }); };
  const secure = window.isSecureContext, shell = app.shell, saved = shell || (secure && navigator.serviceWorker?.controller), installed = matchMedia('(display-mode: standalone)').matches || navigator.standalone, finger = 'vibrate' in navigator && matchMedia('(pointer: coarse)').matches;

  function main() {
    const n = built(app.engines).length, notices = [], notice = (title, text, on) => notices.push(el('button', { class: 'notice', onclick: on }, el('span', { class: 'ic', html: icon.warn }), el('span', {}, el('b', {}, title), el('small', {}, text)), el('span', { class: 'go', html: icon.right })));
    if (app.update) notice('A new version is ready', 'Press to restart into it.', () => app.reload()); if (settings.volume < 0.02) notice('The volume is all the way down', 'Turn it up under Sound.', sound); if (!shell && !secure) notice('Not on https', 'Sound runs in a slower fallback, and the app cannot be installed or used offline.', offline);
    sheet('Settings', el('div', {}, ...notices,
      group('Hear and see', row('sound', 'Sound', `Volume ${Math.round(settings.volume * 100)}%${app.sound.running ? '' : ', not started yet'}`, sound), row('eye', 'Picture', { auto: 'Detail adjusts itself', high: 'High detail', low: 'Low detail, saves battery' }[settings.detail] || 'Detail adjusts itself', picture)),
      group('Drive', row('gauge', 'Driving', `${settings.units === 'mph' ? 'Miles' : 'Kilometers'}, gas on the ${settings.lefty ? 'left' : 'right'}`, driving), row('wrench', 'Your builds', n ? `${n === 1 ? 'One engine' : `${n} engines`} changed from stock` : 'Every engine is stock', builds)),
      !shell && group('This device', row('phone', 'Install and offline', secure ? (installed ? [dot('ok'), 'Installed'] : saved ? [dot('ok'), 'Works offline. Not installed yet'] : [dot('warn'), 'Being saved']) : [dot('warn'), 'Needs https'], offline)),
      group('Help', app.tour.able && row('wave', 'How the sound is made', toured.at() ? 'Go on where you left, or start over' : 'From the four strokes to the note you hear', () => app.tour.open()), app.tour.able && row('spool', 'Turbos and superchargers', 'How boost is made, and what you hear', () => app.tour.open(9)), row('key', 'Keys and gamepad', 'Every control on one page', keys), row('help', 'Help and support', debugOn() ? [dot('warn'), `Debug mode is on until ${day(debugUntil())}`] : 'Check everything, or make a report', help), row('list', 'Activity', 'What the app has been doing', activity), row('info', 'About', `Version ${app.version}`, about)),
      el('p', { class: 'last' }, `Manifold ${app.version} \u00b7 `, el('a', { href: REPO, target: '_blank', rel: 'noopener' }, 'github.com/au12/Manifold'))), 'narrow');
  }
  function sound() {
    const s = app.sound, load = Math.round((s.snap?.[28] || 0) * 100), v = volume(app), now = el('output', {}, `${Math.round(settings.volume * 100)}%`); v.addEventListener('input', () => { now.textContent = `${Math.round(settings.volume * 100)}%`; });
    page('Sound', says('Every sound is worked out as you listen: there are no recordings in the app.'), state(!s.running ? '' : s.ctx.state === 'running' ? (s.mode === 'worklet' ? 'ok' : 'warn') : 'bad', !s.running ? 'Not started yet' : s.ctx.state === 'running' ? (app.on ? 'Playing' : 'The engine is off') : 'Paused by the browser', s.running ? `${s.mode === 'worklet' ? 'Made right next to the audio hardware' : 'In fallback mode, so pedals react a little later'}, using ${load}% of the time it has. Headphones or good speakers make the biggest difference: small ones cannot play the lowest notes.` : 'Press Start on the engine first.'),
      card(el('div', { class: 'set tall' }, el('span', { class: 'two' }, el('b', {}, 'Volume'), now), v, el('small', {}, 'On top of the device\'s own volume. Past 100% it is louder than the engine should be.')), finger && flip('Buzz on every pop', 'Feel the pops in your hand.', 'haptics')),
      more('Technical detail', 'The simulation takes 96,000 steps a second: gas in every cylinder and pipe, the valves, the turbo and the car. What reaches the microphone is played at 48 kHz.'));
  }
  function picture() {
    const st = app.stage; page('Picture', says('The engine is drawn from the same numbers the sound is made from.'), state(st.r.none ? 'bad' : st.fps > 40 || !st.fps ? 'ok' : 'warn', st.r.none ? 'This browser cannot draw it' : st.fps ? `Drawing ${Math.round(st.fps)} times a second` : 'Drawing', st.r.none ? 'WebGL 2 is off or missing. Try turning on hardware acceleration.' : `At ${Math.round(st.quality * 100)}% detail. On automatic, detail drops when the device cannot keep up and comes back when it can.`),
      card(choose('Detail', 'detail', [['auto', 'Automatic'], ['high', 'Always high'], ['low', 'Low, saves battery']]), flip('Slowed picture', 'Draws a fast engine slower than it turns, so your eye can follow the pistons. The sound stays real.', 'slowed'), flip('Calm picture', 'No shaking, no sparks and no flashing.', 'shake', true), flip('Keep the screen on', 'While an engine runs.', 'awake')));
  }
  function driving() {
    page('Driving', says('Hold a pedal and slide up to press harder. N revs freely, D shifts by itself, and M leaves the shifting to you. ESC, on top of the gas, eases the throttle so that the tires don\'t spin.'),
      card(choose('Units', 'units', [['mph', 'Miles, lb-ft, psi'], ['kmh', 'Kilometers, Nm, bar']]), choose('Gas pedal', 'lefty', [[false, 'On the right'], [true, 'On the left']])));
  }
  function builds() {
    const ids = built(app.engines), list = app.engines.filter((e) => ids.includes(e.id)); if (!list.length) return page('Your builds', says('What you change on an engine is kept with that engine, on this device.'), state('', 'Every engine is stock', 'Press Build under the engine to change its exhaust, its tune or its cam.'));
    const ask = el('div', { class: 'rows ask' }), quiet = () => ask.replaceChildren(el('button', { class: 'set danger', onclick: sure }, el('b', {}, 'Put every engine back to stock'))), sure = () => ask.replaceChildren(el('div', { class: 'set tall' }, el('p', {}, `This forgets the builds of ${list.length === 1 ? 'one engine' : `${list.length} engines`}. Favorites and quiz scores stay.`), el('div', { class: 'two' }, el('button', { class: 'main red', onclick: () => { forgetBuilds(app.engines); app.build = loadBuild(app.engine); app.built('all'); if (app.garage.open) app.garage.draw(); toast('Every engine is stock again'); builds(); } }, 'Back to stock'), el('button', { class: 'plain', onclick: quiet }, 'Keep')))); quiet();
    page('Your builds', says('What you change on an engine is kept with that engine, on this device. Press one to drive it.'), card(...list.map((e) => { const n = diff(e, loadBuild(e)).n; return el('button', { class: 'set', onclick: () => { document.querySelector('#sheet').close(); app.choose(e.id); } }, portrait(e), el('span', {}, el('b', {}, e.short), el('small', {}, n === 1 ? 'One change' : `${n} changes`)), el('span', { class: 'go', html: icon.right })); })), ask);
  }
  function offline() {
    const ios = /iP(hone|ad|od)/.test(navigator.userAgent) || (navigator.platform === 'MacIntel' && navigator.maxTouchPoints > 1);
    page('Install and offline', says('Installed, Manifold opens full screen from its own icon. After the first visit everything it needs is on the device, so it runs without a connection.'), state(secure ? (saved ? 'ok' : 'warn') : 'bad', secure ? (saved ? 'Saved on this device' : 'Not saved yet') : 'This page is not on https', secure ? (saved ? 'It works in flight mode.' : 'Reload once while connected.') : 'Browsers only allow installing and offline use on https. Open it through your reverse proxy.'),
      app.install ? el('button', { class: 'main', onclick: () => app.install.prompt() }, 'Install Manifold') : ios ? says('On iPhone and iPad: tap Share, then Add to Home Screen.') : !installed && secure && says('Look for Install or Add to Home screen in the browser\'s menu.'),
      more('Technical detail', 'A service worker stores the page, the fonts and the simulation in this browser\'s cache, one copy per version. Builds, scores and settings are in local storage. Nothing is sent anywhere.'));
  }
  function keys() {
    const K = (t, ...k) => el('div', {}, el('span', {}, t), el('span', {}, ...k.map((q) => el('kbd', {}, q)))), part = (name, ...rows) => el('section', { class: 'group' }, el('h3', {}, name), el('div', { class: 'rows facts' }, ...rows));
    page('Keys and gamepad', part('Driving', K('Gas', 'W', '\u2191'), K('Brake', 'S', '\u2193'), K('Shift up, shift down', 'E', 'Q'), K('Clutch', 'Space'), K('Neutral', 'N'), K('Automatic or manual', 'G'), K('ESC on or off', 'F'), K('Start or stop the engine', 'Enter'), K('Let it drive by itself', 'A')), part('Looking and listening', K('Engine, exhaust, taken apart', '1', '2', '3'), K('Slow motion', 'P'), K('Where you listen from', 'M'), K('Tunnel', 'T'), K('Record', 'R')), part('Engines', K('Choose an engine', 'C'), K('Previous, next', '[', ']'), K('Build: exhaust and engine', 'X'), K('Close', 'Esc')),
      part('Gamepad', K('Gas, brake', 'RT', 'LT'), K('Shift up, shift down', 'RB', 'LB'), K('Clutch', 'X'), K('Slow motion', 'Y'), K('ESC on or off', 'B'), K('Start or stop', 'A')), el('h3', {}, 'Launch control'), says('In first gear, hold the brake and the gas together, then let go of the brake.'), el('h3', {}, 'With the mouse or a finger'), says('Drag the engine to turn it, scroll or pinch to come closer, and double-click to go back. Hold a pedal and slide up to press harder.'));
  }
  function help() {
    const list = el('div', { class: 'found' }), run = async () => { list.replaceChildren(says('Checking.')); const c = await checkup(app); list.replaceChildren(card(...c.map(([n, s, t]) => el('div', { class: 'set plainrow' }, dot(s), el('span', {}, el('b', {}, n), el('small', {}, t)))))); };
    page('Help and support', says('Most problems show up in the check. If they do not, make a report: one file that says what happened.'), el('button', { class: 'main', onclick: run }, 'Check everything'), list, state(debugOn() ? 'warn' : '', debugOn() ? 'Debug mode is on' : 'Debug mode is off', debugOn() ? `It switches itself off on ${day(debugUntil())}.` : 'Turn it on to record what the app does in detail.'),
      card(toggle({ label: 'Debug mode', hint: 'Records in detail for a week, then switches itself off.', value: debugOn(), on: (v) => { setDebug(v); help(); } }), debugOn() && el('button', { class: 'set', onclick: () => { mark(); toast('Moment marked'); } }, el('span', {}, el('b', {}, 'Mark this moment'), el('small', {}, 'Puts a line in the record when something goes wrong')))),
      el('div', { class: 'two' }, el('button', { class: 'plain', onclick: async () => { const t = await report(app); await saveFile(new Blob([t], { type: 'text/markdown' }), `manifold-report-${new Date().toISOString().slice(0, 10)}.md`); trace('report', 'made'); } }, 'Make a report'), el('button', { class: 'plain', onclick: async () => { const t = await report(app); try { await navigator.clipboard.writeText(t.slice(0, t.indexOf('## State'))); toast('Summary copied'); } catch { toast('This browser does not allow copying here'); } } }, 'Copy the summary')),
      more('What a report holds, and what it leaves out', 'The checks, the last crash, your build and settings, browser and screen size, and the newest 600 recorded lines. Web addresses, IP addresses, email addresses and user names in file paths are removed as each line is written. It is only saved as a file; nothing is sent.'));
  }
  function activity() {
    const l = logLines(), ask = el('div', { class: 'two' }), quiet = () => ask.replaceChildren(el('button', { class: 'plain', onclick: () => ask.replaceChildren(el('button', { class: 'main red', onclick: () => { clearLog(); activity(); } }, 'Delete every line'), el('button', { class: 'plain', onclick: quiet }, 'Keep')) }, 'Delete the record')); quiet();
    page('Activity', says(debugOn() ? 'Newest first, in UTC.' : 'With debug mode off, only problems are kept. Newest first.'), l.length ? el('pre', {}, [...l].reverse().slice(0, 200).join('\n')) : state('ok', 'Nothing to report', 'No problems so far.'), l.length > 0 && ask);
  }
  function about() {
    const F = (a, b) => el('div', {}, el('span', {}, a), el('span', {}, b));
    page('About', says('Gas leaves the cylinders, travels down the pipes and bounces off what it meets. You hear that, worked out as you listen.'), el('div', { class: 'rows facts' }, F('Version', app.version), F('App', shell ? `${shell} app` : installed ? 'Installed web app' : 'Web page'), F('Engines', String(app.engines.length)), F('Simulation', '96,000 steps a second')),
      card(link('code', 'Source code', 'github.com/au12/Manifold', REPO), link('star', 'What\'s new', 'Every release, with its notes', `${REPO}/releases`), link('warn', 'Report a problem', 'Opens GitHub', `${REPO}/issues`)), el('h3', {}, 'Thanks'), says('Built on Firing Order by Meenic, who wrote the original simulation for the terminal. The look owes a lot to keir.is/revving by @probabletrain. Type: Barlow by Jeremy Tribby.'), says('Car and engine names say what each model was based on. None of the makers are involved, and the numbers are estimates.'));
  }
  main();
}
