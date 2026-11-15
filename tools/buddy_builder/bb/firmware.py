"""Firmware workspace: master lists (read live from the firmware source), validation that
mirrors core/SanityCheck.h, and the generator that writes profiles/my_buddy.h."""
import glob, os, re, json, shutil, zipfile, hashlib, time

from . import paths

RESERVED_NAMES = {"gamma game", "lil boom", "hi-fi hero", "diag_tool", "handheld", "kc handheld"}

# Hardware kits: what the generated profile turns on. "board" is a pin map in src/boards/.
KITS = [
    {"id": "lilboom", "label": "Lil Boom kit", "board": "boards/pins_lilboom_n16r8.h",
     "face": "FACE_DUAL_OLED", "boombox": True, "arcade": False,
     "about": "ESP32-S3 N16R8 + two OLED eyes/mouth, buzzer, speaker, SD card, boombox buttons."},
    {"id": "gamma", "label": "Gamma kit", "board": "boards/pins_gamma_s3cam.h",
     "face": "FACE_ST7920_HANDHELD", "boombox": False, "arcade": True,
     "about": "ESP32-S3-CAM + 128x64 ST7920 screen, 6-button pad, arcade carts."},
    {"id": "core", "label": "Screenless core", "board": "boards/pins_lilboom_n16r8.h",
     "face": "FACE_NONE", "boombox": False, "arcade": False,
     "about": "Any ESP32-S3 N16R8 board. No face: it lives on your handheld's screen."},
]
ENVS = {"ttl": "my_buddy", "usb": "my_buddy_usb"}

# Balance: custom buddies get the same strength as the official ones. A plain stat total isn't
# enough (HP 60 / ATK 70 has an official-looking total but hits 4x harder), so each stat has a
# range and a cost: 5 HP = 1 point, 1 ATK/DEF/SPD = 1 point, above the range minimum.
# Official buddies: Lil Boom 27 points, Gamma Game 24, HI-FI HERO 24.
BALANCE = {"pool": 27,
           "stats": {"hp": {"min": 80, "max": 140, "per_point": 5}, "attack": {"min": 12, "max": 24, "per_point": 1},
                     "defense": {"min": 10, "max": 22, "per_point": 1}, "speed": {"min": 10, "max": 24, "per_point": 1}}}


def balance_points(b):
    return sum((int(b.get(k, 0) or 0) - r["min"]) / r["per_point"] for k, r in BALANCE["stats"].items())


TEXT_LIMITS = {"ping": 56, "attack": 52, "play": 56, "quote": 40, "speech": 40}


# ---------------------------------------------------------------------------- workspace
def bundled_firmware():
    """The firmware snapshot shipped with the app (zip), or the repo when running from source."""
    z = paths.resource("firmware.zip")
    if os.path.exists(z):
        return ("zip", z)
    repo = os.path.abspath(os.path.join(paths.APP_DIR, "..", ".."))
    if os.path.exists(os.path.join(repo, "platformio.ini")):
        return ("dir", repo)
    return (None, None)


def project_dir():
    s = paths.settings()
    p = s.get("project_dir") or paths.WORKSPACE
    return p


def _fingerprint(kind, src):
    if kind == "zip":
        h = hashlib.sha1()
        with open(src, "rb") as f:
            for chunk in iter(lambda: f.read(1 << 20), b""):
                h.update(chunk)
        return h.hexdigest()[:12]
    return "source-tree"


COPY_DIRS = ("src", "assets", "tools")
COPY_FILES = ("platformio.ini",)


