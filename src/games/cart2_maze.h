// ========================================================================================
// ARCADE MODULE (FEATURE_ARCADE) :: games/cart2_maze.h
// Cartridge 2: Khaos Maze — a Pac-Man style tile maze.
//   Hound (player) eats data chips, 4 blinking power cores turn the drones scared/edible.
//   3 drones with distinct personalities: RUSH (direct chase), SNEAK (ambush ahead of you),
//   DRIFT (chases from afar, wanders off when close). Wrap-around tunnel, levels speed up.
// ========================================================================================
#pragma once

void evaluatePlaySessionScore(uint16_t score);

// ---------------------------------------------------------------- layout
#define MZ_COLS     21
#define MZ_ROWS     9
#define MZ_T        5                       // tile size in pixels
#define MZ_OX       0                       // maze origin on screen
#define MZ_OY       10
#define MZ_PW       (MZ_COLS * MZ_T)        // 105
#define MZ_PH       (MZ_ROWS * MZ_T)        // 45
#define MZ_STRIDE   ((MZ_PW + 7) / 8)       // 14 bytes per wall-bitmap row
#define MZ_TILES    (MZ_COLS * MZ_ROWS)     // 189
#define MZ_NDRONES  3

#define MZ_DOOR_X   10
#define MZ_DOOR_Y   4
#define MZ_PEN_Y    5
#define MZ_START_X  10
#define MZ_START_Y  7

// '#' wall  '.' data chip  'o' power core  '-' drone-pen door  ' ' empty floor
static const char MAZE_MAP[MZ_ROWS][MZ_COLS + 1] PROGMEM = {
    "#####################",
    "#o...#.........#...o#",
    "#.##.#.###.###.#.##.#",
    "#...................#",
    "#.#.##.###-###.##.#.#",
    " ...##.#     #.##... ",      // row 5: wrap-around tunnel
    "#.#.##.#######.##.#.#",
    "#o...#.........#...o#",
    "#####################",
};

// ---------------------------------------------------------------- sprites (7x6)
// MAZE_DRONE_BODY: solid drone, eyes are punched in at draw time so they look where it goes
//     ###
//    #####
//   #######
//   #######
//   #######
//   # # # #
static const unsigned char MAZE_DRONE_A[] PROGMEM = { 0x1C, 0x3E, 0x7F, 0x7F, 0x7F, 0x55 };
//   (walk frame B: feet shuffle)   # # #
static const unsigned char MAZE_DRONE_B[] PROGMEM = { 0x1C, 0x3E, 0x7F, 0x7F, 0x7F, 0x2A };
// MAZE_DRONE_SCARED: hollow, shaky drone
//     ###
//    #   #
//   # # # #
//   #     #
//   ## # ##
//   # # # #
static const unsigned char MAZE_DRONE_SCARED[] PROGMEM = { 0x1C, 0x22, 0x55, 0x41, 0x6B, 0x55 };
// MAZE_DRONE_FLASH: inverted scared drone (end-of-power warning flash)
static const unsigned char MAZE_DRONE_FLASH[] PROGMEM = { 0x1C, 0x3E, 0x6B, 0x7F, 0x55, 0x2A };
#define MAZE_DRONE_W 7
#define MAZE_DRONE_H 6

// ---------------------------------------------------------------- sound sequences
// {freq, ms} pairs, one note per frame, terminated by {0,0}. freq 1 = rest.
static const uint16_t MZ_SFX_START[] PROGMEM = { 784,40, 1,0, 1047,40, 1,0, 1319,40, 1568,50, 1,0, 2093,60, 0,0 };
static const uint16_t MZ_SFX_POWER[] PROGMEM = { 520,40, 700,40, 900,40, 1200,40, 1600,50, 0,0 };
static const uint16_t MZ_SFX_EAT[]   PROGMEM = { 1800,30, 1300,30, 2200,30, 2900,45, 0,0 };
static const uint16_t MZ_SFX_DEATH[] PROGMEM = { 1200,50, 1100,50, 980,50, 860,50, 740,50, 640,50, 540,50,
                                                 450,50, 370,50, 300,50, 1,0, 220,50, 160,80, 0,0 };
static const uint16_t MZ_SFX_CLEAR[] PROGMEM = { 1047,45, 1319,45, 1568,45, 2093,50, 1,0, 1568,45, 2093,50,
                                                 1,0, 2637,55, 0,0 };

// ---------------------------------------------------------------- state
enum MazePhase : uint8_t { MZ_READY, MZ_PLAY, MZ_EATFREEZE, MZ_DYING, MZ_CLEAR };
enum MazeDroneMode : uint8_t { DM_PEN, DM_EXIT, DM_ROAM, DM_EATEN, DM_ENTER };

struct MazeActor { int16_t x, y; int8_t dx, dy; uint8_t acc; };   // x/y = pixel inside maze
struct MazeDrone { MazeActor a; uint8_t mode; bool scared; uint16_t releaseAt; };

