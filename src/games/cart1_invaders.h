// ========================================================================================
// ARCADE MODULE (FEATURE_ARCADE) :: games/cart1_invaders.h
// Cartridge 1: GAMMA INVADERS - a Galaga / Space Invaders hybrid.
//   * Marching 3-row formation (bosses, crabs, bees) with 2-frame animation + march thump
//   * Galaga entry swoops at the start of every wave, divers that loop out of formation
//     and curve down at the player, bosses that take two hits and dive with escorts
//   * Formation fire from the bottom of each column, aimed shots from divers
//   * Mystery UFO crossing the top (it pops out from behind Gamma's face) for bonus points
//   * Parallax starfield, explosion rings + particles, score pop-ups, screen shake,
//     "WAVE n" banners, wave-clear fanfare and warp, rising difficulty per wave
// ========================================================================================
#pragma once

// ---------------------------------------------------------------------------------------
// Sprites (XBM, LSB = leftmost pixel). Prefix INV_ so they never clash with sprites.h.
// ---------------------------------------------------------------------------------------
// INV_BOSS_A 9x7
//   ..#...#..
//   ...###...
//   .#######.
//   ##.###.##
//   #########
//   #.#...#.#
//   .#.....#.
#define INV_BOSS_A_W 9
#define INV_BOSS_A_H 7
static const unsigned char INV_BOSS_A[] PROGMEM = { 0x44, 0x00, 0x38, 0x00, 0xFE, 0x00, 0xBB, 0x01, 0xFF, 0x01, 0x45, 0x01, 0x82, 0x00 };

// INV_BOSS_B 9x7
//   ..#...#..
//   #..###..#
//   #.#####.#
//   ##.###.##
//   #########
//   ..#...#..
//   .#.....#.
#define INV_BOSS_B_W 9
#define INV_BOSS_B_H 7
static const unsigned char INV_BOSS_B[] PROGMEM = { 0x44, 0x00, 0x39, 0x01, 0x7D, 0x01, 0xBB, 0x01, 0xFF, 0x01, 0x44, 0x00, 0x82, 0x00 };

// INV_BOSS_HURT 9x7
//   ..#...#..
//   ...#.#...
//   .##...##.
//   #..#.#..#
//   #.......#
//   #.#...#.#
//   .#.....#.
#define INV_BOSS_HURT_W 9
#define INV_BOSS_HURT_H 7
static const unsigned char INV_BOSS_HURT[] PROGMEM = { 0x44, 0x00, 0x28, 0x00, 0xC6, 0x00, 0x29, 0x01, 0x01, 0x01, 0x45, 0x01, 0x82, 0x00 };

// INV_CRAB_A 8x6
//   .#....#.
//   ..####..
//   .##..##.
//   ########
//   #.####.#
//   .#....#.
#define INV_CRAB_A_W 8
#define INV_CRAB_A_H 6
static const unsigned char INV_CRAB_A[] PROGMEM = { 0x42, 0x3C, 0x66, 0xFF, 0xBD, 0x42 };

// INV_CRAB_B 8x6
//   .#....#.
//   #.####.#
//   ###..###
//   ########
//   ..####..
//   .#....#.
#define INV_CRAB_B_W 8
#define INV_CRAB_B_H 6
static const unsigned char INV_CRAB_B[] PROGMEM = { 0x42, 0xBD, 0xE7, 0xFF, 0x3C, 0x42 };

// INV_BEE_A 7x6
//   ..###..
//   .#####.
//   ##.#.##
//   #######
//   .#...#.
//   #.....#
#define INV_BEE_A_W 7
#define INV_BEE_A_H 6
static const unsigned char INV_BEE_A[] PROGMEM = { 0x1C, 0x3E, 0x6B, 0x7F, 0x22, 0x41 };

// INV_BEE_B 7x6
//   ..###..
//   .#####.
//   ##.#.##
//   #######
//   .#.#.#.
//   .#...#.
#define INV_BEE_B_W 7
#define INV_BEE_B_H 6
static const unsigned char INV_BEE_B[] PROGMEM = { 0x1C, 0x3E, 0x6B, 0x7F, 0x2A, 0x22 };

// INV_SHIP 9x7
//   ....#....
//   ....#....
//   ...###...
//   #..#.#..#
//   #.#####.#
//   #########
//   ##.#.#.##
#define INV_SHIP_W 9
#define INV_SHIP_H 7
static const unsigned char INV_SHIP[] PROGMEM = { 0x10, 0x00, 0x10, 0x00, 0x38, 0x00, 0x29, 0x01, 0x7D, 0x01, 0xFF, 0x01, 0xAB, 0x01 };

// INV_UFO_A 13x5
//   ....#####....
//   ..#########..
//   .#.##.#.##.#.
//   #############
//   ..###...###..
#define INV_UFO_A_W 13
#define INV_UFO_A_H 5
static const unsigned char INV_UFO_A[] PROGMEM = { 0xF0, 0x01, 0xFC, 0x07, 0x5A, 0x0B, 0xFF, 0x1F, 0x1C, 0x07 };

// INV_UFO_B 13x5
//   ....#####....
//   ..#########..
//   .##.#.##.#.##
//   #############
//   ..###...###..
#define INV_UFO_B_W 13
#define INV_UFO_B_H 5
static const unsigned char INV_UFO_B[] PROGMEM = { 0xF0, 0x01, 0xFC, 0x07, 0xD6, 0x1A, 0xFF, 0x1F, 0x1C, 0x07 };

