"""Packs the firmware the app ships with (firmware.zip) and draws the app icon (kc.ico).
Run by build_exe.bat before PyInstaller."""
import os, zipfile
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
SKIP_DIRS = {".pio", ".vscode", "__pycache__", "node_modules", "buddy_builder", ".git"}

def pack():
    out = os.path.join(HERE, "firmware.zip")
    n = 0
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        z.write(os.path.join(ROOT, "platformio.ini"), "platformio.ini"); n += 1
        for top in ("src", "assets/sprites", "tools"):
            base = os.path.join(ROOT, top)
            for dp, dn, fn in os.walk(base):
                dn[:] = [d for d in dn if d not in SKIP_DIRS]
                for f in fn:
                    if f.endswith((".pyc", ".orig", ".kcbb-orig", ".bak")) or f.startswith("~"):
                        continue
                    if top == "tools" and not f.endswith(".py"):
                        continue
                    full = os.path.join(dp, f)
                    z.write(full, os.path.relpath(full, ROOT).replace(os.sep, "/")); n += 1
    print(f"firmware.zip: {n} files, {os.path.getsize(out) // 1024} KB")

def icon():
    imgs = []
    for size in (16, 24, 32, 48, 64, 128, 256):
        im = Image.new("RGBA", (size, size), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
        s = size; c = s / 2; r = s * 0.46; t = max(2, round(s * 0.16))
        d.rounded_rectangle((0, 0, s - 1, s - 1), radius=s * 0.18, fill=(8, 16, 32, 255))
        d.polygon([(c, c - r), (c + r, c), (c, c + r), (c - r, c)], fill=(255, 60, 156, 255))
        ri = r - t * 1.25
        d.polygon([(c, c - ri), (c + ri, c), (c, c + ri), (c - ri, c)], fill=(8, 16, 32, 255))
        rc = ri * 0.45
        d.polygon([(c, c - rc), (c + rc, c), (c, c + rc), (c - rc, c)], fill=(49, 226, 255, 255))
        imgs.append(im)
    imgs[-1].save(os.path.join(HERE, "kc.ico"), sizes=[(i.width, i.height) for i in imgs], append_images=imgs[:-1])
    imgs[-1].save(os.path.join(HERE, "ui", "icon.png"))
    print("kc.ico written")

if __name__ == "__main__":
    pack(); icon()
