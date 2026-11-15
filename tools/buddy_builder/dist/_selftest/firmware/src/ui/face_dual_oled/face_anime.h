// ========================================================================================
// FACE MODULE (dual OLED) :: ui/face_dual_oled/face_anime.h
// Anime eyes (128x32 screen) + big expressive mouth (128x64 screen).
// Every master expression has its own style below; the renderer eases between styles,
// so eyelids and pupils glide instead of snapping.
// ========================================================================================
#pragma once

enum LBEyeKind : uint8_t { E_NORMAL, E_HAPPY_ARC, E_CLOSED, E_LINE, E_HEART, E_X, E_SWIRL, E_STAR, E_RING, E_MATRIX, E_LOADING, E_STATIC, E_WINK };
enum LBMouth   : uint8_t { LM_EQ, LM_SMILE, LM_GRIN, LM_FROWN, LM_FLAT, LM_TSK, LM_O, LM_SMALL_O, LM_ZIGZAG, LM_TEETH, LM_WAVY, LM_SMIRK, LM_SNORE, LM_SING, LM_TONGUE, LM_GLITCH, LM_CAT };

#define LFX_BLUSH        0x0001
#define LFX_SPARKLE      0x0002
#define LFX_TEAR         0x0004
#define LFX_SWEAT        0x0008
#define LFX_ZZZ          0x0010
#define LFX_VEIN         0x0020
#define LFX_EXCLAIM      0x0040
#define LFX_QUESTION     0x0080
#define LFX_NOTES        0x0100
#define LFX_HEARTS       0x0200
#define LFX_BROW_ANGRY   0x0400
#define LFX_BROW_SAD     0x0800
#define LFX_SKEPTIC      0x1000
#define LFX_GLITCH       0x2000
#define LFX_SCAN         0x4000
#define LFX_BOB          0x8000

struct LBStyle {
    int8_t lidO, lidI, lidB;     // top lid at outer / inner corner, bottom lid (px of a 24 px eye)
    int8_t pupW, pupH;
    int8_t gx, gy;               // resting gaze
    int8_t grow;
    uint8_t eye, mouth;
    uint16_t fx;
};

