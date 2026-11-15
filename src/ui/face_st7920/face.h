// ========================================================================================
// FACE MODULE (ST7920 handheld) :: ui/face_st7920/face.h
// System state enum, menu list, mini HUD face and full-screen face renderer.
// ========================================================================================
#pragma once

// ========================================================================================
// 🎮 GAME BOY ENGINE: 6-BUTTON STATE MACHINE & ARCADE CORE
// ========================================================================================

enum SystemMode {
    STATE_IDLE_FACE,     
    STATE_ATTRACT_DEMO,  
    STATE_MENU,          
    STATE_GAME_PLAY,     
    STATE_SCORE_REWARD,
    STATE_SETTINGS       
};

SystemMode currentSysState = STATE_ATTRACT_DEMO;

const uint8_t TOTAL_MENU_ITEMS = 6;
const char* menuTitles[TOTAL_MENU_ITEMS] = {
    "GAMMA INVADERS",
    "KHAOS MAZE",
    "CYBER BREAKER",
    "3D CRAWLER",
    "MONSTER BATTLE",
    "SETTINGS"
};
int8_t selectedMenuIndex = 0;
uint8_t runningGameIndex = 0;
uint16_t activeSessionScore = 0;

int8_t selectedSettingIndex = 0;
const uint8_t TOTAL_SETTINGS_ITEMS = 4; 

unsigned long lastActivityTime = 0;
const unsigned long MENU_TIMEOUT_MS = 8000;    
const unsigned long IDLE_CYCLE_MS   = 16000;   
unsigned long nextStateCycleTime    = 0;
unsigned long rewardEndTime         = 0;

#define MINI_FACE_X  108
#define MINI_FACE_Y  1
#define MINI_FACE_W  19
#define MINI_FACE_H  12

EyeExpression miniFaceExpr = PROFILE_HOME_EXPR;
unsigned long miniExprResetTime = 0;
unsigned long miniLastBlinkTime = 0;
bool miniIsBlinking = false;

// ========================================================================================
// FACE STYLE TABLE — how this LCD draws EVERY master expression.
// Each expression is a set of numbers (eyelids, pupils, gaze, mouth, extras). The renderer
// eases between them, so changing expression animates instead of snapping.
// ========================================================================================
enum FaceMouth : uint8_t { M_SMIRK, M_SMILE, M_GRIN, M_TEETH, M_GRIT, M_FLAT, M_FROWN, M_O, M_TSK, M_SNORE, M_WAVY, M_SIDE, M_CAT, M_SMALL_O };

#define FX_BLUSH        0x00001UL
#define FX_SWEAT        0x00002UL
#define FX_ZZZ          0x00004UL
#define FX_VEIN         0x00008UL
#define FX_SPARKLE      0x00010UL
#define FX_SWIRL        0x00020UL
#define FX_BROW_ANGRY   0x00040UL
#define FX_BROW_SAD     0x00080UL
#define FX_BROW_SKEPTIC 0x00100UL
#define FX_EXCLAIM      0x00200UL
#define FX_QUESTION     0x00400UL
#define FX_HEART_EYES   0x00800UL
#define FX_GLITCH       0x01000UL
#define FX_SCAN         0x02000UL
#define FX_LOADING      0x04000UL
#define FX_MATRIX       0x08000UL
#define FX_TEAR         0x10000UL
#define FX_X_EYES       0x20000UL
#define FX_NOTES        0x40000UL
#define FX_CLOSED       0x80000UL

struct FaceStyle {
    int8_t lidOuter, lidInner;   // top eyelid coverage (px of a 20 px eye) at the outer / inner corner
    int8_t lidBottom;            // bottom carve: >0 makes happy "^" eyes
    int8_t pupilW, pupilH;
    int8_t gazeX, gazeY;         // resting gaze
    int8_t grow;                 // eyes bigger (+) for shock
    uint8_t mouth;
    uint32_t fx;
};

