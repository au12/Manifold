# Puts small copies of a folder's pictures into a run's log, for whoever can read the log but not download its files.
import base64, io, pathlib, sys
from PIL import Image

for f in sorted(pathlib.Path(sys.argv[1]).rglob("*.png")):
    try:
        p = Image.open(f).convert("RGB")
    except OSError:
        print(f"{f} is not a picture")
        continue
    p.thumbnail((1000, 1000))
    b = io.BytesIO()
    p.save(b, "JPEG", quality=60)
    print(f"@@picture {f.stem} {base64.b64encode(b.getvalue()).decode()}")