static const LBStyle LB_STYLES[EYE_COUNT] = {
    /* NEUTRAL      */ {  2,  2,  0, 14, 18,  0,  0, 0, E_NORMAL,    LM_EQ,      0 },
    /* HAPPY        */ {  0,  0,  0, 14, 18,  0,  0, 0, E_HAPPY_ARC, LM_SMILE,   LFX_BLUSH },
    /* VERY_HAPPY   */ {  0,  0,  0, 16, 20,  0,  0, 1, E_STAR,      LM_GRIN,    LFX_BLUSH | LFX_SPARKLE },
    /* SAD          */ {  9,  2,  0, 14, 18,  0,  3, 0, E_NORMAL,    LM_FROWN,   LFX_BROW_SAD | LFX_TEAR },
    /* ANGRY        */ {  2, 12,  0, 10, 13,  0,  2, 0, E_NORMAL,    LM_ZIGZAG,  LFX_BROW_ANGRY | LFX_VEIN },
    /* ANNOYED      */ { 11, 11,  4, 12, 14,  5,  2, 0, E_NORMAL,    LM_TSK,     0 },
    /* SURPRISED    */ {  0,  0,  0,  9, 11,  0,  0, 2, E_NORMAL,    LM_SMALL_O, LFX_EXCLAIM },
    /* SHOCK        */ {  0,  0,  0,  4,  4,  0,  0, 2, E_RING,      LM_O,       LFX_SWEAT | LFX_EXCLAIM },
    /* CONFUSED     */ {  5,  5,  0, 12, 15, -5, -2, 0, E_NORMAL,    LM_WAVY,    LFX_QUESTION | LFX_SKEPTIC },
    /* SQUINT       */ { 10, 10, 10, 14, 10,  0,  0, 0, E_NORMAL,    LM_FLAT,    0 },
    /* SLEEPY       */ { 14, 14,  2, 14, 14,  0,  4, 0, E_NORMAL,    LM_SMALL_O, LFX_ZZZ },
    /* SLEEPING     */ {  0,  0,  0,  0,  0,  0,  0, 0, E_CLOSED,    LM_SNORE,   LFX_ZZZ },
    /* DIZZY        */ {  0,  0,  0,  0,  0,  0,  0, 0, E_SWIRL,     LM_WAVY,    LFX_SWEAT },
    /* SMUG         */ { 10,  6,  4, 13, 16,  6,  1, 0, E_NORMAL,    LM_SMIRK,   LFX_SKEPTIC },
    /* DEVIOUS_GRIN */ {  3, 12,  3, 10, 14,  0,  0, 0, E_NORMAL,    LM_TEETH,   LFX_SPARKLE },
    /* SIDE_GLANCE  */ {  7,  4,  2, 12, 16, 10,  1, 0, E_NORMAL,    LM_SMIRK,   0 },
    /* HYPNO_SWIRL  */ {  0,  0,  0,  0,  0,  0,  0, 1, E_SWIRL,     LM_WAVY,    0 },
    /* JUDGMENTAL   */ { 12, 12,  4, 11, 14,  7,  1, 0, E_NORMAL,    LM_FLAT,    LFX_SKEPTIC },
    /* DISAPPOINTED */ { 11,  3,  2, 12, 15,  0,  4, 0, E_NORMAL,    LM_FROWN,   LFX_BROW_SAD | LFX_SWEAT },
    /* GLITCH       */ {  0,  0,  0, 14, 18,  0,  0, 0, E_NORMAL,    LM_GLITCH,  LFX_GLITCH },
    /* STATIC       */ {  0,  0,  0,  0,  0,  0,  0, 0, E_STATIC,    LM_GLITCH,  0 },
    /* GLITCH_TEAR  */ {  7,  2,  0, 14, 18,  0,  2, 0, E_NORMAL,    LM_FROWN,   LFX_GLITCH | LFX_TEAR },
    /* MATRIX       */ {  2,  2,  0,  0,  0,  0,  0, 0, E_MATRIX,    LM_EQ,      0 },
    /* SCANNER      */ {  4,  4,  4,  5, 14,  0,  0, 0, E_NORMAL,    LM_FLAT,    LFX_SCAN },
    /* LOADING      */ {  0,  0,  0,  0,  0,  0,  0, 0, E_LOADING,   LM_FLAT,    0 },
    /* DATA_PARSING */ {  4,  4,  0,  0,  0,  0,  0, 0, E_MATRIX,    LM_EQ,      LFX_SCAN },
    /* OFFLINE      */ {  0,  0,  0,  0,  0,  0,  0, 0, E_X,         LM_FLAT,    0 },
    /* HEART        */ {  0,  0,  0,  0,  0,  0,  0, 0, E_HEART,     LM_GRIN,    LFX_BLUSH | LFX_HEARTS },
    /* ROCKING      */ {  4, 11,  0, 15, 18,  0,  1, 0, E_NORMAL,    LM_SING,    LFX_NOTES | LFX_BOB | LFX_BROW_ANGRY },
    /* CHILL_NOD    */ {  0,  0,  0,  0,  0,  0,  0, 0, E_LINE,      LM_SMILE,   LFX_NOTES | LFX_BOB },
    /* SUSPICIOUS   */ { 11, 11,  5, 11, 13,  8,  1, 0, E_NORMAL,    LM_TSK,     LFX_SKEPTIC },
    /* CURIOUS      */ {  0,  0,  0, 17, 21,  0, -2, 1, E_NORMAL,    LM_SMALL_O, LFX_QUESTION },
    /* STARTLED     */ {  0,  0,  0,  3,  3,  0,  0, 3, E_RING,      LM_O,       LFX_EXCLAIM },
    /* PLAYFUL      */ {  0,  0,  0, 14, 18,  3,  0, 0, E_WINK,      LM_TONGUE,  LFX_SPARKLE | LFX_BLUSH },
};
static_assert(sizeof(LB_STYLES) / sizeof(LB_STYLES[0]) == EYE_COUNT, "LB_STYLES must cover every master expression");