// Indexed by EyeExpression — keep in the same order as master/expressions.h.
static const FaceStyle FACE_STYLES[EYE_COUNT] = {
    /* NEUTRAL      */ {  3,  3,  0, 8, 10,  0,  0, 0, M_SMILE,   0 },
    /* HAPPY        */ {  0,  0, 12, 8, 10,  0,  0, 0, M_SMILE,   FX_BLUSH },
    /* VERY_HAPPY   */ {  0,  0, 15, 8, 10,  0,  0, 0, M_GRIN,    FX_BLUSH | FX_SPARKLE },
    /* SAD          */ {  8,  2,  0, 8, 10,  0,  3, 0, M_FROWN,   FX_BROW_SAD | FX_TEAR },
    /* ANGRY        */ {  2, 11,  0, 6,  8,  0,  1, 0, M_GRIT,    FX_BROW_ANGRY | FX_VEIN },
    /* ANNOYED      */ { 10, 10,  3, 7,  8,  3,  1, 0, M_TSK,     0 },
    /* SURPRISED    */ {  0,  0,  0, 6,  7,  0,  0, 2, M_SMALL_O, FX_EXCLAIM },
    /* SHOCK        */ {  0,  0,  0, 4,  5,  0,  0, 3, M_O,       FX_SWEAT | FX_EXCLAIM },
    /* CONFUSED     */ {  4,  4,  0, 7,  9, -3, -2, 0, M_WAVY,    FX_QUESTION | FX_BROW_SKEPTIC },
    /* SQUINT       */ {  8,  8,  8, 8,  6,  0,  0, 0, M_FLAT,    0 },
    /* SLEEPY       */ { 12, 12,  2, 8,  8,  0,  3, 0, M_SMALL_O, FX_ZZZ },
    /* SLEEPING     */ { 20, 20,  0, 8,  8,  0,  0, 0, M_SNORE,   FX_ZZZ | FX_CLOSED },
    /* DIZZY        */ {  0,  0,  0, 0,  0,  0,  0, 0, M_WAVY,    FX_SWIRL | FX_SWEAT },
    /* SMUG         */ { 10,  7,  4, 8,  9,  3,  1, 0, M_SMIRK,   FX_BROW_SKEPTIC },
    /* DEVIOUS_GRIN */ {  3, 10,  5, 6,  8,  0,  0, 0, M_TEETH,   FX_SPARKLE },
    /* SIDE_GLANCE  */ {  8,  5,  3, 7,  9,  8,  1, 0, M_SIDE,    0 },
    /* HYPNO_SWIRL  */ {  0,  0,  0, 0,  0,  0,  0, 1, M_WAVY,    FX_SWIRL },
    /* JUDGMENTAL   */ { 11, 11,  4, 6,  8,  5,  1, 0, M_FLAT,    FX_BROW_SKEPTIC },
    /* DISAPPOINTED */ { 10,  3,  2, 7,  8,  0,  3, 0, M_FROWN,   FX_BROW_SAD | FX_SWEAT },
    /* GLITCH       */ {  0,  0,  0, 8, 10,  0,  0, 0, M_WAVY,    FX_GLITCH },
    /* STATIC       */ {  0,  0,  0, 8, 10,  0,  0, 0, M_FLAT,    FX_GLITCH | FX_SCAN },
    /* GLITCH_TEAR  */ {  6,  2,  0, 8, 10,  0,  2, 0, M_FROWN,   FX_GLITCH | FX_TEAR },
    /* MATRIX       */ {  2,  2,  0, 0,  0,  0,  0, 0, M_FLAT,    FX_MATRIX },
    /* SCANNER      */ {  6,  6,  6, 4, 10,  0,  0, 0, M_FLAT,    FX_SCAN },
    /* LOADING      */ {  0,  0,  0, 0,  0,  0,  0, 0, M_FLAT,    FX_LOADING },
    /* DATA_PARSING */ {  4,  4,  0, 0,  0,  0,  0, 0, M_SMALL_O, FX_MATRIX | FX_SCAN },
    /* OFFLINE      */ {  0,  0,  0, 0,  0,  0,  0, 0, M_FLAT,    FX_X_EYES },
    /* HEART        */ {  0,  0,  0, 0,  0,  0,  0, 0, M_GRIN,    FX_HEART_EYES | FX_BLUSH },
    /* ROCKING      */ {  0,  0, 12, 8, 10,  0,  0, 0, M_GRIN,    FX_NOTES },
    /* CHILL_NOD    */ {  7,  7,  8, 8,  8,  0,  1, 0, M_SMILE,   FX_NOTES },
    /* SUSPICIOUS   */ {  9,  9,  4, 6,  7,  6,  1, 0, M_TSK,     FX_BROW_SKEPTIC },
    /* CURIOUS      */ {  0,  0,  0, 9, 11,  0, -2, 1, M_SMALL_O, FX_QUESTION },
    /* STARTLED     */ {  0,  0,  0, 3,  4,  0,  0, 3, M_O,       FX_EXCLAIM },
    /* PLAYFUL      */ {  0,  0, 12, 8, 10,  0,  0, 0, M_CAT,     FX_SPARKLE | FX_BLUSH },
};
static_assert(sizeof(FACE_STYLES) / sizeof(FACE_STYLES[0]) == EYE_COUNT, "FACE_STYLES must cover every master expression");

// This face can draw every master expression now, so nothing needs remapping.
EyeExpression faceResolve(EyeExpression e) { return (e < EYE_COUNT) ? e : EYE_SMUG; }

static inline const FaceStyle& faceStyle(EyeExpression e) { return FACE_STYLES[faceResolve(e)]; }

// Is Gamma "talking" right now? (typewriter still running, or bubble up and mouth flapping)
extern unsigned long speechStartTime;
static bool faceIsTalking(unsigned long now) {
    if (now > speechBubbleEndTime || currentSpeech[0] == 0) return false;
    unsigned long typedMs = (unsigned long)strlen(currentSpeech) * 28UL;
    return (now - speechStartTime) < typedMs + 150;
}

// ========================================================================================
// MINI HUD FACE (19x12, top-right of every game screen)
// ========================================================================================
void setMiniFaceReaction(EyeExpression expr, uint16_t durationMs) {
    miniFaceExpr = faceResolve(expr);
    miniExprResetTime = millis() + durationMs;
}

