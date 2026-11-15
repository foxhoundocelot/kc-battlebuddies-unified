// ========================================================================================
// ARCADE MODULE (FEATURE_ARCADE) :: games/cart3_paddle.h
// Cartridge 3: Cyber Breaker — Breakout / Arkanoid style brick breaker.
// ========================================================================================
#pragma once

// ========================================================================================
// CARTRIDGE 3: CYBER BREAKER
//   * 6 hand-built layouts (flash), cycling with a speed bump every loop
//   * normal / 2-hit armoured (cracks) / indestructible steel bricks
//   * paddle hit position steers the ball, combo counter for consecutive breaks
//   * drop power-ups: W = wide paddle, M = multi-ball, S = slow ball
//   * ball trail, brick shards, score pop-ups, LEVEL banners, level-clear fanfare
// Layout: y0..7 status strip, playfield x0..106 / y8..55, side panel x107..127 below
// the mini face, y56..63 ticker.
// ========================================================================================

// ---- Playfield geometry ----
#define BRK_FX0      1      // inner left
#define BRK_FX1    105      // inner right
#define BRK_FY0      9      // inner top
#define BRK_COLS    10
#define BRK_ROWS     5
#define BRK_GX       3      // grid origin
#define BRK_GY      13
#define BRK_CW      10      // cell pitch
#define BRK_CH       6
#define BRK_BW       9      // drawn brick size
#define BRK_BH       5
#define BRK_PAD_Y   51      // paddle top
#define BRK_PAD_W   16
#define BRK_PAD_WW  24      // wide paddle
#define BRK_MAX_BALLS 3
#define BRK_MAX_CAPS  2
#define BRK_LEVELS    6

// ---- Brick codes in the grid ----
enum : uint8_t { BRK_EMPTY = 0, BRK_N1, BRK_N2, BRK_N3, BRK_ARMOR, BRK_CRACKED, BRK_STEEL };
enum : uint8_t { BRK_PU_WIDE = 0, BRK_PU_MULTI, BRK_PU_SLOW };
enum : uint8_t { BRK_PH_SERVE = 0, BRK_PH_PLAY, BRK_PH_CLEAR };

// Layouts: '.' empty, a/b/c normal (looks), A armoured (2 hits), X steel (unbreakable)
const char BRK_LAYOUTS[BRK_LEVELS][BRK_ROWS][BRK_COLS + 1] PROGMEM = {
    {   // 1: warm-up wall
        ".aaaaaaaa.",
        ".bbbbbbbb.",
        ".cccccccc.",
        ".bbbbbbbb.",
        "..........",
    },
    {   // 2: invader
        "..a....a..",
        "...bbbb...",
        "..AbAAbA..",
        ".cccccccc.",
        ".c.c..c.c.",
    },
    {   // 3: diamond with a steel core
        "....AA....",
        "..abbbba..",
        ".AccXXccA.",
        "..abbbba..",
        "....AA....",
    },
    {   // 4: fortress
        "AAAAAAAAAA",
        "abbbbbbbba",
        "a.cXccXc.a",
        "a........a",
        "a.X....X.a",
    },
    {   // 5: checkerboard
        "a.b.c.b.a.",
        ".A.A.A.A.A",
        "c.b.a.b.c.",
        ".X.b..b.X.",
        "a.a.a.a.a.",
    },
    {   // 6: Gamma's own face (rude)
        "bbbbbbbbbb",
        "bAAbbbbAAb",
        "bAAbccbAAb",
        "bbbbXXbbbb",
        "cc.cccc.cc",
    },
};

const char* const BRK_LEVEL_NAMES[BRK_LEVELS] = {
    "WARM-UP", "INVADER", "DIAMOND", "FORTRESS", "CHECKER", "GAMMA FACE"
};

// Non-blocking level-clear fanfare (played one note every other frame)
const uint16_t BRK_FANFARE[] = { 1047, 1319, 1568, 2093, 1568, 2093, 2637 };
#define BRK_FANFARE_LEN 7

struct BrkBall {
    float x, y, vx, vy;
    int8_t tx[2], ty[2];      // trail
    bool active;
};

struct BrkCapsule {
    float y;
    int8_t x;
    uint8_t type;
    bool active;
};

struct BreakerState {
    uint8_t grid[BRK_ROWS][BRK_COLS];
    BrkBall balls[BRK_MAX_BALLS];
    BrkCapsule caps[BRK_MAX_CAPS];
    float padX, padV;
    float speed;              // base ball speed (px/frame)
    uint8_t level;            // 0-based, keeps counting past BRK_LEVELS
    uint8_t phase;
    uint8_t left;             // breakable bricks remaining
    uint8_t total;
    uint8_t combo, bestCombo;
    uint8_t padHits;
    uint8_t heldFrames;
    uint8_t fanfareIdx;
    int8_t serveOffset;
    int8_t aiAim;             // demo AI: where on the paddle to take the ball
    uint8_t padFlash, wallFlashL, wallFlashR, wallFlashT;
    uint8_t lastHitR, lastHitC, hitFlash;
    unsigned long phaseUntil;
    unsigned long wideUntil, slowUntil;
    unsigned long levelStart;
    unsigned long lastBreak;
    bool started;
    bool steelQuipDone;
    unsigned long lastFrame;
} brk;

