// ========================================================================================
// ARCADE MODULE (FEATURE_ARCADE) :: games/cart4_crawler3d.h
// Cartridge 4: "3D CRAWLER" — first-person raycaster dungeon crawler.
//
//   * DDA raycaster, one ray per screen column, fish-eye corrected (perpendicular distance)
//   * 1-bit shading: ordered dither by distance, N/S vs E/W faces, brick mortar drawn in
//     screen space (never aliases), stone grain up close, crisp corner / top / bottom edges
//   * Perspective floor + vaulted ceiling grid, fading into darkness
//   * New recursive-backtracker maze every floor (13x13 -> 15x15 -> 17x17) with a few loops,
//     wall torches, and a glowing exit portal at the farthest dead end
//   * Billboard sprites (wraiths, data shards, hourglasses) occluded by a per-column depth buffer
//   * Mini-map that reveals as the rays explore, compass needle, floor timer, danger heartbeat
//   * Grid movement with smooth eased walk / 90-degree turns, head-bob, wall bumps
//   * A = Gamma's zapper (hitscan down the corridor)
//
// Controls: UP walk, DOWN step back, LEFT/RIGHT turn 90 degrees, A zap.
// Score: shard +5, hourglass +5 (+15 s), wraith +15, exit +40 + half the seconds left + 5/floor.
// ========================================================================================
#pragma once

#define RC_MAXN     17          // largest maze (8x8 cells)
#define RC_VW       106         // 3D viewport width  (x 0..105); HUD panel x 106..127
#define RC_VY0      8           // viewport top row
#define RC_VY1      55          // viewport bottom row (inclusive)
#define RC_SCALE    70.0f       // projection: wall height in px at distance 1
#define RC_PLANE    0.75f       // camera plane half-width (~74 degree FOV)
#define RC_MAX_EN   3
#define RC_MAX_IT   8
#define RC_MOVE_FR  4           // frames per cell walked (~220 ms)
#define RC_TURN_FR  4           // frames per 90-degree turn
#define RC_FPS_NUM  1000UL      // seconds <-> frames (55 ms frames)

enum { RC_EMPTY = 0, RC_STONE = 1, RC_TORCH = 2, RC_DOOR = 3 };
#define RC_SEEN 0x80            // map high bit: revealed on the mini-map
#define RC_T(x, y) (rcMap[y][x] & 0x0F)

static const int8_t RC_DX[4] = { 1, 0, -1, 0 };   // 0 = E, 1 = S, 2 = W, 3 = N  (y grows down)
static const int8_t RC_DY[4] = { 0, 1, 0, -1 };
static const uint8_t RC_BAYER[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };

// ---- Billboard sprites (16x16, MSB = left). INK = lit pixels, MSK = sprite area incl. dark outline
static const uint16_t RC_WRAITH_A_INK[16] PROGMEM = { 0x0000, 0x03C0, 0x0FF0, 0x1FF8, 0x3FFC, 0x33CC, 0x73CE, 0x73CE, 0x7FFE, 0x7C3E, 0x781E, 0x7C3E, 0x7FFE, 0x77BC, 0x6318, 0x4108 };
static const uint16_t RC_WRAITH_A_MSK[16] PROGMEM = { 0x07E0, 0x1FF8, 0x3FFC, 0x7FFE, 0x7FFE, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE, 0xF7BC };
static const uint16_t RC_WRAITH_B_INK[16] PROGMEM = { 0x0000, 0x03C0, 0x0FF0, 0x1FF8, 0x3FFC, 0x33CC, 0x73CE, 0x73CE, 0x7FFE, 0x7C3E, 0x7C3E, 0x7FFE, 0x7FFE, 0x3DEE, 0x18C6, 0x0841 };
static const uint16_t RC_WRAITH_B_MSK[16] PROGMEM = { 0x07E0, 0x1FF8, 0x3FFC, 0x7FFE, 0x7FFE, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF, 0x3DEF };
static const uint16_t RC_SHARD_INK[16] PROGMEM = { 0x0180, 0x03C0, 0x06E0, 0x0DF0, 0x1BF8, 0x37FC, 0x6FFE, 0xFFFF, 0x7FFE, 0x3FFC, 0x1FF8, 0x0FF0, 0x07E0, 0x03C0, 0x0180, 0x0000 };
static const uint16_t RC_SHARD_MSK[16] PROGMEM = { 0x07E0, 0x0FF0, 0x1FF8, 0x3FFC, 0x7FFE, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFE, 0x3FFC, 0x1FF8, 0x0FF0, 0x07E0, 0x03C0 };
static const uint16_t RC_GLASS_INK[16] PROGMEM = { 0x7FFE, 0x7FFE, 0x300C, 0x1BD8, 0x0DB0, 0x0660, 0x03C0, 0x0240, 0x0240, 0x0660, 0x0C30, 0x1998, 0x37EC, 0x3FFC, 0x7FFE, 0x7FFE };
static const uint16_t RC_GLASS_MSK[16] PROGMEM = { 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFE, 0x3FFC, 0x1FF8, 0x0FF0, 0x07E0, 0x0FF0, 0x1FF8, 0x3FFC, 0x7FFE, 0x7FFE, 0xFFFF, 0xFFFF, 0xFFFF };
static const uint16_t RC_GUN_INK[16] PROGMEM = { 0x0180, 0x0240, 0x0240, 0x05A0, 0x0420, 0x0810, 0x0BD0, 0x1008, 0x13C8, 0x2004, 0x2FF4, 0x4002, 0x4FF2, 0x8001, 0x8001, 0x8001 };
static const uint16_t RC_GUN_MSK[16] PROGMEM = { 0x07E0, 0x07E0, 0x0FF0, 0x0FF0, 0x1FF8, 0x1FF8, 0x3FFC, 0x3FFC, 0x7FFE, 0x7FFE, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF };

// ---- World state (~0.8 KB) ----
uint8_t rcMap[RC_MAXN][RC_MAXN];
uint8_t rcDist[RC_MAXN * RC_MAXN];   // BFS steps from the player's cell (255 = unreachable)
uint8_t rcZ[RC_VW];                  // wall depth per column, distance * 16

struct RcEnemy {
    uint8_t x, y, tx, ty;            // current cell and the cell it is gliding to
    uint8_t prog, lastD, hp, flash;
    uint16_t respawn;                // frames until a dead wraith reforms
    bool alive, spotted, onScreen;
    int8_t scrX, scrY;               // last projected screen position (for zap bolts / bursts)
};
struct RcItem { uint8_t x, y, type; bool alive; };   // type 1 = data shard, 2 = hourglass

struct RaycastState {
    unsigned long lastFrame;
    uint8_t n, floorNum;
    uint8_t cx, cy, dir;             // logical cell + facing
    uint8_t anim, animT, animLen;    // 0 idle, 1 walk, 2 turn, 3 bump
    uint8_t turnTo;
    float fx, fy, tx, ty, a0, a1;    // animation endpoints
    float px, py, ang;               // camera
    float bob;
    uint8_t exitX, exitY, exitDir;   // dead-end cell in front of the portal, and the portal side
    uint16_t timeFr;                 // floor timer in frames
    uint8_t phase, phaseT;           // 0 play, 1 iris-out into the portal, 2 iris-in on a new floor
    uint8_t zapCd, zapFx;
    int8_t zapX, zapY;
    uint8_t hitFlash, graceFr, aiWait, stepAlt;
    uint8_t shards, shardsTotal;
    uint16_t frame;
    unsigned long quipCd;
    bool exitSeen, needIntro;
    RcEnemy en[RC_MAX_EN];
    uint8_t enCount;
    RcItem it[RC_MAX_IT];
    uint8_t itCount;
} rc;