struct MazeState {
    MazeActor pac;
    int8_t wantX, wantY;
    bool faceLeft;
    MazeDrone dr[MZ_NDRONES];
    uint8_t dots[(MZ_TILES + 7) / 8];
    uint8_t dotsLeft, dotsTotal;
    uint8_t level;
    uint8_t phase;
    uint16_t phaseT;          // frames in current phase
    uint16_t frame;           // frames since level/life start (drone release clock)
    uint16_t scaredT;         // frames of power mode left
    uint8_t eatChain;
    uint16_t modeT;           // scatter/chase clock
    bool chase;
    const uint16_t* sfx;      // active sound sequence
    uint8_t sfxIdx;
    bool waka;
    bool needIntro;
    uint8_t chipsSinceGood;
    uint16_t quipCool;
    int16_t popX, popY;       // where the last drone was eaten (freeze frame)
    bool animFrame;
    unsigned long lastFrame;
} maze;

static uint8_t mzWallBmp[MZ_PH * MZ_STRIDE];   // pre-rendered outlined walls (XBM)
static bool mzWallBuilt = false;

static const int8_t MZ_DX[4] = { 0, -1, 0, 1 };   // up, left, down, right (Pac-Man tie order)
static const int8_t MZ_DY[4] = { -1, 0, 1, 0 };

// ---------------------------------------------------------------- tile helpers
static char mzTile(int tx, int ty) {
    if (ty < 0 || ty >= MZ_ROWS) return '#';
    tx = ((tx % MZ_COLS) + MZ_COLS) % MZ_COLS;
    return MAZE_MAP[ty][tx];
}
static bool mzWalkable(int tx, int ty, bool door) {
    char c = mzTile(tx, ty);
    if (c == '#') return false;
    if (c == '-') return door;
    return true;
}
static int mzIdx(int tx, int ty) { return ty * MZ_COLS + tx; }
static bool mzHasDot(int tx, int ty) {
    if (tx < 0 || tx >= MZ_COLS || ty < 0 || ty >= MZ_ROWS) return false;
    int i = mzIdx(tx, ty); return maze.dots[i >> 3] & (1 << (i & 7));
}
static void mzClearDot(int tx, int ty) { int i = mzIdx(tx, ty); maze.dots[i >> 3] &= ~(1 << (i & 7)); }
static bool mzAtCenter(const MazeActor& a) { return (a.x % MZ_T) == 2 && (a.y % MZ_T) == 2; }
static int mzTX(const MazeActor& a) { return a.x / MZ_T; }
static int mzTY(const MazeActor& a) { return a.y / MZ_T; }
static void mzPlace(MazeActor& a, int tx, int ty, int8_t dx) { a.x = tx * MZ_T + 2; a.y = ty * MZ_T + 2; a.dx = dx; a.dy = 0; a.acc = 0; }

// ---------------------------------------------------------------- wall bitmap
// Each wall tile is shrunk 1px where it faces floor, outer corners are rounded, then only
// the outline of that shape is kept -> classic double-line Pac-Man walls.
static bool mzWallT(int tx, int ty) {
    if (tx < 0 || ty < 0 || tx >= MZ_COLS || ty >= MZ_ROWS) return false;
    return MAZE_MAP[ty][tx] == '#';
}
static bool mzMask(int x, int y) {
    if (x < 0 || y < 0 || x >= MZ_PW || y >= MZ_PH) return false;
    int tx = x / MZ_T, ty = y / MZ_T, lx = x % MZ_T, ly = y % MZ_T;
    if (!mzWallT(tx, ty)) return false;
    bool L = mzWallT(tx - 1, ty), R = mzWallT(tx + 1, ty), U = mzWallT(tx, ty - 1), D = mzWallT(tx, ty + 1);
    if ((lx == 0 && !L) || (lx == 4 && !R) || (ly == 0 && !U) || (ly == 4 && !D)) return false;
    if (lx == 0 && ly == 0 && !mzWallT(tx - 1, ty - 1)) return false;          // inner corners
    if (lx == 4 && ly == 0 && !mzWallT(tx + 1, ty - 1)) return false;
    if (lx == 0 && ly == 4 && !mzWallT(tx - 1, ty + 1)) return false;
    if (lx == 4 && ly == 4 && !mzWallT(tx + 1, ty + 1)) return false;
    if (lx == 1 && ly == 1 && !L && !U) return false;                           // round outer corners
    if (lx == 3 && ly == 1 && !R && !U) return false;
    if (lx == 1 && ly == 3 && !L && !D) return false;
    if (lx == 3 && ly == 3 && !R && !D) return false;
    return true;
}
static void mzBuildWalls() {
    memset(mzWallBmp, 0, sizeof(mzWallBmp));
    for (int y = 0; y < MZ_PH; y++) for (int x = 0; x < MZ_PW; x++) {
        if (!mzMask(x, y)) continue;
        if (mzMask(x - 1, y) && mzMask(x + 1, y) && mzMask(x, y - 1) && mzMask(x, y + 1)) continue;
        mzWallBmp[y * MZ_STRIDE + (x >> 3)] |= (1 << (x & 7));
    }
    mzWallBuilt = true;
}

// ---------------------------------------------------------------- sound
static void mzPlaySeq(const uint16_t* seq) { maze.sfx = seq; maze.sfxIdx = 0; }
static void mzServiceSfx() {
    if (!maze.sfx) return;
    uint16_t f = maze.sfx[maze.sfxIdx * 2], ms = maze.sfx[maze.sfxIdx * 2 + 1];
    if (f == 0) { maze.sfx = nullptr; return; }
    if (f > 1) triggerBuzzerChirp(f, ms);
    maze.sfxIdx++;
}