// ---------------------------------------------------------------------------------------
// Tunables / layout
// ---------------------------------------------------------------------------------------
#define INV_ENEMIES      16
#define INV_PBULLETS     2
#define INV_EBULLETS     5
#define INV_STARS        18
#define INV_BOOMS        6
#define INV_COL_PITCH    13
#define INV_PLAYER_Y     48
#define INV_UFO_Y        8
#define INV_FIELD_TOP    8
#define INV_FIELD_BOT    55

enum InvEnemyState : uint8_t { IE_DEAD = 0, IE_FORM, IE_DIVE, IE_RETURN, IE_ENTER };
enum InvPhase : uint8_t { IP_ENTRY = 0, IP_BATTLE, IP_CLEAR };
enum InvType : uint8_t { IT_BOSS = 0, IT_CRAB, IT_BEE };

// slot layout: 4 bosses (cols 1..4), 6 crabs, 6 bees
static const uint8_t INV_SLOT_COL[INV_ENEMIES] = { 1,2,3,4, 0,1,2,3,4,5, 0,1,2,3,4,5 };
static const uint8_t INV_SLOT_ROW[INV_ENEMIES] = { 0,0,0,0, 1,1,1,1,1,1, 2,2,2,2,2,2 };
static const uint8_t INV_ROW_Y[3] = { 14, 23, 32 };

struct InvEnemy {
    float x, y, h, spd;      // position, heading (rad), speed (px/frame)
    float turned;            // accumulated loop turn while diving
    int16_t t;               // state timer (frames); <0 = waiting
    int8_t turnDir;
    uint8_t st, type, hp, fireAt;
};
struct InvShot  { float x, y, vx, vy; bool on; };
struct InvStar  { uint8_t x; uint16_t y8; uint8_t spd; };   // y in 1/8 px
struct InvBoom  { int8_t x, y; uint8_t f; bool big; };

struct InvaderState {
    InvEnemy e[INV_ENEMIES];
    InvShot pb[INV_PBULLETS];
    InvShot eb[INV_EBULLETS];
    InvStar stars[INV_STARS];
    InvBoom booms[INV_BOOMS];
    float playerX;
    float formX;
    int8_t formDir;
    uint8_t marchTimer;
    bool animFrame;
    uint8_t wave;
    uint8_t phase;
    uint16_t phaseT;
    uint8_t diveTimer;
    uint8_t fireCool;
    bool ufoOn;
    float ufoX;
    int8_t ufoDir;
    uint16_t ufoTimer;
    uint8_t fanfareStep;
    uint8_t flashFrames;
    uint8_t aiFireDelay;
    bool soundThisFrame;
    bool started;
    uint16_t shots, hits;
    uint32_t tick;
    unsigned long lastFrame;
} inv;

void evaluatePlaySessionScore(uint16_t score);

static const char* const INV_SAY_WAVE[]  = { "Here they come again.", "More bugs. Lovely.", "Shoot the swoopy ones.", "They brought friends.", "Faster now. Keep up." };
static const char* const INV_SAY_CLEAR[] = { "Wave cleared. Obviously.", "Sector clean. Show-off.", "Too easy. Next!", "I helped. Mostly me." };
static const char* const INV_SAY_UFO[]   = { "Mothership? Nailed it.", "Ooh, bonus points!", "UFO down. Smooth.", "Right in the saucer." };
static const char* const INV_SAY_BOSS[]  = { "Big one diving!", "Boss incoming. Move!", "That one's angry." };
static const char* const INV_SAY_SEE[]   = { "UFO! Shoot the UFO!", "Saucer up top!", "Bonus ship! Get it!" };

// ---------------------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------------------
static void invChirp(uint16_t f, uint16_t ms) { triggerBuzzerChirp(f, ms); inv.soundThisFrame = true; }

static uint8_t invW(uint8_t type) { return type == IT_BOSS ? INV_BOSS_A_W : (type == IT_CRAB ? INV_CRAB_A_W : INV_BEE_A_W); }
static uint8_t invH(uint8_t type) { return type == IT_BOSS ? INV_BOSS_A_H : (type == IT_CRAB ? INV_CRAB_A_H : INV_BEE_A_H); }

static float invSlotX(uint8_t i) {
    return inv.formX + INV_SLOT_COL[i] * INV_COL_PITCH + (9 - invW(inv.e[i].type)) / 2;
}
static float invSlotY(uint8_t i) { return INV_ROW_Y[INV_SLOT_ROW[i]]; }

static float invWrapAng(float a) {
    while (a > 3.14159f) a -= 6.28318f;
    while (a < -3.14159f) a += 6.28318f;
    return a;
}

// Turn heading toward (tx,ty) by at most `rate` radians, then advance.
static void invSteer(InvEnemy& en, float tx, float ty, float rate) {
    float want = atan2f(ty - en.y, tx - en.x);
    float d = invWrapAng(want - en.h);
    if (d > rate) d = rate; else if (d < -rate) d = -rate;
    en.h = invWrapAng(en.h + d);
    en.x += cosf(en.h) * en.spd;
    en.y += sinf(en.h) * en.spd;
}

