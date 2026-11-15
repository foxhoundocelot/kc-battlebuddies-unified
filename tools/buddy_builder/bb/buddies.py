"""Your buddy library: Documents\\KC Buddy Builder\\buddies\\<id>\\buddy.json + sheet.png"""
import os, json, re, shutil, uuid, time, base64
from PIL import Image

from . import paths, sprites, firmware


def _dir(bid):
    d = paths.inside(paths.BUDDIES, bid)
    if not d or not re.fullmatch(r"[a-z0-9_-]{1,40}", bid):
        raise ValueError("bad buddy id")
    return d


def list_all():
    out = []
    for bid in sorted(os.listdir(paths.BUDDIES)):
        f = os.path.join(paths.BUDDIES, bid, "buddy.json")
        if os.path.exists(f):
            try:
                b = json.load(open(f, encoding="utf-8"))
                out.append({"id": bid, "name": b.get("name"), "element": b.get("element"), "level": b.get("level"),
                            "accent": b.get("accent"), "updated": b.get("updated", b.get("created"))})
            except ValueError:
                out.append({"id": bid, "name": "(damaged file)", "broken": True})
    return out


def create(name="New Buddy", copy_from=None):
    slug = re.sub(r"[^a-z0-9]+", "-", name.lower()).strip("-")[:24] or "buddy"
    bid = f"{slug}-{uuid.uuid4().hex[:4]}"
    d = _dir(bid); os.makedirs(d)
    if copy_from:
        src = _dir(copy_from)
        b = json.load(open(os.path.join(src, "buddy.json"), encoding="utf-8"))
        b["name"] = name[:11]
        if os.path.exists(os.path.join(src, "sheet.png")):
            shutil.copy2(os.path.join(src, "sheet.png"), os.path.join(d, "sheet.png"))
    else:
        b = firmware.default_buddy(name[:11])
    save(bid, b)
    if not os.path.exists(os.path.join(d, "sheet.png")):
        set_sheet(bid, sprites.animate(sprites.starter(sprites.hex_rgb(b["accent"])), b.get("facing", 1), sprites.hex_rgb(b["accent"])))
    return bid


def load(bid):
    b = json.load(open(os.path.join(_dir(bid), "buddy.json"), encoding="utf-8"))
    base = firmware.default_buddy()
    for k, v in base.items():                       # fill fields added in newer app versions
        b.setdefault(k, v)
    for k, v in base["faces"].items():
        b["faces"].setdefault(k, v)
    return b


def save(bid, b):
    b["updated"] = time.strftime("%Y-%m-%d %H:%M")
    d = _dir(bid)
    tmp = os.path.join(d, "buddy.json.tmp")
    with open(tmp, "w", encoding="utf-8") as f:
        json.dump(b, f, indent=2, ensure_ascii=False)
    os.replace(tmp, os.path.join(d, "buddy.json"))


def delete(bid):
    d = _dir(bid)
    trash = os.path.join(paths.HOME, "deleted", f"{bid}_{time.strftime('%Y%m%d_%H%M%S')}")
    os.makedirs(os.path.dirname(trash), exist_ok=True)
    shutil.move(d, trash)                            # recoverable, never hard-deleted
    return trash


def sheet(bid):
    p = os.path.join(_dir(bid), "sheet.png")
    if os.path.exists(p):
        return Image.open(p).convert("RGBA")
    return None


def set_sheet(bid, im):
    im.save(os.path.join(_dir(bid), "sheet.png"))


_uploads = {}                                       # upload key -> raw bytes (last few only)


def upload(data_b64):
    raw = base64.b64decode(data_b64.split(",", 1)[-1])
    if len(raw) > 12 * 1024 * 1024:
        raise ValueError("That picture is too big (12 MB max).")
    try:
        from PIL import Image as _I; import io as _io
        im = _I.open(_io.BytesIO(raw)); im.load(); size = im.size
    except Exception:
        raise ValueError("That file isn't a picture this app can read (try PNG or JPG).")
    key = uuid.uuid4().hex[:12]
    _uploads[key] = raw
    while len(_uploads) > 4:
        _uploads.pop(next(iter(_uploads)))
    return {"key": key, "w": size[0], "h": size[1]}


def preview_base(key, crop=None, bg="auto"):
    raw = _uploads.get(key)
    if raw is None:
        raise ValueError("Upload expired - drop the picture again.")
    base = sprites.base_from_image(raw, crop, bg)
    return "data:image/png;base64," + base64.b64encode(sprites.png_bytes(base, 4)).decode()


def import_sprite(bid, key, mode, crop=None, bg="auto"):
    raw = _uploads.get(key)
    if raw is None:
        raise ValueError("Upload expired - drop the picture again.")
    b = load(bid)
    d = _dir(bid)
    if mode == "sheet":
        im = sprites.sheet_from_upload(raw)
        open(os.path.join(d, "sheet_imported"), "w").close()        # hand-made frames: never re-animate
        if os.path.exists(os.path.join(d, "base.png")):
            os.remove(os.path.join(d, "base.png"))
    else:
        base = sprites.base_from_image(raw, crop, bg)
        base.save(os.path.join(d, "base.png"))
        if os.path.exists(os.path.join(d, "sheet_imported")):
            os.remove(os.path.join(d, "sheet_imported"))
        im = sprites.animate(base, b.get("facing", 1), sprites.hex_rgb(b.get("accent", "#31e2ff")))
    set_sheet(bid, im)
    return {"colours": sprites.colour_count(im)}


def reanimate(bid):
    """Facing/accent changed: rebuild the frames from the imported single drawing (if there is one)."""
    b = load(bid); p = os.path.join(_dir(bid), "base.png")
    base = Image.open(p).convert("RGBA") if os.path.exists(p) else None
    if base is None and not os.path.exists(os.path.join(_dir(bid), "sheet_imported")):
        base = sprites.starter(sprites.hex_rgb(b["accent"]))
    if base is not None:
        set_sheet(bid, sprites.animate(base, b.get("facing", 1), sprites.hex_rgb(b["accent"])))


def write_firmware_files(bid):
    """Generate my_buddy.h + its sprite pack into the firmware workspace."""
    b = load(bid)
    v = firmware.validate(b)
    if not v["ok"]:
        return v
    im = sheet(bid) or sprites.animate(sprites.starter(), 1)
    data = sprites.pack(im, b.get("facing", 1), b.get("accent", "#31e2ff"))
    sp = os.path.join(firmware.project_dir(), "src", "profiles", "sprites")
    os.makedirs(sp, exist_ok=True)
    with open(os.path.join(sp, "my_buddy_pack.h"), "w", encoding="utf-8", newline="\n") as f:
        f.write(sprites.pack_header(data, b["name"]))
    v["profile"] = firmware.generate(b)
    v["pack_bytes"] = len(data)
    return v