static void mzQuip(const char* s, uint16_t ms = 2600) {
    if (maze.quipCool > 0 || millis() < speechBubbleEndTime) return;
    uiSay(s, ms);
    maze.quipCool = 90;   // ~5 s
}

// ---------------------------------------------------------------- level / life setup
static uint8_t mzDroneSpeed() { int s = 12 + maze.level; return (uint8_t)(s > 17 ? 17 : s); }

static void mzResetActors() {
    mzPlace(maze.pac, MZ_START_X, MZ_START_Y, -1);
    maze.wantX = -1; maze.wantY = 0; maze.faceLeft = true;
    uint16_t quick = (maze.level > 3) ? 3 : (maze.level - 1);   // later levels release faster
    // RUSH starts outside, SNEAK and DRIFT wait in the pen
    mzPlace(maze.dr[0].a, MZ_DOOR_X, MZ_DOOR_Y - 1, -1); maze.dr[0].mode = DM_ROAM; maze.dr[0].releaseAt = 0;
    mzPlace(maze.dr[1].a, MZ_DOOR_X, MZ_PEN_Y, 1);       maze.dr[1].mode = DM_PEN;  maze.dr[1].releaseAt = 30 - quick * 6;
    mzPlace(maze.dr[2].a, MZ_DOOR_X - 1, MZ_PEN_Y, 1);   maze.dr[2].mode = DM_PEN;  maze.dr[2].releaseAt = 110 - quick * 22;
    for (uint8_t i = 0; i < MZ_NDRONES; i++) maze.dr[i].scared = false;
    maze.scaredT = 0; maze.eatChain = 0;
    maze.frame = 0; maze.modeT = 0; maze.chase = false;
    maze.phase = MZ_READY; maze.phaseT = 0;
}

static void mzFillDots() {
    memset(maze.dots, 0, sizeof(maze.dots));
    maze.dotsLeft = 0;
    for (int ty = 0; ty < MZ_ROWS; ty++) for (int tx = 0; tx < MZ_COLS; tx++) {
        char c = MAZE_MAP[ty][tx];
        if (c == '.' || c == 'o') { int i = mzIdx(tx, ty); maze.dots[i >> 3] |= (1 << (i & 7)); maze.dotsLeft++; }
    }
    maze.dotsTotal = maze.dotsLeft;
}

void initPacMaze() {
    resetArcadeRun();
    if (!mzWallBuilt) mzBuildWalls();
    maze.level = 1;
    mzFillDots();
    mzResetActors();
    maze.sfx = nullptr; maze.waka = false;
    maze.needIntro = true;
    maze.chipsSinceGood = 0;
    maze.quipCool = 60;
    currentStreak = 0;
    consecutiveDamage = 0;
    miniFaceExpr = faceResolve(PROFILE_HOME_EXPR);
}

// ---------------------------------------------------------------- movement
static void mzMovePixel(MazeActor& a) {
    a.x += a.dx; a.y += a.dy;
    if (a.x < 0) a.x += MZ_PW;
    if (a.x >= MZ_PW) a.x -= MZ_PW;
}

static void mzPacStep() {
    MazeActor& p = maze.pac;
    if ((p.dx || p.dy) && maze.wantX == -p.dx && maze.wantY == -p.dy) { p.dx = maze.wantX; p.dy = maze.wantY; }  // instant U-turn
    if (mzAtCenter(p)) {
        int tx = mzTX(p), ty = mzTY(p);
        if ((maze.wantX || maze.wantY) && mzWalkable(tx + maze.wantX, ty + maze.wantY, false)) { p.dx = maze.wantX; p.dy = maze.wantY; }
        if (!mzWalkable(tx + p.dx, ty + p.dy, false)) { p.dx = 0; p.dy = 0; return; }
    }
    mzMovePixel(p);
    if (p.dx < 0) maze.faceLeft = true; else if (p.dx > 0) maze.faceLeft = false;
}

static int mzDist2(int ax, int ay, int bx, int by) { int dx = ax - bx, dy = ay - by; return dx * dx + dy * dy; }

static void mzDroneTarget(uint8_t i, int& gx, int& gy) {
    int px = mzTX(maze.pac), py = mzTY(maze.pac);
    static const int8_t CX[3] = { 21, -1, -1 }, CY[3] = { -2, -2, 10 };   // scatter corners
    if (!maze.chase) { gx = CX[i]; gy = CY[i]; return; }
    if (i == 0) { gx = px; gy = py; }                                       // RUSH: straight at you
    else if (i == 1) {                                                      // SNEAK: 3 tiles ahead of you
        int8_t fx = maze.pac.dx, fy = maze.pac.dy;
        if (!fx && !fy) { fx = maze.wantX; fy = maze.wantY; }
        gx = px + fx * 3; gy = py + fy * 3;
    } else {                                                                // DRIFT: shy when close
        MazeActor& a = maze.dr[i].a;
        if (mzDist2(mzTX(a), mzTY(a), px, py) > 25) { gx = px; gy = py; } else { gx = CX[i]; gy = CY[i]; }
    }
}