static uint8_t invAliveCount() {
    uint8_t n = 0;
    for (uint8_t i = 0; i < INV_ENEMIES; i++) if (inv.e[i].st != IE_DEAD) n++;
    return n;
}

static void invBoom(int x, int y, bool big) {
    for (auto& b : inv.booms) {
        if (b.f) continue;
        b.x = x; b.y = y; b.f = 1; b.big = big;
        return;
    }
}

static void invAddScore(uint16_t pts, int x, int y) {
    activeSessionScore += pts;
    char buf[8];
    snprintf(buf, sizeof(buf), "+%u", (unsigned)pts);
    arcadePopup(constrain(x, 8, 100), constrain(y, 16, 50), buf);
}

static void invEnemyShoot(float x, float y, float aimX) {
    uint8_t cap = 3 + (inv.wave > 4 ? 2 : inv.wave / 2);
    if (cap > INV_EBULLETS) cap = INV_EBULLETS;
    uint8_t live = 0;
    for (auto& b : inv.eb) if (b.on) live++;
    if (live >= cap) return;
    for (auto& b : inv.eb) {
        if (b.on) continue;
        float spd = 1.5f + 0.12f * (inv.wave > 8 ? 8 : inv.wave);
        b.x = x; b.y = y; b.vy = spd;
        b.vx = constrain((aimX - x) / 40.0f, -0.5f, 0.5f);
        b.on = true;
        return;
    }
}

// New wave: everybody flies in along Galaga swoops.
static void invStartWave() {
    inv.wave++;
    inv.formX = 26;
    inv.formDir = 1;
    inv.marchTimer = 0;
    for (auto& b : inv.eb) b.on = false;
    for (uint8_t i = 0; i < INV_ENEMIES; i++) {
        InvEnemy& en = inv.e[i];
        en.type = INV_SLOT_ROW[i] == 0 ? IT_BOSS : (INV_SLOT_ROW[i] == 1 ? IT_CRAB : IT_BEE);
        en.hp = en.type == IT_BOSS ? 2 : 1;
        en.st = IE_ENTER;
        en.spd = 2.3f;
        en.turned = 0;
        uint8_t row = INV_SLOT_ROW[i];
        uint8_t k = (row == 0) ? i : (row == 1 ? i - 4 : i - 10);
        bool alt = (inv.wave & 1) == 0;            // mirror the entry every other wave
        if (row == 0) {                            // bosses drop in from the top centre
            en.x = 50 + (k & 1) * 6; en.y = -8; en.h = 1.5708f;
            en.t = -(int16_t)(34 + k * 5);
        } else if ((row == 2) != alt) {            // from the left edge, rising
            en.x = -10; en.y = 40; en.h = -0.6f;
            en.t = -(int16_t)((row == 2 ? 0 : 3) + k * 6);
        } else {                                   // from the right edge, rising
            en.x = 136; en.y = 40; en.h = 3.14159f + 0.6f;
            en.t = -(int16_t)((row == 2 ? 0 : 3) + k * 6);
        }
    }
    inv.phase = IP_ENTRY;
    inv.phaseT = 0;
    inv.diveTimer = 18;
    char buf[12];
    snprintf(buf, sizeof(buf), "WAVE %u", (unsigned)inv.wave);
    arcadeBanner(buf, 1500);
    invChirp(880, 40);
}

static void invLaunchDiver(uint8_t i, bool isAttract) {
    InvEnemy& en = inv.e[i];
    en.st = IE_DIVE;
    en.t = 0;
    en.h = -1.5708f;
    en.turned = 0;
    en.turnDir = (en.x + 4 < 54) ? -1 : 1;
    en.spd = 1.7f + 0.06f * (inv.wave > 8 ? 8 : inv.wave);
    en.fireAt = random(12, 22);
    invChirp(en.type == IT_BOSS ? 520 : 760, 30);
    if (en.type == IT_BOSS) {
        // Bring up to two escorts from the crab row under this boss
        uint8_t col = INV_SLOT_COL[i], taken = 0;
        for (uint8_t j = 4; j < 10 && taken < 2; j++) {
            InvEnemy& es = inv.e[j];
            if (es.st != IE_FORM) continue;
            int dc = (int)INV_SLOT_COL[j] - (int)col;
            if (dc < -1 || dc > 1) continue;
            es.st = IE_DIVE; es.h = -1.5708f; es.turned = 0; es.turnDir = en.turnDir;
            es.spd = en.spd; es.fireAt = random(14, 26);
            es.t = -(int16_t)(2 + taken * 2);
            taken++;
        }
        if (!isAttract && millis() > speechBubbleEndTime && random(0, 3) == 0) uiSay(QUIP(INV_SAY_BOSS), 2200);
    }
}