// This face draws every master expression natively.
EyeExpression faceResolve(EyeExpression e) { return (e < EYE_COUNT) ? e : EYE_NEUTRAL; }

// ---- animation state ----
struct LBFaceAnim {
    bool init;
    float lidO, lidI, lidB, pw, ph, gx, gy, grow;
} lbAnim = { false };
unsigned long lbTalkUntil = 0;        // uiSay() makes the mouth "talk" until then
float lbBeat = 0;                     // 0..1 music energy (set by the music screens)

#define LB_EYE_W   30
#define LB_EYE_H   24
#define LB_EYE_LX  32
#define LB_EYE_RX  96
#define LB_EYE_Y   17

// --------------------------------------------------------------- eyes
static void lbDrawEye(Adafruit_GFX& d, int cx, int cy, bool right, const LBStyle& st, float blink, unsigned long t) {
    int grow = (int)(lbAnim.grow + 0.5f);
    int w = LB_EYE_W + grow * 2, h = LB_EYE_H + grow;
    int x0 = cx - w / 2, y0 = cy - h / 2;
    uint8_t kind = st.eye;
    if (kind == E_WINK) kind = right ? E_NORMAL : E_HAPPY_ARC;

    // closed shapes
    if (kind == E_HAPPY_ARC || (blink > 0.9f && kind == E_NORMAL && st.eye != E_WINK) || kind == E_CLOSED || kind == E_LINE) {
        if (kind == E_HAPPY_ARC) {                 // ^ ^ : thick upward arcs
            oEllipseArc(d, cx, cy + 5, 12, 10, OW, 2, 3);
        } else if (kind == E_CLOSED) {             // sleeping: soft downward arcs + lashes
            oEllipseArc(d, cx, cy - 2, 12, 6, OW, 1, 2);
            int ox = right ? cx + 12 : cx - 12;
            d.drawLine(ox, cy - 2, ox + (right ? 3 : -3), cy - 4, OW);
        } else if (kind == E_LINE) {               // chill: relaxed flat lids
            d.fillRoundRect(cx - 12, cy - 1, 24, 3, 1, OW);
            d.drawLine(cx - 12, cy - 1, cx - 14, cy - 3, OW); d.drawLine(cx + 12, cy - 1, cx + 14, cy - 3, OW);
        } else {                                   // blink
            d.fillRoundRect(cx - 13, cy, 26, 3, 1, OW);
        }
        return;
    }

    switch (kind) {
        case E_HEART: {
            int r = 7 + (((t / 220) % 2) ? 1 : 0);
            oHeart(d, cx, cy - 3, r, OW);
            d.fillCircle(cx - r + 1, cy - 5, 2, OB);
            return; }
        case E_X:
            for (int k = -1; k <= 1; k++) { d.drawLine(cx - 9 + k, cy - 9, cx + 9 + k, cy + 9, OW); d.drawLine(cx + 9 + k, cy - 9, cx - 9 + k, cy + 9, OW); }
            return;
        case E_STATIC:
            d.drawRoundRect(x0, y0, w, h, 7, OW);
            for (int i = 0; i < 110; i++) d.drawPixel(x0 + 2 + random(0, w - 4), y0 + 2 + random(0, h - 4), OW);
            return;
        default: break;
    }

    // ---- eye white ----
    d.fillRoundRect(x0, y0, w, h, 8, OW);
    int px = cx + (int)roundf(lbAnim.gx), py = cy + (int)roundf(lbAnim.gy);

    // ---- iris / pupil ----
    if (kind == E_SWIRL) {
        float spin = t / 120.0f * (right ? -1 : 1);
        for (float k = 0; k < 2.7f; k += 0.06f) {
            float r = k * 3.6f, a = k * 6.2832f + spin;
            d.fillRect(cx + (int)(cosf(a) * r) - 1, cy + (int)(sinf(a) * r * 0.85f) - 1, 2, 2, OB);
        }
    } else if (kind == E_RING) {
        d.fillRoundRect(x0, y0, w, h, 8, OB);
        d.drawCircle(cx, cy, 10, OW); d.drawCircle(cx, cy, 9, OW);
        int s = (int)(lbAnim.pw + 0.5f);
        d.fillCircle(cx + (int)(lbAnim.gx / 2), cy, max(1, s / 2), OW);
    } else if (kind == E_MATRIX) {
        d.fillRoundRect(x0 + 2, y0 + 2, w - 4, h - 4, 6, OB);
        for (int col = x0 + 4; col < x0 + w - 3; col += 4) {
            int off = (int)((t / 60 + col * 13) % h);
            for (int k = 0; k < 5; k++) { int yy = y0 + 2 + (off + k * 4) % (h - 4); d.drawPixel(col, yy, OW); if (k == 0) d.drawPixel(col, yy + 1, OW); }
        }
    } else if (kind == E_LOADING) {
        d.fillRoundRect(x0 + 2, y0 + 2, w - 4, h - 4, 6, OB);
        int head = (t / 80) % 8;
        for (int i = 0; i < 8; i++) {
            float a = i * 0.785f;
            int dx = (int)roundf(cosf(a) * 7), dy = (int)roundf(sinf(a) * 6);
            int s = (i == head) ? 2 : (i == (head + 7) % 8) ? 1 : 0;
            if (s == 0) d.drawPixel(cx + dx, cy + dy, OW); else d.fillCircle(cx + dx, cy + dy, s, OW);
        }
    } else {
        int pw = (int)(lbAnim.pw + 0.5f), ph = (int)(lbAnim.ph + 0.5f);
        if (pw > 0 && ph > 0) {
            d.fillRoundRect(px - pw / 2, py - ph / 2, pw, ph, min(pw, ph) / 2, OB);
            if (kind == E_STAR) {                         // sparkly star pupils
                int s = 4 + (((t / 150) % 2) ? 1 : 0);
                d.drawLine(px - s, py, px + s, py, OW); d.drawLine(px, py - s, px, py + s, OW);
                d.drawLine(px - 2, py - 2, px + 2, py + 2, OW); d.drawLine(px - 2, py + 2, px + 2, py - 2, OW);
            } else if (pw >= 8) {                         // anime highlights: big + small
                d.fillCircle(px + pw / 4, py - ph / 4, 2, OW);
                d.drawPixel(px - pw / 4, py + ph / 4, OW);
                d.drawPixel(px - pw / 4 + 1, py + ph / 4, OW);
            } else {
                d.drawPixel(px + 1, py - 1, OW);
            }
        }
    }

    // ---- scanner bar ----
    if (st.fx & LFX_SCAN) {
        int sy = y0 + 2 + (int)((sinf(t / 200.0f) * 0.5f + 0.5f) * (h - 6));
        d.fillRect(x0, sy, w, 2, OB);
        d.drawFastHLine(x0 - 3, sy, 3, OW); d.drawFastHLine(x0 + w, sy, 3, OW);
    }

    // ---- top lid ----
    float lidO = lbAnim.lidO, lidI = lbAnim.lidI;
    if ((st.fx & LFX_SKEPTIC) && right) { lidO = max(0.0f, lidO - 6); lidI = max(0.0f, lidI - 6); }
    float lo = lidO + (h - lidO) * blink, li = lidI + (h - lidI) * blink;
    int yOuter = y0 + (int)(lo + 0.5f), yInner = y0 + (int)(li + 0.5f);
    int yL = right ? yInner : yOuter, yR = right ? yOuter : yInner;
    if (lo > 0.5f || li > 0.5f) {
        d.fillTriangle(x0 - 1, y0 - 2, x0 + w + 1, y0 - 2, x0 + w + 1, yR, OB);
        d.fillTriangle(x0 - 1, y0 - 2, x0 + w + 1, yR, x0 - 1, yL, OB);
        d.fillRect(x0 - 1, 0, w + 3, max(0, y0 - 1), OB);
        if (blink < 0.9f) d.drawLine(x0 + 2, yL, x0 + w - 3, yR, OW);     // crisp lid line
    }

    // ---- bottom lid ----
    float lb = lbAnim.lidB;
    if (lb > 0.5f) {
        int cut = (int)(lb + 0.5f);
        d.fillRect(x0 - 1, y0 + h - cut, w + 2, cut + 2, OB);
        d.drawLine(x0 + 3, y0 + h - cut - 1, x0 + w - 4, y0 + h - cut - 1, OB);
    }

    // ---- glitch slices ----
    if ((st.fx & LFX_GLITCH) && (t / 80) % 3 != 0) {
        for (int k = 0; k < 3; k++) {
            int gy = y0 + (int)((t / 33 + k * 9 + cx) % h);
            d.drawFastHLine(x0, gy, w, OB);
            int sh = ((t / 45 + k) % 2) ? 4 : -4;
            d.drawFastHLine(x0 + sh + 3, gy + 1, w / 2, OW);
        }
    }
}

