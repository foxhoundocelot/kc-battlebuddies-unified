// ========================================================================================
// HANDHELD :: hh_sprites.h
// Creature sprites (from assets/sprites via tools/sprite2h.py) and the blitter that draws
// them into the screen buffer at 1/2x, 1x, 2x or 3x. Unknown creatures get a mystery orb.
// Frame map (32 per creature, see assets/sprites/draw.py):
//   0-7 idle | 8-11 flourish | 12-17 attack | 18-19 hurt | 20-22 happy | 23-25 KO | 26-29 ready | 30-31 victory
// ========================================================================================
#pragma once
#if HH_BUILTIN_SPRITES
#include "hh_sprites_data.h"
#endif

#define SPR_W 64
#define SPR_H 64
enum { SPR_IDLE = 0, SPR_FLOURISH = 8, SPR_ATTACK = 12, SPR_HURT = 18, SPR_HAPPY = 20, SPR_KO = 23, SPR_READY = 26, SPR_VICTORY = 30, SPR_FRAMES = 32 };

struct HHSpriteSet { const char* name; const uint16_t* pal; const uint8_t* pix; uint16_t accent; int8_t facing; };   // facing: +1 art faces right, -1 left
#if HH_BUILTIN_SPRITES
static const HHSpriteSet HH_SPRITES[] = {
    { "Gamma Game", SPR_GAMMA_PAL,   SPR_GAMMA_PIX,   0x3D1F, +1 },   // accent: screen blue
    { "Lil Boom",   SPR_LILBOOM_PAL, SPR_LILBOOM_PIX, 0xA45F, -1 },   // accent: speaker purple
};
#endif

// Sprites downloaded from buddies over the radio (hh_spriteshare.h)
#define HH_DYN_SPRITES 6
struct HHDynSprite { bool used; char name[12]; uint32_t id; HHSpriteSet set; uint16_t pal[64]; uint8_t* pix; };
static HHDynSprite hhDyn[HH_DYN_SPRITES];
static HHDynSprite* hhDynSlot(const char* name) {
    for (auto& d : hhDyn) if (d.used && strcmp(d.name, name) == 0) return &d;
    for (auto& d : hhDyn) if (!d.used) return &d;
    return &hhDyn[0];
}
uint32_t hhDynId(const char* name) { for (auto& d : hhDyn) if (d.used && strcmp(d.name, name) == 0) return d.id; return 0; }

const HHSpriteSet* hhSpriteFor(const char* name) {
    for (auto& d : hhDyn) if (d.used && strcmp(d.name, name) == 0) return &d.set;
#if HH_BUILTIN_SPRITES
    for (auto& s : HH_SPRITES) if (strcmp(s.name, name) == 0) return &s;
#endif
    return nullptr;
}

// Which frame a buddy should show right now.
// ctx: 0 calm | 1 in a battle (ready stance) | 2 just won (victory)
static uint32_t hhNameHash(const char* s) { uint32_t h = 2166136261u; while (*s) { h ^= (uint8_t)*s++; h *= 16777619u; } return h; }
int hhPoseFrame(const HHBuddy& b, unsigned long now, uint8_t ctx = 0) {
    if (b.maxHp > 0 && b.hp <= 0 && b.koSince) {
        unsigned long t = now - b.koSince;
        return t < 260 ? SPR_KO : t < 520 ? SPR_KO + 1 : SPR_KO + 2;
    }
    if (b.hitAt && now >= b.hitAt && now < b.hitAt + HH_HURT_MS) return (now - b.hitAt) < 260 ? SPR_HURT : SPR_HURT + 1;
    if (now < b.hurtUntil) return (b.hurtUntil - now) > HH_HURT_MS - 260 ? SPR_HURT : SPR_HURT + 1;
    if (now < b.attackUntil) {
        int i = (int)(now + HH_ATTACK_MS - b.attackUntil) / (HH_ATTACK_MS / 6);
        return SPR_ATTACK + (i < 0 ? 0 : i > 5 ? 5 : i);
    }
    if (ctx == 2) return SPR_VICTORY + (int)((now / 300) & 1);
    if (now < b.happyUntil) { static const uint8_t J[] = { 0, 1, 1, 2 }; return SPR_HAPPY + J[(now / 170) % 4]; }
    if (ctx == 1) return SPR_READY + (int)((now / 190) % 4);
    // calm: breathing loop, and every ~14 s a little flourish (game on Gamma's screen, bass drop on Lil Boom)
    unsigned long ph = (now + hhNameHash(b.name) % 9000) % 14000;
    if (ph < 1600) return SPR_FLOURISH + (int)((ph / 200) % 4);
    return SPR_IDLE + (int)((now / 260) % 8);
}