// ---------------------------------------------------------------------------------------
// Init
// ---------------------------------------------------------------------------------------
void initInvaders() {
    resetArcadeRun();
    memset(&inv.e, 0, sizeof(inv.e));
    for (auto& b : inv.pb) b.on = false;
    for (auto& b : inv.eb) b.on = false;
    for (auto& b : inv.booms) b.f = 0;
    for (auto& s : inv.stars) {
        s.x = random(0, 128);
        s.y8 = random(INV_FIELD_TOP, INV_FIELD_BOT) * 8;
        s.spd = random(0, 3) == 0 ? 6 : 2;   // near / far layer
    }
    inv.wave = 0;
    inv.playerX = 59;
    inv.ufoOn = false;
    inv.ufoTimer = random(220, 320);
    inv.fanfareStep = 0;
    inv.flashFrames = 0;
    inv.fireCool = 0;
    inv.aiFireDelay = 0;
    inv.shots = 0; inv.hits = 0;
    inv.tick = 0;
    inv.started = false;
    currentStreak = 0;
    consecutiveDamage = 0;
    miniFaceExpr = faceResolve(PROFILE_HOME_EXPR);
}

// ---------------------------------------------------------------------------------------
// Player / AI input
// ---------------------------------------------------------------------------------------
static void invFirePlayer(bool isAttract) {
    if (inv.fireCool) return;
    for (auto& b : inv.pb) {
        if (b.on) continue;
        b.x = inv.playerX + 4; b.y = INV_PLAYER_Y - 3; b.on = true;
        inv.fireCool = 5;
        inv.shots++;
        invChirp(1900, 10);
        if (!isAttract) executeCoinPulse(15);
        return;
    }
}

// Demo pilot: dodge bullets and divers first, otherwise line up a shot.
static void invRunAI(bool isAttract) {
    float pc = inv.playerX + 4;
    float dodge = 0;
    for (auto& b : inv.eb) {
        if (!b.on || b.y < 26) continue;
        float fx = b.x + b.vx * ((INV_PLAYER_Y - b.y) / b.vy);
        if (fabsf(fx - pc) < 7 && (inv.tick % 41) > 9) dodge += (fx < pc) ? 1 : -1;
    }
    for (auto& en : inv.e) {
        if (en.st != IE_DIVE || en.y < 30) continue;
        float ex = en.x + invW(en.type) / 2;
        if (fabsf(ex - pc) < 12) dodge += (ex < pc) ? 1.5f : -1.5f;
    }
    float target = pc;
    if (dodge != 0) {
        target = pc + (dodge > 0 ? 10 : -10);
        if (target < 6) target = pc + 10;   // cornered: break the other way
        if (target > 120) target = pc - 10;
    } else {
        // Prefer a diver high enough to hit, else the lowest formation enemy nearest us
        float best = 999; bool found = false;
        for (auto& en : inv.e) {
            if (en.st == IE_DEAD || (en.st == IE_ENTER && en.t < 0)) continue;
            float ex = en.x + invW(en.type) / 2;
            if (en.st == IE_DIVE && en.y > 34) continue;
            float lead = (en.st == IE_DIVE) ? cosf(en.h) * en.spd * 6 : (en.st == IE_FORM ? inv.formDir * 1.5f : 0);
            float score = fabsf(ex - pc) - en.y * 0.6f - (en.st == IE_DIVE ? 25 : 0);
            if (score < best) { best = score; target = ex + lead; found = true; }
        }
        if (!found) target = 59;
        if (inv.ufoOn && fabsf(inv.ufoX + 6 - pc) < 30) target = inv.ufoX + 6 + inv.ufoDir * 8;
    }
    float d = target - pc;
    if (d > 1.5f) inv.playerX += 2.0f;
    else if (d < -1.5f) inv.playerX -= 2.0f;

    if (inv.aiFireDelay) inv.aiFireDelay--;
    if (fabsf(d) < 4 && dodge == 0 && !inv.aiFireDelay && inv.phase == IP_BATTLE) {
        invFirePlayer(isAttract);
        inv.aiFireDelay = random(3, 10);
    }
}

// ---------------------------------------------------------------------------------------
// Player hit
// ---------------------------------------------------------------------------------------
// Returns true when the run is over.
static bool invPlayerHit(bool isAttract) {
    if (arcadeInvulnerable()) return false;
    int cx = (int)inv.playerX + 4, cy = INV_PLAYER_Y + 3;
    arcadeBurst(cx, cy, 22, 2.4f);
    invBoom(cx, cy, true);
    arcadeShake(500);
    inv.flashFrames = 2;
    for (auto& b : inv.eb) b.on = false;
    // divers break off and head home, like Galaga after a death
    for (auto& en : inv.e) if (en.st == IE_DIVE && en.t >= 0) { en.st = IE_RETURN; en.t = 0; }
    if (arcadeLoseLife(isAttract)) { evaluatePlaySessionScore(activeSessionScore); return true; }
    return false;
}

// ---------------------------------------------------------------------------------------
// Kill an enemy
// ---------------------------------------------------------------------------------------
static void invKill(uint8_t i, bool isAttract) {
    InvEnemy& en = inv.e[i];
    int cx = (int)en.x + invW(en.type) / 2, cy = (int)en.y + invH(en.type) / 2;
    bool diving = (en.st == IE_DIVE || en.st == IE_RETURN || en.st == IE_ENTER);
    uint8_t base = en.type == IT_BOSS ? 5 : (en.type == IT_CRAB ? 3 : 2);
    uint8_t pts = diving ? base * 2 : base;
    en.st = IE_DEAD;
    inv.hits++;
    invAddScore(pts, cx, cy - 2);
    arcadeBurst(cx, cy, en.type == IT_BOSS ? 12 : 7, en.type == IT_BOSS ? 2.0f : 1.6f);
    invBoom(cx, cy, en.type == IT_BOSS);
    invChirp(en.type == IT_BOSS ? 220 : 420, en.type == IT_BOSS ? 60 : 30);
    if (en.type == IT_BOSS) arcadeShake(150);
    if (isAttract) {
        if (diving || en.type == IT_BOSS) setMiniFaceReaction(EYE_DEVIOUS_GRIN, 600);
    } else if (diving || en.type == IT_BOSS) {
        recordGoodPlay(1);
    } else {
        setMiniFaceReaction(EYE_HAPPY, 300);
    }
}