static void lbDrawBrows(Adafruit_GFX& d, const LBStyle& st, int bob) {
    for (int s = 0; s < 2; s++) {
        bool right = s == 1;
        int cx = right ? LB_EYE_RX : LB_EYE_LX;
        int xo = right ? cx + 14 : cx - 14, xi = right ? cx - 8 : cx + 8;
        if (st.fx & LFX_BROW_ANGRY) { d.drawLine(xo, 0 + bob, xi, 4 + bob, OW); d.drawLine(xo, 1 + bob, xi, 5 + bob, OW); }
        else if (st.fx & LFX_BROW_SAD) { d.drawLine(xo, 4 + bob, xi, 0 + bob, OW); d.drawLine(xo, 5 + bob, xi, 1 + bob, OW); }
    }
}

// --------------------------------------------------------------- mouth (128x64)
static void lbDrawMouth(Adafruit_GFX& d, uint8_t m, bool talking, unsigned long t) {
    const int cx = 64, cy = 30;
    if (talking && m != LM_SNORE) {            // chatter: open/close in an irregular rhythm
        static const uint8_t LB_TALK_OPEN[8] = { 3, 9, 14, 6, 12, 4, 10, 2 };
        int o = LB_TALK_OPEN[(t / 80) % 8];
        oFillEllipse(d, cx, cy, 14, o, OW);
        if (o > 6) { oFillEllipse(d, cx, cy + 2, 10, o - 4, OB); oFillEllipse(d, cx, cy + o - 4, 7, 3, OW); }
        return;
    }
    switch (m) {
        case LM_EQ: {                            // Lil Boom's signature: a little equaliser mouth
            const int bars = 11, bw = 6, gap = 3;
            int x = cx - (bars * (bw + gap) - gap) / 2;
            for (int i = 0; i < bars; i++) {
                float wave = sinf(t * 0.008f + i * 0.7f) * 0.5f + sinf(t * 0.013f - i * 1.3f) * 0.3f;
                float env = 1.0f - fabsf(i - bars / 2) / (bars * 0.75f);
                int hgt = 4 + (int)((wave * 0.5f + 0.5f + lbBeat) * 20 * env);
                d.fillRoundRect(x + i * (bw + gap), cy - hgt / 2, bw, hgt, 2, OW);
            }
            break; }
        case LM_SMILE:
            oEllipseArc(d, cx, cy - 8, 22, 14, OW, 1, 3);
            d.fillCircle(cx - 22, cy - 8, 2, OW); d.fillCircle(cx + 22, cy - 8, 2, OW);
            break;
        case LM_GRIN:                            // big open D smile with tongue
            oFillEllipse(d, cx, cy - 8, 24, 20, OW, 1);
            oFillEllipse(d, cx, cy - 4, 19, 13, OB, 1);
            oFillEllipse(d, cx, cy + 6, 10, 4, OW);
            d.drawFastHLine(cx - 4, cy + 4, 9, OB);
            break;
        case LM_FROWN:
            oEllipseArc(d, cx, cy + 10, 18, 10, OW, 2, 3);
            break;
        case LM_FLAT:
            d.fillRoundRect(cx - 16, cy - 1, 32, 4, 2, OW);
            break;
        case LM_TSK:
            d.fillRoundRect(cx - 16, cy, 22, 4, 2, OW);
            d.drawLine(cx + 5, cy, cx + 15, cy - 5, OW); d.drawLine(cx + 5, cy + 1, cx + 15, cy - 4, OW); d.drawLine(cx + 5, cy + 2, cx + 15, cy - 3, OW);
            break;
        case LM_O: {
            int r = 11 + (((t / 160) % 2) ? 1 : 0);
            oFillEllipse(d, cx, cy, r, r + 3, OW);
            oFillEllipse(d, cx, cy + 1, r - 4, r - 1, OB);
            break; }
        case LM_SMALL_O:
            d.fillCircle(cx, cy, 6, OW); d.fillCircle(cx, cy + 1, 3, OB);
            break;
        case LM_ZIGZAG: {                        // angry shout with zig-zag teeth
            oFillEllipse(d, cx, cy, 24, 11, OW);
            oFillEllipse(d, cx, cy, 21, 8, OB);
            int jit = ((t / 60) % 2);
            for (int i = 0; i < 5; i++) {
                int x = cx - 20 + i * 8;
                d.fillTriangle(x, cy - 8, x + 8, cy - 8, x + 4, cy - 2 + jit, OW);
            }
            for (int i = 0; i < 4; i++) {
                int x = cx - 16 + i * 8;
                d.fillTriangle(x, cy + 8, x + 8, cy + 8, x + 4, cy + 2 - jit, OW);
            }
            d.drawFastHLine(cx - 22, cy - 9, 45, OW); d.drawFastHLine(cx - 18, cy + 9, 37, OW);
            break; }
        case LM_TEETH: {                         // devious wide grin
            oFillEllipse(d, cx, cy - 8, 28, 16, OW, 1);
            d.drawFastHLine(cx - 26, cy - 2, 53, OB);
            for (int x = cx - 21; x <= cx + 21; x += 6) d.drawFastVLine(x, cy - 7, 14, OB);
            d.drawLine(cx - 28, cy - 8, cx - 32, cy - 13, OW); d.drawLine(cx + 28, cy - 8, cx + 32, cy - 13, OW);
            break; }
        case LM_WAVY:
            for (int i = -22; i <= 22; i++) {
                int y = cy + (int)roundf(sinf(i * 0.35f + t / 110.0f) * 4);
                d.fillRect(cx + i, y, 1, 3, OW);
            }
            break;
        case LM_SMIRK:
            for (int k = 0; k < 3; k++) { d.drawLine(cx - 20, cy + 2 + k, cx, cy + 5 + k, OW); d.drawLine(cx, cy + 5 + k, cx + 18, cy - 4 + k, OW); }
            d.fillCircle(cx + 20, cy - 4, 2, OW);
            break;
        case LM_SNORE: {
            int r = 3 + (int)((sinf(t / 600.0f) + 1) * 2.5f);
            d.drawCircle(cx + 4, cy, r, OW); d.drawCircle(cx + 4, cy, r - 1, OW);
            if (r > 6) { d.drawCircle(cx + 4 + r + 4, cy - r - 2, 2, OW); }        // snot bubble, sorry
            break; }
        case LM_SING: {                          // open singing mouth that pumps with the beat
            int o = 6 + (int)(lbBeat * 12) + (int)(sinf(t / 140.0f) * 3);
            oFillEllipse(d, cx, cy, 15, o, OW);
            oFillEllipse(d, cx, cy + 2, 11, max(1, o - 4), OB);
            oFillEllipse(d, cx, cy + o - 3, 7, 3, OW);
            break; }
        case LM_TONGUE:
            oEllipseArc(d, cx, cy - 8, 20, 12, OW, 1, 3);
            oFillEllipse(d, cx + 6, cy + 6, 7, 6, OW, 1);
            d.drawFastVLine(cx + 6, cy + 5, 5, OB);
            break;
        case LM_GLITCH: {
            int seg = 8;
            for (int x = cx - 24; x < cx + 24; x += seg) {
                int off = (int)((t / 70 + x * 7) % 9) - 4;
                if (((t / 90 + x) % 5) == 0) off = 0;
                d.fillRect(x, cy - 1 + off, seg - 1, 3, OW);
            }
            break; }
        case LM_CAT:
        default:
            oEllipseArc(d, cx - 8, cy - 4, 8, 7, OW, 1, 2);
            oEllipseArc(d, cx + 8, cy - 4, 8, 7, OW, 1, 2);
            break;
    }
}

