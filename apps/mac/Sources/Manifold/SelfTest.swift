/// Run by CI with --self-test: starts the real app and reports what works, as JSON. The Windows app runs the same checks.
let selfTest = """
(async () => {
  const wait = (ms) => new Promise((r) => setTimeout(r, ms)), out = { ok: false };
  const send = () => window.webkit.messageHandlers.test.postMessage(JSON.stringify(out));
  try {
    for (let i = 0; i < 200 && !(window.manifold && manifold.engines && manifold.stage); i++) await wait(100);
    const a = window.manifold; out.version = a.version; out.engines = a.engines.length; out.secure = isSecureContext; out.worklet = !!window.AudioWorkletNode; out.shell = a.shell;
    if (a.tour) a.tour.close(); a.begin(); for (let i = 0; i < 100 && !a.started; i++) await wait(100);
    // The engine turns over within six seconds, but a busy machine can take longer to get its sound going.
    await wait(6000); for (let i = 0; i < 300 && a.sound.ctx.state === 'running' && !(a.snap && a.snap[0] > 300); i++) await wait(100);
    out.audio = a.sound.ctx && a.sound.ctx.state; out.mode = a.sound.mode; out.rpm = Math.round(a.snap ? a.snap[0] : 0); out.fps = Math.round(a.stage.fps || 0); out.load = a.snap ? +a.snap[28].toFixed(3) : null;
    out.webgl = !a.stage.r.none; out.error = document.querySelector('#w-err') ? document.querySelector('#w-err').textContent : '';
    out.ok = out.engines === 74 && out.secure && out.worklet && a.started && out.mode === 'worklet' && !out.error && (out.audio !== 'running' || out.rpm > 300);
  } catch (e) { out.why = String(e && e.stack || e); }
  send();
})(); 0
"""