// Pick a direction at a tile center (no reversing), toward target or randomly when scared.
static void mzDroneChoose(MazeDrone& d, int gx, int gy, bool randomPick) {
    int tx = mzTX(d.a), ty = mzTY(d.a);
    int best = -1; long bestD = 0x7FFFFFFF;
    uint8_t opts[4]; uint8_t n = 0;
    for (uint8_t k = 0; k < 4; k++) {
        if (MZ_DX[k] == -d.a.dx && MZ_DY[k] == -d.a.dy) continue;
        if (!mzWalkable(tx + MZ_DX[k], ty + MZ_DY[k], false)) continue;
        opts[n++] = k;
        long dd = mzDist2(tx + MZ_DX[k], ty + MZ_DY[k], gx, gy);
        if (dd < bestD) { bestD = dd; best = k; }
    }
    if (n == 0) { d.a.dx = -d.a.dx; d.a.dy = -d.a.dy; return; }
    if (randomPick) best = opts[random(0, n)];
    d.a.dx = MZ_DX[best]; d.a.dy = MZ_DY[best];
}

static void mzDroneStep(uint8_t i) {
    MazeDrone& d = maze.dr[i];
    if (mzAtCenter(d.a)) {
        int tx = mzTX(d.a), ty = mzTY(d.a);
        switch (d.mode) {
            case DM_PEN:
                if (maze.frame >= d.releaseAt) { d.mode = DM_EXIT; }
                else { if (tx <= MZ_DOOR_X - 1) d.a.dx = 1; else if (tx >= MZ_DOOR_X + 1) d.a.dx = -1; d.a.dy = 0; break; }
                // fall through
            case DM_EXIT:
                if (ty == MZ_DOOR_Y - 1) { d.mode = DM_ROAM; d.a.dx = (i & 1) ? 1 : -1; d.a.dy = 0; break; }
                if (tx != MZ_DOOR_X) { d.a.dx = (tx < MZ_DOOR_X) ? 1 : -1; d.a.dy = 0; }
                else { d.a.dx = 0; d.a.dy = -1; }
                break;
            case DM_EATEN:
                if (tx == MZ_DOOR_X && ty == MZ_DOOR_Y - 1) { d.mode = DM_ENTER; d.a.dx = 0; d.a.dy = 1; }
                else mzDroneChoose(d, MZ_DOOR_X, MZ_DOOR_Y - 1, false);
                break;
            case DM_ENTER:
                if (ty == MZ_PEN_Y) { d.mode = DM_PEN; d.releaseAt = maze.frame + 12; d.a.dx = 1; d.a.dy = 0; }
                break;
            default: {
                int gx, gy; mzDroneTarget(i, gx, gy);
                mzDroneChoose(d, gx, gy, d.scared);
            } break;
        }
    }
    mzMovePixel(d.a);
}

static uint8_t mzDroneSpeedFor(uint8_t i) {
    MazeDrone& d = maze.dr[i];
    if (d.mode == DM_EATEN || d.mode == DM_ENTER) return 36;
    if (d.mode == DM_PEN || d.mode == DM_EXIT) return 8;
    int ty = mzTY(d.a), tx = mzTX(d.a);
    if (ty == 5 && (tx <= 2 || tx >= MZ_COLS - 3)) return 8;     // tunnel drag
    if (d.scared) return 8;
    return mzDroneSpeed();
}

static bool mzDangerous(const MazeDrone& d) {
    return (d.mode == DM_ROAM || d.mode == DM_EXIT) && (!d.scared || maze.scaredT < 18);
}

// ---------------------------------------------------------------- demo AI
// BFS from the hound: path to the nearest chip (or scared drone), steering around tiles
// near dangerous drones. If boxed in, flee to the neighbour farthest from danger.
static int mzWrapDX(int a, int b) { int d = abs(a - b); return d > MZ_COLS / 2 ? MZ_COLS - d : d; }
static bool mzDangerTile(int tx, int ty) {
    for (uint8_t i = 0; i < MZ_NDRONES; i++) {
        const MazeDrone& d = maze.dr[i];
        if (!mzDangerous(d)) continue;
        int dtx = mzTX(d.a), dty = mzTY(d.a);
        int md = mzWrapDX(tx, dtx) + abs(ty - dty);
        if (md <= 1) return true;
        if (md <= 2 && mzWrapDX(tx, dtx + d.a.dx) + abs(ty - (dty + d.a.dy)) <= 1) return true;   // where it's heading
    }
    return false;
}