void evaluatePlaySessionScore(uint16_t score);

// ---------------------------------------------------------------- helpers
static inline uint8_t brkMinU8(uint8_t a, uint8_t b) { return a < b ? a : b; }
float brkPadW() { return (millis() < brk.wideUntil) ? BRK_PAD_WW : BRK_PAD_W; }

float brkBallSpeed() {
    float s = brk.speed;
    if (millis() < brk.slowUntil) s *= 0.68f;
    return s;
}

void brkSetVel(BrkBall& b, float angleRad) {
    float s = brkBallSpeed();
    b.vx = sinf(angleRad) * s;
    b.vy = -cosf(angleRad) * s;
}

// Keep the ball's speed in step with the current target (slow power-up, speed-up)
void brkNormalize(BrkBall& b) {
    float target = brkBallSpeed();
    float cur = sqrtf(b.vx * b.vx + b.vy * b.vy);
    if (cur < 0.01f) return;
    float k = target / cur;
    b.vx *= k; b.vy *= k;
    // never let it go near-horizontal (endless side-to-side rallies)
    float minVy = target * 0.38f;
    if (fabsf(b.vy) < minVy) {
        float sgn = (b.vy < 0) ? -1.0f : 1.0f;
        b.vy = sgn * minVy;
        float vx2 = target * target - minVy * minVy;
        b.vx = (b.vx < 0 ? -1.0f : 1.0f) * sqrtf(vx2 > 0 ? vx2 : 0);
    }
}

void brkLoadLevel() {
    uint8_t L = brk.level % BRK_LEVELS;
    brk.left = 0;
    for (uint8_t r = 0; r < BRK_ROWS; r++) {
        for (uint8_t c = 0; c < BRK_COLS; c++) {
            char ch = (char)pgm_read_byte(&BRK_LAYOUTS[L][r][c]);
            uint8_t t = BRK_EMPTY;
            switch (ch) {
                case 'a': t = BRK_N1; break;
                case 'b': t = BRK_N2; break;
                case 'c': t = BRK_N3; break;
                case 'A': t = BRK_ARMOR; break;
                case 'X': t = BRK_STEEL; break;
                default: break;
            }
            // later loops: some plain bricks get armour
            if (brk.level >= BRK_LEVELS && t == BRK_N2 && ((r + c) & 3) == 0) t = BRK_ARMOR;
            brk.grid[r][c] = t;
            if (t != BRK_EMPTY && t != BRK_STEEL) brk.left++;
        }
    }
    brk.total = brk.left;
    brk.speed = 1.75f + 0.1f * (float)(brk.level < 8 ? brk.level : 8);
    brk.levelStart = millis();
    brk.steelQuipDone = false;
    brk.lastBreak = millis();
}

// Park one ball on the paddle, everything else off
void brkServe() {
    for (auto& b : brk.balls) b.active = false;
    for (auto& c : brk.caps) c.active = false;
    brk.wideUntil = 0; brk.slowUntil = 0;
    BrkBall& b = brk.balls[0];
    b.active = true;
    brk.serveOffset = (int8_t)random(-4, 5);
    b.x = brk.padX + brkPadW() / 2 + brk.serveOffset;
    b.y = BRK_PAD_Y - 2;
    for (uint8_t i = 0; i < 2; i++) { b.tx[i] = (int8_t)b.x; b.ty[i] = (int8_t)b.y; }
    b.vx = 0; b.vy = 0;
    brk.combo = 0;
    brk.lastBreak = millis();
    brk.phase = BRK_PH_SERVE;
    brk.phaseUntil = millis() + 1500;
}

void brkLaunch() {
    BrkBall& b = brk.balls[0];
    float off = (float)brk.serveOffset / 8.0f + brk.padV * 0.08f;
    off = constrain(off, -0.6f, 0.6f);
    if (fabsf(off) < 0.15f) off = (random(0, 2) ? 0.2f : -0.2f);
    brkSetVel(b, off);
    brk.phase = BRK_PH_PLAY;
    triggerBuzzerChirp(1760, 18);
}

void brkStartLevel(bool isAttract) {
    brkLoadLevel();
    brkServe();
    char buf[16];
    snprintf(buf, sizeof(buf), "LEVEL %u", (unsigned)(brk.level + 1));
    arcadeBanner(buf, isAttract ? 1100 : 1300);
}

void brkSpawnCapsule(int x, int y) {
    for (auto& c : brk.caps) {
        if (c.active) continue;
        c.active = true;
        c.x = (int8_t)constrain(x - 4, BRK_FX0 + 1, BRK_FX1 - 9);
        c.y = (float)y;
        uint8_t r = random(0, 10);
        c.type = (r < 4) ? BRK_PU_WIDE : (r < 7) ? BRK_PU_MULTI : BRK_PU_SLOW;
        return;
    }
}

