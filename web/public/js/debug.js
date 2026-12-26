// Debug mode and the one-file report. Off, it writes nothing but the newest problems.
const KEY = 'fo.debug', LOG = 'fo.log', KEEP = 600, WEEK = 7 * 864e5;
const read = (k, d) => { try { return JSON.parse(localStorage.getItem(k)) ?? d; } catch { return d; } };
const write = (k, v) => { try { localStorage.setItem(k, JSON.stringify(v)); } catch { /* storage full or off */ } };
let until = read(KEY, 0), lines = read(LOG, []), dirty = false;

export const debugOn = () => until > Date.now();
export const debugUntil = () => until;
export function setDebug(on) { until = on ? Date.now() + WEEK : 0; write(KEY, until); trace('debug', on ? 'on' : 'off', '', true); }

// Addresses, emails and file paths never reach the log.
export const scrub = (s) => String(s).replace(/\b[\w.+-]+@[\w-]+\.[\w.]+\b/g, '[email]').replace(/\b(https?|wss?|manifold|file):\/\/[^\s/)'"]*/g, '$1://[address]').replace(/\b\d{1,3}(\.\d{1,3}){3}(:\d+)?\b/g, '[address]').replace(/([A-Za-z]:\\|\/)(Users|home)[\\/][^\\/\s]+/g, '$1$2/[name]');

export function trace(what, asked, came = '', always = false) {
  const bad = came === 'error' || what === 'error';
  if (!debugOn() && !bad && !always) return;
  lines.push(`${new Date().toISOString()} ${bad ? '!' : ' '} ${what}: ${scrub(asked)}${came ? ' -> ' + scrub(came) : ''}`);
  if (lines.length > KEEP) lines = lines.slice(-KEEP);
  if (!dirty) { dirty = true; setTimeout(() => { dirty = false; write(LOG, lines); }, 800); }
}
export const logLines = () => lines;
export const clearLog = () => { lines = []; write(LOG, lines); };
export const mark = () => trace('mark', 'the person marked this moment', '', true);

addEventListener('error', (e) => { trace('error', e.message || 'a file did not load', e.error?.stack?.split('\n').slice(0, 4).join(' | ') || ''); write('fo.crash', { at: new Date().toISOString(), text: scrub(e.error?.stack || e.message) }); });
addEventListener('unhandledrejection', (e) => trace('error', String(e.reason?.message || e.reason), e.reason?.stack?.split('\n').slice(0, 4).join(' | ') || ''));

// Each check returns [name, 'ok' | 'warn' | 'bad', plain words].
export async function checkup(app) {
  const s = app.sound, snap = s.snap, out = [], add = (...a) => out.push(a);
  if (!s.running) add('Sound', 'warn', 'Not started yet. Start the engine, then check again.');
  else if (s.ctx.state !== 'running') add('Sound', 'bad', `The browser has paused the sound (${s.ctx.state}). Tap Start.`);
  else if (performance.now() - app.snapAt > 2000) add('Sound', 'bad', 'The simulation has stopped. Reload the page.');
  else add('Sound', 'ok', `Playing at ${(s.ctx.sampleRate / 1000).toFixed(1)} kHz.`);
  if (s.running) {
    const d = new Float32Array(2048); s.scope.getFloatTimeDomainData(d); const loud = Math.max(...d.map(Math.abs));
    add('Signal', loud > 0.001 ? 'ok' : 'warn', loud > 0.001 ? `Sound is leaving the engine (peak ${(loud * 100).toFixed(0)}%). If you hear nothing, check the device's volume and mute switch.` : 'The engine is silent. Is it running, and is the volume up?');
    const l = snap ? snap[28] : 0; add('Simulation', l < 0.6 ? 'ok' : l < 0.9 ? 'warn' : 'bad', `Uses ${(l * 100).toFixed(0)}% of the time it has.${l >= 0.9 ? ' This device cannot keep up; close other apps.' : ''}`);
    add('How it runs', s.mode === 'worklet' ? 'ok' : 'warn', s.mode === 'worklet' ? 'Next to the audio hardware, as it should.' : `In fallback mode, because this page is not on https. Pedals react about 50 ms later.${s.gaps ? ` ${s.gaps} gaps so far.` : ''}`);
  }
  if (app.stage.r.none) add('Picture', 'bad', 'This browser cannot draw the engine: WebGL 2 is off or missing. Try turning on hardware acceleration.');
  else add('Picture', app.stage.fps > 40 ? 'ok' : 'warn', `${(app.stage.fps || 0).toFixed(0)} frames a second at ${(app.stage.quality * 100).toFixed(0)}% detail.`);
  if (app.shell) add('Offline', 'ok', 'This is the desktop app: nothing to download.');
  else if (!window.isSecureContext) add('Offline', 'warn', 'Needs https. Open Manifold through your reverse proxy to install it and use it offline.');
  else { const keys = 'caches' in window ? await caches.keys() : []; add('Offline', keys.some((k) => k.startsWith('manifold')) ? 'ok' : 'warn', keys.length ? 'Saved on this device. Works without a connection.' : 'Not saved yet. Reload once while connected.'); }
  try { localStorage.setItem('fo.t', '1'); localStorage.removeItem('fo.t'); add('Saved builds', 'ok', 'This browser can save your builds and scores.'); } catch { add('Saved builds', 'bad', 'This browser blocks storage, so builds and scores are lost when you close it.'); }
  return out;
}

export async function report(app) {
  const checks = await checkup(app), crash = read('fo.crash', null), bad = lines.filter((l) => l.includes(' ! ')).slice(-12), s = app.sound, snap = s.snap;
  const word = { ok: 'fine', warn: 'look at this', bad: 'broken' }, worst = checks.find((c) => c[1] === 'bad') || checks.find((c) => c[1] === 'warn');
  return scrub(`# Manifold report

Made ${new Date().toISOString()} with version ${app.version}${app.shell ? `, ${app.shell} app` : ', web app'}.

## Summary

${worst ? `Most likely cause: **${worst[0]}** - ${worst[2]}` : bad.length ? 'Every check passes, but there are errors in the record below.' : 'Every check passes and nothing went wrong recently.'}

${checks.map(([a, b, c]) => `- ${a}: ${word[b]}. ${c}`).join('\n')}

Last crash: ${crash ? `${crash.at}\n\n    ${crash.text.replaceAll('\n', '\n    ')}` : 'none recorded'}

Newest problems:
${bad.length ? bad.map((l) => `- ${l}`).join('\n') : '- none'}

## State

- Browser: ${navigator.userAgent}
- Screen: ${innerWidth} x ${innerHeight} at ${devicePixelRatio}x, ${app.stage.r.gl.getParameter(app.stage.r.gl.RENDERER)}
- Audio: ${s.running ? `${s.mode}, ${s.ctx.state}, ${s.ctx.sampleRate} Hz, base ${((s.ctx.baseLatency || 0) * 1000).toFixed(0)} ms, output ${((s.ctx.outputLatency || 0) * 1000).toFixed(0)} ms, gaps ${s.gaps}` : 'not started'}
- Engine: ${app.engine.id}, ${snap ? `${snap[0].toFixed(0)} rpm, gear ${snap[12]}, load ${(snap[28] * 100).toFixed(0)}%` : 'not running'}
- Build: ${JSON.stringify(app.build)}
- Settings: ${JSON.stringify(app.settings)}

## Record (debug mode ${debugOn() ? 'on' : 'off'}, UTC)

${lines.join('\n') || 'Empty.'}
`);
}