static void mzAiThink() {
    int sx = mzTX(maze.pac), sy = mzTY(maze.pac);
    uint8_t first[MZ_TILES];
    uint8_t q[MZ_TILES];
    memset(first, 0xFF, sizeof(first));
    uint8_t qh = 0, qt = 0;
    int s = mzIdx(sx, sy);
    first[s] = 4; q[qt++] = (uint8_t)s;
    bool hunt = maze.scaredT > 30;
    while (qh < qt) {
        int cur = q[qh++];
        int cx = cur % MZ_COLS, cy = cur / MZ_COLS;
        for (uint8_t k = 0; k < 4; k++) {
            int nx = ((cx + MZ_DX[k]) + MZ_COLS) % MZ_COLS, ny = cy + MZ_DY[k];
            if (!mzWalkable(nx, ny, false)) continue;
            int ni = mzIdx(nx, ny);
            if (first[ni] != 0xFF) continue;
            if (mzDangerTile(nx, ny)) continue;
            uint8_t fd = (cur == s) ? k : first[cur];
            first[ni] = fd;
            bool goal = mzHasDot(nx, ny);
            if (hunt) for (uint8_t i = 0; i < MZ_NDRONES; i++)
                if (maze.dr[i].scared && maze.dr[i].mode == DM_ROAM && mzTX(maze.dr[i].a) == nx && mzTY(maze.dr[i].a) == ny) goal = true;
            if (goal) { maze.wantX = MZ_DX[fd]; maze.wantY = MZ_DY[fd]; return; }
            q[qt++] = (uint8_t)ni;
        }
    }
    // No safe path: run from the nearest threat
    int best = -1, bestScore = -1;
    for (uint8_t k = 0; k < 4; k++) {
        int nx = sx + MZ_DX[k], ny = sy + MZ_DY[k];
        if (!mzWalkable(nx, ny, false)) continue;
        int m = 99;
        for (uint8_t i = 0; i < MZ_NDRONES; i++) {
            if (!mzDangerous(maze.dr[i])) continue;
            int dd = mzWrapDX(nx, mzTX(maze.dr[i].a)) + abs(ny - mzTY(maze.dr[i].a));
            if (dd < m) m = dd;
        }
        if (m > bestScore) { bestScore = m; best = k; }
    }
    if (best >= 0) { maze.wantX = MZ_DX[best]; maze.wantY = MZ_DY[best]; }
}

static void mzAiUpdate() {
    MazeActor& p = maze.pac;
    if (mzAtCenter(p) || (!p.dx && !p.dy)) { mzAiThink(); return; }
    // mid-corridor: bail out if a threat is right in front
    for (uint8_t i = 0; i < MZ_NDRONES; i++) {
        const MazeDrone& d = maze.dr[i];
        if (!mzDangerous(d)) continue;
        int ddx = d.a.x - p.x, ddy = d.a.y - p.y;
        if (p.dx && abs(ddy) < 3 && ddx * p.dx > 0 && abs(ddx) < 9) { maze.wantX = -p.dx; maze.wantY = 0; }
        if (p.dy && abs(ddx) < 3 && ddy * p.dy > 0 && abs(ddy) < 9) { maze.wantX = 0; maze.wantY = -p.dy; }
    }
}

// ---------------------------------------------------------------- events
static void mzEatAt(int tx, int ty, bool isAttract) {
    if (!mzHasDot(tx, ty)) return;
    mzClearDot(tx, ty);
    maze.dotsLeft--;
    int sx = MZ_OX + tx * MZ_T + 2, sy = MZ_OY + ty * MZ_T + 2;
    if (MAZE_MAP[ty][tx] == 'o') {
        activeSessionScore += 5;
        maze.scaredT = (maze.level >= 6) ? 40 : 120 - maze.level * 12;
        maze.eatChain = 0;
        for (uint8_t i = 0; i < MZ_NDRONES; i++) {
            MazeDrone& d = maze.dr[i];
            if (d.mode == DM_EATEN || d.mode == DM_ENTER) continue;
            d.scared = true;
            if (d.mode == DM_ROAM) { d.a.dx = -d.a.dx; d.a.dy = -d.a.dy; }
        }
        arcadeBurst(sx, sy, 8, 1.4f);
        arcadePopup(sx, sy - 3, "+5");
        mzPlaySeq(MZ_SFX_POWER);
        setMiniFaceReaction(EYE_SURPRISED, 900);
        static const char* const Q[] = { "Oh NOW you're brave.", "Bite them. Hard.", "Power core. Use it." };
        mzQuip(Q[random(0, 3)]);
    } else {
        activeSessionScore += 1;
        if (!maze.sfx) { triggerBuzzerChirp(maze.waka ? 660 : 470, 28); }
        maze.waka = !maze.waka;
        if (random(0, 3) == 0) arcadeBurst(sx, sy, 2, 0.8f);
        if (++maze.chipsSinceGood >= 20) {
            maze.chipsSinceGood = 0;
            if (!isAttract) recordGoodPlay(1);
        }
        if (maze.dotsLeft == 6) mzQuip("Few chips left. Don't choke");
    }
}

static void mzStartClear(bool isAttract) {
    maze.phase = MZ_CLEAR; maze.phaseT = 0;
    activeSessionScore += 25;
    arcadePopup(MZ_OX + maze.pac.x, MZ_OY + maze.pac.y - 4, "+25");
    mzPlaySeq(MZ_SFX_CLEAR);
    setMiniFaceReaction(EYE_VERY_HAPPY, 1800);
    if (!isAttract) recordGoodPlay(3);
    static const char* const Q[] = { "Cleared. They're angrier.", "Board wiped. Show-off.", "Fine. Next maze." };
    maze.quipCool = 0; speechBubbleEndTime = 0;
    mzQuip(Q[random(0, 3)], 3200);
}

static void mzNextLevel() {
    if (maze.level < 99) maze.level++;
    mzFillDots();
    mzResetActors();
    static char buf[12];
    snprintf(buf, sizeof(buf), "LEVEL %u", (unsigned)maze.level);
    arcadeBanner(buf, 1500);
    mzPlaySeq(MZ_SFX_START);
}