void brkApplyPowerup(uint8_t type, bool isAttract) {
    unsigned long now = millis();
    activeSessionScore += 5;
    triggerBuzzerChirp(2400, 30);
    executeCoinPulse(20);
    arcadePopup((int)(brk.padX + brkPadW() / 2), BRK_PAD_Y - 3,
                type == BRK_PU_WIDE ? "WIDE" : type == BRK_PU_MULTI ? "MULTI" : "SLOW");
    bool talk = !isAttract && now > speechBubbleEndTime;
    if (type == BRK_PU_WIDE) {
        // keep the paddle centred while it grows
        if (now >= brk.wideUntil) brk.padX -= (BRK_PAD_WW - BRK_PAD_W) / 2;
        brk.wideUntil = now + 12000;
        if (talk) uiSay("Training wheels: on.", 2600);
    } else if (type == BRK_PU_SLOW) {
        brk.slowUntil = now + 9000;
        for (auto& b : brk.balls) if (b.active) brkNormalize(b);
        if (talk) uiSay("Bullet time. You need it.", 2800);
    } else {
        BrkBall* src = nullptr;
        for (auto& b : brk.balls) if (b.active) { src = &b; break; }
        if (!src) return;
        float base = atan2f(src->vx, -src->vy);
        int spawned = 0;
        for (auto& b : brk.balls) {
            if (b.active) continue;
            b = *src;
            brkSetVel(b, base + (spawned == 0 ? 0.55f : -0.55f));
            if (b.vy > 0) b.vy = -b.vy;
            spawned++;
        }
        if (talk) uiSay("Chaos mode. Keep up.", 2600);
    }
    setMiniFaceReaction(EYE_VERY_HAPPY, 700);
    brk.padX = constrain(brk.padX, (float)BRK_FX0, (float)(BRK_FX1 + 1) - brkPadW());
}

// Ball (centre bx,by, 3x3) vs brick grid. Returns true + cell on overlap.
bool brkFindBrick(float bx, float by, uint8_t& hr, uint8_t& hc) {
    int x0 = (int)floorf(bx) - 1, x1 = (int)floorf(bx) + 1;
    int y0 = (int)floorf(by) - 1, y1 = (int)floorf(by) + 1;
    int c0 = (x0 - BRK_GX) / BRK_CW, c1 = (x1 - BRK_GX) / BRK_CW;
    int r0 = (y0 - BRK_GY) / BRK_CH, r1 = (y1 - BRK_GY) / BRK_CH;
    if (x1 < BRK_GX || y1 < BRK_GY) return false;
    if (x0 < BRK_GX) c0 = 0;
    if (y0 < BRK_GY) r0 = 0;
    for (int r = r0; r <= r1; r++) {
        if (r < 0 || r >= BRK_ROWS) continue;
        for (int c = c0; c <= c1; c++) {
            if (c < 0 || c >= BRK_COLS) continue;
            if (brk.grid[r][c] == BRK_EMPTY) continue;
            int bx0 = BRK_GX + c * BRK_CW, by0 = BRK_GY + r * BRK_CH;
            if (x1 < bx0 || x0 > bx0 + BRK_BW - 1 || y1 < by0 || y0 > by0 + BRK_BH - 1) continue;
            hr = (uint8_t)r; hc = (uint8_t)c;
            return true;
        }
    }
    return false;
}

void brkHitBrick(uint8_t r, uint8_t c, bool isAttract) {
    uint8_t& t = brk.grid[r][c];
    int cx = BRK_GX + c * BRK_CW + BRK_BW / 2;
    int cy = BRK_GY + r * BRK_CH + BRK_BH / 2;
    brk.lastHitR = r; brk.lastHitC = c; brk.hitFlash = 2;

    if (t == BRK_STEEL) {
        triggerBuzzerChirp(320, 10);
        arcadeBurst(cx, cy, 2, 0.8f);
        if (!isAttract && !brk.steelQuipDone && millis() > speechBubbleEndTime) {
            brk.steelQuipDone = true;
            uiSay("That one's load-bearing.", 2600);
        }
        return;
    }
    if (t == BRK_ARMOR) {
        t = BRK_CRACKED;
        activeSessionScore += 1;
        triggerBuzzerChirp(620, 14);
        arcadeBurst(cx, cy, 3, 0.9f);
        return;
    }

    bool wasArmor = (t == BRK_CRACKED);
    t = BRK_EMPTY;
    if (brk.left) brk.left--;
    brk.combo++;
    if (brk.combo > brk.bestCombo) brk.bestCombo = brk.combo;
    brk.lastBreak = millis();

    uint16_t pts = wasArmor ? 4 : 2;
    if (brk.combo >= 3) pts += brkMinU8(brk.combo - 2, 5);
    activeSessionScore += pts;

    // brick-row pitch: top rows sing higher, combos climb
    uint16_t f = 1900 - r * 170 + brkMinU8(brk.combo, 10) * 60;
    triggerBuzzerChirp(f, 16);
    arcadeBurst(cx, cy, wasArmor ? 7 : 5, wasArmor ? 1.5f : 1.2f);

    char buf[8];
    int popX = constrain(cx, 10, 96), popY = (cy < 22) ? cy + 8 : cy;
    if (brk.combo >= 3) {
        snprintf(buf, sizeof(buf), "x%u", (unsigned)brk.combo);
        arcadePopup(popX, popY, buf);
    } else if (wasArmor) {
        snprintf(buf, sizeof(buf), "+%u", (unsigned)pts);
        arcadePopup(popX, popY, buf);
    }

    if (brk.combo == 4 || brk.combo == 8 || brk.combo == 12) {
        if (!isAttract) recordGoodPlay(brk.combo >= 8 ? 2 : 1);
        else setMiniFaceReaction(EYE_SMUG, 600);
        executeCoinPulse(25);
    } else if (isAttract || brk.combo < 4) {
        setMiniFaceReaction(isAttract ? EYE_DEVIOUS_GRIN : EYE_HAPPY, 300);
    }

    // drops: armoured bricks are generous
    if (random(0, 100) < (wasArmor ? 45 : 11)) brkSpawnCapsule(cx, cy);
}