def ensure_workspace(log=print):
    """Create the firmware workspace from the bundled copy (first run), or report its state."""
    proj = project_dir()
    if paths.settings().get("project_dir"):
        ok = os.path.exists(os.path.join(proj, "platformio.ini"))
        return {"dir": proj, "ok": ok, "custom": True}
    kind, src = bundled_firmware()
    marker = os.path.join(proj, ".kcbb_firmware")
    have = open(marker).read().strip() if os.path.exists(marker) else ""
    want = _fingerprint(kind, src) if kind else ""
    if os.path.exists(os.path.join(proj, "platformio.ini")) and (have == want or not kind):
        return {"dir": proj, "ok": True, "custom": False, "update": False}
    if not kind:
        return {"dir": proj, "ok": False, "error": "No firmware bundled with the app."}
    if os.path.exists(os.path.join(proj, "platformio.ini")) and have and have != want:
        # an update: keep the old copy (the user may have edited code in Advanced mode)
        bak = proj + time.strftime("_old_%Y%m%d_%H%M%S")
        log(f"Firmware update: your previous copy is kept at {bak}")
        shutil.move(proj, bak)
        # the old copy's build cache is ~1 GB and rebuilds by itself: drop it, and keep only the
        # 3 newest old copies, so updates don't slowly fill the disk
        shutil.rmtree(os.path.join(bak, ".pio"), ignore_errors=True)
        olds = sorted(glob.glob(proj + "_old_*"))
        for old in olds[:-3]:
            shutil.rmtree(old, ignore_errors=True)
    os.makedirs(proj, exist_ok=True)
    log("Unpacking the firmware...")
    if kind == "zip":
        with zipfile.ZipFile(src) as z:
            z.extractall(proj)
    else:
        for d in COPY_DIRS:
            s = os.path.join(src, d)
            if os.path.isdir(s):
                shutil.copytree(s, os.path.join(proj, d), dirs_exist_ok=True,
                                ignore=shutil.ignore_patterns("__pycache__", "*.pyc", "node_modules", ".pio", "buddy_builder"))
        for f in COPY_FILES:
            shutil.copy2(os.path.join(src, f), os.path.join(proj, f))
    ensure_usb_env(proj)
    with open(marker, "w") as f:
        f.write(want)
    return {"dir": proj, "ok": True, "custom": False, "update": bool(have)}


def ensure_usb_env(proj):
    """A my_buddy variant whose console is on the board's own USB port (boards without a CH340)."""
    ini = os.path.join(proj, "platformio.ini")
    t = open(ini, encoding="utf-8").read()
    if "[env:my_buddy_usb]" in t:
        return
    t += ("\n; Added by KC Buddy Builder: your creature, console on the board's own USB-C port\n"
          "[env:my_buddy_usb]\nbuild_flags = ${env.build_flags} -D BUDDY_PROFILE=PROFILE_CUSTOM"
          " -U ARDUINO_USB_CDC_ON_BOOT -D ARDUINO_USB_CDC_ON_BOOT=1\n")
    open(ini, "w", encoding="utf-8").write(t)


# ---------------------------------------------------------------------------- master lists
def _read(rel):
    p = os.path.join(project_dir(), "src", rel)
    return open(p, encoding="utf-8", errors="replace").read() if os.path.exists(p) else ""


def _enum(text, name):
    m = re.search(r"enum\s+" + name + r"\b[^{]*\{(.*?)\};", text, re.S)
    if not m:
        return []
    body = re.sub(r"//[^\n]*", "", m.group(1))
    return [re.match(r"\s*(\w+)", part).group(1) for part in body.split(",") if re.match(r"\s*\w+", part)]


def catalog():
    moves_h = _read("master/moves.h")
    rows = re.findall(r"/\*\s*(MV_\w+)\s*\*/\s*\{\"(\w+)\",\s*(\w+),\s*(\d+),\s*(true|false),\s*(\w+),\s*(\d+)\}", moves_h)
    moves = [{"id": mid, "name": n, "element": el, "power": int(p), "heal": h == "true",
              "status": st.replace("STATUS_", "").lower(), "chance": int(c)} for mid, n, el, p, h, st, c in rows]
    ids = [m["id"] for m in moves]
    if "MV_AUTO_TRUST" not in ids:
        moves.append({"id": "MV_AUTO_TRUST", "name": "Auto_Trust", "element": "NEUTRAL", "power": 0, "heal": True, "status": "none", "chance": 0})
    for m in moves:
        m["charges"] = None if m["heal"] else (5 if m["power"] >= 40 else 10 if m["power"] >= 35 else 20 if m["power"] >= 25 else -1)
        m["trust"] = m["heal"] or m["id"] == "MV_AUTO_TRUST"
    types_h = _read("core/types.h")
    elements = [e.split("=")[0] for e in _enum(types_h, "ElementType")]
    stances = [s for s in _enum(types_h, "StanceType") if s in ("AGGRESSIVE", "PASSIVE", "FRIENDLY", "PLAYFUL")]
    if "STANCE_WILD" in _enum(types_h, "StanceType"):
        stances.append("WILD")                                  # firmware with wild encounters
    events = [e for e in _enum(types_h, "KCEvent") if e != "KC_EVT_COUNT"]
    exprs = [e for e in _enum(_read("master/expressions.h"), "EyeExpression") if e != "EYE_COUNT"]
    sounds = [s for s in _enum(_read("master/sound_ids.h"), "SoundID") if s != "SFX_COUNT"]
    adv = _read("Configuration_adv.h")
    def num(name, d):
        m = re.search(r"#define\s+" + name + r"\s+(\d+)", adv)
        return int(m.group(1)) if m else d
    budget = {"base": num("FIREWALL_BASE_BUDGET", 200), "per_level": num("FIREWALL_BUDGET_PER_LEVEL", 30),
              "max_level": num("MAX_STARTING_LEVEL", 5)}
    boards = sorted("boards/" + f for f in os.listdir(os.path.join(project_dir(), "src", "boards"))) \
        if os.path.isdir(os.path.join(project_dir(), "src", "boards")) else []
    trust = dict(re.findall(r"case (\w+): strlcpy\(movePool\[4\]\.name, \"(\w+)\"", _read("core/battle.h")))
    m = re.search(r"default: strlcpy\(movePool\[4\]\.name, \"(\w+)\"", _read("core/battle.h"))
    trust["default"] = m.group(1) if m else "Core_Surge"
    trust.setdefault("NEUTRAL", trust["default"])
    return {"trust_names": trust, "moves": moves, "elements": elements, "stances": stances, "events": events,
            "expressions": exprs, "sounds": sounds, "budget": budget, "kits": KITS, "boards": boards,
            "reserved": sorted(RESERVED_NAMES), "limits": TEXT_LIMITS, "balance": BALANCE}


