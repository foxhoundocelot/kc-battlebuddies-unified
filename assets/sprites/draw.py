# Pixel-art sprite generator for Gamma Game, Lil Boom and HI-FI HERO (64x64 frames, transparent bg).
# v2: 32 frames per creature. Frame map (must match src/handheld/hh_sprites.h):
#   0-7   idle loop (breathe, glance, blink)
#   8-11  idle flourish (Gamma plays a game on his screen / Lil Boom drops the bass)
#   12-17 attack: wind-up, charge, lunge, impact, follow-through, recover
#   18-19 hurt: knock-back, dizzy
#   20-22 happy: crouch, jump, land
#   23-25 knocked out: stagger, fall, down
#   26-29 battle-ready stance loop
#   30-31 victory cheer
# Run:  python assets/sprites/draw.py   then   python tools/sprite2h.py
import os
from PIL import Image, ImageDraw
HERE = os.path.dirname(os.path.abspath(__file__))
W = H = 64

def new(): return Image.new("RGBA", (W, H), (0, 0, 0, 0))
def rect(d, x0, y0, x1, y1, c): d.rectangle([x0, y0, x1, y1], fill=c)
def px(d, x, y, c): d.point((x, y), fill=c)
def rrect(d, x0, y0, x1, y1, r, fill, outline=None): d.rounded_rectangle([x0, y0, x1, y1], r, fill=fill, outline=outline)
def disc(d, cx, cy, r, c, outline=None): d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=c, outline=outline)
def plus(d, x, y, c, r=2): d.line([x - r, y, x + r, y], fill=c); d.line([x, y - r, x, y + r], fill=c)
def star(d, cx, cy, r, c):   # 4-point impact star
    d.polygon([(cx, cy - r), (cx + r // 3, cy - r // 3), (cx + r, cy), (cx + r // 3, cy + r // 3), (cx, cy + r), (cx - r // 3, cy + r // 3), (cx - r, cy), (cx - r // 3, cy - r // 3)], fill=c)

# Pose = what changes frame to frame
def P(**k):
    p = dict(dx=0, dy=0, squash=0, eyes="smug", mouth="smirk", arms="down", feet="stand", lcd="normal", fx=(), t=0)
    p.update(k); return p

# ============================== GAMMA GAME ==============================
G = dict(
    ink=(24, 24, 32), body=(140, 144, 150), bodyL=(178, 182, 188), bodyD=(96, 100, 108),
    bezel=(40, 42, 48), lcd=(46, 84, 230), lcdL=(110, 150, 255), lcdD=(26, 46, 150), face=(220, 236, 255),
    blue=(40, 140, 220), white=(240, 240, 240), yellow=(250, 214, 40), orange=(250, 150, 50),
    red=(230, 80, 110), hurt=(200, 60, 90), hurtD=(150, 40, 60), green=(150, 230, 120), pink=(240, 110, 140),
    purple=(170, 130, 240), cyan=(120, 230, 255),
)

def g_arm(d, x0, y0, x1, y1, hand=True):
    d.line([x0, y0, x1, y1], fill=G["ink"], width=5); d.line([x0, y0, x1, y1], fill=G["body"], width=3)
    if hand: disc(d, x1, y1, 3, G["white"], G["ink"])

def g_face(d, ox, oy, p):
    fc = G["face"]; ex1, ex2, ey = ox + 15, ox + 29, oy + 17
    lcd = p["lcd"]
    bg = G["hurt"] if lcd == "hurt" else G["white"] if lcd == "flash" else G["lcd"]
    line = G["hurtD"] if lcd == "hurt" else (200, 210, 230) if lcd == "flash" else G["lcdD"]
    rect(d, ox + 7, oy + 10, ox + 37, oy + 28, bg)
    for y in range(oy + 11, oy + 28, 3): d.line([ox + 8, y, ox + 36, y], fill=line)
    rect(d, ox + 8, oy + 11, ox + 36, oy + 11, G["lcdL"] if lcd != "hurt" else (240, 120, 150))
    if lcd == "flash":
        return
    if lcd.startswith("game"):          # mini shooter on his own screen
        t = int(lcd[4:])
        ix = ox + 10 + t * 4
        for (x, y) in ((ix, oy + 13), (ix + 10, oy + 13)):     # two invaders
            rect(d, x, y, x + 4, y + 2, G["green"]); px(d, x, y + 3, G["green"]); px(d, x + 4, y + 3, G["green"]); px(d, x + 2, y - 1, G["green"])
        sx = ox + 14 + (t % 2) * 6                               # player ship
        rect(d, sx, oy + 25, sx + 4, oy + 26, G["cyan"]); px(d, sx + 2, oy + 24, G["cyan"])
        if t in (1, 3): d.line([sx + 2, oy + 22, sx + 2, oy + 19], fill=G["yellow"])
        if t == 3: star(d, ix + 12, oy + 14, 3, G["yellow"])
        return
    if lcd == "charge":
        for r in (3, 6, 9): d.ellipse([ox + 22 - r, oy + 19 - r // 2, ox + 22 + r, oy + 19 + r // 2], outline=G["cyan"])
    e = p["eyes"]
    if e in ("smug", "look_l", "look_r"):
        sh = -2 if e == "look_l" else 2 if e == "look_r" else 0
        rect(d, ex1 - 3, ey, ex1 + 3, ey + 3, fc); rect(d, ex2 - 3, ey, ex2 + 3, ey + 3, fc)
        d.line([ex1 - 4, ey - 1, ex1 + 3, ey], fill=G["ink"]); d.line([ex2 - 3, ey - 2, ex2 + 4, ey - 3], fill=fc)
        rect(d, ex1 + sh, ey + 1, ex1 + 1 + sh, ey + 2, G["lcdD"]); rect(d, ex2 + sh, ey + 1, ex2 + 1 + sh, ey + 2, G["lcdD"])
    elif e == "blink":
        d.line([ex1 - 3, ey + 2, ex1 + 3, ey + 2], fill=fc); d.line([ex2 - 3, ey + 2, ex2 + 3, ey + 2], fill=fc)
    elif e in ("angry", "focus"):
        d.line([ex1 - 4, ey - 2, ex1 + 3, ey + 1], fill=fc); d.line([ex2 + 4, ey - 2, ex2 - 3, ey + 1], fill=fc)
        h = 1 if e == "focus" else 2
        rect(d, ex1 - 2, ey + 2, ex1 + 2, ey + 2 + h, fc); rect(d, ex2 - 2, ey + 2, ex2 + 2, ey + 2 + h, fc)
    elif e == "x":
        for x in (ex1, ex2): d.line([x - 3, ey - 1, x + 3, ey + 4], fill=fc); d.line([x - 3, ey + 4, x + 3, ey - 1], fill=fc)
    elif e == "dizzy":
        for x in (ex1, ex2): d.arc([x - 3, ey - 1, x + 3, ey + 5], 0, 300, fill=fc); px(d, x, ey + 2, fc)
    elif e == "happy":
        d.arc([ex1 - 4, ey - 1, ex1 + 4, ey + 7], 200, 340, fill=fc, width=2); d.arc([ex2 - 4, ey - 1, ex2 + 4, ey + 7], 200, 340, fill=fc, width=2)
    elif e == "wide":
        rect(d, ex1 - 3, ey - 1, ex1 + 3, ey + 4, fc); rect(d, ex2 - 3, ey - 1, ex2 + 3, ey + 4, fc)
        rect(d, ex1 - 1, ey + 1, ex1, ey + 2, G["lcdD"]); rect(d, ex2 - 1, ey + 1, ex2, ey + 2, G["lcdD"])
    m = p["mouth"]
    if m == "smirk": d.line([ox + 17, oy + 25, ox + 23, oy + 26], fill=fc); d.line([ox + 23, oy + 26, ox + 28, oy + 23], fill=fc)
    elif m == "grit":
        rect(d, ox + 16, oy + 23, ox + 28, oy + 26, fc)
        for x in range(ox + 17, ox + 28, 2): d.line([x, oy + 24, x, oy + 25], fill=G["lcd"])
    elif m == "yell": d.ellipse([ox + 18, oy + 21, ox + 27, oy + 27], fill=fc); d.ellipse([ox + 20, oy + 23, ox + 25, oy + 26], fill=G["lcdD"])
    elif m == "frown": d.arc([ox + 17, oy + 22, ox + 27, oy + 30], 200, 340, fill=fc)
    elif m == "wobble":
        for i in range(5): px(d, ox + 17 + i * 2, oy + 25 + (i % 2), fc); px(d, ox + 18 + i * 2, oy + 25 + ((i + 1) % 2), fc)
    elif m == "grin": d.chord([ox + 16, oy + 20, ox + 28, oy + 28], 0, 180, fill=fc)
    elif m == "flat": d.line([ox + 18, oy + 25, ox + 26, oy + 25], fill=fc)

def g_draw(d, ox, oy, p, squash):
    a = p["arms"]
    # feet
    f = p["feet"]
    lf = {"stand": 0, "step1": 2, "step2": 0, "air": -3, "crouch": 1}[f]; rf = {"stand": 0, "step1": 0, "step2": 2, "air": -3, "crouch": 1}[f]
    fy = oy + 50 + (1 if f == "crouch" else 0)
    if f == "air":
        rrect(d, ox + 8, fy - 2, ox + 18, fy + 2, 2, G["bodyD"], G["ink"]); rrect(d, ox + 26, fy - 2, ox + 36, fy + 2, 2, G["bodyD"], G["ink"])
    else:
        rrect(d, ox + 8, fy - lf, ox + 18, fy + 5 - lf, 2, G["bodyD"], G["ink"])
        rrect(d, ox + 26, fy - rf, ox + 36, fy + 5 - rf, 2, G["bodyD"], G["ink"])
    # arms behind the body
    if a == "down":
        rrect(d, ox - 5, oy + 28, ox + 2, oy + 38, 2, G["body"], G["ink"]); rrect(d, ox + 42, oy + 28, ox + 49, oy + 38, 2, G["body"], G["ink"])
    elif a == "windup":   # right fist cocked back behind, left forward guard
        g_arm(d, ox + 2, oy + 30, ox - 7, oy + 24); g_arm(d, ox + 42, oy + 30, ox + 50, oy + 34)
    elif a == "punch":
        rrect(d, ox + 40, oy + 26, ox + 49, oy + 31, 2, G["body"], G["ink"]); disc(d, ox + 50, oy + 28, 4, G["white"], G["ink"])
        rrect(d, ox - 6, oy + 30, ox + 2, oy + 35, 2, G["body"], G["ink"])
    elif a == "guard":    # fists up, boxer
        g_arm(d, ox + 2, oy + 32, ox + 2, oy + 22); g_arm(d, ox + 42, oy + 32, ox + 47, oy + 21)
    elif a == "up":
        g_arm(d, ox + 1, oy + 30, ox - 5, oy + 18); g_arm(d, ox + 43, oy + 30, ox + 49, oy + 18)
    elif a == "pump":     # one fist high, one on hip
        g_arm(d, ox + 43, oy + 28, ox + 50, oy + 12); rrect(d, ox - 5, oy + 28, ox + 2, oy + 38, 2, G["body"], G["ink"])
    elif a == "flail":
        g_arm(d, ox + 1, oy + 30, ox - 7, oy + 36); g_arm(d, ox + 43, oy + 30, ox + 51, oy + 22)
    elif a == "play":     # thumbs on his own buttons
        g_arm(d, ox + 1, oy + 30, ox - 4, oy + 36); g_arm(d, ox + 43, oy + 30, ox + 48, oy + 36)
    # body
    bh = 52 - squash
    rrect(d, ox - (1 if squash else 0), oy + squash, ox + 44 + (1 if squash else 0), oy + bh, 5, G["body"], G["ink"])
    rect(d, ox + 2, oy + 2 + squash, ox + 42, oy + 3 + squash, G["bodyL"]); rect(d, ox + 2, oy + 2 + squash, ox + 3, oy + bh - 4, G["bodyL"])
    rect(d, ox + 41, oy + 4 + squash, ox + 42, oy + bh - 2, G["bodyD"]); rect(d, ox + 3, oy + bh - 3, ox + 42, oy + bh - 2, G["bodyD"])
    for i, c in enumerate([G["green"]] * 4 + [G["pink"]] * 3):
        px(d, ox + 8 + i * 3, oy + 5 + squash, c); px(d, ox + 9 + i * 3, oy + 5 + squash, c)
    so = squash
    rrect(d, ox + 5, oy + 8 + so, ox + 39, oy + 30 + so, 2, G["bezel"])
    g_face(d, ox, oy + so, p)
    cy = oy + so
    disc(d, ox + 9, cy + 37, 3, G["blue"], G["ink"]); disc(d, ox + 16, cy + 34, 3, G["white"], G["ink"])
    disc(d, ox + 16, cy + 41, 3, G["blue"], G["ink"]); disc(d, ox + 23, cy + 37, 3, G["blue"], G["ink"])
    disc(d, ox + 34, cy + 34, 3, G["yellow"], G["ink"]); disc(d, ox + 37, cy + 41, 2, G["white"], G["ink"])
    if a == "play":   # pressed buttons light up
        disc(d, ox + 9, cy + 37, 2, G["cyan"]); disc(d, ox + 34, cy + 34, 2, (255, 250, 160))
    for (x, y) in ((ox + 8, cy + 36), (ox + 15, cy + 33), (ox + 33, cy + 33)): px(d, x, y, (255, 255, 255))
    disc(d, ox + 26, cy + 46, 4, G["red"], G["ink"]); disc(d, ox + 26, cy + 46, 2, G["bodyD"])
    d.line([ox + 25, cy + 44, ox + 25, cy + 48], fill=G["ink"]); d.line([ox + 27, cy + 44, ox + 27, cy + 48], fill=G["ink"])
    d.polygon([(ox + 36, cy + 44), (ox + 39, cy + 47), (ox + 36, cy + 50), (ox + 33, cy + 47)], fill=G["bodyD"], outline=G["ink"])
    px(d, ox + 36, cy + 47, G["purple"])

def g_ko_lying(d, ox, oy):
    rrect(d, ox - 4, oy + 22, ox + 48, oy + 52, 4, G["body"], G["ink"])
    rect(d, ox - 2, oy + 24, ox + 46, oy + 25, G["bodyL"])
    rrect(d, ox + 2, oy + 27, ox + 30, oy + 46, 2, G["bezel"])
    rect(d, ox + 4, oy + 29, ox + 28, oy + 44, G["lcdD"])
    for (x, y) in ((ox + 10, oy + 34), (ox + 20, oy + 34)):
        d.line([x - 2, y - 2, x + 2, y + 2], fill=G["face"]); d.line([x - 2, y + 2, x + 2, y - 2], fill=G["face"])
    d.line([ox + 12, oy + 40, ox + 19, oy + 40], fill=G["face"])
    disc(d, ox + 38, oy + 32, 2, G["blue"], G["ink"]); disc(d, ox + 42, oy + 40, 2, G["yellow"], G["ink"])
    rrect(d, ox + 48, oy + 30, ox + 53, oy + 36, 2, G["bodyD"], G["ink"]); rrect(d, ox + 48, oy + 40, ox + 53, oy + 46, 2, G["bodyD"], G["ink"])

def fx(d, im, p, kind, ox, oy, faceDir=1):
    for f in p["fx"]:
        if f == "speed":
            for y in (oy + 18, oy + 26, oy + 34): d.line([ox - 12, y, ox - 4, y], fill=G["white"])
        elif f == "impact": star(d, min(ox + 55, 58), oy + 28, 6, G["yellow"]); star(d, min(ox + 55, 58), oy + 28, 3, G["white"])
        elif f == "hitL": star(d, ox - 4, oy + 18, 6, G["white"]); star(d, ox - 4, oy + 18, 3, G["red"])
        elif f == "chargeR":
            for i, r in enumerate((14, 20, 26)):
                if (p["t"] + i) % 2 == 0: d.arc([ox + 22 - r, oy + 26 - r, ox + 22 + r, oy + 26 + r], 200, 340, fill=G["cyan"])
            for (x, y) in ((ox - 4, oy + 8), (ox + 50, oy + 12), (ox + 46, oy - 2)): plus(d, x, y, G["cyan"], 1)
        elif f == "stars":
            for i in range(3):
                x = ox + 10 + i * 12 + p["t"] * 3; y = oy - 2 + (i % 2) * 3
                plus(d, x % 60 + 2, y, G["yellow"], 2)
        elif f == "sweat": d.ellipse([ox + 46, oy + 6, ox + 49, oy + 11], fill=G["cyan"]); px(d, ox + 47, oy + 5, G["cyan"])
        elif f == "sparkle":
            for (x, y) in ((ox - 6, oy + 2), (ox + 50, oy), (ox + 54, oy + 20) if p["t"] else (ox - 8, oy + 18)): plus(d, x, y, G["yellow"], 2)
        elif f == "dust":
            for x in (ox - 2, ox + 46): d.ellipse([x - 3, oy + 53, x + 3, oy + 56], outline=G["bodyL"])
        elif f == "notes" and kind == "lb":
            pass

def gamma(p):
    im = new(); d = ImageDraw.Draw(im)
    ox, oy = 10 + p["dx"], 4 + p["dy"]
    if p.get("ko") == "down":
        g_ko_lying(d, ox, oy + 8)
        for i in range(3): plus(d, ox + 30 + i * 6, oy + 12 - i * 3 + (p["t"] % 2), G["yellow"], 1)
        return im
    g_draw(d, ox, oy, p, p["squash"])
    fx(d, im, p, "g", ox, oy)
    if p.get("ko") == "fall":
        im = im.rotate(-28, resample=Image.NEAREST, center=(36, 58), translate=(8, 2))
    return im

GAMMA_FRAMES = [
    # idle 0-7
    P(), P(), P(dy=1, squash=1), P(dy=1, squash=1, eyes="look_l"), P(eyes="look_l"), P(eyes="look_r"), P(dy=1, squash=1, eyes="blink"), P(),
    # flourish 8-11: plays a game on his own face
    P(arms="play", lcd="game0", feet="step1"), P(arms="play", lcd="game1", dy=1, squash=1), P(arms="play", lcd="game2", feet="step2"), P(arms="play", lcd="game3", fx=("sparkle",), t=1),
    # attack 12-17
    P(dx=-3, dy=1, squash=1, arms="windup", eyes="focus", mouth="grit", feet="crouch"),
    P(dx=-3, dy=1, squash=1, arms="windup", eyes="angry", mouth="grit", feet="crouch", lcd="charge", fx=("chargeR",), t=0),
    P(dx=2, arms="punch", eyes="angry", mouth="yell", feet="step1", fx=("speed",)),
    P(dx=3, arms="punch", eyes="angry", mouth="yell", feet="step1", fx=("impact",), lcd="normal"),
    P(dx=2, arms="punch", eyes="focus", mouth="grit", feet="step2"),
    P(dx=1, arms="guard", eyes="smug", mouth="smirk"),
    # hurt 18-19
    P(dx=-5, dy=1, lcd="hurt", eyes="x", mouth="frown", arms="flail", fx=("hitL",)),
    P(dx=-2, eyes="dizzy", mouth="wobble", arms="down", fx=("sweat",)),
    # happy 20-22
    P(dy=2, squash=2, eyes="happy", mouth="grin", arms="down", feet="crouch"),
    P(dy=-6, eyes="happy", mouth="grin", arms="up", feet="air", fx=("sparkle",), t=0),
    P(dy=1, squash=1, eyes="happy", mouth="grin", arms="up", fx=("dust",)),
    # knocked out 23-25
    P(dx=-2, eyes="dizzy", mouth="wobble", arms="flail", fx=("stars",), t=0),
    P(dx=-2, eyes="x", mouth="frown", arms="flail", ko="fall"),
    P(ko="down", t=0),
    # battle-ready 26-29
    P(arms="guard", eyes="focus", mouth="smirk", feet="step1"), P(dy=1, squash=1, arms="guard", eyes="focus", mouth="smirk"),
    P(arms="guard", eyes="focus", mouth="smirk", feet="step2"), P(dy=1, squash=1, arms="guard", eyes="angry", mouth="smirk"),
    # victory 30-31
    P(dy=-3, arms="pump", eyes="happy", mouth="grin", feet="step1", fx=("sparkle",), t=0),
    P(arms="up", eyes="smug", mouth="grin", fx=("sparkle",), t=1),
]

# ============================== LIL BOOM ==============================
L = dict(
    ink=(14, 12, 20), body=(44, 42, 52), bodyL=(76, 74, 88), bodyD=(26, 24, 32),
    purple=(160, 120, 240), purpleL=(210, 180, 255), grill=(70, 66, 84), oled=(14, 20, 40), eye=(200, 236, 255),
    red=(240, 70, 80), orange=(250, 150, 50), yellow=(250, 220, 60), green=(110, 220, 90), blue=(70, 110, 230), white=(235, 235, 245),
)

def lb_face(d, ox, by, p):
    e = L["eye"]; eyes = p["eyes"]; m = p["mouth"]
    rect(d, ox + 22, by + 8, ox + 34, by + 15, L["oled"]); rect(d, ox + 22, by + 18, ox + 34, by + 27, L["oled"])
    if p["lcd"] == "flash":
        rect(d, ox + 22, by + 8, ox + 34, by + 15, e); rect(d, ox + 22, by + 18, ox + 34, by + 27, e); return
    if eyes in ("smug", "look_l", "look_r"):
        sh = -1 if eyes == "look_l" else 1 if eyes == "look_r" else 0
        rect(d, ox + 23 + sh, by + 10, ox + 26 + sh, by + 13, e); rect(d, ox + 30 + sh, by + 10, ox + 33 + sh, by + 13, e)
        px(d, ox + 25 + sh, by + 10, L["oled"]); px(d, ox + 32 + sh, by + 10, L["oled"])
    elif eyes == "blink": d.line([ox + 23, by + 12, ox + 33, by + 12], fill=e)
    elif eyes in ("angry", "focus"):
        d.line([ox + 23, by + 9, ox + 26, by + 11], fill=e); d.line([ox + 33, by + 9, ox + 30, by + 11], fill=e)
        h = 13 if eyes == "angry" else 12
        rect(d, ox + 23, by + 12, ox + 26, by + h, e); rect(d, ox + 30, by + 12, ox + 33, by + h, e)
    elif eyes == "x":
        for x in (ox + 25, ox + 31): d.line([x - 2, by + 9, x + 2, by + 13], fill=e); d.line([x - 2, by + 13, x + 2, by + 9], fill=e)
    elif eyes == "hurt":
        for x in (ox + 25, ox + 31): d.line([x - 2, by + 10, x + 1, by + 12], fill=e); d.line([x - 2, by + 13, x + 1, by + 11], fill=e)
    elif eyes == "dizzy":
        for x in (ox + 25, ox + 31): d.arc([x - 2, by + 9, x + 2, by + 14], 0, 300, fill=e)
    elif eyes == "happy":
        d.arc([ox + 22, by + 9, ox + 27, by + 15], 200, 340, fill=e); d.arc([ox + 29, by + 9, ox + 34, by + 15], 200, 340, fill=e)
    elif eyes == "wide":
        rect(d, ox + 23, by + 9, ox + 26, by + 14, e); rect(d, ox + 30, by + 9, ox + 33, by + 14, e)
    if m == "eq" or m == "eqbig":
        hs = [2, 4, 6, 3, 5] if m == "eq" else [6, 8, 9, 7, 8]
        for i in range(5):
            h = hs[(i + p["t"]) % 5]
            rect(d, ox + 23 + i * 2, by + 26 - h, ox + 23 + i * 2, by + 26, e if h < 7 else L["purpleL"])
    elif m == "o": d.ellipse([ox + 24, by + 19, ox + 32, by + 26], fill=e); d.ellipse([ox + 26, by + 21, ox + 30, by + 25], fill=L["oled"])
    elif m == "big": d.ellipse([ox + 23, by + 18, ox + 33, by + 27], fill=e); d.ellipse([ox + 25, by + 20, ox + 31, by + 26], fill=L["oled"])
    elif m == "frown": d.arc([ox + 24, by + 21, ox + 32, by + 28], 200, 340, fill=e)
    elif m == "grin": d.chord([ox + 24, by + 19, ox + 32, by + 26], 0, 180, fill=e)
    elif m == "flat": d.line([ox + 24, by + 23, ox + 32, by + 23], fill=e)
    elif m == "wobble":
        for i in range(4): px(d, ox + 24 + i * 2, by + 23 + (i % 2), e); px(d, ox + 25 + i * 2, by + 23 + ((i + 1) % 2), e)

def lb_body(d, ox, oy, p, ko=False):
    squash = p["squash"]
    f = p["feet"]
    if not ko:
        # handle
        hy = oy - 8 + (1 if squash else 0)
        d.line([ox + 14, oy - 1, ox + 14, hy], fill=L["ink"], width=3); d.line([ox + 42, oy - 1, ox + 42, hy], fill=L["ink"], width=3)
        d.line([ox + 14, hy, ox + 42, hy], fill=L["ink"], width=3); d.line([ox + 14, hy + 1, ox + 42, hy + 1], fill=L["bodyL"])
        lf = {"stand": 0, "step1": 2, "step2": 0, "air": -2, "crouch": 0}[f]; rf = {"stand": 0, "step1": 0, "step2": 2, "air": -2, "crouch": 0}[f]
        rrect(d, ox + 10, oy + 36 - lf, ox + 20, oy + 41 - lf, 2, L["bodyD"], L["ink"])
        rrect(d, ox + 36, oy + 36 - rf, ox + 46, oy + 41 - rf, 2, L["bodyD"], L["ink"])
    top = oy + (6 if ko else squash)
    rrect(d, ox - (1 if squash else 0), top, ox + 56 + (1 if squash else 0), oy + (38 if ko else 36), 4, L["body"], L["ink"])
    rect(d, ox + 2, top + 2, ox + 54, top + 3, L["bodyL"])
    by = top
    pump = p.get("pump", 0)
    for cx in (ox + 11, ox + 45):
        r = 9 + pump
        disc(d, cx, by + 19, r, L["purpleL"] if pump >= 2 else L["purple"], L["ink"]); disc(d, cx, by + 19, r - 2, L["grill"])
        for gx in range(-5, 6, 2):
            for gy in range(-5, 6, 2):
                if gx * gx + gy * gy <= 30: px(d, cx + gx, by + 19 + gy, L["bodyD"])
        disc(d, cx, by + 19, 2 + (1 if pump > 0 else 0), L["bodyD"])
    rrect(d, ox + 21, by + 6, ox + 35, by + 30, 2, L["bodyD"], L["ink"])
    lb_face(d, ox, by, p)
    dial = [L["green"], L["green"], L["yellow"], L["orange"], L["red"]]
    lvl = p.get("vol", 5)
    for i, c in enumerate(dial):
        cc = c if i < lvl else L["bodyD"]
        px(d, ox + 3 + i, by + 4, cc); px(d, ox + 3 + i, by + 5, cc)
    disc(d, ox + 5, by + 7, 1, L["blue"])
    for i in range(7): px(d, ox + 40 + i, by + 4, L["white"])
    px(d, ox + 52, by + 33, L["purple"]); px(d, ox + 53, by + 33, L["purple"])
    return by

def note(d, x, y, c):
    disc(d, x, y + 5, 1, c); d.line([x + 1, y, x + 1, y + 5], fill=c); d.line([x + 1, y, x + 3, y + 1], fill=c)

def lb_fx(d, p, ox, by):
    for f in p["fx"]:
        if f == "waves":       # sound blast to the LEFT (his natural facing)
            for i, r in enumerate((4, 9, 14, 19)):
                if i <= p["t"] + 1: d.arc([ox - 6 - r, by + 19 - r, ox - 6 + r, by + 19 + r], 120, 240, fill=L["purpleL"] if i == p["t"] + 1 else L["purple"], width=2 if i == p["t"] + 1 else 1)
        elif f == "boom":
            star(d, ox - 6, by + 19, 9, L["yellow"]); star(d, ox - 6, by + 19, 4, L["white"])
        elif f == "inhale":
            for (x, y) in ((ox - 6, by + 10), (ox - 8, by + 26), (ox + 62, by + 12), (ox + 62, by + 28)):
                d.line([x, y, x + (4 if x < ox else -4), y + (2 if y < by + 19 else -2)], fill=L["purple"])
        elif f == "notes":
            for i, (x, y) in enumerate(((ox + 58, by - 4), (ox - 4, by - 8), (ox + 50, by - 12))):
                yy = y - ((p["t"] + i) % 3) * 2
                note(d, x, yy, [L["yellow"], L["purpleL"], L["green"]][i])
        elif f == "hitR": star(d, ox + 58, by + 14, 6, L["white"]); star(d, ox + 58, by + 14, 3, L["red"])
        elif f == "stars":
            for i in range(3): plus(d, ox + 16 + i * 12 + p["t"] * 2, by - 4 + (i % 2) * 3, L["yellow"], 2)
        elif f == "sweat": d.ellipse([ox + 2, by + 1, ox + 5, by + 6], fill=(120, 200, 255)); px(d, ox + 3, by, (120, 200, 255))
        elif f == "sparkle":
            for (x, y) in ((ox - 4, by - 2), (ox + 60, by + 2), (ox + 30, by - 14) if p["t"] else (ox + 58, by + 30)): plus(d, x, y, L["yellow"], 2)
        elif f == "dust":
            for x in (ox + 8, ox + 48): d.ellipse([x - 3, by + 39, x + 3, by + 42], outline=L["bodyL"])

def lilboom(p):
    im = new(); d = ImageDraw.Draw(im)
    ox, oy = 4 + p["dx"], 14 + p["dy"]
    if p.get("ko") == "down":
        by = lb_body(d, ox, oy + 10, p, ko=True)
        for i in range(3): plus(d, ox + 40 + i * 5, oy + 6 - i * 3 + (p["t"] % 2), L["yellow"], 1)
        return im
    by = lb_body(d, ox, oy, p)
    lb_fx(d, p, ox, by)
    if p.get("ko") == "fall":
        im = im.rotate(20, resample=Image.NEAREST, center=(32, 56), translate=(4, 2))
    return im

LILBOOM_FRAMES = [
    # idle 0-7 (EQ mouth always dancing)
    P(mouth="eq", t=0), P(mouth="eq", t=1), P(dy=1, squash=1, mouth="eq", t=2), P(dy=1, squash=1, mouth="eq", t=3, eyes="look_l"),
    P(mouth="eq", t=4, eyes="look_l"), P(mouth="eq", t=0, eyes="look_r"), P(dy=1, squash=1, mouth="eq", t=1, eyes="blink"), P(mouth="eq", t=2),
    # flourish 8-11: bass drop
    P(mouth="eqbig", t=0, pump=1, fx=("notes",), feet="step1"), P(dy=2, squash=2, mouth="eqbig", t=1, pump=2, eyes="happy", fx=("notes",), vol=5),
    P(dy=-2, mouth="eqbig", t=2, pump=1, eyes="happy", feet="air", fx=("notes",)), P(mouth="eqbig", t=3, pump=2, fx=("notes",), feet="step2"),
    # attack 12-17 (sound blast to the left)
    P(dx=3, dy=1, squash=1, eyes="focus", mouth="flat", fx=("inhale",), pump=0, vol=2),
    P(dx=3, dy=1, squash=1, eyes="angry", mouth="o", fx=("inhale",), pump=0, vol=4),
    P(dx=-3, eyes="angry", mouth="big", pump=2, fx=("waves",), t=0, vol=5),
    P(dx=-4, eyes="angry", mouth="big", pump=2, fx=("waves", "boom"), t=2, vol=5),
    P(dx=-2, eyes="angry", mouth="o", pump=1, fx=("waves",), t=1, vol=4),
    P(dx=0, eyes="smug", mouth="eq", t=2, vol=3),
    # hurt 18-19
    P(dx=5, dy=1, eyes="hurt", mouth="frown", lcd="normal", fx=("hitR",), vol=1),
    P(dx=2, eyes="dizzy", mouth="wobble", fx=("sweat",), vol=2),
    # happy 20-22
    P(dy=2, squash=2, eyes="happy", mouth="grin", pump=1),
    P(dy=-6, eyes="happy", mouth="grin", feet="air", pump=2, fx=("notes", "sparkle"), t=0),
    P(dy=1, squash=1, eyes="happy", mouth="grin", pump=1, fx=("dust",)),
    # knocked out 23-25
    P(dx=2, eyes="dizzy", mouth="wobble", fx=("stars",), t=0, vol=1),
    P(dx=2, eyes="x", mouth="frown", ko="fall", vol=0),
    P(eyes="x", mouth="flat", ko="down", t=0, vol=0),
    # battle-ready 26-29
    P(eyes="focus", mouth="eq", t=0, feet="step1", pump=1), P(dy=1, squash=1, eyes="focus", mouth="eq", t=1),
    P(eyes="focus", mouth="eq", t=2, feet="step2", pump=1), P(dy=1, squash=1, eyes="angry", mouth="eq", t=3),
    # victory 30-31
    P(dy=-3, eyes="happy", mouth="eqbig", t=0, pump=2, fx=("notes", "sparkle"), feet="air"),
    P(eyes="smug", mouth="grin", t=1, pump=1, fx=("notes", "sparkle")),
]

# ============================== HI-FI HERO (tape-deck ghost, MYST_MACH) ==============================
# A haunted Walkman: tape-deck body (the SC Ghost case - black, coloured transport keys,
# "AUTO STOP SYSTEM" stripe), cassette window face whose REELS ARE ITS EYES, and a glowing
# ghost tail instead of feet. Faces RIGHT. It never touches the ground - it hovers.
A = dict(
    ink=(10, 10, 16), body=(40, 40, 48), bodyL=(70, 70, 82), bodyD=(24, 24, 30),
    glow=(160, 255, 220), glowD=(70, 190, 160), glowDD=(40, 120, 110),
    win=(18, 22, 34), winL=(40, 52, 70), reel=(232, 232, 240), hub=(120, 124, 140), tape=(110, 70, 50),
    green=(150, 230, 120), red=(230, 80, 110), yellow=(240, 220, 90), white=(240, 240, 245), blue=(120, 110, 230),
    hurt=(200, 60, 90), cyan=(120, 230, 255),
)
import math
def as_reel(d, cx, cy, p, side):
    e = p["eyes"]; t = p["t"]; spin = p.get("spin", 1)
    if e == "x":
        disc(d, cx, cy, 5, A["reel"], A["ink"])
        d.line([cx - 3, cy - 3, cx + 3, cy + 3], fill=A["red"], width=2); d.line([cx - 3, cy + 3, cx + 3, cy - 3], fill=A["red"], width=2); return
    if e == "happy":
        d.arc([cx - 5, cy - 3, cx + 5, cy + 6], 200, 340, fill=A["glow"], width=2); return
    if e == "blink":
        d.line([cx - 5, cy, cx + 5, cy], fill=A["reel"], width=2); return
    if e == "dizzy":
        disc(d, cx, cy, 5, A["reel"], A["ink"])
        for k in range(3):
            a0 = (t * 70 + k * 120) % 360
            d.arc([cx - 4 + k, cy - 4 + k, cx + 4 - k, cy + 4 - k], a0, a0 + 200, fill=A["hub"])
        return
    big = e == "wide"
    r = 6 if big else 5
    disc(d, cx, cy, r, A["reel"], A["ink"])
    # spokes turn with the tape (t), faster when charging
    for k in range(3):
        a = math.radians(t * 40 * spin + k * 120 + (0 if side == 0 else 60))
        d.line([cx, cy, cx + round(math.cos(a) * (r - 1)), cy + round(math.sin(a) * (r - 1))], fill=A["hub"])
    sh = -1 if e == "look_l" else 1 if e == "look_r" else 1 if e in ("focus", "angry") else 0
    disc(d, cx + sh, cy, 2, A["ink"])               # pupil = the hub hole
    px(d, cx + sh - 1, cy - 1, A["white"])
    if e in ("angry", "focus"):                      # glowing brows over the window
        if side == 0: d.line([cx - 5, cy - 8, cx + 3, cy - 6], fill=A["glow"], width=2)
        else:         d.line([cx + 5, cy - 8, cx - 3, cy - 6], fill=A["glow"], width=2)
    elif e == "smug":
        if side == 1: d.line([cx - 4, cy - 7, cx + 4, cy - 7], fill=A["glowD"])

def as_mouth(d, ox, by, p):
    m = p["mouth"]; cx = ox + 22; y = by + 24
    if m == "smirk":   d.line([cx - 4, y, cx + 3, y - 1], fill=A["tape"], width=2)
    elif m == "grin":  d.chord([cx - 6, y - 3, cx + 6, y + 4], 0, 180, fill=A["glow"])
    elif m == "yell":  d.ellipse([cx - 4, y - 3, cx + 4, y + 4], fill=A["ink"], outline=A["glow"])
    elif m == "grit":
        rect(d, cx - 5, y - 1, cx + 5, y + 2, A["reel"]); d.line([cx - 5, y, cx + 5, y], fill=A["ink"])
    elif m == "frown": d.arc([cx - 5, y, cx + 5, y + 6], 200, 340, fill=A["tape"], width=2)
    elif m == "wobble":
        for i in range(5): px(d, cx - 5 + i * 2, y + (i % 2), A["tape"]); px(d, cx - 4 + i * 2, y + ((i + 1) % 2), A["tape"])
    elif m == "eq":
        hs = [2, 4, 3, 5, 2, 4]
        for i in range(6): h = hs[(i + p["t"]) % 6]; rect(d, cx - 6 + i * 2, y + 2 - h, cx - 6 + i * 2, y + 2, A["glow"])
    else:              d.line([cx - 4, y, cx + 4, y], fill=A["tape"], width=2)

def as_tail(d, ox, by, p):
    # wavy ghost tail under the deck (flutters with t)
    t = p["t"]; base = by + 34
    w = 30 if not p.get("ko") else 34
    pts = [(ox + 7, base), (ox + 7 + w, base)]
    tip_y = base + 12 + (2 if p["feet"] == "air" else 0) - (3 if p["squash"] else 0)
    for i in range(4, -1, -1):
        x = ox + 7 + i * w // 4
        y = base + 7 + (3 if (i + t) % 2 else 0)
        pts.append((x + ((t % 2) * 2 - 1), y))
    d.polygon(pts, fill=A["glow"], outline=A["glowD"])
    d.polygon([(ox + 14, tip_y - 6), (ox + 22, tip_y - 6), (ox + 18 + (2 if t % 2 else -2), tip_y)], fill=A["glowD"])
    for i in range(3): px(d, ox + 12 + i * 9 + (t % 3), base + 3 + i % 2, A["white"])

def as_arm(d, x0, y0, x1, y1):
    d.line([x0, y0, (x0 + x1) // 2, (y0 + y1) // 2 + 2, x1, y1], fill=A["glowD"], width=4, joint="curve")
    d.line([x0, y0, (x0 + x1) // 2, (y0 + y1) // 2 + 2, x1, y1], fill=A["glow"], width=2, joint="curve")
    disc(d, x1, y1, 2, A["glow"], A["glowD"])

def as_body(d, ox, oy, p, hurt=False):
    sq = p["squash"]; by = oy + sq
    # aura
    d.rounded_rectangle([ox - 2, by - 2, ox + 46, by + 36], 6, outline=A["glowDD"])
    if not p.get("notail"): as_tail(d, ox, by, p)
    # deck
    rrect(d, ox, by, ox + 44, by + 34 - sq, 4, A["hurt"] if hurt else A["body"], A["ink"])
    rect(d, ox + 2, by + 2, ox + 42, by + 3, A["bodyL"])
    # transport keys on top (play, stop, pause, ff) - like the real case
    keys = [A["green"], A["red"], A["yellow"], A["green"]]
    press = p.get("press", -1)
    for i, c in enumerate(keys):
        kx = ox + 4 + i * 7; ky = by - 3 + (2 if i == press else 0)
        rect(d, kx, ky, kx + 4, by - 1, c); d.line([kx, ky, kx + 4, ky], fill=A["white"] if i != press else c)
    # power knob + KC diamond
    disc(d, ox + 38, by + 7, 2, A["white"], A["ink"])
    # cassette window = face
    rrect(d, ox + 5, by + 7, ox + 39, by + 21, 3, A["win"], A["ink"])
    rect(d, ox + 7, by + 8, ox + 37, by + 8, A["winL"])
    d.line([ox + 14, by + 19, ox + 30, by + 19], fill=A["tape"])               # tape between the reels
    as_reel(d, ox + 13, by + 14, p, 0); as_reel(d, ox + 31, by + 14, p, 1)
    as_mouth(d, ox, by, p)
    # AUTO STOP SYSTEM stripe
    rect(d, ox + 6, by + 29 - sq, ox + 15, by + 30 - sq, A["green"]); rect(d, ox + 17, by + 29 - sq, ox + 26, by + 30 - sq, A["red"]); rect(d, ox + 28, by + 29 - sq, ox + 38, by + 30 - sq, A["white"])
    # speaker slots on the sides
    for i in range(3): d.line([ox + 40, by + 24 + i * 2, ox + 42, by + 22 + i * 2], fill=A["bodyD"])
    return by

def as_arms(d, ox, by, p):
    a = p["arms"]; L0 = (ox + 1, by + 18); R0 = (ox + 43, by + 18)
    if a == "down":     as_arm(d, *L0, ox - 4, by + 26); as_arm(d, *R0, ox + 48, by + 26)
    elif a == "up":     as_arm(d, *L0, ox - 5, by + 4);  as_arm(d, *R0, ox + 49, by + 4)
    elif a == "windup": as_arm(d, *L0, ox - 7, by + 12); as_arm(d, *R0, ox + 46, by + 10)
    elif a == "punch":  as_arm(d, *L0, ox - 4, by + 24); as_arm(d, *R0, ox + 56, by + 16)
    elif a == "guard":  as_arm(d, *L0, ox - 3, by + 14); as_arm(d, *R0, ox + 49, by + 12)
    elif a == "flail":  as_arm(d, *L0, ox - 7, by + 6);  as_arm(d, *R0, ox + 50, by + 30)
    elif a == "pump":   as_arm(d, *L0, ox - 4, by + 26); as_arm(d, *R0, ox + 50, by + 0)
    elif a == "play":   as_arm(d, *L0, ox + 8, by - 2);  as_arm(d, *R0, ox + 49, by + 24)   # presses its own PLAY key

def as_fx(d, p, ox, by):
    for f in p["fx"]:
        if f == "notes":
            for i, (x, y) in enumerate(((ox + 50, by - 2), (ox - 6, by - 6), (ox + 40, by - 12))):
                note(d, x, y - ((p["t"] + i) % 3) * 2, [A["green"], A["glow"], A["yellow"]][i])
        elif f == "tape":            # unspooled tape whips out to the right
            n = 2 + p["t"]
            pts = [(ox + 31, by + 19)] + [(ox + 44 + i * 5, by + 16 + (4 if i % 2 else -3)) for i in range(n)]
            d.line(pts, fill=A["tape"], width=2)
        elif f == "impact": star(d, ox + 60, by + 14, 7, A["white"]); star(d, ox + 60, by + 14, 3, A["glow"])
        elif f == "chargeR":
            for r in (5, 9): d.arc([ox + 44 - r, by + 14 - r, ox + 44 + r, by + 14 + r], 300, 60, fill=A["glow"])
        elif f == "speed":
            for i in range(3): d.line([ox - 12, by + 8 + i * 8, ox - 4, by + 8 + i * 8], fill=A["glowD"])
        elif f == "hitL": star(d, ox - 2, by + 12, 6, A["white"]); star(d, ox - 2, by + 12, 3, A["red"])
        elif f == "stars":
            for i in range(3): plus(d, ox + 8 + i * 12 + p["t"] * 2, by - 6 + (i % 2) * 3, A["yellow"], 2)
        elif f == "sweat": d.ellipse([ox + 40, by - 2, ox + 43, by + 3], fill=A["cyan"])
        elif f == "sparkle":
            for (x, y) in ((ox - 6, by), (ox + 52, by + 4), (ox + 22, by - 10) if p["t"] else (ox + 50, by + 30)): plus(d, x, y, A["glow"], 2)
        elif f == "wisp":            # ghost puffs drifting off
            for i in range(3):
                x = ox + 4 + i * 16 + (p["t"] % 2) * 2; y = by + 40 + i % 2 * 2 - p["t"] % 3
                disc(d, x, y, 1, A["glowD"])

def autostop(p):
    im = new(); d = ImageDraw.Draw(im)
    ox, oy = 9 + p["dx"], 12 + p["dy"]
    if p.get("ko") == "down":
        # tail gone, the deck has dropped to the floor, its ghost drifting out of the window
        q = dict(p); q["eyes"] = "x"; q["mouth"] = "flat"; q["squash"] = 2; q["feet"] = "stand"; q["notail"] = True
        by = as_body(d, ox, oy + 11, q)
        gx, gy = ox + 22 + (p["t"] % 2), by - 10
        disc(d, gx, gy, 5, A["glow"], A["glowD"]); d.polygon([(gx - 5, gy), (gx + 5, gy), (gx + 2, gy + 9), (gx - 1, gy + 6), (gx - 4, gy + 9)], fill=A["glow"])
        px(d, gx - 2, gy - 1, A["ink"]); px(d, gx + 2, gy - 1, A["ink"]); d.line([gx - 1, gy + 2, gx + 1, gy + 2], fill=A["ink"])
        for i in range(3): plus(d, ox + 40 + i * 5, by - 4 - i * 3, A["glow"], 1)
        return im
    by = as_body(d, ox, oy, p, hurt=p["lcd"] == "hurt")
    as_arms(d, ox, by, p)
    as_fx(d, p, ox, by)
    if p.get("ko") == "fall":
        im = im.rotate(-25, resample=Image.NEAREST, center=(34, 50), translate=(6, 4))
    return im

AUTOSTOP_FRAMES = [
    # idle 0-7: hovering, reels turning, tail fluttering
    P(t=0, eyes="smug", mouth="smirk"), P(t=1, dy=-1, eyes="smug", mouth="smirk"), P(t=2, dy=-2, eyes="look_r", mouth="flat"), P(t=3, dy=-1, eyes="look_r", mouth="flat"),
    P(t=4, eyes="look_l", mouth="smirk"), P(t=5, dy=1, eyes="smug", mouth="smirk"), P(t=6, dy=1, eyes="blink", mouth="smirk"), P(t=7, eyes="smug", mouth="smirk", fx=("wisp",)),
    # flourish 8-11: presses its own PLAY and grooves
    P(t=0, arms="play", press=0, eyes="smug", mouth="eq"), P(t=2, dy=-2, arms="pump", eyes="happy", mouth="eq", fx=("notes",)),
    P(t=4, dy=-3, arms="up", eyes="happy", mouth="eq", fx=("notes",), feet="air"), P(t=6, dy=-1, arms="pump", eyes="happy", mouth="eq", fx=("notes", "sparkle")),
    # attack 12-17: rewind (wind-up), fast-forward lunge, tape whip
    P(dx=-3, dy=1, squash=1, arms="windup", eyes="focus", mouth="grit", spin=-3, t=1, press=1),
    P(dx=-3, dy=1, squash=1, arms="windup", eyes="angry", mouth="grit", spin=-3, t=3, fx=("chargeR",)),
    P(dx=3, arms="punch", eyes="angry", mouth="yell", spin=4, t=1, press=3, fx=("speed", "tape")),
    P(dx=4, arms="punch", eyes="wide", mouth="yell", spin=4, t=3, fx=("tape", "impact")),
    P(dx=2, arms="punch", eyes="focus", mouth="grit", t=2, fx=("tape",)),
    P(dx=1, arms="guard", eyes="smug", mouth="smirk", t=3),
    # hurt 18-19
    P(dx=-5, dy=1, lcd="hurt", eyes="x", mouth="frown", arms="flail", fx=("hitL",)),
    P(dx=-2, eyes="dizzy", mouth="wobble", arms="down", fx=("sweat",), t=2),
    # happy 20-22
    P(dy=2, squash=2, eyes="happy", mouth="grin", arms="down"),
    P(dy=-6, eyes="happy", mouth="grin", arms="up", feet="air", fx=("sparkle", "notes"), t=0),
    P(dy=0, squash=1, eyes="happy", mouth="grin", arms="up", fx=("wisp",), t=1),
    # knocked out 23-25
    P(dx=-2, eyes="dizzy", mouth="wobble", arms="flail", fx=("stars",), t=0),
    P(dx=-2, eyes="x", mouth="frown", arms="flail", ko="fall"),
    P(ko="down", t=0),
    # battle-ready 26-29
    P(arms="guard", eyes="focus", mouth="smirk", t=0), P(dy=-1, arms="guard", eyes="focus", mouth="smirk", t=2),
    P(dy=-2, arms="guard", eyes="focus", mouth="smirk", t=4), P(dy=-1, arms="guard", eyes="angry", mouth="grit", t=6),
    # victory 30-31
    P(dy=-4, arms="pump", eyes="happy", mouth="grin", feet="air", fx=("sparkle", "notes"), t=0),
    P(dy=-2, arms="up", eyes="smug", mouth="grin", fx=("sparkle", "notes"), t=1),
]

def sheet(fn, frames, name):
    ims = [fn(p) for p in frames]
    assert len(ims) == 32
    sh = Image.new("RGBA", (W * len(ims), H), (0, 0, 0, 0))
    for i, fr in enumerate(ims): sh.paste(fr, (i * W, 0), fr)
    sh.save(os.path.join(HERE, f"{name}_sheet.png"))
    # preview: 8 per row, 3x
    prev = Image.new("RGB", (W * 8, H * 4), (16, 18, 28))
    for i, fr in enumerate(ims): prev.paste(fr, ((i % 8) * W, (i // 8) * H), fr)
    prev.resize((prev.width * 3, prev.height * 3), Image.NEAREST).save(os.path.join(HERE, f"{name}_preview.png"))
    return sh

if __name__ == "__main__":
    sheet(gamma, GAMMA_FRAMES, "gamma"); sheet(lilboom, LILBOOM_FRAMES, "lilboom"); sheet(autostop, AUTOSTOP_FRAMES, "hifihero")
    print("ok")