// ---------------------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------------------
static void invDrawEnemy(const InvEnemy& en, int ox, int oy, bool frame) {
    int x = (int)en.x + ox, y = (int)en.y + oy;
    switch (en.type) {
        case IT_BOSS:
            if (en.hp < 2) u8g2.drawXBMP(x, y, INV_BOSS_HURT_W, INV_BOSS_HURT_H, INV_BOSS_HURT);
            else u8g2.drawXBMP(x, y, INV_BOSS_A_W, INV_BOSS_A_H, frame ? INV_BOSS_B : INV_BOSS_A);
            break;
        case IT_CRAB: u8g2.drawXBMP(x, y, INV_CRAB_A_W, INV_CRAB_A_H, frame ? INV_CRAB_B : INV_CRAB_A); break;
        default:      u8g2.drawXBMP(x, y, INV_BEE_A_W, INV_BEE_A_H, frame ? INV_BEE_B : INV_BEE_A); break;
    }
}

static void invDrawBooms(int ox, int oy) {
    for (auto& b : inv.booms) {
        if (!b.f) continue;
        int x = b.x + ox, y = b.y + oy;
        uint8_t f = b.f;
        if (f == 1) {                                  // white-hot core
            u8g2.drawBox(x - 1, y - 1, 3, 3);
            u8g2.drawPixel(x, y - 3); u8g2.drawPixel(x, y + 3);
            u8g2.drawPixel(x - 3, y); u8g2.drawPixel(x + 3, y);
        } else if (f == 2) {                           // star burst
            u8g2.drawPixel(x, y);
            for (int k = 2; k <= 4; k++) {
                u8g2.drawPixel(x - k, y); u8g2.drawPixel(x + k, y);
                u8g2.drawPixel(x, y - k); u8g2.drawPixel(x, y + k);
            }
            u8g2.drawPixel(x - 3, y - 3); u8g2.drawPixel(x + 3, y - 3);
            u8g2.drawPixel(x - 3, y + 3); u8g2.drawPixel(x + 3, y + 3);
        } else {                                       // expanding dotted ring
            int r = 2 + f + (b.big ? f : 0);
            for (int a = 0; a < 12; a++) {
                if ((a + f) & 1) continue;
                float ang = a * 0.5236f;
                u8g2.drawPixel(x + (int)(cosf(ang) * r), y + (int)(sinf(ang) * r));
            }
        }
        b.f++;
        if (b.f > (b.big ? 7 : 4)) b.f = 0;
    }
}

static void invDrawShip(int x, int y) {
    u8g2.drawXBMP(x, y, INV_SHIP_W, INV_SHIP_H, INV_SHIP);
    // engine flicker
    u8g2.drawPixel(x + 4, y + 7);
    if (inv.tick & 1) { u8g2.drawPixel(x + 3, y + 7); u8g2.drawPixel(x + 5, y + 7); }
}

static void invDrawWaveFlags() {
    // Galaga-style wave badges just left of Gamma's face box
    if (inv.wave <= 5) {
        for (uint8_t w = 0; w < inv.wave; w++) {
            int x = 102 - w * 5;
            u8g2.drawVLine(x, 1, 6);
            u8g2.drawBox(x + 1, 1, 3, 3);
        }
    } else {
        char buf[6];
        snprintf(buf, sizeof(buf), "W%u", (unsigned)inv.wave);
        u8g2.setFont(u8g2_font_4x6_tr);
        int w = u8g2.getStrWidth(buf);
        u8g2.drawVLine(104 - w - 6, 1, 6);
        u8g2.drawBox(104 - w - 5, 1, 3, 3);
        u8g2.drawStr(105 - w, 7, buf);
    }
}