static void lbDrawMouthFx(Adafruit_GFX& d, const LBStyle& st, unsigned long t) {
    if (st.fx & LFX_BLUSH) {                       // dithered cheeks
        for (int s = 0; s < 2; s++) {
            int bx = s ? 104 : 8;
            for (int i = 0; i < 4; i++) d.drawLine(bx + i * 5, 36, bx + i * 5 + 4, 30, OW);
        }
    }
    if (st.fx & LFX_SPARKLE) {
        static const int8_t LB_SPARK[4][2] = { { 10, 8 }, { 118, 12 }, { 20, 54 }, { 108, 52 } };
        for (int i = 0; i < 4; i++) { int ph = (int)((t / 110 + i * 3) % 8); int sz = ph < 4 ? ph : 7 - ph; if (sz) oTwinkle(d, LB_SPARK[i][0], LB_SPARK[i][1], sz); }
    }
    if (st.fx & LFX_TEAR) {
        int ph = (int)((t / 35) % 64);
        d.fillCircle(30, ph, 2, OW); d.fillTriangle(28, ph, 32, ph, 30, ph - 4, OW);
    }
    if (st.fx & LFX_SWEAT) {
        int ph = (int)((t / 50) % 24);
        int sx = 18, sy = 4 + ph;
        d.fillCircle(sx, sy + 3, 3, OW); d.fillTriangle(sx - 3, sy + 3, sx + 3, sy + 3, sx, sy - 3, OW); d.drawPixel(sx - 1, sy + 3, OB);
    }
    if (st.fx & LFX_ZZZ) {
        for (int i = 0; i < 3; i++) {
            int ph = (int)((t / 30 + i * 33) % 100);
            if (ph < 10) continue;
            int zx = 92 + ph / 3, zy = 50 - ph / 2;
            oText(d, zx, zy, "z", ph > 60 ? &FreeSansBold9pt7b : &Org_01);
        }
    }
    if (st.fx & LFX_VEIN) {
        int s = ((t / 220) % 2) ? 4 : 3, vx = 112, vy = 10;
        for (int q = 0; q < 4; q++) {
            int sx = (q & 1) ? 1 : -1, sy = (q & 2) ? 1 : -1;
            d.drawLine(vx + sx, vy + sy, vx + sx * (s + 1), vy + sy, OW); d.drawLine(vx + sx, vy + sy, vx + sx, vy + sy * (s + 1), OW);
        }
    }
    if (st.fx & LFX_EXCLAIM) {
        int j = ((t / 120) % 4 == 0) ? -2 : 0;
        d.fillRoundRect(112, 6 + j, 4, 14, 1, OW); d.fillRect(112, 23 + j, 4, 4, OW);
        d.fillRoundRect(119, 9 + j, 3, 11, 1, OW); d.fillRect(119, 23 + j, 3, 3, OW);
    }
    if (st.fx & LFX_QUESTION) oText(d, 108, 22 + (int)roundf(sinf(t / 260.0f) * 3), "?", &FreeSansBold9pt7b);
    if (st.fx & LFX_NOTES) {
        for (int i = 0; i < 3; i++) {
            int ph = (int)((t / 28 + i * 33) % 100);
            int nx = (i % 2) ? 108 + ph / 10 : 8 - ph / 12 + 4, ny = 52 - ph / 2;
            if (ph > 8 && ph < 92) oNote(d, nx, ny, i == 1);
        }
    }
    if (st.fx & LFX_HEARTS) {
        for (int i = 0; i < 3; i++) {
            int ph = (int)((t / 30 + i * 33) % 100);
            int hx = (i % 2) ? 112 + (int)(sinf(ph * 0.15f) * 3) : 14 + (int)(sinf(ph * 0.15f) * 3), hy = 60 - ph / 2;
            if (ph > 5 && ph < 95) oHeart(d, hx, hy, ph < 50 ? 3 : 2, OW);
        }
    }
}

