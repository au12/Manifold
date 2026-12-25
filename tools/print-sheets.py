# Trial only: the pictures of each turn on one sheet, small, with their times, into the run's log in pieces.
import base64, collections, io, pathlib, re, sys
from PIL import Image, ImageDraw
sets = collections.defaultdict(list)
for f in sorted(pathlib.Path(sys.argv[1]).glob("turn-*.png")):
    sets[re.sub(r"-\d+$", "", f.stem)].append(f)
for name, every in sets.items():
    print(name, len(every), "pictures", flush=True)
    start, small = every[0].stat().st_mtime, []
    some = every if len(every) <= 27 else [every[round(i * (len(every) - 1) / 26)] for i in range(27)]
    for f in some:
        try:
            p = Image.open(f).convert("RGB")
        except OSError:
            continue
        size = p.size
        p.thumbnail((300, 440))
        ImageDraw.Draw(p).text((4, 4), f"{f.stat().st_mtime - start:.1f} s", fill=(255, 255, 0))
        small.append(p)
    if not small:
        continue
    print(name, "each was", size, flush=True)
    w, h = max(p.width for p in small) + 6, max(p.height for p in small) + 6
    sheet = Image.new("RGB", (w * 9, h * ((len(small) + 8) // 9)), (90, 90, 90))
    for i, p in enumerate(small):
        sheet.paste(p, (i % 9 * w, i // 9 * h))
    b = io.BytesIO()
    sheet.save(b, "JPEG", quality=72)
    t = base64.b64encode(b.getvalue()).decode()
    parts = [t[i:i + 50000] for i in range(0, len(t), 50000)]
    for i, p in enumerate(parts):
        print(f"@@sheet {name} {i + 1}/{len(parts)} {p}", flush=True)