// ----------------------------------------------------------------------------------------
// Helpers
// ----------------------------------------------------------------------------------------
static inline bool rcIn(int x, int y) { return x >= 0 && y >= 0 && x < rc.n && y < rc.n; }
static inline bool rcOpen(int x, int y) { return rcIn(x, y) && RC_T(x, y) == RC_EMPTY; }
static inline uint8_t rcD(int x, int y) { return rcDist[y * RC_MAXN + x]; }
static inline uint16_t rcSecs() { return (uint16_t)(((unsigned long)rc.timeFr * ARCADE_FRAME_MS) / RC_FPS_NUM); }

// Short sarcastic line, rate-limited so Gamma doesn't talk over herself
void rcQuip(const char* s, uint16_t ms = 3000) {
    unsigned long now = millis();
    if (now < rc.quipCd || now < speechBubbleEndTime) return;
    uiSay(s, ms);
    rc.quipCd = now + 5000;
}

void rcBFS(uint8_t sx, uint8_t sy) {
    static uint16_t q[128];
    memset(rcDist, 255, sizeof(rcDist));
    uint8_t head = 0, tail = 0;
    rcDist[sy * RC_MAXN + sx] = 0;
    q[tail++] = sy * RC_MAXN + sx;
    while (head != tail) {
        uint16_t i = q[head]; head = (head + 1) & 127;
        int x = i % RC_MAXN, y = i / RC_MAXN;
        uint8_t d = rcDist[i];
        for (uint8_t k = 0; k < 4; k++) {
            int nx = x + RC_DX[k], ny = y + RC_DY[k];
            if (!rcOpen(nx, ny)) continue;
            uint16_t ni = ny * RC_MAXN + nx;
            if (rcDist[ni] != 255) continue;
            rcDist[ni] = d < 253 ? d + 1 : 254;
            if (((tail + 1) & 127) != head) { q[tail] = ni; tail = (tail + 1) & 127; }
        }
    }
}

// Recursive backtracker on (n-1)/2 cells, then knock out a few walls for loops
void rcGenMaze() {
    uint8_t n = rc.n, c = (n - 1) / 2;
    memset(rcMap, RC_STONE, sizeof(rcMap));
    uint8_t stack[64]; uint8_t sp = 0;
    rcMap[1][1] = RC_EMPTY; stack[sp++] = 0;
    while (sp) {
        uint8_t cur = stack[sp - 1], cx = cur % c, cy = cur / c;
        uint8_t opts[4], no = 0;
        for (uint8_t k = 0; k < 4; k++) {
            int nx = cx + RC_DX[k], ny = cy + RC_DY[k];
            if (nx < 0 || ny < 0 || nx >= c || ny >= c) continue;
            if (rcMap[ny * 2 + 1][nx * 2 + 1] == RC_STONE) opts[no++] = k;
        }
        if (!no) { sp--; continue; }
        uint8_t k = opts[random(0, no)];
        rcMap[cy * 2 + 1 + RC_DY[k]][cx * 2 + 1 + RC_DX[k]] = RC_EMPTY;
        uint8_t nx = cx + RC_DX[k], ny = cy + RC_DY[k];
        rcMap[ny * 2 + 1][nx * 2 + 1] = RC_EMPTY;
        if (sp < 64) stack[sp++] = ny * c + nx;
    }
    // Braid: a few loops so wraiths can be dodged
    for (uint8_t made = 0, tries = 0; made < c - 2 && tries < 80; tries++) {
        int x = random(1, n - 1), y = random(1, n - 1);
        if (rcMap[y][x] != RC_STONE || ((x + y) & 1) == 0) continue;
        bool h = (x & 1) == 0;   // wall between horizontal neighbours
        if (h ? (rcOpen(x - 1, y) && rcOpen(x + 1, y)) : (rcOpen(x, y - 1) && rcOpen(x, y + 1))) {
            rcMap[y][x] = RC_EMPTY; made++;
        }
    }
}

void rcPlaceEnemy(RcEnemy& e, uint8_t minD) {
    for (uint16_t tries = 0; tries < 300; tries++) {
        int x = random(1, rc.n - 1), y = random(1, rc.n - 1);
        if (!rcOpen(x, y)) continue;
        uint8_t d = rcD(x, y);
        if (d == 255 || d < minD) { if (tries < 250) continue; }
        if (x == rc.cx && y == rc.cy) continue;
        e.x = e.tx = x; e.y = e.ty = y; e.prog = 0; e.lastD = 0;
        e.alive = true; e.hp = rc.floorNum >= 2 ? 2 : 1; e.flash = 0; e.respawn = 0; e.spotted = false;
        return;
    }
}

void rcNewFloor() {
    rc.n = rc.floorNum == 0 ? 13 : (rc.floorNum == 1 ? 15 : 17);
    rcGenMaze();
    rc.cx = 1; rc.cy = 1;
    rc.dir = rcOpen(2, 1) ? 0 : 1;
    rc.px = 1.5f; rc.py = 1.5f; rc.ang = rc.dir * 1.5707963f;
    rc.anim = 0; rc.zapCd = 0; rc.zapFx = 0; rc.hitFlash = 0; rc.aiWait = 6;
    rc.exitSeen = false;

    // Exit portal: farthest dead end from the start, portal in the wall straight ahead
    rcBFS(1, 1);
    uint8_t best = 0; rc.exitX = 1; rc.exitY = 1; rc.exitDir = 0;
    for (int y = 1; y < rc.n - 1; y++) for (int x = 1; x < rc.n - 1; x++) {
        if (!rcOpen(x, y) || rcD(x, y) == 255) continue;
        uint8_t open = 0, od = 0;
        for (uint8_t k = 0; k < 4; k++) if (rcOpen(x + RC_DX[k], y + RC_DY[k])) { open++; od = k; }
        if (open != 1 || rcD(x, y) <= best) continue;
        // portal goes in the end wall, but only if no other corridor can see that wall block
        uint8_t pd = (od + 2) & 3;
        int wx = x + RC_DX[pd], wy = y + RC_DY[pd], seen = 0;
        for (uint8_t k = 0; k < 4; k++) if (rcOpen(wx + RC_DX[k], wy + RC_DY[k])) seen++;
        if (seen == 1) { best = rcD(x, y); rc.exitX = x; rc.exitY = y; rc.exitDir = pd; }
    }
    rcMap[rc.exitY + RC_DY[rc.exitDir]][rc.exitX + RC_DX[rc.exitDir]] = RC_DOOR;

    // Torches on some walls that face a corridor
    for (uint8_t placed = 0, tries = 0; placed < rc.n / 2 + 1 && tries < 120; tries++) {
        int x = random(0, rc.n), y = random(0, rc.n);
        if (rcMap[y][x] != RC_STONE) continue;
        bool faces = false;
        for (uint8_t k = 0; k < 4; k++) if (rcOpen(x + RC_DX[k], y + RC_DY[k])) faces = true;
        if (faces) { rcMap[y][x] = RC_TORCH; placed++; }
    }

    // Items
    rc.itCount = 0; rc.shards = 0;
    rc.shardsTotal = 4 + (rc.floorNum < 3 ? rc.floorNum : 3);
    uint8_t want = rc.shardsTotal + (rc.floorNum >= 1 ? 1 : 0);
    for (uint16_t tries = 0; tries < 400 && rc.itCount < want; tries++) {
        int x = random(1, rc.n - 1), y = random(1, rc.n - 1);
        if (!rcOpen(x, y) || rcD(x, y) < 3 || rcD(x, y) == 255) continue;
        if (x == rc.exitX && y == rc.exitY) continue;
        bool dup = false;
        for (uint8_t i = 0; i < rc.itCount; i++) if (rc.it[i].x == x && rc.it[i].y == y) dup = true;
        if (dup) continue;
        RcItem& it = rc.it[rc.itCount++];
        it.x = x; it.y = y; it.alive = true; it.type = (rc.itCount > rc.shardsTotal) ? 2 : 1;
    }
    rc.shardsTotal = rc.itCount < rc.shardsTotal ? rc.itCount : rc.shardsTotal;

    // Wraiths
    rc.enCount = rc.floorNum + 1 < RC_MAX_EN ? rc.floorNum + 1 : RC_MAX_EN;
    for (uint8_t i = 0; i < rc.enCount; i++) rcPlaceEnemy(rc.en[i], 8);

    uint16_t secs = (rc.n == 13 ? 50 : rc.n == 15 ? 60 : 72) - (rc.floorNum < 6 ? rc.floorNum : 6) * 2;
    rc.timeFr = (uint16_t)((unsigned long)secs * RC_FPS_NUM / ARCADE_FRAME_MS);
    rc.graceFr = 40;
    rcMap[1][1] |= RC_SEEN;
    rcBFS(rc.cx, rc.cy);
}