// --------------------------------------------------------------- whole face
void drawAnimeFace(unsigned long t, EyeExpression expr, int lookOffset, bool blinking, bool drawMouth = true) {
    expr = faceResolve(expr);
    const LBStyle& st = LB_STYLES[expr];

    float rate = lbAnim.init ? 0.35f : 1.0f; lbAnim.init = true;
    lbAnim.lidO = oApproach(lbAnim.lidO, st.lidO, rate);
    lbAnim.lidI = oApproach(lbAnim.lidI, st.lidI, rate);
    lbAnim.lidB = oApproach(lbAnim.lidB, st.lidB, rate);
    lbAnim.pw   = oApproach(lbAnim.pw, st.pupW, rate);
    lbAnim.ph   = oApproach(lbAnim.ph, st.pupH, rate);
    lbAnim.grow = oApproach(lbAnim.grow, st.grow, rate);
    lbAnim.gx   = oApproach(lbAnim.gx, constrain(st.gx + lookOffset * 1.5f, -10.0f, 10.0f), rate * 0.7f);
    lbAnim.gy   = oApproach(lbAnim.gy, st.gy, rate * 0.7f);

    // blink: 0..1 with a quick close / slower open
    static unsigned long blinkStart = 0;
    if (blinking && blinkStart == 0) blinkStart = t;
    float blink = 0;
    if (blinkStart) {
        unsigned long b = t - blinkStart;
        blink = b < 60 ? b / 60.0f : (b < 100 ? 1 : (b < 190 ? 1 - (b - 100) / 90.0f : 0));
        if (b >= 190) blinkStart = 0;
    }
    if (st.eye != E_NORMAL && st.eye != E_STAR && st.eye != E_WINK) blink = 0;

    int bob = 0;
    if (st.fx & LFX_BOB) bob = (int)roundf(sinf(t * (expr == EYE_CHILL_NOD ? 0.005f : 0.015f)) * 3);
    if (inMP3Mode && !isAudioPaused) bob += (int)(lbBeat * 3);

    if (topReady) {
        topScreen.clearDisplay();
        lbDrawEye(topScreen, LB_EYE_LX, LB_EYE_Y + bob, false, st, blink, t);
        lbDrawEye(topScreen, LB_EYE_RX, LB_EYE_Y + bob, true,  st, blink, t);
        lbDrawBrows(topScreen, st, bob);
        topScreen.display();
    }
    if (botReady && drawMouth) {
        botScreen.clearDisplay();
        lbDrawMouth(botScreen, st.mouth, t < lbTalkUntil, t);
        lbDrawMouthFx(botScreen, st, t);
        botScreen.display();
    }
}
