"""Sprites: a buddy's 32-frame 64x64 sheet (same layout as assets/sprites/*_sheet.png) and the
'sprite pack' the buddy sends to handhelds over ESP-NOW (format: tools/sprite2h.py).

Frame map: 0-7 idle | 8-11 flourish | 12-17 attack | 18-19 hurt | 20-22 happy | 23-25 KO |
           26-29 ready | 30-31 victory
Users can import a full sheet, or ONE drawing that gets animated into all 32 frames here."""
import io, math, struct, zlib
from PIL import Image, ImageOps, ImageChops

W = H = 64
N = 32
MAX_COLOURS = 63            # + index 0 = transparent
GROUPS = [("idle", 0, 8), ("flourish", 8, 4), ("attack", 12, 6), ("hurt", 18, 2), ("happy", 20, 3),
          ("ko", 23, 3), ("ready", 26, 4), ("victory", 30, 2)]


def hex_rgb(h):
    h = h.lstrip("#")
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


# ---------------------------------------------------------------------------- input
def _open(data):
    im = Image.open(io.BytesIO(data))
    im.load()
    return im.convert("RGBA")


def _has_transparency(im):
    a = im.getchannel("A")
    return a.getextrema()[0] < 128 and sum(1 for v in a.getdata() if v < 128) > a.width * a.height * 0.02


def _flood_background(im, tol=52):
    """Clear the background by flooding in from the edges (works for plain / soft backgrounds)."""
    from collections import deque
    w, h = im.size; px = im.load()
    seen = bytearray(w * h); q = deque()
    for x in range(w):
        q.append((x, 0, px[x, 0])); q.append((x, h - 1, px[x, h - 1]))
    for y in range(h):
        q.append((0, y, px[0, y])); q.append((w - 1, y, px[w - 1, y]))
    while q:
        x, y, seed = q.popleft()
        i = y * w + x
        if seen[i]:
            continue
        r, g, b, a = px[x, y]
        if a >= 128 and abs(r - seed[0]) + abs(g - seed[1]) + abs(b - seed[2]) > tol:
            continue
        seen[i] = 1; px[x, y] = (0, 0, 0, 0)
        for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= nx < w and 0 <= ny < h and not seen[ny * w + nx]:
                q.append((nx, ny, seed))
    return im