// ----------------------------------------------------------------------------------------
// Player actions
// ----------------------------------------------------------------------------------------
void rcTurn(int8_t delta) {
    rc.anim = 2; rc.animT = 0; rc.animLen = RC_TURN_FR;
    rc.a0 = rc.dir * 1.5707963f; rc.a1 = rc.a0 + delta * 1.5707963f;
    rc.turnTo = (rc.dir + 4 + delta) & 3;
    triggerBuzzerChirp(240, 4);
}

void rcTryMove(uint8_t d) {
    int nx = rc.cx + RC_DX[d], ny = rc.cy + RC_DY[d];
    rc.fx = rc.cx + 0.5f; rc.fy = rc.cy + 0.5f;
    uint8_t t = rcIn(nx, ny) ? RC_T(nx, ny) : RC_STONE;
    if (t == RC_EMPTY) {
        rc.anim = 1; rc.animT = 0; rc.animLen = RC_MOVE_FR;
        rc.tx = nx + 0.5f; rc.ty = ny + 0.5f;
        rc.stepAlt ^= 1;
        triggerBuzzerChirp(rc.stepAlt ? 140 : 115, 7);   // footstep
    } else if (t == RC_DOOR && d == rc.dir && rc.cx == rc.exitX && rc.cy == rc.exitY) {
        // Walk into the portal: iris closes, next floor
        rc.anim = 1; rc.animT = 0; rc.animLen = RC_MOVE_FR * 2;
        rc.tx = rc.fx + RC_DX[d] * 0.42f; rc.ty = rc.fy + RC_DY[d] * 0.42f;
        rc.phase = 1; rc.phaseT = 0;
        uint16_t secs = rcSecs();
        uint16_t pts = 40 + secs / 2 + rc.floorNum * 5;
        activeSessionScore += pts;
        char b[8]; snprintf(b, sizeof(b), "+%u", pts);
        arcadePopup(53, 30, b);
        arcadeBurst(53, 30, 14, 2.2f);
        setMiniFaceReaction(EYE_VERY_HAPPY, 1600);
        recordGoodPlay(2);
        triggerBuzzerChirp(1760, 60);
    } else {
        // Bump: lean into the wall and bounce back
        rc.anim = 3; rc.animT = 0; rc.animLen = 4;
        rc.tx = rc.fx + RC_DX[d] * 0.16f; rc.ty = rc.fy + RC_DY[d] * 0.16f;
        triggerBuzzerChirp(90, 25);
        arcadeShake(110);
        if (random(0, 3) == 0) {
            static const char* const bumpQ[] = { "That's a wall. Genius.", "Walls: still solid.", "Ow. My pixels.", "Try the open bits." };
            rcQuip(bumpQ[random(0, 4)]);
        }
    }
}

static inline uint8_t rcEnemyFr() { return rc.floorNum < 4 ? 9 - rc.floorNum : 5; }   // frames per cell
static inline void rcEnemyPos(const RcEnemy& e, float& x, float& y) {
    float f = (float)e.prog / (float)rcEnemyFr();
    x = e.x + 0.5f + ((int)e.tx - (int)e.x) * f;
    y = e.y + 0.5f + ((int)e.ty - (int)e.y) * f;
}
static inline void rcEnemyCell(const RcEnemy& e, int& x, int& y) {
    float fx, fy; rcEnemyPos(e, fx, fy); x = (int)fx; y = (int)fy;
}

void rcKillEnemy(RcEnemy& e) {
    if (e.hp > 1) {
        e.hp--; e.flash = 4;
        triggerBuzzerChirp(1300, 25);
        if (e.onScreen) arcadeBurst(e.scrX, e.scrY, 4, 1.2f);
        return;
    }
    e.alive = false; e.respawn = 220;
    activeSessionScore += 15;
    triggerBuzzerChirp(2400, 40);
    if (e.onScreen) { arcadeBurst(e.scrX, e.scrY, 12, 2.0f); arcadePopup(e.scrX, e.scrY - 4, "+15"); }
    recordGoodPlay(1);
    if (random(0, 2) == 0) {
        static const char* const killQ[] = { "Zapped. You're welcome.", "Ghost? More like toast.", "Delete. Delete.", "Stay dead, nerd." };
        rcQuip(killQ[random(0, 4)]);
    }
}

// Hitscan zap straight down the corridor (up to 6 cells)
void rcZap() {
    rc.zapCd = 7; rc.zapFx = 3;
    rc.zapX = RC_VW / 2; rc.zapY = 31;
    triggerBuzzerChirp(1900, 18);
    int x = (int)rc.px, y = (int)rc.py;
    for (uint8_t k = 0; k < 7; k++) {
        if (k > 0) { x += RC_DX[rc.dir]; y += RC_DY[rc.dir]; }
        if (!rcOpen(x, y)) { arcadeBurst(RC_VW / 2, 31, 3, 1.0f); return; }
        for (uint8_t i = 0; i < rc.enCount; i++) {
            RcEnemy& e = rc.en[i];
            if (!e.alive) continue;
            int ex, ey; rcEnemyCell(e, ex, ey);
            if (ex == x && ey == y) {
                if (e.onScreen) { rc.zapX = e.scrX; rc.zapY = e.scrY; }
                rcKillEnemy(e);
                return;
            }
        }
    }
}

