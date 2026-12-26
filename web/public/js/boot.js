// Says so when the app cannot load. A plain script of its own, because a module that is missing cannot speak for itself.
// The page starts as <body class="loading">, with a start button that turns; boot() in app.js takes that away.
{
  const find = (s) => document.querySelector(s); let failed = false;
  const offer = (text) => { if (failed || !document.body.classList.contains('loading')) return; const go = find('#go'); go.classList.remove('crank'); go.disabled = false; go.onclick = () => location.reload(); find('#go b').textContent = 'Reload'; find('#w-err').textContent = text; };
  window.failed = () => { offer('Manifold did not load. Check the connection, then reload. If that does not help, update the browser.'); failed = true; };
  addEventListener('error', (e) => { if (e.target === window || e.target.tagName === 'SCRIPT') window.failed(); }, true);
  setTimeout(() => offer('This is taking a while. Wait a little longer, or reload.'), 15000);        // it goes on loading, and may still make it
}