static void miniEye(int x, int y, const FaceStyle& st, bool rightEye, int pX, int pY, bool blink) {
    if (blink || (st.fx & FX_CLOSED)) { u8g2.drawHLine(x, y + 3, 5); u8g2.drawPixel(x + (rightEye ? 4 : 0), y + 2); return; }
    if (st.fx & FX_HEART_EYES) { u8g2.drawPixel(x + 1, y + 1); u8g2.drawPixel(x + 3, y + 1); u8g2.drawHLine(x, y + 2, 5); u8g2.drawHLine(x + 1, y + 3, 3); u8g2.drawPixel(x + 2, y + 4); return; }
    if (st.fx & FX_X_EYES) { u8g2.drawLine(x, y, x + 4, y + 4); u8g2.drawLine(x + 4, y, x, y + 4); return; }
    if (st.lidBottom >= 10) {    // happy arcs
        u8g2.drawPixel(x, y + 3); u8g2.drawPixel(x + 1, y + 2); u8g2.drawHLine(x + 1, y + 1, 3); u8g2.drawPixel(x + 3, y + 2); u8g2.drawPixel(x + 4, y + 3);
        u8g2.drawPixel(x + 2, y + 1);
        return;
    }
    for (int c = 0; c < 5; c++) {
        // lid height for this column (outer corner = 0 on the left eye, 4 on the right eye)
        int outerC = rightEye ? 4 - c : c;
        float lid = (st.lidOuter + (st.lidInner - st.lidOuter) * (outerC / 4.0f)) * 5.0f / 20.0f;
        int top = (int)(lid + 0.5f);
        int bottom = 5 - (st.lidBottom > 6 ? 1 : 0);
        if (st.grow > 1) { top = 0; }
        for (int r = top; r < bottom; r++) u8g2.drawPixel(x + c, y + r);
    }
    if (st.fx & (FX_SWIRL | FX_LOADING)) { u8g2.setDrawColor(0); u8g2.drawPixel(x + 2, y + 2); u8g2.drawPixel(x + 1 + (millis() / 120) % 3, y + 3); u8g2.setDrawColor(1); return; }
    u8g2.setDrawColor(0);
    int gx = constrain(pX + (st.gazeX > 3 ? 1 : st.gazeX < -3 ? -1 : 0), -1, 1);
    int ph = (st.pupilH <= 5 && st.pupilH > 0) ? 1 : 2;
    u8g2.drawVLine(x + 2 + gx, y + 2 + constrain(pY, -1, 1), ph);
    u8g2.setDrawColor(1);
}

static void miniMouth(uint8_t m, int lookX, unsigned long now, bool talking) {
    int x = MINI_FACE_X + 5, y = MINI_FACE_Y + 8;    // mouth row origin (9 px wide area)
    if (talking && m != M_SNORE && (now / 110) % 2) { u8g2.drawFrame(x + 3, y, 3, 3); return; }
    switch (m) {
        case M_SMIRK:  u8g2.drawHLine(x + 1, y + 2, 5); u8g2.drawPixel(x + 6, y + 1); break;
        case M_SMILE:  u8g2.drawPixel(x + 1, y + 1); u8g2.drawHLine(x + 2, y + 2, 5); u8g2.drawPixel(x + 7, y + 1); break;
        case M_GRIN:   u8g2.drawHLine(x + 1, y + 1, 7); u8g2.drawHLine(x + 2, y + 2, 5); break;
        case M_TEETH:  u8g2.drawHLine(x, y + 1, 9); u8g2.drawPixel(x + 2, y + 2); u8g2.drawPixel(x + 4, y + 2); u8g2.drawPixel(x + 6, y + 2); break;
        case M_GRIT:   u8g2.drawFrame(x + 1, y + 1, 7, 3); u8g2.drawPixel(x + 3, y + 2); u8g2.drawPixel(x + 5, y + 2); break;
        case M_FLAT:   u8g2.drawHLine(x + 2, y + 2, 5); break;
        case M_FROWN:  u8g2.drawPixel(x + 1, y + 3); u8g2.drawHLine(x + 2, y + 2, 5); u8g2.drawPixel(x + 7, y + 3); break;
        case M_O:      u8g2.drawFrame(x + 3, y + 1, 3, 3); break;
        case M_TSK:    u8g2.drawHLine(x + 2, y + 2, 4); u8g2.drawPixel(x + 6, y + 1); break;
        case M_SNORE:  u8g2.drawPixel(x + 4, y + 2); if ((now / 600) % 2) u8g2.drawPixel(x + 5, y + 2); break;
        case M_WAVY:   for (int i = 0; i < 7; i++) u8g2.drawPixel(x + 1 + i, y + 1 + ((i + now / 150) % 2)); break;
        case M_SIDE:   u8g2.drawHLine(x + 2 + lookX, y + 2, 3); u8g2.drawPixel(x + 5 + lookX, y + 1); break;
        case M_CAT:    u8g2.drawPixel(x + 2, y + 1); u8g2.drawPixel(x + 3, y + 2); u8g2.drawPixel(x + 4, y + 1); u8g2.drawPixel(x + 5, y + 2); u8g2.drawPixel(x + 6, y + 1); break;
        default:       u8g2.drawBox(x + 4, y + 1, 2, 2); break;
    }
}

void drawMiniFaceHUD(int8_t lookDirX, int8_t lookDirY) {
    unsigned long now = millis();
    if (miniFaceExpr != faceResolve(PROFILE_HOME_EXPR) && now >= miniExprResetTime) miniFaceExpr = faceResolve(PROFILE_HOME_EXPR);
    if (!miniIsBlinking && (now - miniLastBlinkTime > 4500)) { miniIsBlinking = true; miniLastBlinkTime = now; }
    if (miniIsBlinking && (now - miniLastBlinkTime > 140)) { miniIsBlinking = false; miniLastBlinkTime = now; }

    const FaceStyle& st = faceStyle(miniFaceExpr);
    u8g2.setDrawColor(0);
    u8g2.drawBox(MINI_FACE_X - 1, MINI_FACE_Y - 1, MINI_FACE_W + 2, MINI_FACE_H + 2);
    u8g2.setDrawColor(1);
    u8g2.drawRFrame(MINI_FACE_X, MINI_FACE_Y, MINI_FACE_W, MINI_FACE_H, 2);

    int pX = constrain(lookDirX, -1, 1), pY = constrain(lookDirY, -1, 1);
    miniEye(MINI_FACE_X + 3,  MINI_FACE_Y + 2, st, false, pX, pY, miniIsBlinking);
    miniEye(MINI_FACE_X + 11, MINI_FACE_Y + 2, st, true,  pX, pY, miniIsBlinking);
    if (st.fx & FX_BROW_ANGRY) { u8g2.drawPixel(MINI_FACE_X + 7, MINI_FACE_Y + 2); u8g2.drawPixel(MINI_FACE_X + 11, MINI_FACE_Y + 2); }
    miniMouth(st.mouth, pX, now, faceIsTalking(now));
}

