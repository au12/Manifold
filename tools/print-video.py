# Trial only: each turn from the recording of the simulator's screen, found by how much the picture changes, as sheets with the times, into the run's log in pieces.
import base64, io, pathlib, re, statistics, subprocess, sys, tempfile
import imageio_ffmpeg
from PIL import Image, ImageDraw
video, log, since = sys.argv[1], pathlib.Path(sys.argv[2]).read_text(errors="replace"), float(pathlib.Path(sys.argv[3]).read_text().split()[-1])
ffmpeg = imageio_ffmpeg.get_ffmpeg_exe()
said = subprocess.run([ffmpeg, "-hide_banner", "-i", video], capture_output=True, text=True).stderr
print("\n".join(l for l in said.splitlines() if "Duration" in l or "Video:" in l), flush=True)

def sheet(name, files, times, across):
    small = [Image.open(f).convert("RGB") for f in files]
    w, h = small[0].width + 6, small[0].height + 6
    s = Image.new("RGB", (w * across, h * ((len(small) + across - 1) // across)), (90, 90, 90))
    for i, p in enumerate(small):
        ImageDraw.Draw(p).text((4, 4), f"{times[i]:.3f} s", fill=(255, 255, 0))
        s.paste(p, (i % across * w, i // across * h))
    b = io.BytesIO()
    s.save(b, "JPEG", quality=72)
    t = base64.b64encode(b.getvalue()).decode()
    parts = [t[i:i + 50000] for i in range(0, len(t), 50000)]
    for i, p in enumerate(parts):
        print(f"@@sheet {name} {i + 1}/{len(parts)} {p}", flush=True)

for name, at in re.findall(r"SCREEN began (\S+) ([0-9.]+)", log):
    start = max(0, float(at) - since - 1)
    W, H = 60, 130
    raw = subprocess.run([ffmpeg, "-hide_banner", "-loglevel", "error", "-ss", f"{start:.3f}", "-t", "7", "-i", video, "-vf", f"fps=60,scale={W}:{H},format=gray", "-f", "rawvideo", "-"], capture_output=True).stdout
    frames = [raw[i:i + W * H] for i in range(0, len(raw) - W * H + 1, W * H)]
    change = [0.0] + [sum(abs(a - b) for a, b in zip(p, q)) / (W * H) for p, q in zip(frames, frames[1:])]
    usual = statistics.median(change)
    first = next((i for i, c in enumerate(change) if c > usual * 4 + 1.2), None)
    print(name, "from", round(start, 2), "s:", len(frames), "pictures, usual change", round(usual, 2), "the turn begins at picture", first, "and changes by", [round(c, 1) for c in change[max(0, (first or 0) - 3):(first or 0) + 60]], flush=True)
    if first is None:
        continue
    with tempfile.TemporaryDirectory() as d:
        subprocess.run([ffmpeg, "-hide_banner", "-loglevel", "error", "-ss", f"{start:.3f}", "-t", "7", "-i", video, "-vf", "fps=60,scale=300:-2", d + "/%04d.png"])
        files = sorted(pathlib.Path(d).glob("*.png"))
        turn = [i for i in range(first - 2, first + 46, 2) if 0 <= i < len(files)]
        sheet(name + "-turn", [files[i] for i in turn], [(i - first) / 60 for i in turn], 8)
        glide = [i for i in range(first + 46, first + 46 + 6 * 16, 6) if i < len(files)]
        if glide:
            sheet(name + "-after", [files[i] for i in glide], [(i - first) / 60 for i in glide], 8)