# ---------------------------------------------------------------------------- buddy specs
def default_buddy(name="New Buddy"):
    return {
        "name": name, "short_name": "", "owner": "PLAYER", "element": "NEUTRAL", "level": 5,
        "hp": 110, "attack": 18, "defense": 16, "speed": 17, "stance": "FRIENDLY", "trust_heal": 25,
        "moves": ["MV_TACKLE", "MV_QUICK_STRIKE", "MV_GEAR_GRIND", "MV_FOCUS_BLAST", "MV_AUTO_TRUST"],
        "kit": "lilboom", "usb": "ttl", "emoji": "", "facing": 1, "accent": "#31e2ff",
        "faces": {"home": "EYE_NEUTRAL", "combat": "EYE_ANGRY", "hurt": "EYE_SAD", "ko": "EYE_OFFLINE",
                  "AGGRESSIVE": "EYE_ANGRY", "PASSIVE": "EYE_NEUTRAL", "FRIENDLY": "EYE_HAPPY", "PLAYFUL": "EYE_PLAYFUL", "WILD": "EYE_CURIOUS"},
        "idle_sounds": ["SFX_IDLE_HAPPY", "SFX_IDLE_SCAN"],
        "ping_texts": ["{name} is looking around...", "{name} hums to itself...", "{name} waits for a challenger..."],
        "attack_texts": ["{name} lunges with [{move}]!", "{name} unleashes [{move}]!"],
        "quotes": ["Hi!", "Ready when you are."],
        "reactions": {"KC_EVT_VICTORY": "We did it!", "KC_EVT_DEFEAT": "I'll be back...", "KC_EVT_CHALLENGER": "Bring it on!"},
        "created": time.strftime("%Y-%m-%d %H:%M"),
    }