static inline uint16_t hhSwapGrey(uint16_t sw) {
    uint16_t c = (sw >> 8) | (sw << 8);
    int r = (c >> 11) << 3, g = ((c >> 5) & 63) << 2, b = (c & 31) << 3;
    int l = (r * 77 + g * 150 + b * 29) >> 8; l = l * 3 / 5 + 20;
    uint16_t o = ((l & 0xF8) << 8) | ((l & 0xFC) << 3) | (l >> 3);
    return (o >> 8) | (o << 8);
}

// mode: 0 normal, 1 white flash, 2 greyed out (offline)
// scale: 0 = half size (32x32), 1..3 = whole multiples
void hhDrawSprite(LGFX_Sprite& c, const HHSpriteSet* set, int frame, int x, int y, int scale, uint8_t mode = 0, bool flip = false) {
    uint16_t* buf = (uint16_t*)c.getBuffer();
    if (!buf || !set) return;
    const int W = c.width(), H = c.height();
    const uint8_t* src = set->pix + frame * SPR_W * SPR_H;
    const uint16_t* pal = set->pal;               // always 64 entries (see tools/sprite2h.py)
    if (scale == 0) {
        for (int sy = 0; sy < SPR_H; sy += 2) {
            int py = y + sy / 2; if (py < 0 || py >= H) continue;
            for (int sx = 0; sx < SPR_W; sx += 2) {
                int fx = flip ? SPR_W - 2 - sx : sx;
                uint8_t v = pgm_read_byte(src + sy * SPR_W + fx);
                if (!v) { v = pgm_read_byte(src + (sy + 1) * SPR_W + fx + 1); if (!v) continue; }
                int px = x + sx / 2; if (px < 0 || px >= W) continue;
                uint16_t col = mode == 1 ? 0xFFFF : mode == 2 ? hhSwapGrey(pal[v]) : pal[v];
                buf[py * W + px] = col;
            }
        }
        return;
    }
    for (int sy = 0; sy < SPR_H; sy++) {
        for (int sx = 0; sx < SPR_W; sx++) {
            uint8_t v = pgm_read_byte(src + sy * SPR_W + (flip ? SPR_W - 1 - sx : sx));
            if (!v) continue;
            uint16_t col = mode == 1 ? 0xFFFF : mode == 2 ? hhSwapGrey(pal[v]) : pal[v];
            for (int dy = 0; dy < scale; dy++) {
                int py = y + sy * scale + dy; if (py < 0 || py >= H) continue;
                uint16_t* row = buf + py * W;
                for (int dx = 0; dx < scale; dx++) { int px = x + sx * scale + dx; if (px >= 0 && px < W) row[px] = col; }
            }
        }
    }
}

// A buddy we have no art for: a glowing mystery orb with its initial
void hhDrawMystery(LGFX_Sprite& c, const char* name, int x, int y, int size, unsigned long now, uint8_t mode = 0) {
    int r = size * 3 / 8, cx = x + size / 2, cy = y + size / 2 + (int)(sinf(now * 0.004f) * size / 32);
    uint16_t base = mode == 2 ? 0x630C : 0x8010, rim = mode == 2 ? 0x9CD3 : 0xF81F;
    c.fillCircle(cx, cy, r, base);
    c.fillCircle(cx - r / 3, cy - r / 3, r / 3, mode == 2 ? 0x7BCF : 0xB01F);
    c.drawCircle(cx, cy, r, rim);
    c.drawCircle(cx, cy, r + 2 + (int)((now / 120) % 3), rim);
    char ch[2] = { name && name[0] ? name[0] : '?', 0 };
    if (size >= 96) c.setFont(&fonts::FreeSansBold18pt7b); else if (size >= 48) c.setFont(&fonts::FreeSansBold9pt7b); else c.setFont(&fonts::Font2);
    c.setTextDatum(middle_center); c.setTextColor(TFT_WHITE);
    c.drawString(ch, cx, cy + 1);
    c.setTextDatum(top_left);
}

// Draw buddy b in a size x size box (size 32, 64, 128 or 192).
// face: 0 = as drawn, +1 = make it face right, -1 = face left.  ctx: see hhPoseFrame.
void hhDrawBuddy(LGFX_Sprite& c, const HHBuddy& b, int x, int y, int size, unsigned long now, bool offline = false, int8_t face = 0, uint8_t ctx = 0) {
    const HHSpriteSet* set = hhSpriteFor(b.name);
    bool hurtFlash = (now < b.hurtUntil && now + HH_HURT_MS - b.hurtUntil < 160) || (b.hitAt && now >= b.hitAt && now < b.hitAt + 160);
    uint8_t mode = offline ? 2 : (hurtFlash && ((now / 50) & 1)) ? 1 : 0;
    if (!set) { hhDrawMystery(c, b.name, x, y, size, now, mode); return; }
    int scale = size >= 192 ? 3 : size >= 128 ? 2 : size >= 64 ? 1 : 0;
    bool flip = face != 0 && face != set->facing;
    hhDrawSprite(c, set, offline ? SPR_IDLE : hhPoseFrame(b, now, ctx), x, y, scale, mode, flip);
}