// Demo AI: predict where the most urgent ball crosses the paddle line (with wall folds)
float brkPredictLandX(const BrkBall& b) {
    if (b.vy <= 0.05f) return b.x;
    float t = ((BRK_PAD_Y - 2) - b.y) / b.vy;
    float x = b.x + b.vx * t;
    float lo = BRK_FX0 + 1, hi = BRK_FX1 - 1, span = hi - lo;
    float u = fmodf(x - lo, 2 * span);
    if (u < 0) u += 2 * span;
    return lo + (u > span ? 2 * span - u : u);
}

// Aim: choose where on the paddle to take the ball so it heads for a live brick
int8_t brkPickAim(float landX) {
    int bestC = -1, bestR = -1; float bestD = 9999;
    for (int r = BRK_ROWS - 1; r >= 0; r--) {
        for (int c = 0; c < BRK_COLS; c++) {
            uint8_t t = brk.grid[r][c];
            if (t == BRK_EMPTY || t == BRK_STEEL) continue;
            bool shielded = false;
            for (int rr = r + 1; rr < BRK_ROWS; rr++) if (brk.grid[rr][c] == BRK_STEEL) shielded = true;
            float d = (shielded ? 60 : 0) + fabsf((BRK_GX + c * BRK_CW + 4) - landX) + random(0, 30);
            if (d < bestD) { bestD = d; bestC = c; bestR = r; }
        }
    }
    if (bestC < 0) return 0;
    float dx = (BRK_GX + bestC * BRK_CW + 4) - landX;
    float dy = (float)(BRK_PAD_Y - (BRK_GY + bestR * BRK_CH + 2));
    float ang = atan2f(dx, dy);                    // desired angle from vertical
    float off = ang / 1.05f;                       // paddle maps +-1 -> +-60 deg
    off = constrain(off, -0.85f, 0.85f);
    return (int8_t)(off * (brkPadW() / 2));
}

// ---------------------------------------------------------------- drawing
void brkDrawBrick(int x, int y, uint8_t t, bool flash) {
    if (flash) { u8g2.drawBox(x, y, BRK_BW, BRK_BH); return; }
    switch (t) {
        case BRK_N1:   // solid, rounded corners, glint pixel
            u8g2.drawBox(x, y, BRK_BW, BRK_BH);
            u8g2.setDrawColor(0);
            u8g2.drawPixel(x, y); u8g2.drawPixel(x + BRK_BW - 1, y);
            u8g2.drawPixel(x, y + BRK_BH - 1); u8g2.drawPixel(x + BRK_BW - 1, y + BRK_BH - 1);
            u8g2.drawPixel(x + 2, y + 1);
            u8g2.setDrawColor(1);
            break;
        case BRK_N2:   // outline with a bar
            u8g2.drawFrame(x, y, BRK_BW, BRK_BH);
            u8g2.drawHLine(x + 2, y + 2, BRK_BW - 4);
            break;
        case BRK_N3:   // outline + dither
            u8g2.drawFrame(x, y, BRK_BW, BRK_BH);
            u8g2.drawPixel(x + 2, y + 2); u8g2.drawPixel(x + 4, y + 2); u8g2.drawPixel(x + 6, y + 2);
            u8g2.drawPixel(x + 3, y + 1); u8g2.drawPixel(x + 5, y + 1);
            u8g2.drawPixel(x + 3, y + 3); u8g2.drawPixel(x + 5, y + 3);
            break;
        case BRK_ARMOR:   // heavy plate with rivets
            u8g2.drawBox(x, y, BRK_BW, BRK_BH);
            u8g2.setDrawColor(0);
            u8g2.drawPixel(x + 1, y + 1); u8g2.drawPixel(x + BRK_BW - 2, y + 1);
            u8g2.drawPixel(x + 1, y + 3); u8g2.drawPixel(x + BRK_BW - 2, y + 3);
            u8g2.drawHLine(x + 3, y + 2, 3);
            u8g2.setDrawColor(1);
            break;
        case BRK_CRACKED:  // plate split by a zig-zag crack
            u8g2.drawBox(x, y, BRK_BW, BRK_BH);
            u8g2.setDrawColor(0);
            u8g2.drawPixel(x + 3, y);     u8g2.drawPixel(x + 4, y + 1);
            u8g2.drawPixel(x + 3, y + 2); u8g2.drawPixel(x + 5, y + 2);
            u8g2.drawPixel(x + 6, y + 3); u8g2.drawPixel(x + 5, y + 4);
            u8g2.drawPixel(x + 1, y + 3); u8g2.drawPixel(x + 2, y + 2);
            u8g2.setDrawColor(1);
            break;
        case BRK_STEEL:    // solid plate with hazard stripes: clearly not breakable
            u8g2.drawBox(x, y, BRK_BW, BRK_BH);
            u8g2.setDrawColor(0);
            for (int i = 1; i < BRK_BW - 1; i++)
                for (int j = 1; j < BRK_BH - 1; j++)
                    if (((i + j) % 3) == 0) u8g2.drawPixel(x + i, y + j);
            u8g2.setDrawColor(1);
            break;
        default: break;
    }
}