def validate(b, cat=None):
    """Errors block a build; warnings don't. Mirrors core/SanityCheck.h + the radio limits."""
    cat = cat or catalog()
    err, warn = [], []
    name = b.get("name", "")
    if not name.strip():
        err.append(("name", "Give your buddy a name."))
    elif len(name) > 11:
        err.append(("name", "Name is too long: 11 characters max (radio packet limit)."))
    elif not all(32 <= ord(c) < 127 for c in name):
        err.append(("name", "Name: plain letters, numbers and symbols only (no emoji or accents)."))
    elif name.strip().lower() in RESERVED_NAMES:
        err.append(("name", f"'{name}' is an official buddy's name - pick your own."))
    if '"' in name or "\\" in name:
        err.append(("name", "Name can't contain \" or \\."))
    owner = b.get("owner", "")
    if not owner.strip() or len(owner) > 11 or not all(32 <= ord(c) < 127 for c in owner) or '"' in owner or "\\" in owner:
        err.append(("owner", "Owner: 1-11 plain characters (this must match your handheld's owner)."))
    if len(b.get("short_name", "")) > 23:
        err.append(("short_name", "Short name: 23 characters max."))
    if b.get("element") not in cat["elements"]:
        err.append(("element", "Pick a type."))
    bud = cat["budget"]
    lvl = int(b.get("level", 0) or 0)
    if not 1 <= lvl <= bud["max_level"]:
        err.append(("level", f"Starting level must be 1-{bud['max_level']}."))
    stats = [int(b.get(k, 0) or 0) for k in ("hp", "attack", "defense", "speed")]
    if min(stats) <= 0:
        err.append(("stats", "Every stat must be above 0."))
    limit = bud["base"] + lvl * bud["per_level"]
    if sum(stats) > limit:
        err.append(("stats", f"Stats total {sum(stats)} is over the firmware's fair-play limit of {limit} - other buddies would reject it."))
    for k, r in BALANCE["stats"].items():
        v = int(b.get(k, 0) or 0)
        if not r["min"] <= v <= r["max"]:
            err.append(("stats", f"{k.upper() if k == 'hp' else k.capitalize()} must be {r['min']}-{r['max']} (it's {v})."))
    pts = balance_points(b)
    if pts > BALANCE["pool"] + 1e-9:
        err.append(("stats", f"{pts:g} balance points used - the limit is {BALANCE['pool']} (same as the official buddies)."))
    elif pts < BALANCE["pool"] - 3:
        warn.append(("stats", f"{BALANCE['pool'] - pts:g} balance points unspent - it'll be weaker than other buddies."))
    if not 0 <= int(b.get("trust_heal", 0) or 0) <= 50:
        err.append(("trust_heal", "Trust heal must be 0-50%."))
    mv = b.get("moves", [])
    by = {m["id"]: m for m in cat["moves"]}
    if len(mv) != 5 or any(m not in by for m in mv):
        err.append(("moves", "Pick 4 moves and a trust skill."))
    else:
        if len(set(mv[:4])) < 4:
            err.append(("moves", "The 4 battle moves must all be different."))
        if any(by[m]["trust"] and m != "MV_AUTO_TRUST" and by[m]["heal"] for m in mv[:4]) and sum(by[m]["heal"] for m in mv[:4]) > 1:
            err.append(("moves", "Only one healing move in the battle slots."))
        if not by[mv[4]]["trust"]:
            err.append(("moves", "Slot 5 must be a trust/heal skill."))
        if all(by[m]["heal"] for m in mv[:4]):
            err.append(("moves", "It needs at least one attack."))
        if not any(by[m]["element"] == b.get("element") for m in mv[:4]) and b.get("element") != "NEUTRAL":
            warn.append(("moves", "None of its moves match its own type."))
    if b.get("kit") not in [k["id"] for k in KITS]:
        err.append(("kit", "Pick the hardware kit it runs on."))
    for field, key, need, label in (("ping_texts", "ping", ["{name}"], "Radio chatter"), ("attack_texts", "attack", ["{name}", "{move}"], "Attack line")):
        for i, t in enumerate(b.get(field, [])):
            if not t.strip():
                continue                                  # empty lines are skipped when building
            if len(t) > TEXT_LIMITS[key]:
                err.append((field, f"{label} {i+1} is too long ({len(t)}/{TEXT_LIMITS[key]})."))
            for n in need:
                if t.count(n) != 1:
                    err.append((field, f"{label} {i+1} needs exactly one {n}."))
            if "%" in t:
                err.append((field, f"{label} {i+1}: '%' isn't allowed."))
    for i, t in enumerate(b.get("quotes", [])):
        if len(t) > TEXT_LIMITS["quote"]:
            err.append(("quotes", f"Quote {i+1} is too long ({len(t)}/{TEXT_LIMITS['quote']})."))
    for ev, t in (b.get("reactions") or {}).items():
        if ev not in cat["events"]:
            err.append(("reactions", f"Unknown event {ev}."))
        if len(t) > TEXT_LIMITS["speech"]:
            err.append(("reactions", f"{ev}: speech too long ({len(t)}/{TEXT_LIMITS['speech']})."))
    for k, v in (b.get("faces") or {}).items():
        if v not in cat["expressions"] and v != "NO_FACE":
            err.append(("faces", f"Unknown face {v}."))
    for s in b.get("idle_sounds", []):
        if s not in cat["sounds"]:
            err.append(("idle_sounds", f"Unknown sound {s}."))
    return {"ok": not err, "errors": [{"field": f, "msg": m} for f, m in err],
            "warnings": [{"field": f, "msg": m} for f, m in warn], "budget": limit, "total": sum(stats),
            "points": balance_points(b), "pool": BALANCE["pool"]}


# ---------------------------------------------------------------------------- generator
def _c(s):
    """C string literal body (UTF-8 kept, quotes/backslashes escaped)."""
    return s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", " ")


def _fmt(t):
    return _c(t.replace("{name}", "%s").replace("{move}", "%s"))