// ---------------------------------------------------------------- drawing
static void mzDrawDrone(const MazeDrone& d, uint8_t i, int ox, int oy) {
    int sx = ox + d.a.x - 3, sy = oy + d.a.y - 3;
    if (sx < MZ_OX || sx + MAZE_DRONE_W > MZ_OX + MZ_PW) return;          // inside the tunnel
    if (d.mode == DM_EATEN || d.mode == DM_ENTER) {                         // just the eyes, heading home
        u8g2.drawBox(sx + 1 + d.a.dx, sy + 2 + d.a.dy, 2, 2);
        u8g2.drawBox(sx + 4 + d.a.dx, sy + 2 + d.a.dy, 2, 2);
        return;
    }
    if (d.scared) {
        bool flash = maze.scaredT < 30 && ((maze.scaredT / 3) & 1);
        u8g2.drawXBMP(sx, sy, MAZE_DRONE_W, MAZE_DRONE_H, flash ? MAZE_DRONE_FLASH : MAZE_DRONE_SCARED);
        return;
    }
    bool walk = ((maze.phaseT + i) / 2) & 1;
    u8g2.drawXBMP(sx, sy, MAZE_DRONE_W, MAZE_DRONE_H, walk ? MAZE_DRONE_B : MAZE_DRONE_A);
    // eyes look where the drone is going
    int ex = d.a.dx, ey = d.a.dy;
    u8g2.setDrawColor(0);
    u8g2.drawVLine(sx + 2 + ex, sy + 2 + ey, 2);
    u8g2.drawVLine(sx + 4 + ex, sy + 2 + ey, 2);
    if (i == 0) u8g2.drawPixel(sx + 3, sy);                                 // RUSH: notched crown
    if (i == 2) { u8g2.drawPixel(sx + 1, sy + 1); u8g2.drawPixel(sx + 5, sy + 1); }   // DRIFT: rounder
    u8g2.setDrawColor(1);
}

static void mzDrawHound(int ox, int oy) {
    const MazeActor& p = maze.pac;
    int sx = ox + p.x - 4, sy = oy + p.y - 3;
    if (sx < MZ_OX || sx + SPR_HOUND_R1_W > MZ_OX + MZ_PW + 1) return;
    bool moving = (p.dx || p.dy) && maze.phase == MZ_PLAY;
    bool f = moving ? ((maze.phaseT / 2) & 1) : false;
    const unsigned char* spr = maze.faceLeft ? (f ? SPR_HOUND_L2 : SPR_HOUND_L1) : (f ? SPR_HOUND_R2 : SPR_HOUND_R1);
    u8g2.drawXBMP(sx, sy - ((p.dy && f) ? 1 : 0), SPR_HOUND_R1_W, SPR_HOUND_R1_H, spr);
}

static void mzDrawPanel() {
    // side panel under the mini face: level, chip gauge, power gauge
    const int px = 108, py = 16, pw = 20, ph = 39;
    u8g2.drawRFrame(px, py, pw, ph, 2);
    u8g2.setFont(u8g2_font_4x6_tr);
    u8g2.drawStr(px + 3, py + 8, "LVL");
    char b[4]; snprintf(b, sizeof(b), "%u", (unsigned)(maze.level % 100));
    u8g2.setFont(u8g2_font_6x10_tr);
    int w = u8g2.getStrWidth(b);
    u8g2.drawStr(px + (pw - w) / 2, py + 19, b);
    u8g2.drawHLine(px + 2, py + 21, pw - 4);
    // chips remaining (bar shrinks as you eat)
    u8g2.drawPixel(px + 3, py + 26);
    int bw = 12;
    u8g2.drawFrame(px + 5, py + 24, bw + 2, 5);
    int fill = maze.dotsTotal ? (maze.dotsLeft * bw + maze.dotsTotal - 1) / maze.dotsTotal : 0;
    u8g2.drawBox(px + 6, py + 25, fill, 3);
    // power core gauge
    int cy = py + 33;
    u8g2.drawPixel(px + 3, cy - 1); u8g2.drawPixel(px + 2, cy); u8g2.drawPixel(px + 4, cy); u8g2.drawPixel(px + 3, cy + 1);
    u8g2.drawFrame(px + 5, cy - 2, bw + 2, 5);
    if (maze.scaredT) {
        int pf = (maze.scaredT * bw + 119) / 120; if (pf > bw) pf = bw;
        if (maze.scaredT > 30 || ((maze.scaredT / 3) & 1)) u8g2.drawBox(px + 6, cy - 1, pf, 3);
    }
}