def base_from_image(data, crop=None, bg="auto"):
    """Any picture -> one 64x64 pose, feet on the ground, centred.
    crop: [x, y, w, h] in source pixels. bg: auto | remove | keep."""
    im = _open(data)
    if crop:
        x, y, w, h = (int(round(v)) for v in crop)
        x = max(0, min(im.width - 1, x)); y = max(0, min(im.height - 1, y))
        w = max(1, min(im.width - x, w)); h = max(1, min(im.height - y, h))
        im = im.crop((x, y, x + w, y + h))
    small = max(im.size) <= 64
    if max(im.size) > 240:                                # work at 4x the final size: fast + clean edges
        k = 240 / max(im.size)
        im = im.resize((max(1, round(im.width * k)), max(1, round(im.height * k))), Image.LANCZOS)
    if bg == "remove" or (bg == "auto" and not _has_transparency(im)):
        im = _flood_background(im)
    bbox = im.getchannel("A").point(lambda a: 255 if a >= 128 else 0).getbbox()
    if not bbox:
        raise ValueError("Nothing left after removing the background - try 'Keep background' or crop tighter.")
    im = im.crop(bbox)
    w, h = im.size
    k = min(52 / w, 54 / h)                               # leave room to lunge / hop inside the frame
    nw, nh = max(1, round(w * k)), max(1, round(h * k))
    if small and k >= 1:                                  # pixel art: whole-number scaling only
        f = max(1, int(k)); nw, nh = w * f, h * f
    im = im.resize((nw, nh), Image.NEAREST if small else Image.LANCZOS)
    a = im.getchannel("A").point(lambda v: 255 if v >= 128 else 0)
    im.putalpha(a)
    out = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    out.paste(im, ((W - nw) // 2, H - 3 - nh), im)
    return out


def sheet_from_upload(data):
    im = _open(data)
    if im.size != (W * N, H):
        raise ValueError(f"A full sprite sheet must be {W * N}x{H} (32 frames of 64x64 in a row); this one is {im.size[0]}x{im.size[1]}.")
    return quantize(im)


# ---------------------------------------------------------------------------- animation
def _place(base, dx=0, dy=0, sx=1.0, sy=1.0, rot=0.0, tint=None, tint_amt=0.0, dark=0.0):
    """Transform the pose about its bottom-centre and drop it into a 64x64 frame."""
    img = base
    if sx != 1 or sy != 1:
        nw, nh = max(1, round(W * sx)), max(1, round(H * sy))
        img = img.resize((nw, nh), Image.NEAREST)
        canvas = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        canvas.paste(img, ((W - nw) // 2, H - nh), img)
        img = canvas
    if rot:
        # rotate on a bigger canvas so nothing is cut off, then put it back on the ground
        big = Image.new("RGBA", (W * 2, H * 2), (0, 0, 0, 0)); big.paste(img, (W // 2, H // 2), img)
        big = big.rotate(rot, resample=Image.NEAREST, center=(W, H))
        bb = big.getchannel("A").getbbox()
        img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        if bb:
            part = big.crop(bb)
            if part.width > W:
                part = part.resize((W, max(1, part.height * W // part.width)), Image.NEAREST)
            img.paste(part, ((W - part.width) // 2, H - 3 - part.height), part)
    if tint is not None or dark:
        r, g, b, a = img.split()
        rgb = Image.merge("RGB", (r, g, b))
        if tint is not None:
            rgb = Image.blend(rgb, Image.new("RGB", rgb.size, tint), tint_amt)
        if dark:
            rgb = Image.blend(rgb, Image.new("RGB", rgb.size, (8, 16, 32)), dark)
        img = Image.merge("RGBA", (*rgb.split(), a))
    frame = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    frame.paste(img, (round(dx), round(dy)), img)
    return frame


def _sparkle(frame, accent, seed):
    px = frame.load()
    pts = [(6, 8), (56, 6), (55, 24), (7, 26), (31, 3)]
    for i, (x, y) in enumerate(pts):
        if (i + seed) % 2:
            continue
        for dx, dy in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1), (2, 0), (-2, 0), (0, 2), (0, -2)):
            if 0 <= x + dx < W and 0 <= y + dy < H:
                px[x + dx, y + dy] = (*accent, 255)
    return frame


def animate(base, facing=1, accent=(49, 226, 255)):
    """One pose -> the 32-frame sheet. facing: +1 = the drawing faces right, -1 = left."""
    f = facing
    frames = []
    for dy in (0, 0, -1, -2, -2, -1, 0, 0):                                       # idle: breathe
        frames.append(_place(base, dy=dy))
    for s in (1.06, 1.0, 0.94, 1.0):                                              # flourish: squash/stretch
        frames.append(_place(base, sx=1 / s, sy=s))
    for dx, sy in ((-2, 0.96), (-4, 0.92), (3, 1.02), (6, 1.0), (3, 1.0), (1, 1.0)):   # attack: wind up, lunge
        frames.append(_place(base, dx=dx * f, sy=sy, sx=1 / sy))
    frames.append(_place(base, dx=-4 * f, tint=(255, 40, 40), tint_amt=0.55))    # hurt
    frames.append(_place(base, dx=2 * f, tint=(255, 255, 255), tint_amt=0.35))
    for dy in (-4, -8, -3):                                                       # happy: hop
        frames.append(_place(base, dy=dy))
    for rot, dy, dk in ((12 * f, 0, 0.15), (45 * f, 0, 0.3), (90 * f, 0, 0.45)):  # KO: topple
        frames.append(_place(base, rot=rot, dy=dy, dark=dk))
    for dy, sy in ((1, 0.97), (2, 0.94), (2, 0.94), (1, 0.97)):                   # ready: crouch
        frames.append(_place(base, dy=dy, sy=sy, sx=1 / sy))
    frames.append(_sparkle(_place(base, dy=-7), accent, 0))                       # victory
    frames.append(_sparkle(_place(base, dy=-2), accent, 1))
    sheet = Image.new("RGBA", (W * N, H), (0, 0, 0, 0))
    for i, fr in enumerate(frames):
        sheet.paste(fr, (i * W, 0), fr)
    return quantize(sheet)


def quantize(sheet):
    """At most 63 colours + transparency (the pack's palette limit); alpha becomes on/off."""
    alpha = sheet.getchannel("A").point(lambda a: 255 if a >= 128 else 0)
    rgb = sheet.convert("RGB")
    colours = {c for c, a in zip(rgb.getdata(), alpha.getdata()) if a}
    if len(colours) > MAX_COLOURS:
        rgb = rgb.quantize(colors=MAX_COLOURS, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE).convert("RGB")
    out = rgb.convert("RGBA")
    out.putalpha(alpha)
    return out


def starter(accent=(49, 226, 255)):
    """A placeholder creature so a new buddy always has a sprite."""
    from PIL import ImageDraw
    base = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(base)
    dark = tuple(max(0, int(c * 0.45)) for c in accent)
    light = tuple(min(255, int(c * 0.6 + 110)) for c in accent)
    d.ellipse((14, 18, 50, 60), fill=dark)
    d.ellipse((16, 20, 48, 58), fill=accent)
    d.ellipse((20, 23, 36, 33), fill=light)
    for ex in (24, 37):
        d.rectangle((ex, 32, ex + 4, 39), fill=(8, 16, 32))
        d.point((ex + 1, 33), fill=(255, 255, 255))
    d.rectangle((28, 44, 35, 46), fill=dark)
    d.polygon([(20, 22), (16, 10), (26, 19)], fill=dark)
    d.polygon([(44, 22), (48, 10), (38, 19)], fill=dark)
    return base


# ---------------------------------------------------------------------------- output
def pack(sheet, facing=1, accent="#31e2ff"):
    """Sprite pack bytes (identical format to tools/sprite2h.py)."""
    def swap565(r, g, b):
        v = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
        return ((v & 0xFF) << 8) | (v >> 8)
    ar, ag, ab = hex_rgb(accent) if isinstance(accent, str) else accent
    acc565 = ((ar & 0xF8) << 8) | ((ag & 0xFC) << 3) | (ab >> 3)
    pal = [(0, 0, 0)]; idx = {}; pix = bytearray()
    px = sheet.load()
    for fidx in range(N):
        for y in range(H):
            for x in range(W):
                r, g, b, a = px[fidx * W + x, y]
                if a < 128:
                    pix.append(0); continue
                if (r, g, b) not in idx:
                    idx[(r, g, b)] = len(pal); pal.append((r, g, b))
                pix.append(idx[(r, g, b)])
    if len(pal) > 64:
        raise ValueError(f"Too many colours ({len(pal) - 1}, max {MAX_COLOURS}).")
    hdr = b"KCSP" + struct.pack("<BBBBBbH", 1, N, W, H, len(pal), 1 if facing >= 0 else -1, acc565) + \
        b"".join(struct.pack("<H", swap565(*c)) for c in pal)
    return hdr + zlib.compress(bytes(pix), 9)


def pack_header(data, label):
    sid = zlib.crc32(data) & 0xFFFFFFFF
    lines = [f"// GENERATED by KC Buddy Builder - {label}'s sprite pack ({len(data)} bytes, shared over ESP-NOW)",
             "#pragma once", f"#define KC_SPRITE_PACK_ID  0x{sid:08X}UL", f"#define KC_SPRITE_PACK_LEN {len(data)}",
             "static const uint8_t KC_SPRITE_PACK[KC_SPRITE_PACK_LEN] PROGMEM = {"]
    for i in range(0, len(data), 24):
        lines.append("  " + ",".join(f"0x{b:02X}" for b in data[i:i + 24]) + ",")
    lines += ["};", ""]
    return "\n".join(lines)


def png_bytes(im, scale=1):
    if scale != 1:
        im = im.resize((im.width * scale, im.height * scale), Image.NEAREST)
    b = io.BytesIO(); im.save(b, "PNG"); return b.getvalue()


def colour_count(sheet):
    a = sheet.getchannel("A")
    return len({c for c, al in zip(sheet.convert("RGB").getdata(), a.getdata()) if al})