def render(b, sprite_pack_name="my_buddy_pack.h"):
    """The profile header text for this buddy."""
    kit = next(k for k in KITS if k["id"] == b["kit"])
    f = b["faces"]
    short = b.get("short_name") or b["name"].split(" ")[0][:23]
    sounds = ", ".join(b.get("idle_sounds") or ["SFX_NONE"])
    L = []
    L += ["// ========================================================================================",
          f"// CREATURE PROFILE :: {b['name']}",
          "// GENERATED by KC Buddy Builder from your buddy's forms. The app rewrites this file every",
          "// time you flash from it - to hand-edit a creature, copy this into a new profile instead.",
          "// ========================================================================================",
          "#pragma once", "",
          f'#define PROFILE_NAME            "{_c(b["name"])}"',
          f'#define PROFILE_SHORT_NAME      "{_c(short)}"',
          f'#define PROFILE_DEFAULT_OWNER   "{_c(b["owner"])}"',
          f"#define PROFILE_ELEMENT         {b['element']}",
          f"#define PROFILE_START_LEVEL     {int(b['level'])}",
          f"#define PROFILE_BASE_HP         {int(b['hp'])}",
          f"#define PROFILE_BASE_ATTACK     {int(b['attack'])}",
          f"#define PROFILE_BASE_DEFENSE    {int(b['defense'])}",
          f"#define PROFILE_BASE_SPEED      {int(b['speed'])}",
          f"#define PROFILE_START_STANCE    {'STANCE_WILD' if b['stance'] == 'WILD' else b['stance']}",
          f"#define PROFILE_TRUST_HEAL_PCT  {int(b['trust_heal'])}",
          f'#define PROFILE_USB_NAME        "{_c(re.sub(r"[^A-Z0-9]", "", b["name"].upper())[:8] or "BUDDY")}_SD"', "",
          f'#define PROFILE_BOARD_FILE      "{kit["board"]}"',
          f"#define FACE_MODULE             {kit['face']}",
          f"#define FEATURE_BOOMBOX         {1 if kit['boombox'] else 0}",
          f"#define FEATURE_ARCADE          {1 if kit['arcade'] else 0}",
          f'#define PROFILE_EMOJI           "{_c(b.get("emoji") or "")}"',
          f'#define PROFILE_SPRITE_PACK     "../profiles/sprites/{sprite_pack_name}"', "",
          f"const uint8_t PROFILE_MOVES[5] = {{ {', '.join(b['moves'])} }};", "",
          f"#define PROFILE_HOME_EXPR        {f['home']}",
          f"#define PROFILE_EXPR_COMBAT      {f['combat']}",
          f"#define PROFILE_EXPR_HURT        {f['hurt']}",
          f"#define PROFILE_EXPR_KNOCKED_OUT {f['ko']}",
          f"const EyeExpression PROFILE_STANCE_EXPR[4] = {{ {f['AGGRESSIVE']}, {f['PASSIVE']}, {f['FRIENDLY']}, {f['PLAYFUL']} }};",
          f"#define PROFILE_EXPR_WILD        {f.get('WILD', 'EYE_CURIOUS')}",
          "#define PROFILE_IDLE_LIST MASTER_IDLE_EXPRESSIONS",
          f"const SoundID PROFILE_IDLE_SOUNDS[] = {{ {sounds} }};", ""]
    reacts = [(ev, t) for ev, t in (b.get("reactions") or {}).items() if t.strip()]
    if reacts:
        L.append("const Reaction PROFILE_REACTIONS[] = {")
        for ev, t in reacts:
            L.append(f'    {{ {ev}, NO_FACE, 2000, SFX_NONE, "{_c(t)}" }},')
        L += ["};", "#define PROFILE_HAS_REACTIONS", ""]
    q = [t for t in b.get("quotes", []) if t.strip()]
    if q:
        L += ["#define PROFILE_HAS_IDLE_QUOTES",
              "const char* const PROFILE_IDLE_QUOTES[] = { " + ", ".join(f'"{_c(t)}"' for t in q) + " };", ""]
    for field, cname, macro in (("ping_texts", "my_ping", "BUDDY_PING_TEXTS"), ("attack_texts", "my_atk", "BUDDY_ATK_TEXTS")):
        lines = [t for t in b.get(field, []) if t.strip()]
        if not lines:
            continue
        for i, t in enumerate(lines):
            L.append(f'const char {cname}{i}[] PROGMEM = "{_fmt(t)}";')
        L.append(f"const char* const MY_{macro}[] PROGMEM = {{ {', '.join(f'{cname}{i}' for i in range(len(lines)))} }};")
        L.append(f"#define {macro} MY_{macro}")
        L.append("")
    return "\n".join(L) + "\n"


def generate(b):
    """Write src/profiles/my_buddy.h for this buddy. Returns the path."""
    out = os.path.join(project_dir(), "src", "profiles", "my_buddy.h")
    with open(out, "w", encoding="utf-8", newline="\n") as fo:
        fo.write(render(b))
    return out
