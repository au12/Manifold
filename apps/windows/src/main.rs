// Manifold in a window of its own, drawn by the WebView2 that Windows already has.
// The whole app is inside this program; it opens no ports and needs no connection.
#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

use tauri::{Manager, WebviewUrl, WebviewWindowBuilder};

const SETUP: &str = r#"
window.__SHELL__ = 'Windows';
addEventListener('click', (e) => { const a = e.target.closest && e.target.closest('a[target=_blank]'); if (a) { e.preventDefault(); location.href = a.href; } }, true);
addEventListener('contextmenu', (e) => { if (!e.target.closest('input')) e.preventDefault(); });
"#;

// The same checks as the Mac app's --self-test. The answer comes back in the window title.
const SELF_TEST: &str = r#"
addEventListener('load', async () => {
  const wait = (ms) => new Promise((r) => setTimeout(r, ms)), out = { ok: false };
  try {
    for (let i = 0; i < 200 && !(window.manifold && manifold.engines && manifold.stage); i++) await wait(100);
    const a = window.manifold; out.version = a.version; out.engines = a.engines.length; out.secure = isSecureContext; out.worklet = !!window.AudioWorkletNode; out.shell = a.shell;
    if (a.tour) a.tour.close(); a.begin(); for (let i = 0; i < 100 && !a.started; i++) await wait(100);
    // The engine turns over within six seconds, but a busy machine can take longer to get its sound going.
    await wait(6000); for (let i = 0; i < 300 && a.sound.ctx.state === 'running' && !(a.snap && a.snap[0] > 300); i++) await wait(100);
    out.audio = a.sound.ctx && a.sound.ctx.state; out.mode = a.sound.mode; out.rpm = Math.round(a.snap ? a.snap[0] : 0); out.fps = Math.round(a.stage.fps || 0); out.load = a.snap ? +a.snap[28].toFixed(3) : null;
    out.webgl = !a.stage.r.none; out.error = document.querySelector('#w-err') ? document.querySelector('#w-err').textContent : '';
    out.ok = out.engines > 0 && out.secure && out.worklet && a.started && out.mode === 'worklet' && !out.error && (out.audio !== 'running' || out.rpm > 300);
  } catch (e) { out.why = String(e && e.stack || e) + ' ' + ((document.querySelector('#w-err') || {}).textContent || ''); }
  document.title = 'SELFTEST ' + JSON.stringify(out);
});
"#;

fn main() {
    let args: Vec<String> = std::env::args().collect();
    let test = args.iter().position(|a| a == "--self-test").and_then(|i| args.get(i + 1).cloned());
    let mut b = tauri::Builder::default();
    if test.is_none() {
        // Started again while it is open: the window that is there comes forward, or two engines would sound at once.
        b = b.plugin(tauri_plugin_single_instance::init(|app, _, _| {
            if let Some(w) = app.get_webview_window("main") {
                let _ = w.unminimize();
                let _ = w.set_focus();
            }
        }));
    }
    b
        .setup(move |app| {
            let mut w = WebviewWindowBuilder::new(app, "main", WebviewUrl::App("index.html".into()))
                .title("Manifold")
                .inner_size(1320.0, 840.0)
                // At 200% a full HD screen has only about 960 by 490 to spare. Centered without prevent_overflow, a taller window has its title bar above the screen.
                .min_inner_size(860.0, 420.0)
                .prevent_overflow()
                .center()
                .theme(Some(tauri::Theme::Dark))
                .background_color(tauri::window::Color(15, 19, 21, 255))
                .initialization_script(SETUP)
                .on_navigation(|url| {
                    // Only the app's own pages open here; everything else goes to the browser.
                    let own = matches!(url.scheme(), "tauri" | "blob" | "about") || url.host_str() == Some("tauri.localhost");
                    if !own && url.scheme() == "https" {
                        let _ = open::that_detached(url.as_str());
                    }
                    own
                });
            if let Some(file) = test {
                std::thread::spawn({
                    let file = file.clone();
                    move || {
                        std::thread::sleep(std::time::Duration::from_secs(120));
                        let _ = std::fs::write(&file, "{\"ok\":false,\"why\":\"timed out\"}");
                        std::process::exit(1);
                    }
                });
                // CI has no graphics card and nobody to click, so the test asks for software drawing and early sound.
                w = w
                    .additional_browser_args("--disable-features=msWebOOUI,msPdfOOUI,msSmartScreenProtection --enable-unsafe-swiftshader --ignore-gpu-blocklist --autoplay-policy=no-user-gesture-required")
                    .initialization_script(SELF_TEST).on_document_title_changed(move |_, title| {
                    if let Some(json) = title.strip_prefix("SELFTEST ") {
                        let _ = std::fs::write(&file, json);
                        std::process::exit(if json.contains("\"ok\":true") { 0 } else { 1 });
                    }
                });
            }
            w.build()?;
            Ok(())
        })
        .run(tauri::generate_context!())
        .expect("Manifold could not open its window");
}