// Is a live wraith in the straight line ahead (for the demo AI)?
bool rcEnemyInLine(uint8_t d, uint8_t range) {
    int x = rc.cx, y = rc.cy;
    for (uint8_t k = 0; k <= range; k++) {
        if (k > 0) { x += RC_DX[d]; y += RC_DY[d]; }
        if (!rcOpen(x, y)) return false;
        for (uint8_t i = 0; i < rc.enCount; i++) {
            if (!rc.en[i].alive) continue;
            int ex, ey; rcEnemyCell(rc.en[i], ex, ey);
            if (ex == x && ey == y) return true;
        }
    }
    return false;
}

// Player reached a new cell
void rcArrive() {
    rcMap[rc.cy][rc.cx] |= RC_SEEN;
    for (uint8_t i = 0; i < rc.itCount; i++) {
        RcItem& it = rc.it[i];
        if (!it.alive || it.x != rc.cx || it.y != rc.cy) continue;
        it.alive = false;
        activeSessionScore += 5;
        if (it.type == 1) {
            rc.shards++;
            triggerBuzzerChirp(2093, 30);
            arcadePopup(53, 40, "+5");
            arcadeBurst(53, 44, 6, 1.4f);
            if (rc.shards == rc.shardsTotal) { recordGoodPlay(2); rcQuip("All shards. Show-off."); }
            else if (rc.shards % 2 == 0) recordGoodPlay(1);
            else setMiniFaceReaction(EYE_HAPPY, 500);
        } else {
            rc.timeFr += (uint16_t)(15UL * RC_FPS_NUM / ARCADE_FRAME_MS);
            triggerBuzzerChirp(1568, 50);
            arcadePopup(53, 40, "+15s");
            arcadeBurst(53, 44, 8, 1.6f);
            setMiniFaceReaction(EYE_SMUG, 900);
            rcQuip("More time. Don't waste it.");
        }
    }
    rcBFS(rc.cx, rc.cy);
}

void rcUpdateAnim() {
    if (!rc.anim) return;
    rc.animT++;
    float f = (float)rc.animT / (float)rc.animLen;
    if (f > 1.0f) f = 1.0f;
    float e = f * f * (3.0f - 2.0f * f);   // smoothstep
    if (rc.anim == 1) {
        rc.px = rc.fx + (rc.tx - rc.fx) * e; rc.py = rc.fy + (rc.ty - rc.fy) * e;
        rc.bob = sinf(f * 3.14159f) * 1.2f;
    } else if (rc.anim == 2) {
        rc.ang = rc.a0 + (rc.a1 - rc.a0) * e;
    } else {
        float b = f < 0.5f ? f * 2.0f : (1.0f - f) * 2.0f;
        rc.px = rc.fx + (rc.tx - rc.fx) * b; rc.py = rc.fy + (rc.ty - rc.fy) * b;
    }
    if (rc.animT < rc.animLen) return;
    uint8_t was = rc.anim; rc.anim = 0; rc.bob = 0;
    if (was == 1 && rc.phase == 0) {
        rc.px = rc.tx; rc.py = rc.ty;
        rc.cx = (uint8_t)rc.px; rc.cy = (uint8_t)rc.py;
        rcArrive();
    } else if (was == 2) {
        rc.dir = rc.turnTo; rc.ang = rc.dir * 1.5707963f;
    } else if (was == 3) {
        rc.px = rc.fx; rc.py = rc.fy;
    }
}

void rcUpdateEnemies(bool isAttract) {
    uint8_t chase = isAttract ? 14 : 6 + rc.floorNum * 2;   // demo wraiths come looking for you
    for (uint8_t i = 0; i < rc.enCount; i++) {
        RcEnemy& e = rc.en[i];
        if (e.flash) e.flash--;
        if (!e.alive) {
            if (e.respawn && --e.respawn == 0) rcPlaceEnemy(e, 7);
            continue;
        }
        if (rc.graceFr || rc.phase) continue;
        if (++e.prog < rcEnemyFr()) continue;
        e.x = e.tx; e.y = e.ty; e.prog = 0;
        uint8_t d0 = rcD(e.x, e.y);
        uint8_t opts[4], no = 0;
        for (uint8_t k = 0; k < 4; k++) {
            int nx = e.x + RC_DX[k], ny = e.y + RC_DY[k];
            if (!rcOpen(nx, ny)) continue;
            bool taken = false;
            for (uint8_t j = 0; j < rc.enCount; j++)
                if (j != i && rc.en[j].alive && rc.en[j].tx == nx && rc.en[j].ty == ny) taken = true;
            if (taken) continue;
            if (d0 != 255 && d0 <= chase) { if (rcD(nx, ny) < d0) opts[no++] = k; }
            else if (k != ((e.lastD + 2) & 3)) {
                opts[no++] = k;
                if (d0 != 255 && rcD(nx, ny) < d0 && random(0, 2)) { opts[0] = k; no = 1; break; }   // drifts your way
            }
        }
        if (!no) {   // dead end while wandering: turn back
            uint8_t k = (e.lastD + 2) & 3;
            if (rcOpen(e.x + RC_DX[k], e.y + RC_DY[k]) && !(d0 != 255 && d0 <= chase)) opts[no++] = k;
        }
        if (!no) continue;
        uint8_t k = opts[random(0, no)];
        e.lastD = k; e.tx = e.x + RC_DX[k]; e.ty = e.y + RC_DY[k];
    }
    (void)isAttract;
}

// Demo AI: grab nearby shards, zap wraiths in line, otherwise path to the exit
void rcAI() {
    if (rc.anim || rc.phase) return;
    if (rc.aiWait) { rc.aiWait--; return; }
    // let a wraith drift into view before zapping it, so the demo shows them off
    if (rc.zapCd == 0 && rcEnemyInLine(rc.dir, 2)) { rcZap(); rc.aiWait = 1; return; }
    if (rcEnemyInLine(rc.dir, 5)) { rc.aiWait = 2; return; }
    for (uint8_t d = 0; d < 4; d++) {
        if (d != rc.dir && rcEnemyInLine(d, 3)) {
            if (d == ((rc.dir + 1) & 3)) rcTurn(1); else rcTurn(-1);
            return;
        }
    }
    int tx = rc.exitX, ty = rc.exitY; uint8_t bd = 9;
    if (rcSecs() > 12) {
        for (uint8_t i = 0; i < rc.itCount; i++) {
            if (!rc.it[i].alive) continue;
            uint8_t d = rcD(rc.it[i].x, rc.it[i].y);
            if (d < bd) { bd = d; tx = rc.it[i].x; ty = rc.it[i].y; }
        }
    }
    uint8_t need;
    if (tx == rc.cx && ty == rc.cy) need = rc.exitDir;
    else {
        uint8_t d = rcD(tx, ty);
        if (d == 255) return;
        while (d > 1) {
            bool stepped = false;
            for (uint8_t k = 0; k < 4 && !stepped; k++) {
                int nx = tx + RC_DX[k], ny = ty + RC_DY[k];
                if (rcOpen(nx, ny) && rcD(nx, ny) == d - 1) { tx = nx; ty = ny; d--; stepped = true; }
            }
            if (!stepped) return;
        }
        need = 0;
        for (uint8_t k = 0; k < 4; k++) if (rc.cx + RC_DX[k] == tx && rc.cy + RC_DY[k] == ty) need = k;
    }
    if (need == rc.dir) {
        rcTryMove(need);
        if (random(0, 14) == 0) rc.aiWait = random(2, 6);   // pause to "look around"
    } else if (need == ((rc.dir + 1) & 3)) rcTurn(1);
    else rcTurn(-1);
}