// ---------------------------------------------------------------------------------------
// Main update
// ---------------------------------------------------------------------------------------
void updateInvaders(bool isAttract) {
    if (!arcadeFrameReady(inv.lastFrame)) return;
    unsigned long now = millis();
    checkPeriodicChatter(now);

    if (!inv.started) {
        inv.started = true;
        resetArcadeRun();
        if (isAttract) activeSessionScore = 0;
        else arcadeStartIntro("GAMMA INVADERS", "THEY SWOOP. YOU SHOOT.", 1800);
    }
    if (!isAttract && arcadeIntroActive()) { arcadeDrawIntro(); return; }
    if (inv.wave == 0) invStartWave();   // first wave starts once the title card is gone

    inv.tick++;
    inv.soundThisFrame = false;
    inv.phaseT++;
    bool battle = (inv.phase == IP_BATTLE);

    // ---------------- player input ----------------
    if (inv.fireCool) inv.fireCool--;
    if (isAttract) {
        invRunAI(isAttract);
    } else {
        if (digitalRead(PIN_PAD_LEFT) == LOW)  inv.playerX -= 2.2f;
        if (digitalRead(PIN_PAD_RIGHT) == LOW) inv.playerX += 2.2f;
        if (digitalRead(PIN_BTN_A) == LOW && inv.phase != IP_CLEAR) invFirePlayer(isAttract);
    }
    inv.playerX = constrain(inv.playerX, 1.0f, 118.0f);

    // ---------------- starfield ----------------
    uint8_t warp = (inv.phase == IP_CLEAR && inv.phaseT > 14) ? 4 : 1;
    for (auto& s : inv.stars) {
        s.y8 += s.spd * warp;
        if (s.y8 >= INV_FIELD_BOT * 8) { s.y8 = INV_FIELD_TOP * 8; s.x = random(0, 128); }
    }

    // ---------------- formation march (Space Invaders step + thump) ----------------
    uint8_t alive = invAliveCount();
    if (inv.marchTimer) inv.marchTimer--;
    else {
        uint8_t stepFrames = 2 + alive / 3;
        if (inv.wave > 2 && stepFrames > 2) stepFrames--;
        inv.marchTimer = stepFrames;
        inv.animFrame = !inv.animFrame;
        // bounce on the living columns
        int minC = 5, maxC = 0;
        for (uint8_t i = 0; i < INV_ENEMIES; i++) {
            if (inv.e[i].st == IE_DEAD) continue;
            if (INV_SLOT_COL[i] < minC) minC = INV_SLOT_COL[i];
            if (INV_SLOT_COL[i] > maxC) maxC = INV_SLOT_COL[i];
        }
        float nx = inv.formX + inv.formDir * 2;
        if (nx + minC * INV_COL_PITCH < 2 || nx + maxC * INV_COL_PITCH + 9 > 125) inv.formDir = -inv.formDir;
        else inv.formX = nx;
        if (!inv.soundThisFrame && inv.phase != IP_CLEAR) triggerBuzzerChirp(inv.animFrame ? 110 : 90, 15);
    }

    // ---------------- enemies ----------------
    float pcx = inv.playerX + 4;
    bool anyEntering = false;
    uint8_t divers = 0;
    for (uint8_t i = 0; i < INV_ENEMIES; i++) {
        InvEnemy& en = inv.e[i];
        float sx = invSlotX(i), sy = invSlotY(i);
        switch (en.st) {
            case IE_FORM:
                en.x = sx; en.y = sy;
                break;
            case IE_ENTER:
                anyEntering = true;
                if (en.t < 0) { en.t++; break; }
                en.t++;
                invSteer(en, sx, sy, 0.05f + en.t * 0.006f);
                if (fabsf(en.x - sx) + fabsf(en.y - sy) < en.spd + 1.5f) { en.st = IE_FORM; en.x = sx; en.y = sy; }
                break;
            case IE_DIVE: {
                divers++;
                if (en.t < 0) { en.t++; en.x = sx; en.y = sy; break; }   // escort waiting its turn
                en.t++;
                if (en.turned < 2.8f) {                                // loop out of formation
                    en.h = invWrapAng(en.h + en.turnDir * 0.28f);
                    en.turned += 0.28f;
                    en.x += cosf(en.h) * en.spd;
                    en.y += sinf(en.h) * en.spd;
                } else {                                               // curving swoop at the player
                    float weave = sinf(en.t * 0.16f) * 18.0f;
                    float rate = 0.07f + 0.004f * (inv.wave > 8 ? 8 : inv.wave);
                    invSteer(en, pcx + weave - invW(en.type) / 2, 70, rate);
                    if (en.spd < 2.4f) en.spd += 0.02f;
                }
                if (battle && (en.t == en.fireAt || (inv.wave > 1 && en.t == en.fireAt + 8)) && en.y < 40)
                    invEnemyShoot(en.x + invW(en.type) / 2, en.y + invH(en.type), pcx);
                if (en.y > 60) {                                       // off the bottom: re-enter from top
                    en.st = IE_RETURN; en.t = 0;
                    en.y = -8; en.x = sx; en.h = 1.5708f; en.spd = 1.8f;
                }
                break;
            }
            case IE_RETURN:
                en.t++;
                invSteer(en, sx, sy, 0.10f + en.t * 0.01f);
                if (fabsf(en.x - sx) + fabsf(en.y - sy) < en.spd + 1.5f) { en.st = IE_FORM; en.x = sx; en.y = sy; }
                break;
            default: break;
        }
        // diver vs player collision
        if ((en.st == IE_DIVE || en.st == IE_RETURN) && en.t >= 0 && !arcadeInvulnerable()) {
            float ex = en.x, ey = en.y;
            if (ex + invW(en.type) > inv.playerX + 1 && ex < inv.playerX + 8 &&
                ey + invH(en.type) > INV_PLAYER_Y + 1 && ey < INV_PLAYER_Y + 7) {
                int cx = (int)ex + invW(en.type) / 2, cy = (int)ey + 3;
                en.st = IE_DEAD;
                arcadeBurst(cx, cy, 8, 1.8f);
                if (invPlayerHit(isAttract)) return;
            }
        }
    }

    // ---------------- phase logic ----------------
    if (inv.phase == IP_ENTRY && !anyEntering) { inv.phase = IP_BATTLE; inv.phaseT = 0; battle = true; }

    if (battle) {
        // dive scheduler
        uint8_t maxDivers = 1 + (inv.wave + 1) / 2;
        if (maxDivers > 4) maxDivers = 4;
        if (inv.diveTimer) inv.diveTimer--;
        else {
            uint8_t base = inv.wave > 6 ? 10 : 34 - inv.wave * 4;
            inv.diveTimer = random(base, base * 2);
            if (divers < maxDivers) {
                uint8_t pick = 255;
                for (uint8_t tries = 0; tries < 8 && pick == 255; tries++) {
                    uint8_t i = random(0, INV_ENEMIES);
                    if (inv.e[i].st == IE_FORM) pick = i;
                }
                if (pick != 255) invLaunchDiver(pick, isAttract);
            }
        }
        // formation fire from the bottom-most enemy of a random column
        if (random(0, 1000) < 34 + (inv.wave > 8 ? 8 : inv.wave) * 8) {
            uint8_t col = random(0, 6), low = 255;
            for (uint8_t i = 0; i < INV_ENEMIES; i++)
                if (inv.e[i].st == IE_FORM && INV_SLOT_COL[i] == col) low = i;   // later index = lower row
            if (low != 255) {
                InvEnemy& en = inv.e[low];
                invEnemyShoot(en.x + invW(en.type) / 2, en.y + invH(en.type) + 1, en.x + invW(en.type) / 2);
            }
        }
        // UFO spawn
        if (!inv.ufoOn) {
            if (inv.ufoTimer) inv.ufoTimer--;
            else if (alive > 3) {
                inv.ufoOn = true;
                inv.ufoDir = random(0, 2) ? 1 : -1;
                inv.ufoX = inv.ufoDir > 0 ? -14 : 108;   // right-to-left pops out from behind Gamma
                setMiniFaceReaction(EYE_SURPRISED, 700);
                if (millis() > speechBubbleEndTime && random(0, 2) == 0) uiSay(QUIP(INV_SAY_SEE), 2200);
            }
        }
        // wave clear?
        if (alive == 0) {
            inv.phase = IP_CLEAR; inv.phaseT = 0; inv.fanfareStep = 0;
            for (auto& b : inv.eb) b.on = false;
            uint16_t bonus = 5 + inv.wave * 5;
            invAddScore(bonus, 54, 44);
            arcadeBanner("WAVE CLEAR", 1500);
            setMiniFaceReaction(EYE_VERY_HAPPY, 1500);
            if (!isAttract) {
                recordGoodPlay(3);
                uiSay(QUIP(INV_SAY_CLEAR), 3200);
            }
        }
    }

    if (inv.phase == IP_CLEAR) {
        // non-blocking fanfare: one note every other frame
        static const uint16_t FANFARE[] = { 784, 988, 1175, 1568, 0, 1319, 1568 };
        if ((inv.phaseT & 1) == 0 && inv.fanfareStep < sizeof(FANFARE) / sizeof(FANFARE[0])) {
            uint16_t f = FANFARE[inv.fanfareStep++];
            if (f) invChirp(f, f == 1568 && inv.fanfareStep == 7 ? 160 : 70);
        }
        if (inv.phaseT > 40) {
            invStartWave();
            if (!isAttract && millis() > speechBubbleEndTime) uiSay(QUIP(INV_SAY_WAVE), 2600);
        }
    }

    // ---------------- UFO ----------------
    if (inv.ufoOn) {
        inv.ufoX += inv.ufoDir * 0.9f;
        if ((inv.tick & 3) == 0 && !inv.soundThisFrame) triggerBuzzerChirp((inv.tick & 4) ? 1180 : 940, 25);
        if (inv.ufoX < -16 || inv.ufoX > 110) { inv.ufoOn = false; inv.ufoTimer = random(260, 420); }
    }

    // ---------------- player bullets ----------------
    for (auto& b : inv.pb) {
        if (!b.on) continue;
        b.y -= 4;
        if (b.y < 1) { b.on = false; continue; }
        // UFO
        if (inv.ufoOn && b.y <= INV_UFO_Y + INV_UFO_A_H && b.y + 4 >= INV_UFO_Y &&
            b.x >= inv.ufoX && b.x <= inv.ufoX + INV_UFO_A_W) {
            b.on = false;
            inv.ufoOn = false; inv.ufoTimer = random(300, 460);
            static const uint8_t UFO_PTS[] = { 10, 15, 20, 25 };
            uint8_t pts = UFO_PTS[random(0, 4)];
            int cx = (int)inv.ufoX + 6;
            inv.hits++;
            invAddScore(pts, cx, INV_UFO_Y + 12);
            arcadeBurst(cx, INV_UFO_Y + 2, 14, 2.0f);
            invBoom(cx, INV_UFO_Y + 2, true);
            arcadeShake(200);
            invChirp(1500, 80);
            setMiniFaceReaction(EYE_VERY_HAPPY, 1000);
            if (!isAttract) { recordGoodPlay(2); if (millis() > speechBubbleEndTime) uiSay(QUIP(INV_SAY_UFO), 2800); }
            continue;
        }
        for (uint8_t i = 0; i < INV_ENEMIES; i++) {
            InvEnemy& en = inv.e[i];
            if (en.st == IE_DEAD || (en.t < 0 && en.st == IE_ENTER)) continue;
            uint8_t w = invW(en.type), h = invH(en.type);
            if (b.x >= en.x - 1 && b.x <= en.x + w && b.y <= en.y + h && b.y + 4 >= en.y) {
                b.on = false;
                if (en.hp > 1) {                       // boss armour cracks first
                    en.hp--;
                    inv.hits++;
                    arcadeBurst((int)en.x + 4, (int)en.y + 6, 4, 1.2f);
                    invChirp(1200, 20);
                } else {
                    invKill(i, isAttract);
                }
                break;
            }
        }
    }

    // ---------------- enemy bullets ----------------
    bool danger = false;
    for (auto& b : inv.eb) {
        if (!b.on) continue;
        b.x += b.vx; b.y += b.vy;
        if (b.y > INV_FIELD_BOT || b.x < 0 || b.x > 127) { b.on = false; continue; }
        if (b.y > 36 && fabsf(b.x - pcx) < 9) danger = true;
        if (!arcadeInvulnerable() && b.y + 3 >= INV_PLAYER_Y + 2 && b.y <= INV_PLAYER_Y + 6 &&
            b.x >= inv.playerX + 1 && b.x <= inv.playerX + 8) {
            b.on = false;
            if (invPlayerHit(isAttract)) return;
        }
    }
    if (danger && !arcadeInvulnerable() && random(0, 6) == 0) {
        setMiniFaceReaction(EYE_SHOCK, 300);
        if (!isAttract && millis() > speechBubbleEndTime && random(0, 8) == 0) uiSay("Dodge it!", 1500);
    }

    // ================= DRAW =================
    u8g2.clearBuffer();
    int ox = arcadeShakeX(), oy = arcadeShakeY();

    // stars (far layer twinkles)
    for (auto& s : inv.stars) {
        int sy = s.y8 / 8 + oy;
        if (warp > 1) u8g2.drawVLine(s.x + ox, sy, s.spd > 2 ? 4 : 2);
        else if (s.spd > 2 || ((inv.tick + s.x) & 7) != 0) u8g2.drawPixel(s.x + ox, sy);
    }

    // UFO
    if (inv.ufoOn) {
        u8g2.drawXBMP((int)inv.ufoX + ox, INV_UFO_Y + oy, INV_UFO_A_W, INV_UFO_A_H, ((inv.tick >> 1) & 1) ? INV_UFO_B : INV_UFO_A);
    }

    // enemies (divers flap faster than the marching formation)
    for (uint8_t i = 0; i < INV_ENEMIES; i++) {
        const InvEnemy& en = inv.e[i];
        if (en.st == IE_DEAD || (en.st == IE_ENTER && en.t < 0)) continue;
        if (en.y < -7 || en.y > 56) continue;
        bool frame = (en.st == IE_FORM || en.t < 0) ? inv.animFrame : (((inv.tick >> 1) + i) & 1);
        invDrawEnemy(en, ox, oy, frame);
    }

    // bullets
    for (auto& b : inv.pb) if (b.on) {
        u8g2.drawVLine((int)b.x + ox, (int)b.y + oy, 4);
    }
    for (auto& b : inv.eb) if (b.on) {               // zig-zag Space Invaders bolt
        int x = (int)b.x + ox, y = (int)b.y + oy;
        bool ph = ((int)b.y >> 1) & 1;
        u8g2.drawPixel(x + (ph ? 1 : 0), y);
        u8g2.drawPixel(x + (ph ? 0 : 1), y + 1);
        u8g2.drawPixel(x + (ph ? 1 : 0), y + 2);
        u8g2.drawPixel(x + (ph ? 0 : 1), y + 3);
    }

    // player
    if (arcadeShowPlayer()) invDrawShip((int)inv.playerX + ox, INV_PLAYER_Y + oy);

    invDrawBooms(ox, oy);

    // hit flash: invert the playfield for a frame or two
    if (inv.flashFrames) {
        inv.flashFrames--;
        u8g2.setDrawColor(2);
        u8g2.drawBox(0, INV_FIELD_TOP, 128, INV_FIELD_BOT - INV_FIELD_TOP + 1);
        u8g2.setDrawColor(1);
    }

    arcadeFxUpdateDraw();

    // HUD
    u8g2.setDrawColor(0); u8g2.drawBox(0, 0, 106, 8); u8g2.setDrawColor(1);
    drawArcadeStatus(0, 0);
    invDrawWaveFlags();
    int8_t lookX = (inv.playerX < 40) ? -1 : ((inv.playerX > 75) ? 1 : 0);
    int8_t lookY = (danger || divers > 0) ? 1 : (inv.ufoOn ? -1 : 0);
    drawMiniFaceHUD(lookX, lookY);

    if (isAttract) {
        drawGameBottomHUD("* DEMO PLAY *");
    } else {
        char buf[26];
        unsigned acc = inv.shots ? (unsigned)((uint32_t)inv.hits * 100 / inv.shots) : 0;
        snprintf(buf, sizeof(buf), "WAVE %u   HIT %u%%", (unsigned)inv.wave, acc);
        drawGameBottomHUD(buf);
    }
    u8g2.sendBuffer();
}