// ========================================================================================
// FULL-SCREEN FACE
// ========================================================================================
#define FACE_EYE_W    28
#define FACE_EYE_H    20
#define FACE_EYE_LX   38
#define FACE_EYE_RX   90
#define FACE_EYE_Y    28
#define FACE_MOUTH_Y  48

struct FaceAnimState {
    bool init;
    float lidO, lidI, lidB, pw, ph, gx, gy, grow;
    unsigned long lastFrame, nextBlink, blinkStart;
    bool doubleBlink;
} faceAnim = { false };

// 0 = open, 1 = shut. Blink: 70 ms close, 50 ms hold, 90 ms open; sometimes a double blink.
static float faceBlinkAmount(unsigned long now) {
    if (faceAnim.nextBlink == 0) faceAnim.nextBlink = now + 2500;
    if (now >= faceAnim.nextBlink && faceAnim.blinkStart == 0) faceAnim.blinkStart = now;
    if (faceAnim.blinkStart == 0) return 0;
    unsigned long t = now - faceAnim.blinkStart;
    float a;
    if (t < 70) a = t / 70.0f; else if (t < 120) a = 1; else if (t < 210) a = 1 - (t - 120) / 90.0f; else a = 0;
    if (t >= 210) {
        faceAnim.blinkStart = 0;
        if (!faceAnim.doubleBlink && random(0, 5) == 0) { faceAnim.doubleBlink = true; faceAnim.nextBlink = now + 120; }
        else { faceAnim.doubleBlink = false; faceAnim.nextBlink = now + random(2600, 6200); }
    }
    return a;
}

static void faceDrawBrow(int cx, int y0, bool rightEye, int8_t outerDy, int8_t innerDy) {
    int xo = rightEye ? cx + FACE_EYE_W / 2 + 1 : cx - FACE_EYE_W / 2 - 1;
    int xi = rightEye ? cx - FACE_EYE_W / 2 + 4 : cx + FACE_EYE_W / 2 - 4;
    u8g2.drawLine(xo, y0 + outerDy, xi, y0 + innerDy);
    u8g2.drawLine(xo, y0 + outerDy + 1, xi, y0 + innerDy + 1);
    u8g2.drawLine(xo, y0 + outerDy + 2, xi, y0 + innerDy + 2);
}