// ----------------------------------------------------------------------------------------
// Rendering
// ----------------------------------------------------------------------------------------
static inline bool rcDith(int x, int y, int b) { return b > 0 && (b >= 16 || RC_BAYER[y & 3][x & 3] < b); }

void rcDrawWorld(int ox, float hz) {
    float dirX = cosf(rc.ang), dirY = sinf(rc.ang);
    float plX = -dirY * RC_PLANE, plY = dirX * RC_PLANE;
    uint8_t ytop[RC_VW], ybot[RC_VW];
    int prevSide = -1, prevCell = -1; float prevU = 0, prevPerp = 0; uint8_t prevType = 0;
    float t = rc.frame * 0.35f;

    for (int x = 0; x < RC_VW; x++) {
        float camX = 2.0f * (x + 0.5f) / RC_VW - 1.0f;
        float rdx = dirX + plX * camX, rdy = dirY + plY * camX;
        int mx = (int)rc.px, my = (int)rc.py;
        float ddx = fabsf(rdx) < 1e-6f ? 1e6f : fabsf(1.0f / rdx);
        float ddy = fabsf(rdy) < 1e-6f ? 1e6f : fabsf(1.0f / rdy);
        int sx, sy; float sdx, sdy;
        if (rdx < 0) { sx = -1; sdx = (rc.px - mx) * ddx; } else { sx = 1; sdx = (mx + 1.0f - rc.px) * ddx; }
        if (rdy < 0) { sy = -1; sdy = (rc.py - my) * ddy; } else { sy = 1; sdy = (my + 1.0f - rc.py) * ddy; }
        int side = 0; uint8_t type = RC_STONE;
        for (uint8_t s = 0; s < 40; s++) {
            if (sdx < sdy) { sdx += ddx; mx += sx; side = 0; } else { sdy += ddy; my += sy; side = 1; }
            if (!rcIn(mx, my)) { type = RC_STONE; break; }
            rcMap[my][mx] |= RC_SEEN;
            type = RC_T(mx, my);
            if (type != RC_EMPTY) break;
        }
        float perp = side == 0 ? sdx - ddx : sdy - ddy;
        if (perp < 0.05f) perp = 0.05f;
        float u = side == 0 ? rc.py + perp * rdy : rc.px + perp * rdx;
        u -= floorf(u);
        if ((side == 0 && rdx > 0) || (side == 1 && rdy < 0)) u = 1.0f - u;   // texture reads left-to-right
        float lineH = RC_SCALE / perp;
        float top = hz - lineH * 0.5f, bot = hz + lineH * 0.5f;
        int y0 = (int)ceilf(top), y1 = (int)floorf(bot);
        if (y0 < RC_VY0) y0 = RC_VY0;
        if (y1 > RC_VY1) y1 = RC_VY1;
        ytop[x] = y0; ybot[x] = y1;
        int zz = (int)(perp * 16.0f); rcZ[x] = zz > 255 ? 255 : zz;

        // distance fog, quantised to clean dither steps; N/S faces one step darker
        int b = (int)(17.0f - perp * 2.6f) - (side ? 4 : 0);
        if (type == RC_TORCH) b += 3;
        b = b >= 15 ? 16 : b >= 11 ? 12 : b >= 7 ? 8 : b >= 4 ? 4 : b >= 2 ? 2 : b >= 1 ? 1 : 0;

        int cell = my * RC_MAXN + mx;
        int pmx = prevCell % RC_MAXN, pmy = prevCell / RC_MAXN;
        bool sameFace = (cell == prevCell && side == prevSide);
        bool continuous = side == prevSide && (side == 0 ? (mx == pmx && abs(my - pmy) <= 1) : (my == pmy && abs(mx - pmx) <= 1));
        bool edge = x > 0 && (type != prevType || !continuous);
        // brick courses in world space: 6 courses near, 3 mid, plain far (no aliasing shimmer)
        int rows = (lineH >= 28 && b >= 8) ? 6 : ((lineH >= 13 && b >= 4) ? 3 : 0);
        // vertical brick joints (half-brick offset on odd courses), detected between columns
        bool jA = sameFace ? ((int)(u * 2.0f) != (int)(prevU * 2.0f)) : (x > 0 && continuous);
        bool jB = sameFace ? ((int)(u * 2.0f + 0.5f) != (int)(prevU * 2.0f + 0.5f)) : false;
        if (rows == 3) jB = jA;   // mid distance: only the cell seams
        int px = x + ox;

        int prevRow = -1;
        float invH = 1.0f / lineH;
        for (int y = y0; y <= y1; y++) {
            float vf = (y + 0.5f - top) * invH;
            bool on;
            if (type == RC_DOOR) {
                // Arched portal: stone frame, shimmering energy inside, bright rim
                float du = u - 0.5f, dv = vf - 0.42f;
                bool inner = (fabsf(du) < 0.30f && vf > 0.42f) || (du * du + dv * dv < 0.09f);
                bool rim = !inner && ((fabsf(du) < 0.36f && vf > 0.42f) || (du * du + dv * dv < 0.13f));
                if (inner) {
                    // swirling vortex rings pulled toward the centre
                    float ex = du * 1.6f, ey = vf - 0.62f;
                    int ring = (int)(sqrtf(ex * ex + ey * ey) * 18.0f + t * 1.4f);
                    on = (ring & 3) < 2 ? true : rcDith(px, y, 4);
                } else if (rim) on = true;
                else on = rcDith(px, y, b - 4);
            } else {
                int row = rows ? (int)(vf * rows) : 0;
                bool mortar = rows && ((row != prevRow && prevRow >= 0) || ((rows == 3 ? row * 2 : row) & 1 ? jB : jA));
                prevRow = row;
                on = !mortar && rcDith(px, y, b);
                if (type == RC_TORCH && lineH >= 10) {
                    // dark wall niche holding a flickering flame on a small iron cup
                    float du = u - 0.5f;
                    if (fabsf(du) < 0.17f && vf > 0.26f && vf < 0.58f) {
                        float fl = 0.08f + 0.025f * sinf(t * 2.3f + cell) + 0.015f * sinf(t * 5.1f);
                        float fy = (0.50f - vf) / 0.20f;                         // 0 at cup .. 1 at tip
                        float sway = 0.02f * sinf(t * 1.7f + cell) * fy;
                        on = fy > 0.0f && fy < 1.0f && fabsf(du - sway) < fl * (1.0f - fy * fy) + 0.012f;
                        if (vf > 0.50f && vf < 0.54f && fabsf(du) < 0.10f) on = true;   // cup
                        if (vf >= 0.54f && fabsf(du) < 0.02f) on = true;                // stem
                    } else if (fabsf(du) < 0.19f && vf > 0.24f && vf < 0.60f) on = true; // niche rim
                }
            }
            if (on) u8g2.drawPixel(px, y);
        }
        // silhouette edges give the geometry a crisp outline at every depth
        if (b >= 2 || type == RC_DOOR) {
            if (top >= RC_VY0) u8g2.drawPixel(px, y0);
            if (bot <= RC_VY1) u8g2.drawPixel(px, y1);
            if (edge && y1 >= y0) {
                if (perp <= prevPerp) u8g2.drawVLine(px, y0, y1 - y0 + 1);
                else if (x > 0) u8g2.drawVLine(px - 1, ytop[x - 1], ybot[x - 1] - ytop[x - 1] + 1);
            }
        }
        prevSide = side; prevCell = cell; prevU = u; prevPerp = perp; prevType = type;
    }

    // Floor and ceiling: perspective tile grid that fades into the dark
    for (int y = RC_VY0; y <= RC_VY1; y++) {
        float p = y + 0.5f - hz;
        bool floorRow = p > 0;
        if (!floorRow) p = -p;
        if (p < 1.0f) continue;
        float rowDist = (RC_SCALE * 0.5f) / p;
        if (rowDist > 4.2f) continue;
        if (!floorRow) continue;
        int bf = (int)(13.0f - rowDist * 3.0f);
        if (bf <= 0) continue;
        int fill = rowDist < 1.7f ? 2 : (rowDist < 2.6f ? 1 : 0);
        float th = 0.035f + 0.02f * rowDist;
        float wx = rc.px + rowDist * (dirX - plX), wy = rc.py + rowDist * (dirY - plY);
        float stx = rowDist * 2.0f * plX / RC_VW, sty = rowDist * 2.0f * plY / RC_VW;
        wx += stx * 0.5f; wy += sty * 0.5f;
        for (int x = 0; x < RC_VW; x++, wx += stx, wy += sty) {
            if (floorRow ? (y <= ybot[x]) : (y >= ytop[x])) continue;
            float fx = wx - floorf(wx), fy = wy - floorf(wy);
            bool line = fx < th || fx > 1.0f - th || fy < th || fy > 1.0f - th;
            if (line ? rcDith(x + ox, y, bf) : rcDith(x + ox, y, fill)) u8g2.drawPixel(x + ox, y);
        }
    }
}