static void mzDraw(bool isAttract) {
    u8g2.clearBuffer();
    int ox = MZ_OX + arcadeShakeX(), oy = MZ_OY + arcadeShakeY();

    // walls (flash on level clear)
    bool wallsOn = true;
    if (maze.phase == MZ_CLEAR && maze.phaseT < 26) wallsOn = ((maze.phaseT / 3) & 1) == 0;
    u8g2.drawXBMP(ox, oy, MZ_PW, MZ_PH, mzWallBmp);
    // pen door
    for (int x = -1; x <= 5; x += 2) u8g2.drawPixel(ox + MZ_DOOR_X * MZ_T + x, oy + MZ_DOOR_Y * MZ_T + 2);

    // chips + power cores
    bool coreBig = ((millis() / 220) & 1) == 0;
    for (int ty = 0; ty < MZ_ROWS; ty++) for (int tx = 0; tx < MZ_COLS; tx++) {
        if (!mzHasDot(tx, ty)) continue;
        int cx = ox + tx * MZ_T + 2, cy = oy + ty * MZ_T + 2;
        if (MAZE_MAP[ty][tx] == 'o') {
            if (coreBig) {   // diamond core
                u8g2.drawBox(cx - 1, cy - 1, 3, 3);
                u8g2.drawPixel(cx, cy - 2); u8g2.drawPixel(cx, cy + 2); u8g2.drawPixel(cx - 2, cy); u8g2.drawPixel(cx + 2, cy);
                u8g2.setDrawColor(0); u8g2.drawPixel(cx, cy); u8g2.setDrawColor(1);
            } else {
                u8g2.drawFrame(cx - 1, cy - 1, 3, 3);
            }
        } else {
            u8g2.drawPixel(cx, cy);
        }
    }

    // drones
    bool showDrones = !(maze.phase == MZ_DYING && maze.phaseT >= 8) && maze.phase != MZ_CLEAR;
    if (showDrones) for (uint8_t i = 0; i < MZ_NDRONES; i++) {
        if (maze.phase == MZ_EATFREEZE && maze.dr[i].mode == DM_EATEN &&
            abs(maze.dr[i].a.x - maze.popX) < 2 && abs(maze.dr[i].a.y - maze.popY) < 2) continue;
        mzDrawDrone(maze.dr[i], i, ox, oy);
    }

    // hound
    if (maze.phase == MZ_DYING) {
        int cx = ox + maze.pac.x, cy = oy + maze.pac.y;
        uint16_t t = maze.phaseT;
        if (t < 8) { if (t & 1) mzDrawHound(ox + ((t & 2) ? 1 : -1), oy); else mzDrawHound(ox, oy); }
        else if (t < 12) { u8g2.drawDisc(cx, cy, 13 - t); }
        else if (t < 22) { u8g2.drawCircle(cx, cy, (t - 10)); if (t > 14) u8g2.drawCircle(cx, cy, t - 14); }
    } else if (maze.phase != MZ_EATFREEZE && (arcadeShowPlayer() || maze.phase != MZ_PLAY)) {
        mzDrawHound(ox, oy);
    }

    if (!wallsOn) {   // level-clear flash: invert the whole maze
        u8g2.setDrawColor(2); u8g2.drawBox(ox, oy, MZ_PW, MZ_PH); u8g2.setDrawColor(1);
    }

    if (maze.phase == MZ_READY && millis() >= arcadeBannerUntil) {
        u8g2.setFont(u8g2_font_4x6_tr);
        const char* t = "READY!";
        int w = u8g2.getStrWidth(t);
        int bx = ox + MZ_PW / 2 - w / 2;
        u8g2.setDrawColor(0); u8g2.drawBox(bx - 2, oy + 28, w + 4, 8); u8g2.setDrawColor(1);
        if ((maze.phaseT / 4) % 2 == 0 || maze.phaseT > 20) u8g2.drawStr(bx, oy + 34, t);
    }

    arcadeFxUpdateDraw();

    // HUD
    drawArcadeStatus(0, 0);
    if (maze.scaredT && maze.eatChain) {
        char b[6]; snprintf(b, sizeof(b), "x%u", (unsigned)(1 << maze.eatChain));
        u8g2.setFont(u8g2_font_4x6_tr); u8g2.drawStr(46, 6, b);
    }
    int lx = (maze.pac.x > MZ_PW / 2) ? 1 : -1, ly = (maze.pac.y > MZ_PH / 2) ? 1 : -1;
    drawMiniFaceHUD(lx, ly);
    mzDrawPanel();
    drawGameBottomHUD(isAttract ? "* DEMO PLAY *" : (maze.scaredT ? "BITE THE DRONES!" : "EAT EVERY DATA CHIP"));
    u8g2.sendBuffer();
}

