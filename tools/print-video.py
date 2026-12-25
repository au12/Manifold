# Trial only: each turn from the recording of the simulator's screen, as one sheet with the times, into the run's log in pieces.
import base64, io, pathlib, re, subprocess, sys, tempfile
import imageio_ffmpeg
from PIL import Image, ImageDraw
video, log, since = sys.argv[1], pathlib.Path(sys.argv[2]).read_text(errors="replace"), float(pathlib.Path(sys.argv[3]).read_text().split()[-1])
ffmpeg = imageio_ffmpeg.get_ffmpeg_exe()
said = subprocess.run([ffmpeg, "-hide_banner", "-i", video], capture_output=True, text=True).stderr
print("\n".join(l for l in said.splitlines() if "Duration" in l or "Video:" in l), flush=True)
for name, at in re.findall(r"SCREEN began (\S+) ([0-9.]+)", log):
    slow = name.startswith("clock")
    start, span, count = float(at) - since - (0.3 if slow else 0.1), 18.6 if slow else 1.8, 24
    with tempfile.TemporaryDirectory() as d:
        subprocess.run([ffmpeg, "-hide_banner", "-loglevel", "error", "-ss", f"{max(0, start):.3f}", "-t", f"{span:.3f}", "-i", video, "-vf", f"fps={count / span:.4f},scale=270:-2", "-frames:v", str(count), d + "/%03d.png"])
        small = [Image.open(f).convert("RGB") for f in sorted(pathlib.Path(d).glob("*.png"))]
    print(name, "starts at", round(start, 2), "s of the recording,", len(small), "pictures", flush=True)
    if not small:
        continue
    w, h = max(p.width for p in small) + 6, max(p.height for p in small) + 6
    sheet = Image.new("RGB", (w * 8, h * ((len(small) + 7) // 8)), (90, 90, 90))
    for i, p in enumerate(small):
        ImageDraw.Draw(p).text((4, 4), f"{i * span / count:.2f} s", fill=(255, 255, 0))
        sheet.paste(p, (i % 8 * w, i // 8 * h))
    b = io.BytesIO()
    sheet.save(b, "JPEG", quality=70)
    t = base64.b64encode(b.getvalue()).decode()
    parts = [t[i:i + 50000] for i in range(0, len(t), 50000)]
    for i, p in enumerate(parts):
        print(f"@@sheet video-{name} {i + 1}/{len(parts)} {p}", flush=True)