// Draw one 16x16 billboard, depth-tested per column against the wall buffer
bool rcDrawBillboard(int ox, float hz, float wx, float wy, float worldH, float zc,
                     const uint16_t* ink, const uint16_t* msk, bool invert, int8_t& outX, int8_t& outY) {
    float dirX = cosf(rc.ang), dirY = sinf(rc.ang);
    float plX = -dirY * RC_PLANE, plY = dirX * RC_PLANE;
    float sx = wx - rc.px, sy = wy - rc.py;
    float inv = 1.0f / (plX * dirY - dirX * plY);
    float tX = inv * (dirY * sx - dirX * sy);
    float tY = inv * (-plY * sx + plX * sy);
    if (tY < 0.25f) return false;
    int cx = (int)((RC_VW / 2) * (1.0f + tX / tY));
    float h = RC_SCALE / tY * worldH;
    if (h < 2.0f) return false;
    int cy = (int)(hz - zc * RC_SCALE / tY);
    int x0 = cx - (int)(h * 0.5f), y0 = cy - (int)(h * 0.5f);
    int sz = (int)h; if (sz < 2) sz = 2;
    int zq = (int)(tY * 16.0f);
    bool any = false;
    for (int i = 0; i < sz; i++) {
        int x = x0 + i;
        if (x < 0 || x >= RC_VW || zq >= rcZ[x]) continue;
        int tu = i * 16 / sz;
        uint16_t bit = 0x8000 >> tu;
        for (int j = 0; j < sz; j++) {
            int y = y0 + j;
            if (y < RC_VY0 || y > RC_VY1) continue;
            int tv = j * 16 / sz;
            if (!(msk[tv] & bit)) continue;
            bool lit = (ink[tv] & bit) != 0;
            if (invert) lit = !lit || (j == 0);
            u8g2.setDrawColor(lit ? 1 : 0);
            u8g2.drawPixel(x + ox, y);
            any = true;
        }
    }
    u8g2.setDrawColor(1);
    outX = (int8_t)constrain(cx, 0, RC_VW - 1); outY = (int8_t)constrain(cy, RC_VY0, RC_VY1);
    return any;
}

void rcDrawSprites(int ox, float hz) {
    // order far -> near
    uint8_t idx[RC_MAX_EN + RC_MAX_IT]; float dist[RC_MAX_EN + RC_MAX_IT]; uint8_t n = 0;
    for (uint8_t i = 0; i < rc.enCount; i++) {
        rc.en[i].onScreen = false;
        if (!rc.en[i].alive) continue;
        float x, y; rcEnemyPos(rc.en[i], x, y);
        idx[n] = i; dist[n] = (x - rc.px) * (x - rc.px) + (y - rc.py) * (y - rc.py); n++;
    }
    for (uint8_t i = 0; i < rc.itCount; i++) {
        if (!rc.it[i].alive) continue;
        float x = rc.it[i].x + 0.5f, y = rc.it[i].y + 0.5f;
        idx[n] = 100 + i; dist[n] = (x - rc.px) * (x - rc.px) + (y - rc.py) * (y - rc.py); n++;
    }
    for (uint8_t a = 1; a < n; a++) {
        for (uint8_t b = a; b > 0 && dist[b] > dist[b - 1]; b--) {
            float tf = dist[b]; dist[b] = dist[b - 1]; dist[b - 1] = tf;
            uint8_t ti = idx[b]; idx[b] = idx[b - 1]; idx[b - 1] = ti;
        }
    }
    for (uint8_t k = 0; k < n; k++) {
        int8_t sx, sy;
        if (idx[k] >= 100) {
            RcItem& it = rc.it[idx[k] - 100];
            float bobz = sinf(rc.frame * 0.3f + it.x) * 0.04f;
            bool spark = it.type == 1 && ((rc.frame + it.x * 3) % 12) < 2;
            rcDrawBillboard(ox, hz, it.x + 0.5f, it.y + 0.5f, 0.30f, -0.22f + bobz,
                            it.type == 1 ? RC_SHARD_INK : RC_GLASS_INK, it.type == 1 ? RC_SHARD_MSK : RC_GLASS_MSK, spark, sx, sy);
        } else {
            RcEnemy& e = rc.en[idx[k]];
            float x, y; rcEnemyPos(e, x, y);
            float bobz = sinf(rc.frame * 0.25f + idx[k] * 2.0f) * 0.05f;
            bool fA = ((rc.frame >> 2) & 1) == 0;
            e.onScreen = rcDrawBillboard(ox, hz, x, y, 0.78f, 0.0f + bobz,
                                         fA ? RC_WRAITH_A_INK : RC_WRAITH_B_INK, fA ? RC_WRAITH_A_MSK : RC_WRAITH_B_MSK,
                                         e.flash > 0 && (e.flash & 1), e.scrX, e.scrY);
            if (e.onScreen && !e.spotted) {
                e.spotted = true;
                triggerBuzzerChirp(330, 60);
                setMiniFaceReaction(EYE_SHOCK, 900);
                static const char* const seeQ[] = { "Something's breathing.", "Wraith. Zap it. [A]", "Oh no. It's ugly.", "Company. Great." };
                rcQuip(seeQ[random(0, 4)]);
            }
        }
    }
}