// ---------------------------------------------------------------- main update
void updatePacMaze(bool isAttract) {
    if (!arcadeFrameReady(maze.lastFrame)) return;
    unsigned long now = millis();
    maze.animFrame = !maze.animFrame;
    checkPeriodicChatter(now);

    if (maze.needIntro) {
        maze.needIntro = false;
        if (!isAttract) arcadeStartIntro("KHAOS MAZE", "EAT CHIPS. DODGE DRONES.");
        mzPlaySeq(MZ_SFX_START);
    }
    if (!isAttract && arcadeIntroActive()) { arcadeDrawIntro(); return; }

    mzServiceSfx();
    if (maze.quipCool) maze.quipCool--;
    maze.phaseT++;

    switch (maze.phase) {
        case MZ_READY:
            if (maze.phaseT >= 24) { maze.phase = MZ_PLAY; maze.phaseT = 0; }
            break;

        case MZ_EATFREEZE:
            if (maze.phaseT >= 8) { maze.phase = MZ_PLAY; maze.phaseT = 0; }
            break;

        case MZ_DYING:
            if (maze.phaseT == 8) {
                arcadeBurst(MZ_OX + maze.pac.x, MZ_OY + maze.pac.y, 16, 2.0f);
                arcadeShake(350);
            }
            if (maze.phaseT >= 26) {
                if (arcadeLoseLife(isAttract)) { evaluatePlaySessionScore(activeSessionScore); return; }
                mzResetActors();
                if (isAttract) mzPlaySeq(MZ_SFX_START);
            }
            break;

        case MZ_CLEAR:
            if (maze.phaseT == 4) arcadeBurst(MZ_OX + maze.pac.x, MZ_OY + maze.pac.y, 12, 1.8f);
            if (maze.phaseT >= 34) mzNextLevel();
            break;

        case MZ_PLAY: {
            maze.frame++;
            // input
            if (isAttract) mzAiUpdate();
            else {
                if (digitalRead(PIN_PAD_LEFT) == LOW)       { maze.wantX = -1; maze.wantY = 0; }
                else if (digitalRead(PIN_PAD_RIGHT) == LOW) { maze.wantX = 1;  maze.wantY = 0; }
                else if (digitalRead(PIN_PAD_UP) == LOW)    { maze.wantX = 0;  maze.wantY = -1; }
                else if (digitalRead(PIN_PAD_DOWN) == LOW)  { maze.wantX = 0;  maze.wantY = 1; }
            }

            // scatter / chase rhythm
            uint16_t limit = maze.chase ? 360 : (maze.level >= 3 ? 90 : 126);
            if (maze.scaredT == 0 && ++maze.modeT >= limit) {
                maze.modeT = 0; maze.chase = !maze.chase;
                for (uint8_t i = 0; i < MZ_NDRONES; i++)
                    if (maze.dr[i].mode == DM_ROAM) { maze.dr[i].a.dx = -maze.dr[i].a.dx; maze.dr[i].a.dy = -maze.dr[i].a.dy; }
            }
            if (maze.scaredT) {
                maze.scaredT--;
                if ((maze.scaredT & 7) == 0 && !maze.sfx) triggerBuzzerChirp(maze.scaredT & 8 ? 340 : 280, 18);   // siren
                if (maze.scaredT == 0) { for (uint8_t i = 0; i < MZ_NDRONES; i++) maze.dr[i].scared = false; maze.eatChain = 0; }
            }

            // hound (1 px/frame) — eat chips as it reaches each tile center
            maze.pac.acc += 16;
            while (maze.pac.acc >= 16) {
                maze.pac.acc -= 16;
                mzPacStep();
                if (mzAtCenter(maze.pac)) mzEatAt(mzTX(maze.pac), mzTY(maze.pac), isAttract);
            }

            // drones
            for (uint8_t i = 0; i < MZ_NDRONES; i++) {
                MazeDrone& d = maze.dr[i];
                d.a.acc += mzDroneSpeedFor(i);
                while (d.a.acc >= 16) { d.a.acc -= 16; mzDroneStep(i); }
            }

            // collisions
            int nearest = 99;
            for (uint8_t i = 0; i < MZ_NDRONES; i++) {
                MazeDrone& d = maze.dr[i];
                if (d.mode == DM_EATEN || d.mode == DM_ENTER) continue;
                int ddx = abs(d.a.x - maze.pac.x); if (ddx > MZ_PW / 2) ddx = MZ_PW - ddx;
                int ddy = abs(d.a.y - maze.pac.y);
                if (ddx < 4 && ddy < 4) {
                    if (d.scared) {
                        uint16_t pts = 20 << maze.eatChain;
                        if (maze.eatChain < 2) maze.eatChain++;
                        activeSessionScore += pts;
                        char b[8]; snprintf(b, sizeof(b), "+%u", (unsigned)pts);
                        int sx = MZ_OX + d.a.x, sy = MZ_OY + d.a.y;
                        arcadePopup(sx, sy - 2, b);
                        arcadeBurst(sx, sy, 10, 1.8f);
                        maze.popX = d.a.x; maze.popY = d.a.y;
                        d.mode = DM_EATEN; d.scared = false;
                        maze.phase = MZ_EATFREEZE; maze.phaseT = 0;
                        mzPlaySeq(MZ_SFX_EAT);
                        setMiniFaceReaction(EYE_SMUG, 1000);
                        if (!isAttract) recordGoodPlay(2);
                        static const char* const Q[] = { "Crunchy. Do it again.", "That one had a family.", "Delicious malware." };
                        if (random(0, 2) == 0) mzQuip(Q[random(0, 3)]);
                    } else if (mzDangerous(d) && !arcadeInvulnerable()) {
                        maze.phase = MZ_DYING; maze.phaseT = 0;
                        maze.scaredT = 0;
                        mzPlaySeq(MZ_SFX_DEATH);
                        setMiniFaceReaction(EYE_DEVIOUS_GRIN, 1200);
                        break;
                    }
                }
                if (mzDangerous(d)) { int m = ddx + ddy; if (m < nearest) nearest = m; }
            }
            if (maze.phase == MZ_PLAY && nearest < 11 && !arcadeInvulnerable()) {
                setMiniFaceReaction(EYE_DEVIOUS_GRIN, 400);
                static const char* const Q[] = { "Drone at six o'clock.", "Run, little hound.", "It's right behind you!", "Ooh, this'll hurt." };
                if (random(0, 6) == 0) mzQuip(Q[random(0, 4)]);
            }

            if (maze.phase == MZ_PLAY && maze.dotsLeft == 0) mzStartClear(isAttract);
        } break;
    }

    mzDraw(isAttract);
}