void brkDrawPaddle(int x, int w) {
    int y = BRK_PAD_Y;
    if (brk.padFlash) { u8g2.drawBox(x - 1, y - 1, w + 2, 4); }
    u8g2.drawHLine(x + 1, y, w - 2);
    u8g2.drawBox(x, y + 1, w, 2);
    u8g2.setDrawColor(0);
    u8g2.drawVLine(x + 2, y + 1, 1); u8g2.drawVLine(x + w - 3, y + 1, 1);   // energy caps
    if (brk.padFlash) u8g2.drawHLine(x + 1, y - 1, w - 2);
    u8g2.setDrawColor(1);
}

void brkDrawCapsule(const BrkCapsule& c) {
    int x = c.x, y = (int)c.y;
    // pill with an inverted letter; blinks its outline so it reads as "grab me"
    u8g2.drawRBox(x, y, 9, 7, 3);
    u8g2.setDrawColor(0);
    u8g2.setFont(u8g2_font_4x6_tr);
    u8g2.drawStr(x + 3, y + 6, c.type == BRK_PU_WIDE ? "W" : c.type == BRK_PU_MULTI ? "M" : "S");
    u8g2.setDrawColor(1);
    if ((millis() / 165) & 1) { u8g2.drawPixel(x - 1, y + 3); u8g2.drawPixel(x + 9, y + 3); }
}

void brkDrawPanel(bool isAttract) {
    unsigned long now = millis();
    const int px = 108, pw = 19;
    u8g2.drawFrame(px - 1, 15, pw + 2, 41);
    u8g2.setFont(u8g2_font_4x6_tr);
    u8g2.drawStr(px + 2, 22, "LVL");
    char buf[8];
    snprintf(buf, sizeof(buf), "%02u", (unsigned)((brk.level + 1) % 100));
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(px + 3, 32, buf);

    // bricks-remaining meter
    u8g2.drawFrame(px + 1, 34, pw - 2, 4);
    int fill = brk.total ? (int)((pw - 4) * (uint16_t)brk.left / brk.total) : 0;
    if (fill > 0) u8g2.drawBox(px + 2, 35, fill, 2);

    // combo or active power-up
    u8g2.setFont(u8g2_font_4x6_tr);
    if (brk.combo >= 2 && now - brk.lastBreak < 2500) {
        snprintf(buf, sizeof(buf), "x%u", (unsigned)brk.combo);
        int w = u8g2.getStrWidth(buf);
        u8g2.drawBox(px, 39, pw, 8);
        u8g2.setDrawColor(0); u8g2.drawStr(px + (pw - w) / 2, 45, buf); u8g2.setDrawColor(1);
    } else {
        if (isAttract) u8g2.drawStr(px + 1, 45, "AUTO");
        else {   // best combo this run
            snprintf(buf, sizeof(buf), "Bx%u", (unsigned)brkMinU8(brk.bestCombo, 99));
            u8g2.drawStr(px + 1, 45, buf);
        }
    }
    // power-up timers (W = wide, S = slow) as draining bars
    int y = 49;
    if (now < brk.wideUntil) {
        u8g2.drawStr(px + 1, y + 5, "W");
        u8g2.drawBox(px + 6, y + 1, (int)((brk.wideUntil - now) * 12 / 12000), 2);
    }
    if (now < brk.slowUntil) {
        if (now >= brk.wideUntil) u8g2.drawStr(px + 1, y + 5, "S");
        u8g2.drawBox(px + 6, y + 4, (int)((brk.slowUntil - now) * 12 / 9000), 2);
    }
}

// ---------------------------------------------------------------- init
void initPaddleGame() {
    resetArcadeRun();
    memset(&brk, 0, sizeof(brk));
    brk.level = 0;
    brk.padX = (BRK_FX0 + BRK_FX1) / 2 - BRK_PAD_W / 2;
    brkLoadLevel();
    brkServe();
    brk.started = false;
    currentStreak = 0;
    consecutiveDamage = 0;
    miniFaceExpr = faceResolve(PROFILE_HOME_EXPR);
}