// Gamma's zapper wand, held low on the right: black-outlined rod with a glowing orb
void rcDrawWeapon(int ox) {
    float wob = rc.anim == 1 ? sinf((float)rc.animT / rc.animLen * 3.14159f) : 0.0f;
    int kick = rc.zapFx == 3 ? 3 : (rc.zapFx == 2 ? 1 : 0);
    int tx = 66 + ox + (int)((rc.stepAlt ? 2.0f : -2.0f) * wob) + kick;
    int ty = 43 + (int)(wob * 2.0f) + kick;
    int bx = tx + 12, by = RC_VY1 + 2;
    // rod: dark outline then a 2px lit shaft with a dark grip band
    u8g2.setDrawColor(0);
    for (int d = -2; d <= 3; d++) u8g2.drawLine(tx + d, ty, bx + d, by);
    u8g2.drawDisc(tx, ty, 6);
    u8g2.setDrawColor(1);
    u8g2.drawLine(tx - 1, ty, bx - 1, by); u8g2.drawLine(tx, ty, bx, by); u8g2.drawLine(tx + 1, ty, bx + 1, by);
    u8g2.setDrawColor(0); u8g2.drawLine(tx + 1, ty + 4, bx + 1, by); u8g2.setDrawColor(1);
    u8g2.setDrawColor(0);
    u8g2.drawLine(tx + 7, ty + 6, tx + 9, ty + 5); u8g2.drawLine(tx + 8, ty + 8, tx + 10, ty + 7);
    u8g2.setDrawColor(1);
    // orb
    u8g2.drawCircle(tx, ty, 5);
    if (rc.zapFx) u8g2.drawDisc(tx, ty, 4);
    else {
        u8g2.drawDisc(tx, ty, (rc.frame & 8) ? 3 : 2);
        u8g2.setDrawColor(0); u8g2.drawPixel(tx - 1, ty - 1); u8g2.setDrawColor(1);
    }
    if (rc.zapFx) {
        int r = 5 + rc.zapFx * 2;
        u8g2.drawLine(tx - r, ty, tx - 6, ty); u8g2.drawLine(tx, ty - r, tx, ty - 6);
        u8g2.drawLine(tx - r + 2, ty - r + 2, tx - 4, ty - 4); u8g2.drawLine(tx + r - 2, ty - r + 2, tx + 4, ty - 4);
        // jagged bolt to the target
        int lx = tx, ly = ty - 4;
        for (uint8_t s = 1; s <= 4; s++) {
            int nx = tx + (rc.zapX + ox - tx) * s / 4 + (s < 4 ? (int)random(-3, 4) : 0);
            int ny = (ty - 4) + (rc.zapY - (ty - 4)) * s / 4;
            u8g2.setDrawColor(0); u8g2.drawLine(lx, ly + 1, nx, ny + 1); u8g2.setDrawColor(1);
            u8g2.drawLine(lx, ly, nx, ny);
            if (rc.zapFx >= 2) u8g2.drawLine(lx - 1, ly, nx - 1, ny);
            lx = nx; ly = ny;
        }
    }
}

void rcDrawHUD(bool isAttract) {
    // top strip
    u8g2.setDrawColor(0); u8g2.drawBox(0, 0, RC_VW, RC_VY0); u8g2.setDrawColor(1);
    for (int x = 0; x < RC_VW; x += 2) u8g2.drawPixel(x, RC_VY0 - 1);
    drawArcadeStatus(0, 0);
    char b[12];
    u8g2.setFont(u8g2_font_4x6_tr);
    snprintf(b, sizeof(b), "B%u", (unsigned)(rc.floorNum + 1));
    u8g2.drawStr(48, 6, b);
    // shard counter: tiny diamond + count
    int sx = 66;
    u8g2.drawLine(sx + 2, 0, sx + 4, 2); u8g2.drawLine(sx + 4, 2, sx + 2, 4);
    u8g2.drawLine(sx + 2, 4, sx, 2);     u8g2.drawLine(sx, 2, sx + 2, 0);
    u8g2.drawPixel(sx + 2, 2);
    snprintf(b, sizeof(b), "%u/%u", (unsigned)rc.shards, (unsigned)rc.shardsTotal);
    u8g2.drawStr(sx + 7, 6, b);

    // right panel
    u8g2.setDrawColor(0); u8g2.drawBox(RC_VW, 0, 128 - RC_VW, 56); u8g2.setDrawColor(1);
    u8g2.drawVLine(RC_VW, 0, 56);

    // mini-map (revealed cells), 17x17 px in a frame
    int mx0 = 108, my0 = 15;
    u8g2.drawFrame(mx0, my0, 19, 19);
    int o = (17 - rc.n) / 2;
    bool blink = (rc.frame & 2) != 0;
    for (int y = 0; y < rc.n; y++) for (int x = 0; x < rc.n; x++) {
        uint8_t c = rcMap[y][x];
        if (!(c & RC_SEEN)) continue;
        uint8_t t = c & 0x0F;
        if (t == RC_EMPTY || (t == RC_DOOR && blink)) u8g2.drawPixel(mx0 + 1 + o + x, my0 + 1 + o + y);
    }
    for (uint8_t i = 0; i < rc.enCount; i++) {
        if (!rc.en[i].alive) continue;
        int ex, ey; rcEnemyCell(rc.en[i], ex, ey);
        if (rcD(ex, ey) <= 5 && (rc.frame & 1)) {
            u8g2.setDrawColor(rcMap[ey][ex] & RC_SEEN ? 0 : 1);
            u8g2.drawPixel(mx0 + 1 + o + ex, my0 + 1 + o + ey);
            u8g2.setDrawColor(1);
        }
    }
    {
        int ppx = mx0 + 1 + o + (int)rc.px, ppy = my0 + 1 + o + (int)rc.py;
        u8g2.setDrawColor(blink ? 0 : 1); u8g2.drawPixel(ppx, ppy); u8g2.setDrawColor(1);
    }

    // compass: needle points to north relative to where you look
    int ccx = 113, ccy = 41;
    u8g2.drawCircle(ccx, ccy, 5);
    float rel = -1.5707963f - rc.ang;
    float nx = sinf(rel), ny = -cosf(rel);
    u8g2.drawLine(ccx, ccy, ccx + (int)roundf(nx * 4.0f), ccy + (int)roundf(ny * 4.0f));
    u8g2.drawPixel(ccx - (int)roundf(nx * 2.0f), ccy - (int)roundf(ny * 2.0f));
    static const char* const DIRS = "ESWN";
    uint8_t shownDir = rc.anim == 2 && rc.animT * 2 >= rc.animLen ? rc.turnTo : rc.dir;
    char d[2] = { DIRS[shownDir], 0 };
    u8g2.drawStr(121, 44, d);

    // danger: nearest wraith by path distance
    uint8_t nearD = 255;
    for (uint8_t i = 0; i < rc.enCount; i++) {
        if (!rc.en[i].alive) continue;
        int ex, ey; rcEnemyCell(rc.en[i], ex, ey);
        uint8_t dd = rcD(ex, ey); if (dd < nearD) nearD = dd;
    }
    if (nearD <= 3 && (rc.frame & 4)) {
        u8g2.drawBox(122, 33, 2, 4); u8g2.drawBox(122, 38, 2, 1);   // "!" danger pip
    }
    if (nearD <= 3 && rc.phase == 0 && rc.frame % (nearD <= 1 ? 6 : 10) == 0) triggerBuzzerChirp(70, 30);   // heartbeat

    // timer
    uint16_t secs = rcSecs();
    snprintf(b, sizeof(b), "%02u", (unsigned)(secs > 99 ? 99 : secs));
    bool low = secs < 10;
    if (low && (rc.frame & 4)) { u8g2.drawBox(108, 48, 19, 7); u8g2.setDrawColor(0); }
    // hourglass glyph
    u8g2.drawLine(109, 49, 113, 49); u8g2.drawLine(109, 53, 113, 53);
    u8g2.drawLine(110, 50, 112, 52); u8g2.drawLine(112, 50, 110, 52);
    u8g2.drawStr(117, 54, b);
    u8g2.setDrawColor(1);

    // Gamma glances where you turn, or at the nearest wraith on screen
    int8_t lookX = 0, lookY = rc.zapFx ? -1 : 0;
    if (rc.anim == 2) lookX = rc.a1 > rc.a0 ? 1 : -1;
    else for (uint8_t i = 0; i < rc.enCount; i++)
        if (rc.en[i].alive && rc.en[i].onScreen) lookX = rc.en[i].scrX < RC_VW / 2 - 10 ? -1 : (rc.en[i].scrX > RC_VW / 2 + 10 ? 1 : 0);
    drawMiniFaceHUD(lookX, lookY);
    (void)isAttract;
}