static void faceDrawEye(int cx, int cy, bool rightEye, const FaceStyle& st, float blink, unsigned long now) {
    int grow = (int)(faceAnim.grow + 0.5f);
    int w = FACE_EYE_W + grow * 2, h = FACE_EYE_H + grow * 2;
    int x0 = cx - w / 2, y0 = cy - h / 2;

    // --- fully closed: a soft curved lash line ---
    if ((st.fx & FX_CLOSED) || blink > 0.92f) {
        bool sleepy = (st.fx & FX_CLOSED);
        for (int i = 0; i < 2; i++) {
            if (sleepy) u8g2.drawEllipse(cx, cy + 1 + i, w / 2 - 2, 4, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
            else        u8g2.drawHLine(x0 + 2, cy + 3 + i, w - 4);
        }
        int ox = rightEye ? x0 + w - 2 : x0 + 1;
        u8g2.drawLine(ox, cy + 3, ox + (rightEye ? 3 : -3), cy + 1);
        return;
    }

    // --- special eyes ---
    if (st.fx & FX_HEART_EYES) {
        int pulse = ((now / 260) % 2) ? 1 : 0;
        int r = 6 + pulse;
        u8g2.drawDisc(cx - r + 1, cy - 2, r); u8g2.drawDisc(cx + r - 1, cy - 2, r);
        u8g2.drawTriangle(cx - 2 * r + 1, cy, cx + 2 * r - 1, cy, cx, cy + 2 * r);
        u8g2.setDrawColor(0); u8g2.drawBox(cx - r, cy - r + 1, 2, 2); u8g2.setDrawColor(1);
        return;
    }
    if (st.fx & FX_X_EYES) {
        for (int d = -1; d <= 1; d++) {
            u8g2.drawLine(cx - 9 + d, cy - 8, cx + 9 + d, cy + 8);
            u8g2.drawLine(cx + 9 + d, cy - 8, cx - 9 + d, cy + 8);
        }
        return;
    }

    // --- eye white ---
    u8g2.drawRBox(x0, y0, w, h, 6);

    // --- pupil / iris ---
    int px = cx + (int)roundf(faceAnim.gx), py = cy + (int)roundf(faceAnim.gy);
    u8g2.setDrawColor(0);
    if (st.fx & FX_SWIRL) {
        float spin = now / 140.0f * (rightEye ? -1 : 1);
        for (float t = 0; t < 2.6f; t += 0.07f) {
            float r = t * 3.2f, a = t * 6.2832f + spin;
            u8g2.drawBox(cx + (int)(cosf(a) * r) - 1, cy + (int)(sinf(a) * r * 0.8f) - 1, 2, 2);
        }
    } else if (st.fx & FX_LOADING) {
        int head = (now / 90) % 8;
        for (int i = 0; i < 8; i++) {
            float a = i * 0.785f;
            int dx = (int)roundf(cosf(a) * 6), dy = (int)roundf(sinf(a) * 5);
            int s = (i == head) ? 3 : (i == (head + 7) % 8) ? 2 : 1;
            u8g2.drawBox(cx + dx - s / 2, cy + dy - s / 2, s, s);
        }
    } else if (st.fx & FX_MATRIX) {
        for (int col = x0 + 3; col < x0 + w - 2; col += 4) {
            int off = (int)((now / 70 + col * 7) % h);
            for (int k = 0; k < 6; k++) u8g2.drawPixel(col, y0 + (off + k * 3) % h);
        }
    } else {
        int pw = (int)(faceAnim.pw + 0.5f), ph = (int)(faceAnim.ph + 0.5f);
        if (pw > 0 && ph > 0) {
            u8g2.drawRBox(px - pw / 2, py - ph / 2, pw, ph, pw >= 6 ? 2 : 1);
            u8g2.setDrawColor(1);
            if (pw >= 5) { u8g2.drawBox(px - pw / 2 + 1, py - ph / 2 + 1, 2, 2); u8g2.drawPixel(px + pw / 2 - 2, py + ph / 2 - 2); }
            else u8g2.drawPixel(px - 1, py - 1);
        }
    }
    u8g2.setDrawColor(0);

    // --- scanner bar ---
    if (st.fx & FX_SCAN) {
        int sy = y0 + (int)((sinf(now / 220.0f) * 0.5f + 0.5f) * (h - 3));
        u8g2.drawBox(x0, sy, w, 2);
    }

    // --- top eyelid (eases between expressions, blink pulls it down) ---
    float lidO = faceAnim.lidO, lidI = faceAnim.lidI;
    if ((st.fx & FX_BROW_SKEPTIC) && rightEye) { lidO = max(0.0f, lidO - 6); lidI = max(0.0f, lidI - 6); }
    float lo = lidO + (h - lidO) * blink;
    float li = lidI + (h - lidI) * blink;
    int yOuter = y0 + (int)(lo + 0.5f), yInner = y0 + (int)(li + 0.5f);
    int xl = x0 - 1, xr = x0 + w;
    int yL = rightEye ? yInner : yOuter, yR = rightEye ? yOuter : yInner;
    if (lo > 0.5f || li > 0.5f) {
        u8g2.drawTriangle(xl, y0 - 2, xr + 1, y0 - 2, xr + 1, yR);
        u8g2.drawTriangle(xl, y0 - 2, xr + 1, yR, xl, yL);
        u8g2.drawBox(xl, y0 - 2, w + 2, 2);
    }

    // --- bottom lid: big values make happy "^" arches, small ones just flatten the bottom ---
    float lb = faceAnim.lidB;
    if (lb >= 7.5f) {
        int R = 14;
        u8g2.drawFilledEllipse(cx, y0 + h + R - (int)(lb + 0.5f), w / 2 + 3, R);
    } else if (lb > 0.5f) {
        int cut = (int)(lb * 0.6f + 0.5f);
        if (cut > 0) u8g2.drawBox(x0 - 1, y0 + h - cut, w + 2, cut + 1);
    }

    // crisp lid line so pupils never notch the eyelid edge
    u8g2.setDrawColor(1);
    if ((lo > 0.5f || li > 0.5f) && blink < 0.9f) u8g2.drawLine(x0 + 2, yL, x0 + w - 3, yR);
    u8g2.setDrawColor(0);

    // --- glitch slices ---
    if ((st.fx & FX_GLITCH) && (now / 90) % 3 != 0) {
        for (int k = 0; k < 3; k++) {
            int gy = y0 + (int)((now / 37 + k * 11 + cx) % h);
            u8g2.drawHLine(x0, gy, w);
            u8g2.setDrawColor(1);
            int shift = ((now / 50 + k) % 2) ? 3 : -3;
            u8g2.drawHLine(x0 + shift + 2, gy + 1, w / 2);
            u8g2.setDrawColor(0);
        }
    }
    u8g2.setDrawColor(1);

    // --- brows ---
    if (st.fx & FX_BROW_ANGRY)  faceDrawBrow(cx, y0 - 6, rightEye, -3, 3);
    if (st.fx & FX_BROW_SAD)    faceDrawBrow(cx, y0 - 6, rightEye, 3, -3);
    if ((st.fx & FX_BROW_SKEPTIC) && rightEye) {
        u8g2.drawEllipse(cx, y0 - 2, w / 2 - 2, 4, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
        u8g2.drawEllipse(cx, y0 - 1, w / 2 - 2, 4, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
    }
}

static void faceDrawMouth(uint8_t m, int cx, int cy, bool talking, unsigned long now) {
    if (talking && m != M_SNORE && m != M_GRIT) {
        static const uint8_t OPEN[6] = { 1, 3, 4, 2, 4, 1 };
        int o = OPEN[(now / 85) % 6];
        u8g2.drawFilledEllipse(cx, cy + 1, 7, o);
        if (o >= 3) { u8g2.setDrawColor(0); u8g2.drawBox(cx - 3, cy + o - 1, 7, 1); u8g2.setDrawColor(1); }
        return;
    }
    switch (m) {
        case M_SMIRK:
            u8g2.drawLine(cx - 12, cy + 1, cx - 2, cy + 3); u8g2.drawLine(cx - 2, cy + 3, cx + 9, cy - 2);
            u8g2.drawLine(cx - 12, cy + 2, cx - 2, cy + 4); u8g2.drawLine(cx - 2, cy + 4, cx + 9, cy - 1);
            u8g2.drawLine(cx + 9, cy - 2, cx + 12, cy - 1);
            break;
        case M_SMILE:
            u8g2.drawEllipse(cx, cy - 2, 10, 5, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
            u8g2.drawEllipse(cx, cy - 1, 10, 5, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
            break;
        case M_GRIN:
            u8g2.drawFilledEllipse(cx, cy - 2, 12, 7, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
            u8g2.setDrawColor(0);
            u8g2.drawFilledEllipse(cx, cy, 9, 4, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
            u8g2.setDrawColor(1);
            u8g2.drawFilledEllipse(cx, cy + 4, 4, 1);           // tongue
            break;
        case M_TEETH: {
            u8g2.drawFilledEllipse(cx, cy - 3, 17, 7, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
            u8g2.setDrawColor(0);
            u8g2.drawHLine(cx - 14, cy, 29);
            for (int x = cx - 12; x <= cx + 12; x += 4) u8g2.drawVLine(x, cy - 2, 7);
            u8g2.setDrawColor(1);
            u8g2.drawLine(cx - 17, cy - 3, cx - 19, cy - 6); u8g2.drawLine(cx + 17, cy - 3, cx + 19, cy - 6);
            break; }
        case M_GRIT:
            u8g2.drawRFrame(cx - 12, cy - 3, 25, 8, 2);
            u8g2.drawHLine(cx - 11, cy + 1, 23);
            for (int x = cx - 8; x <= cx + 8; x += 4) u8g2.drawVLine(x, cy - 2, 6);
            break;
        case M_FLAT:
            u8g2.drawBox(cx - 9, cy, 18, 2);
            break;
        case M_FROWN:
            u8g2.drawEllipse(cx, cy + 4, 9, 4, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
            u8g2.drawEllipse(cx, cy + 5, 9, 4, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
            break;
        case M_O: {
            int r = 4 + (int)((now / 180) % 2);
            u8g2.drawFilledEllipse(cx, cy + 1, r, r + 1);
            u8g2.setDrawColor(0); u8g2.drawFilledEllipse(cx, cy + 2, r - 2, r - 1); u8g2.setDrawColor(1);
            break; }
        case M_TSK:
            u8g2.drawBox(cx - 9, cy + 1, 13, 2);
            u8g2.drawLine(cx + 4, cy + 1, cx + 9, cy - 2); u8g2.drawLine(cx + 4, cy + 2, cx + 9, cy - 1);
            break;
        case M_SNORE: {
            int r = 2 + (int)((sinf(now / 500.0f) + 1) * 1.2f);
            u8g2.drawEllipse(cx + 2, cy + 1, r, r);
            break; }
        case M_WAVY:
            for (int i = -12; i <= 12; i++) {
                int y = cy + (int)roundf(sinf(i * 0.6f + now / 120.0f) * 2);
                u8g2.drawBox(cx + i, y, 1, 2);
            }
            break;
        case M_SIDE:
            u8g2.drawLine(cx - 2, cy + 2, cx + 8, cy + 1); u8g2.drawLine(cx - 2, cy + 3, cx + 8, cy + 2);
            u8g2.drawLine(cx + 8, cy + 1, cx + 11, cy - 2);
            break;
        case M_CAT:
            u8g2.drawEllipse(cx - 4, cy - 1, 4, 3, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
            u8g2.drawEllipse(cx + 4, cy - 1, 4, 3, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
            u8g2.drawEllipse(cx - 4, cy, 4, 3, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
            u8g2.drawEllipse(cx + 4, cy, 4, 3, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
            break;
        case M_SMALL_O:
        default:
            u8g2.drawEllipse(cx, cy + 1, 3, 3); u8g2.drawEllipse(cx, cy + 1, 2, 2);
            break;
    }
}

static void faceDrawExtras(const FaceStyle& st, int bob, unsigned long now) {
    u8g2.setFont(u8g2_font_5x7_tr);
    if (st.fx & FX_BLUSH) {
        for (int s = 0; s < 2; s++) {
            int bx = (s ? FACE_EYE_RX : FACE_EYE_LX) - 9, by = FACE_EYE_Y + 14 + bob;
            for (int i = 0; i < 3; i++) u8g2.drawLine(bx + i * 6, by + 3, bx + i * 6 + 3, by);
        }
    }
    if (st.fx & FX_SWEAT) {
        int t = (now / 50) % 24;
        int sx = FACE_EYE_RX + 19, sy = 12 + t / 2 + bob;
        u8g2.drawDisc(sx, sy + 2, 2); u8g2.drawTriangle(sx - 2, sy + 2, sx + 2, sy + 2, sx, sy - 2);
        u8g2.setDrawColor(0); u8g2.drawPixel(sx - 1, sy + 2); u8g2.setDrawColor(1);
    }
    if (st.fx & FX_TEAR) {
        int t = (now / 45) % 30;
        int tx = FACE_EYE_LX - 8, ty = FACE_EYE_Y + 10 + t / 2 + bob;
        if (t < 26) { u8g2.drawDisc(tx, ty, 1); u8g2.drawPixel(tx, ty - 2); }
    }
    if (st.fx & FX_ZZZ) {
        for (int i = 0; i < 3; i++) {
            int ph = (int)((now / 35 + i * 33) % 100);
            int zx = 106 + ph / 6, zy = 30 - ph / 4;
            if (ph < 20) continue;
            u8g2.setFont(ph > 65 ? u8g2_font_6x10_tr : u8g2_font_5x7_tr);
            u8g2.drawStr(zx, zy, "z");
        }
        u8g2.setFont(u8g2_font_5x7_tr);
    }
    if (st.fx & FX_VEIN) {
        int s = ((now / 250) % 2) ? 3 : 2, vx = 114, vy = 15;
        u8g2.drawLine(vx - s - 1, vy - 1, vx - 1, vy - 1); u8g2.drawLine(vx - 1, vy - s - 1, vx - 1, vy - 1);
        u8g2.drawLine(vx + 1, vy - s - 1, vx + 1, vy - 1); u8g2.drawLine(vx + 1, vy - 1, vx + s + 1, vy - 1);
        u8g2.drawLine(vx - s - 1, vy + 1, vx - 1, vy + 1); u8g2.drawLine(vx - 1, vy + 1, vx - 1, vy + s + 1);
        u8g2.drawLine(vx + 1, vy + 1, vx + s + 1, vy + 1); u8g2.drawLine(vx + 1, vy + 1, vx + 1, vy + s + 1);
    }
    if (st.fx & FX_SPARKLE) {
        static const int8_t SP[4][2] = { { 12, 16 }, { 116, 14 }, { 20, 44 }, { 110, 44 } };
        for (int i = 0; i < 4; i++) {
            int ph = (int)((now / 110 + i * 3) % 8);
            int sz = ph < 4 ? ph : 7 - ph;
            if (sz > 0) uiTwinkle(SP[i][0], SP[i][1] + bob, sz);
        }
    }
    if (st.fx & FX_EXCLAIM) {
        int jump = ((now / 120) % 4 == 0) ? -2 : 0;
        u8g2.drawBox(117, 12 + jump, 3, 9); u8g2.drawBox(117, 23 + jump, 3, 3);
        u8g2.drawBox(122, 14 + jump, 2, 7); u8g2.drawBox(122, 23 + jump, 2, 2);
    }
    if (st.fx & FX_QUESTION) {
        u8g2.setFont(u8g2_font_7x14B_tr);
        u8g2.drawStr(114, 22 + (int)roundf(sinf(now / 260.0f) * 2), "?");
        u8g2.setFont(u8g2_font_5x7_tr);
    }
    if (st.fx & FX_NOTES) {
        for (int i = 0; i < 2; i++) {
            int ph = (int)((now / 40 + i * 50) % 100);
            int nx = i ? 112 + ph / 12 : 8 - ph / 12, ny = 40 - ph / 3;
            if (ph > 10 && ph < 90) uiIconNote(nx, ny);
        }
    }
}

// Status strip across the top: name tag, level, HP and trust.
static void faceDrawStatusStrip(unsigned long now) {
    u8g2.setFont(u8g2_font_4x6_tr);
    int nw = u8g2.getStrWidth(PROFILE_SHORT_NAME) + 5;
    u8g2.drawRBox(0, 0, nw, 7, 1);
    u8g2.setDrawColor(0); u8g2.drawStr(3, 6, PROFILE_SHORT_NAME); u8g2.setDrawColor(1);
    char lv[8]; snprintf(lv, sizeof(lv), "LV%u", (unsigned)myPet.level);
    u8g2.drawStr(nw + 3, 6, lv);
    // recovering after a fight: show it next to the level
    if (currentRecoveryMode == RECOVERING_REGEN || currentRecoveryMode == POST_BATTLE_REST) {
        char rec[12];
        if (currentRecoveryMode == RECOVERING_REGEN) strlcpy(rec, "REGEN", sizeof(rec));
        else { long left = (long)activeRestDuration - (long)(now - recoveryCooldownStartTime); if (left < 0) left = 0;
               snprintf(rec, sizeof(rec), "REST %ld:%02ld", left / 60000, (left / 1000) % 60); }
        int rx = nw + 6 + u8g2.getStrWidth(lv);
        if ((now / 500) % 2 || currentRecoveryMode == POST_BATTLE_REST) {
            u8g2.drawRBox(rx, 0, u8g2.getStrWidth(rec) + 4, 7, 1);
            u8g2.setDrawColor(0); u8g2.drawStr(rx + 2, 6, rec); u8g2.setDrawColor(1);
        }
    }

    // trust heart + HP bar on the right
    int hpMax = myPet.maxHP > 0 ? myPet.maxHP : 1;
    float hp = (float)myPet.currentHP / hpMax;
    bool low = hp < 0.25f;
    u8g2.drawStr(91, 6, "HP");
    if (!low || (now / 300) % 2) uiBar(100, 0, 28, 7, hp);
    if (currentRecoveryMode != RECOVERING_REGEN && currentRecoveryMode != POST_BATTLE_REST) {   // room for the REGEN/REST tag
        uiIconHeart(66, 0);
        char tr[6]; snprintf(tr, sizeof(tr), "%u", (unsigned)myPet.trustLevel);
        u8g2.drawStr(75, 6, tr);
    }
}

// ---- Battle strip: both fighters' HP while a fight is on ----
static unsigned long faceMeHitT = 0, faceRivalHitT = 0;
static int faceMeDmg = 0, faceRivalDmg = 0;

static void faceUpper(char* dst, const char* src, size_t n) {
    size_t i = 0; for (; src[i] && i < n - 1; i++) dst[i] = (src[i] >= 'a' && src[i] <= 'z') ? src[i] - 32 : src[i];
    dst[i] = 0;
}

static void faceDrawCombatStrip(unsigned long now) {
    static float shownMe = -1, shownRival = -1;
    static int lastMe = -1, lastRival = -1;
    int me = max(0, myPet.currentHP), mx = max(1, myPet.maxHP);
    int rv = max(0, rivalHP), rmx = max(1, rivalMaxHP);
    if (lastMe >= 0 && me < lastMe) { faceMeDmg = lastMe - me; faceMeHitT = now; }
    if (lastRival >= 0 && rivalMaxHP > 0 && rv < lastRival) { faceRivalDmg = lastRival - rv; faceRivalHitT = now; }
    lastMe = me; lastRival = rv;
    if (shownMe < 0 || shownMe < me) shownMe = me;
    if (shownRival < 0 || shownRival < rv) shownRival = rv;
    if (shownMe > me) shownMe = max((float)me, shownMe - 1.2f);
    if (shownRival > rv) shownRival = max((float)rv, shownRival - 1.2f);

    char a[10], b[10];
    faceUpper(a, PROFILE_SHORT_NAME, sizeof(a));
    faceUpper(b, rivalName[0] ? rivalName : "RIVAL", sizeof(b));
    u8g2.setFont(u8g2_font_4x6_tr);
    u8g2.drawStr(0, 5, a);
    u8g2.drawStr(128 - u8g2.getStrWidth(b), 5, b);
    u8g2.drawRBox(56, 0, 16, 7, 2);
    u8g2.setDrawColor(0); u8g2.drawStr(59, 6, "VS"); u8g2.setDrawColor(1);

    // my bar fills from the left, the rival's from the right (fighting-game style)
    bool meFlash = (now - faceMeHitT < 400) && ((now / 70) % 2);
    bool rvFlash = (now - faceRivalHitT < 400) && ((now / 70) % 2);
    u8g2.drawFrame(0, 7, 54, 6);
    int wMe = (int)(50 * shownMe / mx + 0.5f), wMeReal = 50 * me / mx;
    if (!meFlash) { u8g2.drawBox(2, 9, wMeReal, 2); if (wMe > wMeReal) uiDither(2 + wMeReal, 9, wMe - wMeReal, 2, 2); }
    u8g2.drawFrame(74, 7, 54, 6);
    if (rivalMaxHP > 0) {
        int wRv = (int)(50 * shownRival / rmx + 0.5f), wRvReal = 50 * rv / rmx;
        if (!rvFlash) { u8g2.drawBox(126 - wRvReal, 9, wRvReal, 2); if (wRv > wRvReal) uiDither(126 - wRv, 9, wRv - wRvReal, 2, 2); }
    } else if ((now / 300) % 2) u8g2.drawStr(96, 12, "?");

    // damage pop-ups float up for a second
    char pop[8];
    if (now - faceMeHitT < 1000) { snprintf(pop, sizeof(pop), "-%d", faceMeDmg); u8g2.drawStr(4, 21 - (int)((now - faceMeHitT) / 200), pop); }
    if (now - faceRivalHitT < 1000) { snprintf(pop, sizeof(pop), "-%d", faceRivalDmg); u8g2.drawStr(112, 21 - (int)((now - faceRivalHitT) / 200), pop); }
}

void drawFullScreenFace(EyeExpression expr, int lookOffset) {
    unsigned long now = millis();
    expr = faceResolve(expr);
    const FaceStyle& st = FACE_STYLES[expr];

    // ease the face parameters toward this expression (~120 ms to settle)
    float rate = faceAnim.init ? 0.35f : 1.0f;
    faceAnim.init = true;
    faceAnim.lidO = uiApproach(faceAnim.lidO, st.lidOuter, rate);
    faceAnim.lidI = uiApproach(faceAnim.lidI, st.lidInner, rate);
    faceAnim.lidB = uiApproach(faceAnim.lidB, st.lidBottom, rate);
    faceAnim.pw   = uiApproach(faceAnim.pw, st.pupilW, rate);
    faceAnim.ph   = uiApproach(faceAnim.ph, st.pupilH, rate);
    faceAnim.grow = uiApproach(faceAnim.grow, st.grow, rate);
    float gazeX = st.gazeX + lookOffset * 0.8f;
    faceAnim.gx = uiApproach(faceAnim.gx, constrain(gazeX, -8.0f, 8.0f), rate * 0.7f);
    faceAnim.gy = uiApproach(faceAnim.gy, st.gazeY, rate * 0.7f);

    float blink = (st.fx & (FX_CLOSED | FX_X_EYES | FX_HEART_EYES)) ? 0 : faceBlinkAmount(now);
    int bob = (int)roundf(sinf(now / 650.0f));          // slow "breathing"
    bool talking = faceIsTalking(now);

    u8g2.clearBuffer();
    if (inCombat) faceDrawCombatStrip(now); else faceDrawStatusStrip(now);
    int shiftX = lookOffset / 3;
    if (inCombat && now - faceMeHitT < 260) { shiftX += (int)random(-3, 4); bob += (int)random(-1, 2); }   // took a hit: shake
    faceDrawEye(FACE_EYE_LX + shiftX, FACE_EYE_Y + bob, false, st, blink, now);
    faceDrawEye(FACE_EYE_RX + shiftX, FACE_EYE_Y + bob, true,  st, blink, now);
    bool bubble = (now <= speechBubbleEndTime && currentSpeech[0]);
    faceDrawMouth(st.mouth, 64 + shiftX, FACE_MOUTH_Y + bob - (bubble ? 4 : 0), talking, now);
    faceDrawExtras(st, bob, now);

    renderFaceSpeechBubble(64, 54, currentSpeech);
    if (inCombat && now - faceMeHitT < 70) { u8g2.setDrawColor(2); u8g2.drawBox(0, 12, 128, 52); u8g2.setDrawColor(1); }   // hit flash
    u8g2.sendBuffer();
}