// ---------------------------------------------------------------- update
void updatePaddle(bool isAttract) {
    if (!arcadeFrameReady(brk.lastFrame)) return;
    unsigned long now = millis();
    checkPeriodicChatter(now);

    if (!brk.started) {
        brk.started = true;
        if (!isAttract) arcadeStartIntro("CYBER BREAKER", "SMASH THE FIREWALL", 1600);
        char buf[16];
        snprintf(buf, sizeof(buf), "LEVEL %u", (unsigned)(brk.level + 1));
        arcadeBanner(buf, isAttract ? 1100 : 2900);
        brk.levelStart = now + (isAttract ? 0 : 1600);
        brk.phaseUntil = now + (isAttract ? 1200 : 3000);
    }
    if (!isAttract && arcadeIntroActive()) { arcadeDrawIntro(); return; }

    float padW = brkPadW();

    // ---- paddle control ----
    float oldPad = brk.padX;
    if (isAttract) {
        // follow the most urgent descending ball (or a falling capsule if calm)
        float target = brk.padX + padW / 2;
        BrkBall* urgent = nullptr; float bestT = 9999;
        for (auto& b : brk.balls) {
            if (!b.active || brk.phase != BRK_PH_PLAY) continue;
            if (b.vy > 0) {
                float t = ((BRK_PAD_Y - 2) - b.y) / b.vy;
                if (t < bestT) { bestT = t; urgent = &b; }
            }
        }
        if (urgent) {
            float land = brkPredictLandX(*urgent);
            if (bestT > 14 || brk.aiAim == 127) brk.aiAim = brkPickAim(land);
            target = land - brk.aiAim;
        } else {
            for (auto& c : brk.caps) if (c.active && c.y > 30) { target = c.x + 4; break; }
            if (brk.phase == BRK_PH_SERVE) target = 53 + 20 * sinf(now / 700.0f);
            brk.aiAim = 127;
        }
        float d = target - (brk.padX + padW / 2);
        float step = constrain(d, -3.2f, 3.2f);
        brk.padX += step;
    } else {
        bool L = digitalRead(PIN_PAD_LEFT) == LOW, R = digitalRead(PIN_PAD_RIGHT) == LOW;
        if (L || R) { if (brk.heldFrames < 8) brk.heldFrames++; } else brk.heldFrames = 0;
        float sp = 2.0f + brk.heldFrames * 0.32f;
        if (L && !R) brk.padX -= sp;
        if (R && !L) brk.padX += sp;
    }
    brk.padX = constrain(brk.padX, (float)BRK_FX0, (float)(BRK_FX1 + 1) - padW);
    brk.padV = brk.padX - oldPad;

    // ---- phase logic ----
    if (brk.phase == BRK_PH_SERVE) {
        BrkBall& b = brk.balls[0];
        b.x = brk.padX + padW / 2 + brk.serveOffset;
        b.y = BRK_PAD_Y - 2;
        for (uint8_t i = 0; i < 2; i++) { b.tx[i] = (int8_t)b.x; b.ty[i] = (int8_t)b.y; }
        bool go = isAttract ? (now > brk.phaseUntil)
                            : (now > brk.phaseUntil && (digitalRead(PIN_BTN_A) == LOW || now > brk.phaseUntil + 4000));
        if (go) brkLaunch();
    } else if (brk.phase == BRK_PH_CLEAR) {
        // fanfare + flourish
        if (brk.fanfareIdx < BRK_FANFARE_LEN && ((now / 55) & 1)) {
            triggerBuzzerChirp(BRK_FANFARE[brk.fanfareIdx++], 45);
        }
        if (random(0, 3) == 0) arcadeBurst(random(10, 96), random(14, 44), 3, 1.4f);
        if (now > brk.phaseUntil) {
            brk.level++;
            brkStartLevel(isAttract);
            if (!isAttract && now > speechBubbleEndTime) {
                uiSay(brk.level % BRK_LEVELS == 5 ? "Wait. Is that MY face?" : BRK_LEVEL_NAMES[brk.level % BRK_LEVELS], 2400);
            }
        }
    }

    // ---- balls ----
    if (brk.phase == BRK_PH_PLAY) {
        uint8_t alive = 0;
        for (auto& b : brk.balls) {
            if (!b.active) continue;
            b.tx[1] = b.tx[0]; b.ty[1] = b.ty[0];
            b.tx[0] = (int8_t)b.x; b.ty[0] = (int8_t)b.y;

            float sp = sqrtf(b.vx * b.vx + b.vy * b.vy);
            int steps = (int)sp + 1;
            float sx = b.vx / steps, sy = b.vy / steps;
            for (int s = 0; s < steps && b.active; s++) {
                uint8_t hr, hc;
                // X axis
                b.x += sx;
                if (b.x - 1 < BRK_FX0) { b.x = BRK_FX0 + 1; b.vx = fabsf(b.vx); sx = fabsf(sx); triggerBuzzerChirp(760, 8); brk.wallFlashL = 2; }
                if (b.x + 1 > BRK_FX1) { b.x = BRK_FX1 - 1; b.vx = -fabsf(b.vx); sx = -fabsf(sx); triggerBuzzerChirp(760, 8); brk.wallFlashR = 2; }
                if (brkFindBrick(b.x, b.y, hr, hc)) {
                    b.x -= sx; b.vx = -b.vx; sx = -sx;
                    brkHitBrick(hr, hc, isAttract);
                }
                // Y axis
                b.y += sy;
                if (b.y - 1 < BRK_FY0) { b.y = BRK_FY0 + 1; b.vy = fabsf(b.vy); sy = fabsf(sy); triggerBuzzerChirp(820, 8); brk.wallFlashT = 2; }
                if (brkFindBrick(b.x, b.y, hr, hc)) {
                    b.y -= sy; b.vy = -b.vy; sy = -sy;
                    brkHitBrick(hr, hc, isAttract);
                }
                // paddle
                if (b.vy > 0 && b.y + 1 >= BRK_PAD_Y && b.y + 1 <= BRK_PAD_Y + 2 &&
                    b.x + 1 >= brk.padX && b.x - 1 <= brk.padX + padW) {
                    float off = (b.x - (brk.padX + padW / 2)) / (padW / 2);
                    off = constrain(off, -1.0f, 1.0f);
                    float ang = off * 1.05f;                  // up to ~60 deg
                    if (fabsf(ang) < 0.14f) ang = (off < 0 || (off == 0 && random(0, 2))) ? -0.14f : 0.14f;
                    if (brk.speed < 1.75f + 0.1f * 8 + 0.7f) brk.speed += 0.02f;
                    brkSetVel(b, ang);
                    b.y = BRK_PAD_Y - 2;
                    sx = b.vx / steps; sy = b.vy / steps;
                    brk.padFlash = 2;
                    brk.padHits++;
                    activeSessionScore += 1;
                    triggerBuzzerChirp(1250 + (int)(fabsf(off) * 300), 12);
                    executeCoinPulse(15);
                    if (brk.combo >= 6 && !isAttract && now > speechBubbleEndTime) uiSay("Rally bonus. Show-off.", 2400);
                    brk.combo = 0;
                    if (!isAttract && fabsf(off) > 0.88f && now > speechBubbleEndTime && random(0, 2) == 0) {
                        uiSay("Edge save. Lucky.", 2200);
                        setMiniFaceReaction(EYE_SHOCK, 500);
                    }
                }
            }
            brkNormalize(b);
            if (b.y > 58) {
                b.active = false;
                arcadeBurst((int)b.x, 54, 6, 1.4f);
            } else alive++;
        }

        // all balls gone -> lose a life
        if (alive == 0) {
            arcadeShake(300);
            if (arcadeLoseLife(isAttract)) { evaluatePlaySessionScore(activeSessionScore); return; }
            if (isAttract) uiSay("Meant to do that.", 2000);
            brkServe();
            brk.phaseUntil = now + (isAttract ? 900 : 700);
        }

        // anti-stall: nothing broken for a long while -> the steel "firewall" crashes
        if (brk.left > 0 && now - brk.lastBreak > 14000) {
            uint8_t freed = 0;
            for (uint8_t r = 0; r < BRK_ROWS; r++) for (uint8_t c = 0; c < BRK_COLS; c++) {
                if (brk.grid[r][c] != BRK_STEEL) continue;
                brk.grid[r][c] = BRK_N3; brk.left++; brk.total++; freed++;
                arcadeBurst(BRK_GX + c * BRK_CW + 4, BRK_GY + r * BRK_CH + 2, 3, 1.0f);
            }
            brk.lastBreak = now;
            if (freed) {
                arcadeBanner("FIREWALL DOWN", 1300);
                triggerBuzzerChirp(240, 60);
                setMiniFaceReaction(EYE_DEVIOUS_GRIN, 1200);
                if (!isAttract) uiSay("Hacked it. You're welcome.", 2600);
            } else if (!isAttract && now > speechBubbleEndTime) {
                uiSay("Aim, maybe? Just a thought", 2400);
            }
        }

        // level clear
        if (brk.left == 0 && brk.phase == BRK_PH_PLAY) {
            brk.phase = BRK_PH_CLEAR;
            brk.phaseUntil = now + 1900;
            brk.fanfareIdx = 0;
            uint16_t bonus = 20 + 5 * (uint16_t)brkMinU8(brk.level, 10);
            activeSessionScore += bonus;
            for (auto& b : brk.balls) b.active = false;
            for (auto& c : brk.caps) c.active = false;
            arcadeBanner("CLEAR!", 1700);
            char buf[8]; snprintf(buf, sizeof(buf), "+%u", (unsigned)bonus);
            arcadePopup(53, 48, buf);
            arcadeShake(250);
            setMiniFaceReaction(EYE_VERY_HAPPY, 1800);
            executeCoinPulse(60);
            if (!isAttract) { recordGoodPlay(3); uiSay("Sector purged. Next!", 2600); }
        }
    }

    // ---- capsules ----
    for (auto& c : brk.caps) {
        if (!c.active) continue;
        c.y += 0.9f;
        if (c.y + 6 >= BRK_PAD_Y && c.y <= BRK_PAD_Y + 2 && c.x + 8 >= brk.padX && c.x <= brk.padX + brkPadW()) {
            c.active = false;
            brkApplyPowerup(c.type, isAttract);
        } else if (c.y > 56) c.active = false;
    }
    padW = brkPadW();
    if (brk.padX + padW > BRK_FX1 + 1) brk.padX = BRK_FX1 + 1 - padW;

    // ======================================================== draw
    u8g2.clearBuffer();
    int ox = arcadeShakeX(), oy = arcadeShakeY();

    // walls (flash briefly when struck)
    u8g2.drawHLine(0 + ox, 8 + oy, 107);
    u8g2.drawVLine(0 + ox, 8 + oy, 48);
    u8g2.drawVLine(106 + ox, 8 + oy, 48);
    if (brk.wallFlashT) { u8g2.drawHLine(1 + ox, 9 + oy, 105); brk.wallFlashT--; }
    if (brk.wallFlashL) { u8g2.drawVLine(1 + ox, 9 + oy, 46); brk.wallFlashL--; }
    if (brk.wallFlashR) { u8g2.drawVLine(105 + ox, 9 + oy, 46); brk.wallFlashR--; }
    // floor danger ticks
    for (int x = 2; x < 106; x += 6) u8g2.drawPixel(x + ox, 55 + oy);

    // bricks (rows drop in at level start)
    long since = (long)(now - brk.levelStart);
    bool clearing = (brk.phase == BRK_PH_CLEAR);
    for (uint8_t r = 0; r < BRK_ROWS; r++) {
        long rowT = since - (long)(BRK_ROWS - 1 - r) * 90;
        if (rowT < 0) continue;
        int drop = (rowT < 270) ? (int)((270 - rowT) / 30) : 0;
        for (uint8_t c = 0; c < BRK_COLS; c++) {
            uint8_t t = brk.grid[r][c];
            if (t == BRK_EMPTY) continue;
            bool fl = (brk.hitFlash && brk.lastHitR == r && brk.lastHitC == c);
            if (clearing && ((now / 110) & 1)) fl = true;   // steel blinks during the clear
            int by = BRK_GY + r * BRK_CH - drop;
            if (by < BRK_FY0 + 1) continue;             // still "materialising" above the field
            brkDrawBrick(BRK_GX + c * BRK_CW + ox, by + oy, t, fl);
        }
    }
    if (brk.hitFlash) brk.hitFlash--;

    // level-clear flourish: a scan bar sweeping up the field
    if (clearing) {
        long el = 1900 - (long)(brk.phaseUntil - now);
        int sy = 54 - (int)(el / 30);
        if (sy > 9) {
            u8g2.drawHLine(1 + ox, sy + oy, 105);
            arcadeDither(1 + ox, sy + 1 + oy, 105, 2, 2);
        }
    }

    // capsules
    for (auto& c : brk.caps) if (c.active) brkDrawCapsule(c);

    // paddle
    if (!clearing && arcadeShowPlayer()) brkDrawPaddle((int)brk.padX + ox, (int)padW);
    if (brk.padFlash) brk.padFlash--;

    // balls + trail
    for (auto& b : brk.balls) {
        if (!b.active) continue;
        int bx = (int)b.x + ox, by = (int)b.y + oy;
        if (brk.phase == BRK_PH_PLAY) {
            u8g2.drawPixel(b.tx[1] + ox, b.ty[1] + oy);
            int mx = (b.tx[0] + bx) / 2, my = (b.ty[0] + by) / 2;
            u8g2.drawPixel(b.tx[0] + ox, b.ty[0] + oy);
            u8g2.drawPixel(mx, my);
        }
        u8g2.drawBox(bx - 1, by - 1, 3, 3);
    }

    // serve hint
    if (brk.phase == BRK_PH_SERVE && !isAttract && now > brk.phaseUntil && ((now / 300) & 1)) {
        u8g2.setFont(u8g2_font_4x6_tr);
        u8g2.setDrawColor(0); u8g2.drawBox(33, 43, 41, 7); u8g2.setDrawColor(1);
        u8g2.drawStr(35, 49, "A: LAUNCH");
    }

    // HUD
    int8_t lookX = 0, lookY = -1;
    for (auto& b : brk.balls) if (b.active) {
        lookX = (b.x < 35) ? -1 : (b.x > 70 ? 1 : 0);
        lookY = (b.vy > 0 && b.y > 32) ? 1 : -1;
        break;
    }
    drawMiniFaceHUD(lookX, lookY);
    brkDrawPanel(isAttract);
    drawArcadeStatus(0, 0);

    arcadeFxUpdateDraw();

    char tick[24];
    if (isAttract) strlcpy(tick, "* DEMO PLAY *", sizeof(tick));
    else snprintf(tick, sizeof(tick), "CYBER BREAKER  %s", BRK_LEVEL_NAMES[brk.level % BRK_LEVELS]);
    drawGameBottomHUD(tick);
    u8g2.sendBuffer();
}