// ----------------------------------------------------------------------------------------
// Cart entry points
// ----------------------------------------------------------------------------------------
void init3DGame() {
    resetArcadeRun();
    memset(&rc, 0, sizeof(rc));
    rc.floorNum = 0;
    rcNewFloor();
    rc.lastFrame = millis();
    rc.needIntro = true;
    rc.phase = 2; rc.phaseT = 0;
    currentStreak = 0;
    consecutiveDamage = 0;
    miniFaceExpr = faceResolve(PROFILE_HOME_EXPR);
}

void update3DGame(bool isAttract) {
    if (!arcadeFrameReady(rc.lastFrame)) return;
    unsigned long now = millis();
    checkPeriodicChatter(now);

    if (rc.needIntro) {
        rc.needIntro = false;
        if (!isAttract) arcadeStartIntro("3D CRAWLER", "ESCAPE THE GLITCH DEPTHS");
    }
    if (!isAttract && arcadeIntroActive()) { arcadeDrawIntro(); return; }
    if (rc.frame == 0) arcadeBanner("FLOOR B1", 1300);
    rc.frame++;

    // ---- phases: iris out through the portal / iris in on the new floor
    if (rc.phase == 1) {
        if (++rc.phaseT >= 12) {
            rc.floorNum++;
            rcNewFloor();
            rc.phase = 2; rc.phaseT = 0;
            char b[16]; snprintf(b, sizeof(b), "FLOOR B%u", (unsigned)(rc.floorNum + 1));
            arcadeBanner(b, 1400);
            if (isAttract) triggerBuzzerChirp(1046, 80);
            else sfx_victory_smug();
            static const char* const deepQ[] = { "Deeper. Darker. Great.", "Exit found. Deeper we go.", "New floor, same mess.", "Who builds these?" };
            uiSay(deepQ[random(0, 4)], 3200);
        }
    } else if (rc.phase == 2) {
        if (++rc.phaseT >= 10) rc.phase = 0;
    }

    // ---- input / AI
    if (rc.zapCd) rc.zapCd--;
    if (rc.zapFx) rc.zapFx--;
    if (rc.hitFlash) rc.hitFlash--;
    if (rc.graceFr && rc.phase == 0) rc.graceFr--;
    if (isAttract) rcAI();
    else if (rc.phase == 0) {
        if (digitalRead(PIN_BTN_A) == LOW && rc.zapCd == 0) rcZap();
        if (!rc.anim) {
            if (digitalRead(PIN_PAD_UP) == LOW) rcTryMove(rc.dir);
            else if (digitalRead(PIN_PAD_DOWN) == LOW) rcTryMove((rc.dir + 2) & 3);
            else if (digitalRead(PIN_PAD_LEFT) == LOW) rcTurn(-1);
            else if (digitalRead(PIN_PAD_RIGHT) == LOW) rcTurn(1);
        }
    }
    rcUpdateAnim();
    rcUpdateEnemies(isAttract);

    if (!rc.exitSeen && (rcMap[rc.exitY + RC_DY[rc.exitDir]][rc.exitX + RC_DX[rc.exitDir]] & RC_SEEN)) {
        rc.exitSeen = true;
        triggerBuzzerChirp(1318, 40);
        setMiniFaceReaction(EYE_VERY_HAPPY, 900);
        rcQuip("Portal! Over there!");
    }

    // ---- danger: wraith contact
    if (rc.phase == 0 && !arcadeInvulnerable()) {
        for (uint8_t i = 0; i < rc.enCount; i++) {
            RcEnemy& e = rc.en[i];
            if (!e.alive) continue;
            float ex, ey; rcEnemyPos(e, ex, ey);
            float dx = ex - rc.px, dy = ey - rc.py;
            if (dx * dx + dy * dy < 0.36f) {
                rc.hitFlash = 4;
                arcadeShake(450);
                arcadeBurst(RC_VW / 2, 31, 10, 2.4f);
                rcPlaceEnemy(e, 8);
                rc.graceFr = 18;
                if (arcadeLoseLife(isAttract)) { evaluatePlaySessionScore(activeSessionScore); return; }
                break;
            }
        }
    }

    // ---- floor timer
    if (rc.phase == 0 && rc.timeFr) {
        rc.timeFr--;
        uint16_t s = rcSecs();
        if (s < 10 && rc.timeFr % 18 == 0) triggerBuzzerChirp(1200, 8);   // tick-tock
        if (s == 15 && rc.timeFr % 18 == 0) rcQuip("Clock's ticking, hero.");
        if (rc.timeFr == 0) {
            rc.hitFlash = 4;
            arcadeShake(400);
            rc.timeFr = (uint16_t)(30UL * RC_FPS_NUM / ARCADE_FRAME_MS);
            if (arcadeLoseLife(isAttract)) { evaluatePlaySessionScore(activeSessionScore); return; }
            if (!isAttract) uiSay("Too slow. Signal lost.", 3500);
        }
    }

    // ---- draw
    u8g2.clearBuffer();
    int ox = arcadeShakeX();
    float hz = 31.5f - rc.bob + arcadeShakeY();
    rcDrawWorld(ox, hz);
    rcDrawSprites(ox, hz);
    rcDrawWeapon(ox);

    // iris transition
    if (rc.phase) {
        float r = rc.phase == 1 ? 1.0f - rc.phaseT / 12.0f : rc.phaseT / 10.0f;
        int hw = (int)(53 * r), hh = (int)(24 * r);
        u8g2.setDrawColor(0);
        u8g2.drawBox(0, RC_VY0, RC_VW, 24 - hh);
        u8g2.drawBox(0, 32 + hh, RC_VW, RC_VY1 + 1 - (32 + hh));
        u8g2.drawBox(0, RC_VY0, 53 - hw, 48);
        u8g2.drawBox(53 + hw, RC_VY0, RC_VW - (53 + hw), 48);
        u8g2.setDrawColor(1);
        if (hw > 2 && hh > 2) u8g2.drawFrame(53 - hw, 32 - hh, hw * 2, hh * 2);
    }
    if (rc.hitFlash & 1) { u8g2.setDrawColor(2); u8g2.drawBox(0, RC_VY0, RC_VW, 48); u8g2.setDrawColor(1); }

    rcDrawHUD(isAttract);
    {
        static const char* const tick = "UP walk  A zap  find portal";
        drawGameBottomHUD(isAttract ? "* DEMO PLAY *" : tick);
    }
    arcadeFxUpdateDraw();
    u8g2.sendBuffer();
}
