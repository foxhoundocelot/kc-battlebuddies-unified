// ========================================================================================
// HANDHELD :: hh_ui.h
// Screens (320x240 landscape), drawn every frame into one full-screen buffer then pushed:
//   BUDDY   your buddy on a stage: HP / XP / stats / stance / items / trust
//   RADAR   sweep + list of everyone in range (signal strength = distance)
//   LOG     everything that happened, newest first
//   CMD     owner commands: stance, pet, repair, overclock, ping
//   MUSIC   play / pause / skip / volume - through your buddy's speaker (or a local amp later)
//   INFO    credits + device info
//   BATTLE  takes over while your buddy fights (tap any tab to leave)
// Immediate-mode touch: every button registers its box while drawing; a tap looks it up.
// ========================================================================================
#pragma once

// ---- palette (RGB565) ----
#define C_BG      0x0884    // deep space navy
#define C_BG2     0x10E7
#define C_PANEL   0x1129
#define C_LINE    0x2A31
#define C_CYAN    0x371F
#define C_MAG     0xF9F3
#define C_AMBER   0xFE07
#define C_GREEN   0x3F8A
#define C_RED     0xF8C5
#define C_TEXT    0xEF7D
#define C_DIM     0x7BF2
#define C_WHITE   0xFFFF
#define C_BLACK   0x0000
#define C_WILD    0x9FE0    // chartreuse: the WILD stance

// The stance buttons, in order (value = StanceType sent to the buddy)
static const uint8_t HH_STANCE_VAL[5] = { 0, 1, 2, 3, 6 };
static const char* const HH_STANCE_LBL[5] = { "AGGRO", "PASSIVE", "FRIEND", "PLAY", "WILD" };
static uint16_t hhStanceColor(uint8_t s) {
    switch (s) { case 0: return C_RED; case 1: return C_DIM; case 2: return C_GREEN; case 6: return C_WILD; default: return C_AMBER; }
}

enum HHScreen : uint8_t { SCR_BUDDY = 0, SCR_RADAR, SCR_LOG, SCR_CMD, SCR_MUSIC, SCR_INFO, SCR_COUNT, SCR_BATTLE = 10 };
static const char* const HH_TAB_NAMES[SCR_COUNT] = { "BUDDY", "RADAR", "LOG", "CMD", "MUSIC", "INFO" };

LGFX_Sprite canvas;
uint8_t hhScreen = SCR_BUDDY;
int hhLogScroll = 0;
float hhBatteryV = 0;
unsigned long hhFrame = 0;

// ---- touch buttons registered while drawing ----
enum : uint8_t { BTN_NONE = 0, BTN_TAB0 = 1, BTN_STANCE0 = 10, BTN_PET = 20, BTN_REPAIR, BTN_OVERCLOCK, BTN_PING, BTN_LOG_UP, BTN_LOG_DN,
                 BTN_MUS_PREV = 30, BTN_MUS_PLAY, BTN_MUS_NEXT, BTN_MUS_STOP, BTN_SPK_DN, BTN_SPK_UP, BTN_BUZ_DN, BTN_BUZ_UP, BTN_INFO, BTN_CAL, BTN_SFX_DN, BTN_SFX_UP,
                 BTN_MOVE0 = 50, BTN_BATTLE_AUTO = 56, BTN_BATTLE_MANUAL };
int16_t hhFocusWantId = -1;          // key navigation: put the highlight on this button next frame
struct HHBtn { int16_t x, y, w, h; uint8_t id; };
HHBtn hhBtns[40]; int hhBtnCount = 0;
static void hhAddBtn(int x, int y, int w, int h, uint8_t id) { if (hhBtnCount < 40) hhBtns[hhBtnCount++] = { (int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h, id }; }
uint8_t hhPressedBtn = BTN_NONE; unsigned long hhPressedAt = 0;

// ---- drawing helpers ----
static uint16_t hhBlend(uint16_t a, uint16_t b, float t) {
    int ar = a >> 11, ag = (a >> 5) & 63, ab = a & 31, br = b >> 11, bg = (b >> 5) & 63, bb = b & 31;
    return ((int)(ar + (br - ar) * t) << 11) | ((int)(ag + (bg - ag) * t) << 5) | (int)(ab + (bb - ab) * t);
}
static uint16_t hhHpColor(float f) { return f > 0.5f ? C_GREEN : f > 0.2f ? C_AMBER : C_RED; }

// Panel with cut corners (the Khaos look)
static void hhPanel(int x, int y, int w, int h, uint16_t border, uint16_t fill = C_PANEL, int cut = 6) {
    canvas.fillRect(x + cut, y, w - 2 * cut, h, fill);
    canvas.fillRect(x, y + cut, w, h - 2 * cut, fill);
    canvas.fillTriangle(x, y + cut, x + cut, y, x + cut, y + cut, fill);
    canvas.fillTriangle(x + w - 1, y + cut, x + w - 1 - cut, y, x + w - 1 - cut, y + cut, fill);
    canvas.fillTriangle(x, y + h - 1 - cut, x + cut, y + h - 1, x + cut, y + h - 1 - cut, fill);
    canvas.fillTriangle(x + w - 1, y + h - 1 - cut, x + w - 1 - cut, y + h - 1, x + w - 1 - cut, y + h - 1 - cut, fill);
    canvas.drawFastHLine(x + cut, y, w - 2 * cut, border); canvas.drawFastHLine(x + cut, y + h - 1, w - 2 * cut, border);
    canvas.drawFastVLine(x, y + cut, h - 2 * cut, border); canvas.drawFastVLine(x + w - 1, y + cut, h - 2 * cut, border);
    canvas.drawLine(x, y + cut, x + cut, y, border); canvas.drawLine(x + w - 1 - cut, y, x + w - 1, y + cut, border);
    canvas.drawLine(x, y + h - 1 - cut, x + cut, y + h - 1, border); canvas.drawLine(x + w - 1 - cut, y + h - 1, x + w - 1, y + h - 1 - cut, border);
}
static void hhText(const char* s, int x, int y, const lgfx::IFont* f, uint16_t col, textdatum_t d = top_left) {
    canvas.setFont(f); canvas.setTextColor(col); canvas.setTextDatum(d); canvas.drawString(s, x, y);
}
static void hhChip(const char* s, int x, int y, uint16_t col, bool filled = false) {
    canvas.setFont(&fonts::Font0);
    int w = canvas.textWidth(s) + 8;
    if (filled) canvas.fillRoundRect(x, y, w, 12, 3, col); else canvas.drawRoundRect(x, y, w, 12, 3, col);
    hhText(s, x + 4, y + 2, &fonts::Font0, filled ? C_BG : col);
}
static int hhChipW(const char* s) { canvas.setFont(&fonts::Font0); return canvas.textWidth(s) + 8; }
// Segmented bar: f 0..1
static void hhBar(int x, int y, int w, int h, float f, uint16_t col, int seg = 4) {
    f = f < 0 ? 0 : f > 1 ? 1 : f;
    canvas.drawRect(x, y, w, h, C_LINE);
    int fill = (int)((w - 4) * f + 0.5f);
    for (int i = 0; i < fill; i++) if ((i % seg) != seg - 1) canvas.drawFastVLine(x + 2 + i, y + 2, h - 4, col);
}
static void hhHeart(int cx, int cy, int r, uint16_t col) {
    canvas.fillCircle(cx - r + 1, cy - 1, r, col); canvas.fillCircle(cx + r - 1, cy - 1, r, col);
    canvas.fillTriangle(cx - 2 * r + 1, cy, cx + 2 * r - 1, cy, cx, cy + 2 * r - 1, col);
}
static void hhBolt(int x, int y, uint16_t col) {   // 8x12
    canvas.fillTriangle(x + 5, y, x, y + 7, x + 4, y + 7, col);
    canvas.fillTriangle(x + 3, y + 5, x + 8, y + 5, x + 2, y + 12, col);
}
static void hhPlus(int cx, int cy, int r, uint16_t col) { canvas.fillRect(cx - r, cy - r / 3, 2 * r + 1, r / 3 * 2 + 1, col); canvas.fillRect(cx - r / 3, cy - r, r / 3 * 2 + 1, 2 * r + 1, col); }
static void hhSignal(int x, int y, int8_t rssi, uint16_t col) {   // 4 bars, 13x10
    int lvl = rssi == 0 ? 0 : rssi > -55 ? 4 : rssi > -67 ? 3 : rssi > -78 ? 2 : 1;
    for (int i = 0; i < 4; i++) { int h = 3 + i * 2; if (i < lvl) canvas.fillRect(x + i * 3, y + 10 - h, 2, h, col); else canvas.drawFastHLine(x + i * 3, y + 9, 2, C_LINE); }
}
static void hhDiamond(int cx, int cy, int r, uint16_t col, bool fill = true) {
    if (fill) { canvas.fillTriangle(cx, cy - r, cx - r, cy, cx + r, cy, col); canvas.fillTriangle(cx, cy + r, cx - r, cy, cx + r, cy, col); }
    else { canvas.drawLine(cx, cy - r, cx + r, cy, col); canvas.drawLine(cx + r, cy, cx, cy + r, col); canvas.drawLine(cx, cy + r, cx - r, cy, col); canvas.drawLine(cx - r, cy, cx, cy - r, col); }
}

#define HH_TAB_Y (HH_H - 28)     // tab bar top
// Rounded screen corners (the watch): keep the top and bottom rows clear of them
#if HH_PORTRAIT
#define HH_CORNER_INSET 12
#else
#define HH_CORNER_INSET 0
#endif
#define HH_CX    (HH_W / 2)

// ---- background: navy with a faint dot grid ----
static void hhBackground() {
    canvas.fillScreen(C_BG);
    for (int y = 20; y < HH_TAB_Y - 2; y += 12) for (int x = 6; x < HH_W; x += 12) canvas.drawPixel(x, y, C_BG2);
}

// ---- status bar (y 0..15) ----
static void hhStatusBar(const char* title) {
    canvas.fillRect(0, 0, HH_W, 16, C_BG2);
    canvas.drawFastHLine(0, 16, HH_W, C_LINE);
    const int L = HH_CORNER_INSET;
    hhDiamond(L + 8, 8, 5, C_MAG); hhDiamond(L + 8, 8, 2, C_BG2);
    hhText("KC LINK", L + 17, 4, &fonts::Font0, C_CYAN);
    if (!HH_PORTRAIT) hhText(HH_OWNER, 64, 4, &fonts::Font0, C_DIM);
    hhText(title, HH_CX, 4, &fonts::Font0, C_TEXT, top_center);
    // right side: buddies in range, partner signal, battery
    int x = HH_W - 6 - HH_CORNER_INSET;
#if HH_HAS_BATTERY
    if (hhBatteryV > 2.5f) {
        float f = (hhBatteryV - 3.3f) / (4.15f - 3.3f); f = f < 0 ? 0 : f > 1 ? 1 : f;
        x -= 20; canvas.drawRect(x, 4, 17, 9, C_DIM); canvas.fillRect(x + 17, 6, 2, 5, C_DIM);
        canvas.fillRect(x + 2, 6, (int)(13 * f), 5, f < 0.2f ? C_RED : C_GREEN);
        x -= 4;
    }
#endif
    x -= 14; hhSignal(x, 3, hhPartnerOnline() ? hhBuddies[hhPartner].rssi : 0, hhPartnerOnline() ? C_CYAN : C_DIM);
    char n[8]; snprintf(n, sizeof(n), "%d", hhBuddyCount());
    x -= 5; hhText(n, x, 4, &fonts::Font0, C_TEXT, top_right);
    x -= 6 * strlen(n) + 6; canvas.drawCircle(x, 8, 3, C_DIM); canvas.drawPixel(x, 8, C_CYAN);
}

// ---- tab bar (bottom 28 px) ----
static void hhTabBar() {
    const int Y = HH_TAB_Y;
    canvas.fillRect(0, Y, HH_W, 28, C_BG2);
    canvas.drawFastHLine(0, Y, HH_W, C_LINE);
    const int TX = HH_CORNER_INSET * 2 / 3, TW = HH_W - 2 * TX;
    for (int i = 0; i < SCR_COUNT; i++) {
        int x = TX + i * TW / SCR_COUNT, w = TX + (i + 1) * TW / SCR_COUNT - x;
        bool on = (hhScreen == i);
        if (on) {
            canvas.fillRect(x + 2, Y + 3, w - 4, 22, C_CYAN);
            canvas.fillTriangle(x + 2, Y + 3, x + 7, Y + 3, x + 2, Y + 8, C_BG2);
            canvas.fillTriangle(x + w - 3, Y + 24, x + w - 8, Y + 24, x + w - 3, Y + 19, C_BG2);
        }
        canvas.setFont(&fonts::Font2);
        const lgfx::IFont* tf = HH_PORTRAIT ? (const lgfx::IFont*)&fonts::Font0 : (const lgfx::IFont*)&fonts::Font2;   // narrow tabs on the watch
        hhText(HH_TAB_NAMES[i], x + w / 2, Y + 10, tf, on ? C_BG : C_DIM, middle_center);
        bool dot = (i == SCR_CMD && hhCmd.active) || (i == SCR_BUDDY && hhBattle.active && hhScreen != SCR_BATTLE) ||
                   (i == SCR_MUSIC && hhPartner >= 0 && hhBuddies[hhPartner].musState == 1);
        uint16_t dc = i == SCR_BUDDY ? C_RED : i == SCR_MUSIC ? C_GREEN : C_AMBER;
        if (dot) canvas.fillCircle(x + w - 6, Y + 6, 2, (hhFrame / 6) & 1 ? dc : C_BG2);
        hhAddBtn(x, Y, w, 28, BTN_TAB0 + i);
    }
}

// ---- toast (bottom centre, above the tabs) ----
static void hhDrawToast(unsigned long now) {
    if (now >= hhToastUntil || !hhToast[0]) return;
    canvas.setFont(&fonts::Font2);
    int w = hhTextWE(hhToast, &fonts::Font2) + 24; if (w > HH_W - 10) w = HH_W - 10;
    unsigned long left = hhToastUntil - now;
    int y = (hhMyTurn.active ? 20 : HH_TAB_Y - 26) + (left < 200 ? (int)(200 - left) / 10 : 0);   // up top while the move menu is open
    hhPanel(HH_CX - w / 2, y, w, 22, hhToastColor, C_BG, 5);
    canvas.fillRect(HH_CX - w / 2 + 6, y + 7, 3, 8, hhToastColor);
    hhTextE(hhToast, HH_CX + 4, y + 11, &fonts::Font2, C_TEXT, middle_center, 0);
}

// ---- BUDDY screen ----
static void hhStage(int x, int y, int w, int h, uint16_t accent, unsigned long now) {
    // perspective floor grid under the buddy
    int horizon = y + h * 62 / 100, cx = x + w / 2;
    for (int i = 0; i < 5; i++) {
        int yy = horizon + (int)((h - (horizon - y)) * (i * i) / 16.0f);
        canvas.drawFastHLine(x + 4, yy, w - 8, hhBlend(C_BG, accent, 0.25f + i * 0.06f));
    }
    for (int i = -4; i <= 4; i++) canvas.drawLine(cx + i * 10, horizon, cx + i * 36, y + h - 1, hhBlend(C_BG, accent, 0.25f));
    canvas.fillRect(x + 4, horizon - 1, w - 8, 1, hhBlend(C_BG, accent, 0.5f));
    // pedestal glow
    int pulse = (int)(sinf(now * 0.003f) * 3);
    canvas.fillEllipse(cx, y + h - 22, 46 + pulse, 9, hhBlend(C_BG, accent, 0.35f));
    canvas.drawEllipse(cx, y + h - 22, 50 + pulse, 11, hhBlend(C_BG, accent, 0.6f));
}

static void hhDamagePop(const HHBuddy& b, int x, int y, unsigned long now) {
    if (!b.dmgAt || now - b.dmgAt > 1100) return;
    float k = (now - b.dmgAt) / 1100.0f;
    char t[8]; snprintf(t, sizeof(t), "-%d", b.lastDmg);
    int yy = y - (int)(k * 26);
    hhText(t, x + 1, yy + 1, &fonts::FreeSansBold12pt7b, C_BLACK, top_center);
    hhText(t, x, yy, &fonts::FreeSansBold12pt7b, k < 0.5f ? C_WHITE : C_RED, top_center);
}

static void hhSearching(unsigned long now, const char* line1, const char* line2) {
    int cx = 78, cy = 108;
    for (int r = 20; r <= 70; r += 25) canvas.drawCircle(cx, cy, r, C_LINE);
    float a = now * 0.003f;
    for (int i = 0; i < 14; i++) {
        float aa = a - i * 0.06f;
        canvas.drawLine(cx, cy, cx + (int)(cosf(aa) * 70), cy + (int)(sinf(aa) * 70), hhBlend(C_BG, C_CYAN, 1.0f - i / 14.0f));
    }
    canvas.fillCircle(cx, cy, 3, C_CYAN);
    hhTextE(line1, 160, 70, &fonts::FreeSansBold9pt7b, C_TEXT);
    hhText(line2, 160, 96, &fonts::Font2, C_DIM);
    char dots[5] = "    "; for (int i = 0; i < (int)((now / 400) % 4); i++) dots[i] = '.';
    hhText("Scanning channel 1", 160, 118, &fonts::Font2, C_CYAN);
    hhText(dots, 160 + canvas.textWidth("Scanning channel 1"), 118, &fonts::Font2, C_CYAN);
    hhText("Make sure your buddy's", 160, 150, &fonts::Font0, C_DIM);
    hhText("owner is " HH_OWNER " and it", 160, 162, &fonts::Font0, C_DIM);
    hhText("isn't DARK / OFFLINE.", 160, 174, &fonts::Font0, C_DIM);
}

static void hhScreenBuddy(unsigned long now) {
    if (hhPartner < 0) {
        hhSearching(now, "📡 SEARCHING...", strlen(HH_PARTNER_NAME) ? HH_PARTNER_NAME : "for your buddy");
        return;
    }
    const HHBuddy& b = hhBuddies[hhPartner];
    bool online = hhPartnerOnline();
    const HHSpriteSet* set = hhSpriteFor(b.name);
    uint16_t accent = set ? set->accent : C_MAG;

    // left: stage + sprite (128x128)
    hhStage(4, 20, 148, 188, accent, now);
    int bob = online && b.hp > 0 ? (int)(sinf(now * 0.004f) * 2) : 0;
    hhDrawBuddy(canvas, b, 14, 46 + bob, 128, now, !online, 0, b.inCombat ? 1 : 0);
    if (online && now < b.happyUntil) {
        for (int i = 0; i < 3; i++) {
            float t = fmodf(now * 0.0012f + i * 0.33f, 1.0f);
            hhHeart(30 + i * 45, 60 - (int)(t * 40), 4, hhBlend(C_MAG, C_BG, t));
        }
    }
    hhDamagePop(b, 78, 40, now);
    if (!online) { hhPanel(24, 98, 108, 24, C_AMBER, C_BG, 5); hhText("SIGNAL LOST", 78, 110, &fonts::Font2, C_AMBER, middle_center); }

    // right: info panel
    int x = 158, w = 156;
    canvas.setFont(&fonts::FreeSansBold12pt7b);
    hhText(b.name, x, 22, canvas.textWidth(b.name) <= w ? (const lgfx::IFont*)&fonts::FreeSansBold12pt7b : (const lgfx::IFont*)&fonts::FreeSansBold9pt7b, C_WHITE);
    char t[40];
    snprintf(t, sizeof(t), "LV %u", b.level);
    hhChip(t, x, 48, C_CYAN, true);
    int cx = x + hhChipW(t) + 4;
    hhChip(hhElementStr(b.element), cx, 48, accent == C_MAG ? C_MAG : C_CYAN);
    cx += hhChipW(hhElementStr(b.element)) + 4;
    const char* mode = hhModeStr(b);
    hhChip(mode, cx, 48, b.inCombat ? C_RED : b.mode == 0 ? C_GREEN : C_AMBER, b.inCombat);

    // HP
    float hpf = b.maxHp ? (float)b.hp / b.maxHp : 0;
    hhText("HP", x, 68, &fonts::Font0, C_DIM);
    snprintf(t, sizeof(t), "%d/%d", b.hp, b.maxHp);
    hhText(t, x + w, 68, &fonts::Font0, C_TEXT, top_right);
    hhBar(x, 77, w, 12, hpf, hhHpColor(hpf));
    // XP
    uint32_t need = hhXpForNext(b.level);
    hhText("XP", x, 93, &fonts::Font0, C_DIM);
    snprintf(t, sizeof(t), "%lu/%lu", (unsigned long)b.xp, (unsigned long)need);
    hhText(t, x + w, 93, &fonts::Font0, C_TEXT, top_right);
    hhBar(x, 102, w, 8, need ? (float)b.xp / need : 0, C_CYAN, 3);

    // stats
    const char* SL[3] = { "ATK", "DEF", "SPD" }; uint16_t SV[3] = { b.atk, b.def, b.spd };
    for (int i = 0; i < 3; i++) {
        int bx = x + i * 53;
        hhPanel(bx, 116, 50, 30, C_LINE, C_PANEL, 4);
        hhText(SL[i], bx + 25, 120, &fonts::Font0, C_DIM, top_center);
        snprintf(t, sizeof(t), "%u", SV[i]);
        hhText(t, bx + 25, 130, &fonts::Font2, C_WHITE, top_center);
    }
    // stance + trust
    hhText("STANCE", x, 152, &fonts::Font0, C_DIM);
    hhChip(hhStanceStr(b.stance), x + 42, 150, hhStanceColor(b.stance), true);
    if (b.hasExtras) {
        hhText("TRUST", x, 170, &fonts::Font0, C_DIM);
        for (int i = 0; i < 5; i++) hhHeart(x + 50 + i * 13, 172, 3, b.trust >= (i + 1) * 20 ? C_MAG : (b.trust > i * 20 ? hhBlend(C_LINE, C_MAG, 0.5f) : C_LINE));
        // items
        hhPlus(x + 6, 191, 4, C_GREEN);
        snprintf(t, sizeof(t), "x%u", b.heal); hhText(t, x + 14, 187, &fonts::Font0, C_TEXT);
        hhBolt(x + 44, 185, C_AMBER);
        snprintf(t, sizeof(t), "x%u", b.oc); hhText(t, x + 55, 187, &fonts::Font0, C_TEXT);
        hhSignal(x + 90, 184, b.rssi, C_CYAN);
        snprintf(t, sizeof(t), "%ddB", b.rssi); hhText(t, x + 106, 187, &fonts::Font0, C_DIM);
    }
    // last event ticker
    const HHLogLine* l = hhLogAt(0);
    if (l) {
        canvas.fillRect(0, 200, 320, 12, C_BG2);
        canvas.fillRect(0, 200, 3, 12, l->color);
        hhTextE(l->text, 7, 202, &fonts::Font0, l->color, top_left, 310);
    }
}

// ---- RADAR screen ----
static uint32_t hhHash(const char* s) { uint32_t h = 2166136261u; while (*s) { h ^= (uint8_t)*s++; h *= 16777619u; } return h; }

static void hhScreenRadar(unsigned long now) {
    const int cx = 92, cy = 112, R = 86;
    canvas.fillCircle(cx, cy, R, 0x0063);
    for (int r = R / 3; r <= R; r += R / 3) canvas.drawCircle(cx, cy, r, C_LINE);
    canvas.drawFastHLine(cx - R, cy, 2 * R, C_LINE); canvas.drawFastVLine(cx, cy - R, 2 * R, C_LINE);
    float sweep = fmodf(now * 0.0025f, 6.28318f);
    for (int i = 0; i < 18; i++) {
        float a = sweep - i * 0.045f;
        canvas.drawLine(cx, cy, cx + (int)(cosf(a) * R), cy + (int)(sinf(a) * R), hhBlend(0x0063, C_GREEN, (1.0f - i / 18.0f) * 0.8f));
    }
    hhText("-30", cx + 3, cy - R / 3 + 1, &fonts::TomThumb, C_DIM);
    hhText("-95dB", cx + 3, cy - R + 2, &fonts::TomThumb, C_DIM);
    // blips
    for (int i = 0; i < HH_MAX_BUDDIES; i++) {
        const HHBuddy& b = hhBuddies[i];
        if (!b.used) continue;
        float d = b.rssi ? (-(float)b.rssi - 30) / 65.0f : 0.8f; d = d < 0.12f ? 0.12f : d > 0.95f ? 0.95f : d;
        float a = (hhHash(b.id) % 628) / 100.0f;
        int bx = cx + (int)(cosf(a) * d * R), by = cy + (int)(sinf(a) * d * R);
        float since = fmodf(sweep - a + 12.566f, 6.28318f);      // how long since the sweep passed
        float glow = since < 1.5f ? 1.0f - since / 1.5f : 0;
        uint16_t col = (i == hhPartner) ? C_CYAN : hhIsMine(b) ? C_GREEN : C_MAG;
        if (glow > 0) canvas.drawCircle(bx, by, 5 + (int)(glow * 4), hhBlend(0x0063, col, glow));
        canvas.fillCircle(bx, by, 3, col);
        hhText(b.name, bx + 6, by - 3, &fonts::TomThumb, hhBlend(C_DIM, col, glow));
    }
    canvas.fillCircle(cx, cy, 3, C_WHITE);

    // list (right)
    int x = 186, y = 20, n = 0;
    hhText("IN RANGE", x, y, &fonts::Font0, C_DIM);
    char t[32]; snprintf(t, sizeof(t), "%d", hhBuddyCount()); hhText(t, 316, y, &fonts::Font0, C_TEXT, top_right);
    y += 11;
    for (int i = 0; i < HH_MAX_BUDDIES && n < 4; i++) {
        const HHBuddy& b = hhBuddies[i];
        if (!b.used) continue;
        bool mine = hhIsMine(b);
        uint16_t col = (i == hhPartner) ? C_CYAN : mine ? C_GREEN : C_MAG;
        hhPanel(x, y, 130, 43, col, C_PANEL, 5);
        hhDrawBuddy(canvas, b, x + 3, y + 5, 32, now, now - b.lastSeen > 7000);
        hhText(b.name, x + 38, y + 4, &fonts::Font2, C_WHITE);
        snprintf(t, sizeof(t), "LV%u %s", b.level, mine ? "MINE" : b.owner);
        hhText(t, x + 38, y + 20, &fonts::Font0, col);
        float f = b.maxHp ? (float)b.hp / b.maxHp : 0;
        hhBar(x + 38, y + 31, 64, 7, f, hhHpColor(f), 3);
        hhSignal(x + 108, y + 29, b.rssi, col);
        y += 46; n++;
    }
    if (n == 0) hhText("nobody yet...", x + 4, y + 6, &fonts::Font2, C_DIM);
}

// ---- LOG screen ----
static void hhScreenLog(unsigned long now) {
    const int rowH = 13, y0 = 22, rows = (HH_TAB_Y - y0) / rowH;
    if (hhLogScroll > hhLogCount - rows) hhLogScroll = max(0, hhLogCount - rows);
    for (int r = 0; r < rows; r++) {
        const HHLogLine* l = hhLogAt(r + hhLogScroll);
        if (!l) break;
        int y = y0 + r * rowH;
        if (r & 1) canvas.fillRect(0, y - 2, HH_W, rowH, C_BG2);
        canvas.fillRect(4, y + 1, 3, 7, l->color);
        hhTextE(l->text, 12, y, &fonts::Font0, r == 0 && hhLogScroll == 0 ? C_WHITE : l->color, top_left, HH_W - 44);
        char t[10]; unsigned long ago = (now - l->t) / 1000;
        if (ago < 60) snprintf(t, sizeof(t), "%lus", ago); else if (ago < 3600) snprintf(t, sizeof(t), "%lum", ago / 60); else snprintf(t, sizeof(t), "%luh", ago / 3600);
        hhText(t, HH_W - 6, y, &fonts::Font0, C_DIM, top_right);
    }
    if (hhLogCount == 0) hhText(HH_PORTRAIT ? "Nothing yet." : "Nothing yet - events show up here.", HH_CX, 100, &fonts::Font2, C_DIM, top_center);
    // scroll zones: top half = newer, bottom half = older
    const int half = (HH_TAB_Y - 17) / 2;
    hhAddBtn(0, 17, HH_W, half, BTN_LOG_UP); hhAddBtn(0, 17 + half, HH_W, half, BTN_LOG_DN);
    if (hhLogScroll > 0) { canvas.fillTriangle(HH_W - 20, HH_TAB_Y - 8, HH_W - 12, HH_TAB_Y - 8, HH_W - 16, HH_TAB_Y - 13, C_CYAN); }
}

// ---- CMD screen ----
static void hhBigButton(int x, int y, int w, int h, uint8_t id, const char* label, const char* sub, uint16_t col, int icon, bool enabled) {
    bool pressed = hhPressedBtn == id && millis() - hhPressedAt < 180;
    bool busy = hhCmd.active && ((id == BTN_PET && hhCmd.cmd == KC_CMD_PET) || (id == BTN_REPAIR && hhCmd.cmd == KC_CMD_ITEM && hhCmd.arg == 1) ||
                                 (id == BTN_OVERCLOCK && hhCmd.cmd == KC_CMD_ITEM && hhCmd.arg == 2) || (id == BTN_PING && hhCmd.cmd == KC_CMD_WILD));
    uint16_t c = enabled ? col : C_LINE;
    hhPanel(x, y, w, h, c, pressed ? hhBlend(C_PANEL, c, 0.5f) : C_PANEL, 8);
    int ix = x + 24, iy = y + h / 2;
    if (icon == 0) hhHeart(ix, iy - 2, 6, c);
    else if (icon == 1) hhPlus(ix, iy, 8, c);
    else if (icon == 2) { hhBolt(ix - 6, iy - 10, c); hhBolt(ix - 1, iy - 4, c); }
    else {                                                    // footprints (EXPLORE)
        canvas.fillEllipse(ix - 5, iy + 4, 3, 5, c); canvas.fillCircle(ix - 5, iy - 3, 2, c);
        canvas.fillEllipse(ix + 5, iy - 3, 3, 5, c); canvas.fillCircle(ix + 5, iy - 10, 2, c);
    }
    hhText(label, x + 44, y + h / 2 - 9, &fonts::FreeSansBold9pt7b, enabled ? C_WHITE : C_DIM);
    hhText(sub, x + 44, y + h / 2 + 8, &fonts::Font0, enabled ? c : C_DIM);
    if (busy) { float a = millis() * 0.012f; for (int i = 0; i < 3; i++) canvas.fillCircle(x + w - 16 + (int)(cosf(a + i * 2.1f) * 6), y + 12 + (int)(sinf(a + i * 2.1f) * 6), 2, C_AMBER); }
    if (enabled) hhAddBtn(x, y, w, h, id);
}

// BATTLES: [ AUTO | MANUAL ] - who picks the moves in a fight (core/manual_battle.h)
static void hhBattleToggle(int x, int y, int w, int h, bool ok, const HHBuddy* b, unsigned long now) {
    hhText("BATTLES", x, y + h / 2 - 4, &fonts::Font0, ok ? C_TEXT : C_DIM);
    int sx = x + 50, sw = (w - 50) / 2;
    bool manual = b && b->manualCtl;
    for (int k = 0; k < 2; k++) {
        bool cur = (k == 1) == manual;
        uint16_t c = !ok ? C_LINE : k ? C_MAG : C_CYAN;
        uint8_t id = k ? BTN_BATTLE_MANUAL : BTN_BATTLE_AUTO;
        bool pressed = hhPressedBtn == id && now - hhPressedAt < 180;
        hhPanel(sx + k * sw, y, sw - 2, h, c, cur ? c : pressed ? hhBlend(C_PANEL, c, 0.4f) : C_PANEL, 4);
        hhTextE(k ? "🎮 MANUAL" : "🤖 AUTO", sx + k * sw + sw / 2, y + h / 2, &fonts::Font2, cur ? C_BG : ok ? C_WHITE : C_DIM, middle_center);
        if (ok && !cur) hhAddBtn(sx + k * sw, y, sw - 2, h, id);
    }
}

// EXPLORE (was PING): look for a wild creature. Sub-line: steps until one finds you.
static const char* hhExploreSub(char* t, size_t n, const HHBuddy* b) {
    if (b && b->inCombat) return "busy fighting";
    if (b && b->mode != 0) return "resting first";
    if (b && b->stance == 1) return "passive: won't explore";
#if HH_HAS_IMU
    if (hhImuOk && b && b->stance == 6) { snprintf(t, n, "wild in %d steps", max(0, (int)hhStepsTarget - (int)hhStepsSinceWild)); return t; }
#endif
    return "find a wild creature";
}

static void hhScreenCmd(unsigned long now) {
    bool ok = hhPartnerOnline();
    const HHBuddy* b = hhPartner >= 0 ? &hhBuddies[hhPartner] : nullptr;
    char t[40];
    snprintf(t, sizeof(t), "ORDERS FOR %s", b ? b->name : "...");
    hhText(t, 8, 22, &fonts::Font0, ok ? C_CYAN : C_DIM);
    if (!ok) hhText(hhPartner < 0 ? "not linked" : "out of range", 312, 22, &fonts::Font0, C_AMBER, top_right);

    // stance row
    for (int i = 0; i < 5; i++) {
        int x = 6 + i * 62, y = 33;
        bool cur = b && b->stance == HH_STANCE_VAL[i];
        bool pressed = hhPressedBtn == BTN_STANCE0 + i && now - hhPressedAt < 180;
        uint16_t c = ok ? hhStanceColor(HH_STANCE_VAL[i]) : C_LINE;
        hhPanel(x, y, 58, 26, c, cur ? c : pressed ? hhBlend(C_PANEL, c, 0.4f) : C_PANEL, 5);
        hhText(HH_STANCE_LBL[i], x + 29, y + 13, &fonts::Font2, cur ? C_BG : ok ? C_WHITE : C_DIM, middle_center);
        if (ok && !cur) hhAddBtn(x, y, 58, 26, BTN_STANCE0 + i);
    }
    // action grid
    bool canPet = ok && b && !b->inCombat && b->mode != 3;
    hhBigButton(6, 64, 152, 52, BTN_PET, "PET", b && b->mode == 3 ? "tired - rest first" : b && b->inCombat ? "busy fighting" : "+trust, play", C_MAG, 0, canPet);
    snprintf(t, sizeof(t), b && b->hasExtras ? "+25 HP  (x%u left)" : "+25 HP", b ? b->heal : 0);
    hhBigButton(162, 64, 152, 52, BTN_REPAIR, "REPAIR", t, C_GREEN, 1, ok && (!b->hasExtras || b->heal > 0));
    snprintf(t, sizeof(t), b && b->hasExtras ? "+ATK  (x%u left)" : "+ATK boost", b ? b->oc : 0);
    hhBigButton(6, 120, 152, 52, BTN_OVERCLOCK, "BOOST", t, C_AMBER, 2, ok && (!b->hasExtras || b->oc > 0));
    hhBigButton(162, 120, 152, 52, BTN_PING, "EXPLORE", hhExploreSub(t, sizeof(t), b), C_GREEN, 3, ok && b && !b->inCombat && b->mode == 0);
    hhBattleToggle(6, 178, 308, 28, ok, b, now);
}


// ---- MUSIC screen ----
static void hhIcon(int kind, int cx, int cy, uint16_t c) {   // 0 prev 1 play 2 pause 3 next 4 stop 5 minus 6 plus
    switch (kind) {
        case 0: canvas.fillRect(cx - 9, cy - 7, 3, 15, c); canvas.fillTriangle(cx + 7, cy - 7, cx + 7, cy + 7, cx - 5, cy, c); break;
        case 1: canvas.fillTriangle(cx - 6, cy - 10, cx - 6, cy + 10, cx + 11, cy, c); break;
        case 2: canvas.fillRect(cx - 8, cy - 9, 6, 19, c); canvas.fillRect(cx + 3, cy - 9, 6, 19, c); break;
        case 3: canvas.fillRect(cx + 7, cy - 7, 3, 15, c); canvas.fillTriangle(cx - 7, cy - 7, cx - 7, cy + 7, cx + 5, cy, c); break;
        case 4: canvas.fillRect(cx - 7, cy - 7, 15, 15, c); break;
        case 5: canvas.fillRect(cx - 6, cy - 1, 13, 3, c); break;
        case 6: canvas.fillRect(cx - 6, cy - 1, 13, 3, c); canvas.fillRect(cx - 1, cy - 6, 3, 13, c); break;
    }
}
static void hhMusBtn(int x, int y, int w, int h, uint8_t id, int icon, uint16_t col, bool enabled, bool big = false) {
    bool pressed = hhPressedBtn == id && millis() - hhPressedAt < 180;
    uint16_t c = enabled ? col : C_LINE;
    hhPanel(x, y, w, h, c, pressed ? hhBlend(C_PANEL, c, 0.5f) : big ? hhBlend(C_PANEL, c, 0.18f) : C_PANEL, 5);
    hhIcon(icon, x + w / 2, y + h / 2, enabled ? (big ? C_WHITE : c) : C_DIM);
    if (enabled) hhAddBtn(x, y, w, h, id);
}
static void hhTimeStr(char* out, size_t n, uint32_t sec) { snprintf(out, n, "%lu:%02lu", (unsigned long)(sec / 60), (unsigned long)(sec % 60)); }

// Cassette with turning reels (it's a Khaos handheld: tapes, not streams)
static void hhCassette(int x, int y, bool spinning, float progress, unsigned long now, uint16_t accent) {
    canvas.fillRoundRect(x, y, 146, 88, 6, 0x2104); canvas.drawRoundRect(x, y, 146, 88, 6, C_LINE);
    canvas.fillRoundRect(x + 8, y + 7, 130, 46, 4, hhBlend(0x2104, accent, 0.35f));   // label
    canvas.fillRect(x + 8, y + 14, 130, 3, accent); canvas.fillRect(x + 8, y + 19, 130, 2, C_MAG);
    canvas.fillRoundRect(x + 28, y + 24, 90, 26, 12, 0x10A2);                           // window
    float a = spinning ? now * 0.006f : 0;
    for (int r = 0; r < 2; r++) {
        int cx = x + 46 + r * 54, cy = y + 37;
        int tape = r == 0 ? (int)(11 - 6 * progress) : (int)(5 + 6 * progress);          // tape moves reel to reel
        canvas.fillCircle(cx, cy, tape, 0x4208);
        canvas.fillCircle(cx, cy, 5, C_TEXT); canvas.fillCircle(cx, cy, 2, 0x10A2);
        for (int k = 0; k < 3; k++) { float aa = a + k * 2.094f; canvas.drawLine(cx, cy, cx + (int)(cosf(aa) * 5), cy + (int)(sinf(aa) * 5), 0x10A2); }
    }
    canvas.fillRect(x + 40, y + 62, 66, 18, 0x18C3);                                     // tape head area
    for (int i = 0; i < 4; i++) canvas.fillCircle(x + 50 + i * 15, y + 71, 2, C_LINE);
    hhText("KC", x + 12, y + 26, &fonts::Font0, C_TEXT);
    hhText("C-90", x + 120, y + 26, &fonts::TomThumb, C_TEXT);
}

static void hhScreenMusic(unsigned long now) {
    const HHBuddy* b = hhPartner >= 0 ? &hhBuddies[hhPartner] : nullptr;
    bool online = hhPartnerOnline();
    char t[64];
    // request a status refresh when the page is open and the info is stale
    static unsigned long lastAsk = 0;
    if (online && !hhCmd.active && (!b->hasMusic || now - b->musAt > 20000) && now - lastAsk > 8000) { lastAsk = now; hhSendCommand(KC_CMD_MUSIC, 0, "Music status", true); }

    bool canPlay = online && b->hasMusic;
    uint8_t st = b && b->hasMusic ? b->musState : 0;
    uint32_t pos = b ? hhMusicPos(*b) : 0, dur = b ? b->musDur : 0;
    float prog = dur ? (float)pos / dur : 0;
    const HHSpriteSet* set = b ? hhSpriteFor(b->name) : nullptr;
    uint16_t accent = set ? set->accent : C_CYAN;

    hhCassette(6, 22, st == 1, prog, now, accent);
    // now playing (right)
    int x = 160, w = 154;
    snprintf(t, sizeof(t), HH_LOCAL_AUDIO ? "ON THIS HANDHELD" : "PLAYING ON %s", b ? b->name : "...");
    for (char* c = t; *c; c++) *c = toupper(*c);
    hhText(t, x, 22, &fonts::Font0, C_DIM);
    const char* name = !b ? "Not linked" : !online ? "Signal lost" : !b->hasMusic ? "Asking..." : st == 0 ? "Stopped" : b->musTrack;
    // marquee for long names
    canvas.setFont(&fonts::FreeSansBold9pt7b);
    int tw = canvas.textWidth(name);
    canvas.setClipRect(x, 34, w, 22);
    int off = tw > w ? (int)((now / 30) % (tw + 40)) : 0;
    hhText(name, x - off, 36, &fonts::FreeSansBold9pt7b, st ? C_WHITE : C_DIM);
    if (tw > w) hhText(name, x - off + tw + 40, 36, &fonts::FreeSansBold9pt7b, C_WHITE);
    canvas.clearClipRect();
    if (b && b->hasMusic) {
        snprintf(t, sizeof(t), "TRACK %u / %u", b->musIdx, b->musTotal);
        hhChip(t, x, 60, accent == C_MAG ? C_MAG : C_CYAN);
        hhChip(st == 1 ? "PLAYING" : st == 2 ? "PAUSED" : "STOPPED", x + hhChipW(t) + 4, 60, st == 1 ? C_GREEN : st == 2 ? C_AMBER : C_DIM, st == 1);
    }
    // progress
    hhBar(x, 78, w, 8, prog, accent == C_MAG ? C_MAG : C_CYAN, 2);
    char a1[10], a2[10]; hhTimeStr(a1, sizeof(a1), pos); if (dur) hhTimeStr(a2, sizeof(a2), dur); else strcpy(a2, "--:--");
    hhText(a1, x, 90, &fonts::Font0, C_TEXT); hhText(a2, x + w, 90, &fonts::Font0, C_DIM, top_right);
    // spectrum (fake, but it dances to the beat of playing)
    for (int i = 0; i < 19; i++) {
        float lv = st == 1 ? (sinf(now * 0.011f + i * 0.9f) * 0.5f + 0.5f) * (sinf(now * 0.0047f + i * 0.37f) * 0.35f + 0.65f) : 0.08f;
        int h = 2 + (int)(lv * 10);
        canvas.fillRect(x + i * 8, 112 - h, 6, h, i > 14 ? C_MAG : i > 9 ? C_AMBER : C_GREEN);
    }

    // transport
    int y = 118;
    hhMusBtn(6, y, 64, 40, BTN_MUS_PREV, 0, C_CYAN, canPlay);
    hhMusBtn(74, y, 104, 40, BTN_MUS_PLAY, st == 1 ? 2 : 1, C_GREEN, online, true);
    hhMusBtn(182, y, 64, 40, BTN_MUS_NEXT, 3, C_CYAN, canPlay);
    hhMusBtn(250, y, 64, 40, BTN_MUS_STOP, 4, C_RED, canPlay && st != 0);

    // volumes
    y = 166;
    for (int k = 0; k < 2; k++) {
        int bx = 6 + k * 156;
        bool spk = k == 0;
        uint8_t v = b ? (spk ? b->spkVol : b->buzVol) : 0, mx = spk ? 21 : 10;
        hhText(spk ? "SPEAKER" : "BUZZER", bx, y, &fonts::Font0, C_DIM);
        snprintf(t, sizeof(t), "%u/%u", v, mx); hhText(t, bx + 152, y, &fonts::Font0, C_TEXT, top_right);
        hhMusBtn(bx, y + 10, 28, 24, spk ? BTN_SPK_DN : BTN_BUZ_DN, 5, C_CYAN, canPlay && v > 0);
        hhMusBtn(bx + 124, y + 10, 28, 24, spk ? BTN_SPK_UP : BTN_BUZ_UP, 6, C_CYAN, canPlay && v < mx);
        hhBar(bx + 32, y + 14, 88, 16, (float)v / mx, spk ? C_GREEN : C_AMBER, spk ? 4 : 8);
    }
    if (!online) { hhPanel(70, 92, 180, 26, C_AMBER, C_BG, 5); hhText(hhPartner < 0 ? "No buddy linked" : "Buddy out of range", 160, 105, &fonts::Font2, C_AMBER, middle_center); }
}

// ---- INFO screen: rolling credits + device info ----
struct HHCredit { uint8_t kind; const char* text; };      // 0 heading 1 name 2 small 3 gap 4 logo
static const HHCredit HH_CREDITS[] = {
    { 4, "" }, { 1, "KC BATTLE BUDDIES" }, { 2, "a Khaos Continuum game" }, { 3, "" },
    { 0, "👑 CREATED BY" }, { 1, "foxhoundocelot" }, { 2, "Battle Buddies + KC TCG" }, { 3, "" },
    { 0, "👾 THE BUDDIES" }, { 1, "🎮 Gamma Game" }, { 2, "retro console, cart slinger" }, { 1, "🎵 Lil Boom" }, { 2, "boombox with a short fuse" }, { 1, "📼 HI-FI HERO" }, { 2, "haunted tape deck" }, { 3, "" },
    { 0, "💾 FIRMWARE" }, { 1, "Unified Buddy Core " KC_CORE_VERSION }, { 2, "one codebase, swappable profiles" }, { 1, "KC Link handheld" }, { 2, "ESP-NOW channel 1, owner " HH_OWNER }, { 3, "" },
    { 0, "🛠 HARDWARE" }, { 1, "Waveshare ESP32-S3-Touch-LCD-2" }, { 1, "ESP32-S3 N16R8 buddies" }, { 2, "ST7920 + SSD1306, MAX98357" }, { 3, "" },
    { 0, "⚙ BUILT WITH" }, { 1, "LovyanGFX" }, { 2, "lovyan03" }, { 1, "ESP32-audioI2S" }, { 2, "schreibfaul1" }, { 1, "U8g2" }, { 2, "olikraus" }, { 1, "Adafruit GFX + SSD1306" }, { 2, "Adafruit" }, { 1, "Arduino-ESP32 + PlatformIO" }, { 3, "" },
    { 0, "🤖 DEV ASSIST" }, { 1, "Gemini + Claude" }, { 3, "" },
    { 0, "💖 THANKS FOR PLAYING 💖" }, { 2, "tap to pause" }, { 3, "" }, { 3, "" },
};
static const int HH_CREDIT_COUNT = sizeof(HH_CREDITS) / sizeof(HH_CREDITS[0]);
bool hhCreditsPaused = false;
static int hhCreditH(uint8_t k) { return k == 4 ? 46 : k == 0 ? 16 : k == 1 ? 18 : k == 2 ? 13 : 10; }

static void hhScreenInfo(unsigned long now) {
    // credits column in the middle, the buddies dancing either side
    const int top = 20, bot = 172, cx = 160;
    static unsigned long scrollMs = 0, lastNow = 0;
    if (!hhCreditsPaused && lastNow) scrollMs += now - lastNow;
    lastNow = now;
    int total = 0; for (int i = 0; i < HH_CREDIT_COUNT; i++) total += hhCreditH(HH_CREDITS[i].kind);
    int scroll = (int)(scrollMs / 40) % (total + (bot - top));
    canvas.setClipRect(70, top, 180, bot - top);
    int y = bot - scroll;
    for (int i = 0; i < HH_CREDIT_COUNT; i++) {
        const HHCredit& c = HH_CREDITS[i];
        int h = hhCreditH(c.kind);
        if (y + h > top && y < bot) {
            if (c.kind == 4) { hhDiamond(cx, y + 20, 18, C_MAG); hhDiamond(cx, y + 20, 12, C_BG); hhDiamond(cx, y + 20, 6, C_CYAN); hhDiamond(cx, y + 20, 22, C_LINE, false); }
            else if (c.kind == 0) hhTextE(c.text, cx, y + 3, &fonts::Font0, C_MAG, top_center);
            else if (c.kind == 1) hhTextE(c.text, cx, y + 1, &fonts::Font2, C_WHITE, top_center);
            else if (c.kind == 2) hhTextE(c.text, cx, y + 1, &fonts::Font0, C_DIM, top_center);
        }
        y += h;
    }
    canvas.clearClipRect();
    canvas.drawFastHLine(70, top, 180, C_LINE); canvas.drawFastHLine(70, bot, 180, C_LINE);
    // dancing buddies
    static HHBuddy g = {}, l = {};
    strlcpy(g.name, "Gamma Game", sizeof(g.name)); strlcpy(l.name, "Lil Boom", sizeof(l.name));
    g.maxHp = l.maxHp = 1; g.hp = l.hp = 1;
    g.happyUntil = l.happyUntil = ((now / 3000) % 2) ? now + 1000 : 0;
    hhDrawBuddy(canvas, g, 2, 96, 64, now, false, +1, ((now / 3000) % 3 == 2) ? 2 : 0);
    hhDrawBuddy(canvas, l, 254, 96, 64, now + 700, false, -1, ((now / 3000) % 3 == 1) ? 2 : 0);
    if (hhCreditsPaused) hhText("PAUSED", cx, bot - 12, &fonts::Font0, C_AMBER, top_center);
    hhAddBtn(0, 17, 320, bot - 17, BTN_INFO);
    // touch calibration button (top-right)
    hhPanel(250, 20, 66, 18, C_LINE, C_PANEL, 4); hhText("TOUCH CAL", 283, 29, &fonts::Font0, C_DIM, middle_center);
    hhAddBtn(244, 17, 76, 26, BTN_CAL);
    // device info strip
    char t[64];
    canvas.fillRect(0, 176, 320, 35, C_BG2); canvas.drawFastHLine(0, 176, 320, C_LINE);
    snprintf(t, sizeof(t), "%s  |  owner %s  |  core %s", HH_DEVICE_NAME, HH_OWNER, KC_CORE_VERSION);
    hhText(t, 6, 180, &fonts::Font0, C_CYAN);
    unsigned long up = now / 1000;
    snprintf(t, sizeof(t), "up %luh%02lum  |  packets %lu  |  buddies %d  |  touch %lu", up / 3600, (up / 60) % 60, hhPacketsSeen, hhBuddyCount(), hhTouchHits);
    hhText(t, 6, 191, &fonts::Font0, C_DIM);
    snprintf(t, sizeof(t), "built " __DATE__ "  |  " HH_BOARD_NAME);
    hhText(t, 6, 201, &fonts::Font0, C_DIM);
}

// ---- BATTLE screen ----
static void hhHpBox(const HHBuddy& b, int x, int y, bool mine, unsigned long now) {
    hhPanel(x, y, 150, 40, mine ? C_CYAN : C_MAG, C_PANEL, 6);
    hhText(b.name, x + 8, y + 4, &fonts::Font2, C_WHITE);
    char t[16]; snprintf(t, sizeof(t), "LV%u", b.level);
    hhText(t, x + 142, y + 6, &fonts::Font0, mine ? C_CYAN : C_MAG, top_right);
    float f = b.maxHp ? (float)b.hp / b.maxHp : 0;
    hhBar(x + 8, y + 22, 100, 10, f, hhHpColor(f), 3);
    snprintf(t, sizeof(t), "%d", b.hp);
    hhText(t, x + 142, y + 23, &fonts::Font0, C_TEXT, top_right);
    if (b.status) {
        static const char* const SN[] = { "", "BRN", "FRZ", "PAR", "DRN", "SLP" };
        if (b.status < 6) hhChip(SN[b.status], x + 90, y + 4, C_AMBER, true);
    }
}

// ---- battle effects: a universal attack-animation library ----
// Every move gets an animation from its NAME (keywords) or, failing that, its ELEMENT,
// so any buddy - even one this handheld has no sprite for - gets proper attack effects.
// Timeline (ms from the attack packet): 0-300 wind-up | 300-620 travel / telegraph |
// 620 hit (defender flinches, screen shakes) | 620-1040 impact effect.
enum HHFx : uint8_t { FX_ORB, FX_SLAM, FX_BITE, FX_BOLT, FX_SOUND, FX_GLITCH, FX_DROP, FX_FIRE, FX_WATER, FX_LEAF,
                      FX_SPORE, FX_ICE, FX_SWARM, FX_GUST, FX_GEAR, FX_BEAM, FX_VOID, FX_COUNT };
struct HHFxKey { const char* word; HHFx fx; };
static const HHFxKey HH_FX_KEYS[] = {
    { "Glitch", FX_GLITCH }, { "Kill_Screen", FX_GLITCH }, { "Insert_Coin", FX_GLITCH }, { "Pixel", FX_GLITCH }, { "Hack", FX_GLITCH },
    { "Invader", FX_DROP }, { "Drop", FX_DROP }, { "Pin", FX_DROP }, { "Meteor", FX_DROP },
    { "Sonic", FX_SOUND }, { "Bass", FX_SOUND }, { "Howl", FX_SOUND }, { "Boom", FX_SOUND }, { "Bark", FX_BOLT },
    { "Static", FX_BOLT }, { "Bolt", FX_BOLT }, { "Volt", FX_BOLT }, { "Shock", FX_BOLT }, { "Thunder", FX_BOLT }, { "Overclock", FX_BOLT },
    { "Bite", FX_BITE }, { "Snap", FX_BITE }, { "Nip", FX_BITE }, { "Peck", FX_BITE }, { "Stinger", FX_BITE }, { "Claw", FX_BITE }, { "Lash", FX_BITE },
    { "Heat", FX_FIRE }, { "Ember", FX_FIRE }, { "Flame", FX_FIRE }, { "Fire", FX_FIRE }, { "Burn", FX_FIRE },
    { "Aqua", FX_WATER }, { "Tidal", FX_WATER }, { "Splash", FX_WATER }, { "Wave", FX_WATER },
    { "Spore", FX_SPORE }, { "Vine", FX_LEAF }, { "Leaf", FX_LEAF },
    { "Frost", FX_ICE }, { "Glacier", FX_ICE }, { "Ice", FX_ICE },
    { "Swarm", FX_SWARM }, { "Gust", FX_GUST }, { "Wind", FX_GUST }, { "Gear", FX_GEAR },
    { "Beam", FX_BEAM }, { "Laser", FX_BEAM }, { "Ray", FX_BEAM },
    { "Void", FX_VOID }, { "Hex", FX_VOID },
    { "Tackle", FX_SLAM }, { "Strike", FX_SLAM }, { "Slam", FX_SLAM }, { "Lunge", FX_SLAM }, { "Thump", FX_SLAM }, { "Dash", FX_SLAM }, { "Punch", FX_SLAM },
    { "Blast", FX_ORB }, { "Pulse", FX_ORB },
};
static HHFx hhFxFor(const char* move, uint8_t elem) {
    for (auto& k : HH_FX_KEYS) if (strstr(move, k.word)) return k.fx;
    switch (elem) { case 1: return FX_FIRE; case 2: return FX_WATER; case 3: return FX_LEAF; case 4: return FX_BEAM; case 5: case 9: return FX_SWARM;
                    case 6: return FX_ICE; case 7: case 8: return FX_VOID; case 10: return FX_GLITCH; default: return FX_ORB; }
}
static uint16_t hhElemColor(uint8_t e) {
    switch (e) { case 1: return 0xFC00; case 2: return 0x3D7F; case 3: return 0x5FE8; case 4: return C_CYAN; case 5: return 0xAFE0;
                 case 6: return 0xBFFF; case 7: case 8: return C_MAG; case 9: return 0x9FE6; case 10: return C_AMBER; default: return C_WHITE; }
}

// ---- MANUAL battle: pick your buddy's move (core/manual_battle.h) ----
// 4 attacks in a 2x2 grid (+ the trust skill if it's ready). Each shows power, charges left and
// whether it's strong (green up) or weak (red down) against the rival; "AI" marks what the buddy
// would pick by itself - that's what happens if the clock runs out.
static void hhMoveMenu(int x, int y, int w, int h, unsigned long now) {
    const HHTurn& T = hhMyTurn;
    hhPanel(x, y, w, h, C_CYAN, C_BG, 6);
    int left = hhTurnSecsLeft(T);
    char t[40];
    if (T.picked >= 0) { snprintf(t, sizeof(t), "✅ %s", T.moves[T.picked].name); for (char* c = t; *c; c++) if (*c == '_') *c = ' '; }
    else snprintf(t, sizeof(t), "🎯 YOUR MOVE");
    hhTextE(t, x + 8, y + 5, &fonts::Font2, T.picked >= 0 ? C_GREEN : C_WHITE);
    snprintf(t, sizeof(t), "%ds", left);
    hhText(t, x + w - 8, y + 5, &fonts::Font2, left <= 5 && (now / 250) & 1 ? C_RED : C_AMBER, top_right);
    hhBar(x + 8, y + 22, w - 16, 5, (float)left / T.secs0, left <= 5 ? C_RED : C_AMBER, 3);
    bool trust = (T.moves[4].flags & 1) != 0;
    int gy = y + 31, gh = h - 35 - (trust ? 20 : 0);
    int cw = (w - 20) / 2, ch = (gh - 4) / 2;
    for (int i = 0; i < 4; i++) {
        const TurnMove& m = T.moves[i];
        int cx = x + 8 + (i % 2) * (cw + 4), cy = gy + (i / 2) * (ch + 4);
        bool ok = (m.flags & 1) && T.picked < 0;
        bool chosen = T.picked == i;
        uint16_t ec = hhElemColor(m.element);
        uint16_t bc = chosen ? C_GREEN : ok ? ec : C_LINE;
        bool pressed = hhPressedBtn == BTN_MOVE0 + i && now - hhPressedAt < 180;
        hhPanel(cx, cy, cw, ch, bc, chosen ? hhBlend(C_PANEL, C_GREEN, 0.35f) : pressed ? hhBlend(C_PANEL, ec, 0.4f) : C_PANEL, 5);
        char nm[17]; strlcpy(nm, m.name, sizeof(nm)); for (char* c = nm; *c; c++) if (*c == '_') *c = ' ';
        canvas.setFont(&fonts::Font2);
        const lgfx::IFont* nf = canvas.textWidth(nm) <= cw - 12 ? (const lgfx::IFont*)&fonts::Font2 : (const lgfx::IFont*)&fonts::Font0;
        hhText(nm, cx + 6, cy + 3, nf, (m.flags & 1) ? C_WHITE : C_DIM);
        int ly = cy + ch - 11;
        snprintf(t, sizeof(t), "PWR %u", m.power); hhText(t, cx + 6, ly, &fonts::Font0, (m.flags & 1) ? ec : C_DIM);
        if (m.charges >= 0) { snprintf(t, sizeof(t), "x%d", m.charges); hhText(t, cx + 56, ly, &fonts::Font0, m.charges ? C_TEXT : C_RED); }
        int ax = cx + cw - 12, ay = ly + 3;
        if (m.edge > 0) canvas.fillTriangle(ax - 4, ay + 3, ax + 4, ay + 3, ax, ay - 3, C_GREEN);
        else if (m.edge < 0) canvas.fillTriangle(ax - 4, ay - 3, ax + 4, ay - 3, ax, ay + 3, C_RED);
        if (i == T.aiPick && T.picked < 0) hhChip("AI", cx + cw - 22, cy + 3, C_AMBER);
        if (ok) hhAddBtn(cx, cy, cw, ch, BTN_MOVE0 + i);
    }
    if (trust) {
        const TurnMove& m = T.moves[4];
        int ty = y + h - 22;
        bool ok = T.picked < 0, chosen = T.picked == 4;
        hhPanel(x + 8, ty, w - 16, 18, chosen ? C_GREEN : C_MAG, chosen ? hhBlend(C_PANEL, C_GREEN, 0.35f) : C_PANEL, 4);
        char nm[17]; strlcpy(nm, m.name, sizeof(nm)); for (char* c = nm; *c; c++) if (*c == '_') *c = ' ';
        snprintf(t, sizeof(t), "💖 %s  +%u%% HP%s", nm, m.power, T.aiPick == 4 && T.picked < 0 ? "  (AI)" : "");
        hhTextE(t, x + w / 2, ty + 9, &fonts::Font0, C_WHITE, middle_center);
        if (ok) hhAddBtn(x + 8, ty, w - 16, 18, BTN_MOVE0 + 4);
    }
}
// "<rival> is choosing... 12s" (a human is picking the rival's move)
static void hhRivalThinking(int x, int y) {
    if (!hhRivalTurn.active) return;
    char t[40]; snprintf(t, sizeof(t), "⏳ choosing... %ds", hhTurnSecsLeft(hhRivalTurn));
    int w = hhTextWE(t, &fonts::Font0) + 10;
    canvas.fillRoundRect(x, y, w, 13, 3, C_BG); canvas.drawRoundRect(x, y, w, 13, 3, C_AMBER);
    hhTextE(t, x + 5, y + 3, &fonts::Font0, C_AMBER);
}
static uint32_t hhRnd(uint32_t s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }   // tiny deterministic noise
static float hhLerp(float a, float b, float t) { return a + (b - a) * t; }
static void hhStar(int cx, int cy, int r, uint16_t c) {
    canvas.fillTriangle(cx - r, cy, cx + r, cy, cx, cy - r / 3, c); canvas.fillTriangle(cx - r, cy, cx + r, cy, cx, cy + r / 3, c);
    canvas.fillTriangle(cx, cy - r, cx, cy + r, cx - r / 3, cy, c); canvas.fillTriangle(cx, cy - r, cx, cy + r, cx + r / 3, cy, c);
}
static void hhBolt(int x0, int y0, int x1, int y1, uint32_t seed, uint16_t c, int jag) {
    int px = x0, py = y0;
    for (int i = 1; i <= 7; i++) {
        float t = i / 7.0f; seed = hhRnd(seed);
        int nx = (int)hhLerp(x0, x1, t) + (i < 7 ? (int)(seed % (2 * jag + 1)) - jag : 0), ny = (int)hhLerp(y0, y1, t);
        canvas.drawLine(px, py, nx, ny, c); canvas.drawLine(px + 1, py, nx + 1, ny, c); px = nx; py = ny;
    }
}
static void hhLeaf(int x, int y, float a, uint16_t c) {
    int dx = (int)(cosf(a) * 5), dy = (int)(sinf(a) * 5);
    canvas.fillTriangle(x - dx, y - dy, x + dx, y + dy, x - dy / 2, y + dx / 2, c);
    canvas.fillTriangle(x - dx, y - dy, x + dx, y + dy, x + dy / 2, y - dx / 2, hhBlend(c, C_BLACK, 0.3f));
}
static void hhGearShape(int cx, int cy, int r, float a, uint16_t c) {
    for (int i = 0; i < 8; i++) { float aa = a + i * 0.785f; canvas.fillCircle(cx + (int)(cosf(aa) * r), cy + (int)(sinf(aa) * r), r / 4 + 1, c); }
    canvas.fillCircle(cx, cy, r - 1, c); canvas.fillCircle(cx, cy, r / 3, C_BG);
}

// where the two fighters stand (sprite top-left, 128x128)
#if HH_PORTRAIT
#define HH_BAT_RV_X 140
#define HH_BAT_RV_Y 26
#define HH_BAT_ME_X 12
#define HH_BAT_ME_Y 146
#else
#define HH_BAT_RV_X 182
#define HH_BAT_RV_Y 8
#define HH_BAT_ME_X 12
#define HH_BAT_ME_Y 72
#endif
static void hhBattleFx(unsigned long now) {
    if (!hhBattle.fxStart || hhBattle.fxFrom < 0 || hhBattle.fxTo < 0) return;
    unsigned long t = now - hhBattle.fxStart;
    const unsigned long LAUNCH = HH_FX_LAUNCH, LAND = HH_FX_LAUNCH + HH_FX_TRAVEL, END = LAND + 420;
    if (t > END) return;
    bool fromMe = hhBattle.fxFrom == hhBattle.me;
    int ax = fromMe ? HH_BAT_ME_X + 100 : HH_BAT_RV_X + 32, ay = fromMe ? HH_BAT_ME_Y + 56 : HH_BAT_RV_Y + 62;   // launch point (in front of the attacker)
    int bx = fromMe ? HH_BAT_RV_X + 64 : HH_BAT_ME_X + 64,  by = fromMe ? HH_BAT_RV_Y + 64 : HH_BAT_ME_Y + 64;   // target centre
    int dir = fromMe ? 1 : -1;
    uint8_t el = hhBattle.fxElem;
    uint16_t col = hhElemColor(el);
    HHFx fx = hhFxFor(hhBattle.move, el);
    float big = hhBattle.fxPower >= 70 ? 1.4f : hhBattle.fxPower >= 45 ? 1.15f : 1.0f;
    uint32_t seed = hhBattle.fxStart * 2654435761u;
    float k = t < LAUNCH ? 0 : t < LAND ? (float)(t - LAUNCH) / (LAND - LAUNCH) : 1;   // travel 0..1
    float e = k * k * (3 - 2 * k);
    float ik = t < LAND ? -1 : (float)(t - LAND) / (END - LAND);                         // impact 0..1

    // ---- wind-up glow at the attacker (all kinds) ----
    if (t < LAUNCH + 80) {
        float g = (float)t / (LAUNCH + 80);
        int r = (int)(4 + g * 10 * big);
        canvas.drawCircle(ax, ay, r, hhBlend(C_BG, col, g)); canvas.drawCircle(ax, ay, r / 2, hhBlend(C_BG, C_WHITE, g));
        for (int i = 0; i < 6; i++) { float aa = i * 1.047f + t * 0.01f; int rr = (int)(18 - g * 14);
            canvas.drawPixel(ax + (int)(cosf(aa) * rr), ay + (int)(sinf(aa) * rr), col); }
    }

    // ---- travel / telegraph ----
    if (t >= LAUNCH && t < LAND) {
        int x = (int)hhLerp(ax, bx, e), y = (int)hhLerp(ay, by, e) - (int)(sinf(k * 3.1416f) * 18);
        switch (fx) {
        case FX_SOUND: {
            float ang = atan2f((float)(by - ay), (float)(bx - ax)) * 57.2958f;
            for (int i = 0; i < 4; i++) { float kk = k - i * 0.1f; if (kk < 0) continue;
                int xx = (int)hhLerp(ax, bx, kk), yy = (int)hhLerp(ay, by, kk), r = (int)((8 + i * 4) * big);
                canvas.drawArc(xx, yy, r, r - 2, ang - 50, ang + 50, i == 0 ? C_WHITE : hhBlend(col, C_MAG, 0.5f)); }
            break; }
        case FX_BEAM: {
            int x2 = (int)hhLerp(ax, bx, e), y2 = (int)hhLerp(ay, by, e);
            int w = (int)(3 * big) + ((t / 40) & 1);
            for (int o = -w; o <= w; o++) canvas.drawLine(ax, ay + o, x2, y2 + o, abs(o) < w / 2 + 1 ? C_WHITE : col);
            canvas.fillCircle(x2, y2, w + 2, C_WHITE);
            break; }
        case FX_FIRE:
            for (int i = 0; i < 10; i++) { seed = hhRnd(seed); float kk = e - i * 0.04f; if (kk < 0) continue;
                int xx = (int)hhLerp(ax, bx, kk) + (int)(seed % 7) - 3, yy = (int)hhLerp(ay, by, kk) - (int)(sinf(kk * 3.1416f) * 18) + (int)((seed >> 8) % 7) - 3;
                canvas.fillCircle(xx, yy, (int)((10 - i) * 0.6f * big), i < 3 ? 0xFFE0 : i < 6 ? 0xFC00 : 0xC800); }
            break;
        case FX_WATER:
            for (int i = 0; i < 8; i++) { float kk = e - i * 0.05f; if (kk < 0) continue;
                int xx = (int)hhLerp(ax, bx, kk), yy = (int)hhLerp(ay, by, kk) + (int)(sinf(kk * 20 + t * 0.02f) * 4);
                canvas.fillCircle(xx, yy, (int)(4 * big) - i / 3, i & 1 ? 0x3D7F : 0xBF9F); }
            break;
        case FX_ICE:
            for (int i = 0; i < 3; i++) { float kk = e - i * 0.12f; if (kk < 0) continue;
                int xx = (int)hhLerp(ax, bx, kk), yy = (int)hhLerp(ay, by, kk) + (i - 1) * 10;
                int L = (int)(9 * big);
                canvas.fillTriangle(xx + dir * L, yy, xx - dir * L / 2, yy - 4, xx - dir * L / 2, yy + 4, 0xBFFF);
                canvas.drawLine(xx - dir * L / 2, yy, xx + dir * L, yy, C_WHITE); }
            break;
        case FX_LEAF: case FX_SPORE: case FX_SWARM:
            for (int i = 0; i < 9; i++) { seed = hhRnd(seed);
                float kk = e - (seed % 30) / 100.0f; if (kk < 0) continue;
                float sw = sinf(kk * 9 + i) * 14;
                int xx = (int)hhLerp(ax, bx, kk) + (int)sw, yy = (int)hhLerp(ay, by, kk) + (int)(cosf(kk * 7 + i) * 12);
                if (fx == FX_LEAF) hhLeaf(xx, yy, t * 0.01f + i, i & 1 ? 0x5FE8 : 0x2C64);
                else if (fx == FX_SPORE) canvas.fillCircle(xx, yy, 2 + (i % 3), i & 1 ? 0xD6BA : 0xA534);
                else { canvas.fillCircle(xx, yy, 2, 0xFFE0); canvas.drawPixel(xx - 1, yy - 2, C_WHITE); canvas.drawPixel(xx + 1, yy - 2, C_WHITE); } }
            break;
        case FX_GUST:
            for (int i = 0; i < 5; i++) { float kk = e - i * 0.07f; if (kk < 0) continue;
                int xx = (int)hhLerp(ax, bx, kk), yy = (int)hhLerp(ay, by, kk) + (i - 2) * 8;
                canvas.drawArc(xx, yy, 10, 9, dir > 0 ? 300 : 120, dir > 0 ? 420 : 240, C_WHITE); }
            break;
        case FX_GEAR:
            hhGearShape(x, y, (int)(7 * big), t * 0.03f * dir, 0xB596); break;
        case FX_VOID:
            canvas.fillCircle(x, y, (int)(8 * big), 0x4010); canvas.drawCircle(x, y, (int)(8 * big) + 2, C_MAG);
            for (int i = 0; i < 3; i++) { float aa = t * 0.02f + i * 2.09f; canvas.fillCircle(x + (int)(cosf(aa) * 13), y + (int)(sinf(aa) * 13), 2, C_MAG); }
            break;
        case FX_SLAM: {           // attacker charges (dust trail), no projectile
            for (int i = 0; i < 4; i++) canvas.drawFastHLine(ax - dir * (10 + i * 8), ay - 8 + i * 5, 14 - i * 2, hhBlend(C_BG, C_WHITE, 1.0f - i * 0.2f));
            break; }
        case FX_BITE: case FX_BOLT: case FX_GLITCH: case FX_DROP: {   // telegraph a mark at the target
            int r = (int)(22 - k * 14);
            uint16_t c2 = hhBlend(C_BG, col, k);
            canvas.drawCircle(bx, by, r, c2);
            canvas.drawFastHLine(bx - r - 4, by, 8, c2); canvas.drawFastHLine(bx + r - 4, by, 8, c2);
            canvas.drawFastVLine(bx, by - r - 4, 8, c2); canvas.drawFastVLine(bx, by + r - 4, 8, c2);
            if (fx == FX_DROP) {                       // the drop falls from the top of the screen
                int fy = (int)hhLerp(18, by - 6, e);
                if (strstr(hhBattle.move, "Invader")) { for (int i = -1; i <= 1; i++) { int xx = bx + i * 16, yy = fy - abs(i) * 8;
                        canvas.fillRect(xx - 5, yy - 3, 11, 5, 0x5FE8); canvas.fillRect(xx - 3, yy - 5, 7, 2, 0x5FE8);
                        canvas.drawPixel(xx - 2, yy - 1, C_BG); canvas.drawPixel(xx + 2, yy - 1, C_BG); canvas.fillRect(xx - 5, yy + 2, 2, 2, 0x5FE8); canvas.fillRect(xx + 4, yy + 2, 2, 2, 0x5FE8); } }
                else canvas.fillTriangle(bx - 7, fy - 16, bx + 7, fy - 16, bx, fy + 4, 0xBFFF);
            }
            break; }
        default:                  // FX_ORB: energy orb with a trail
            for (int i = 6; i >= 1; i--) { float kk = e - i * 0.05f; if (kk < 0) continue;
                int xx = (int)hhLerp(ax, bx, kk), yy = (int)hhLerp(ay, by, kk) - (int)(sinf(kk * 3.1416f) * 18);
                canvas.fillCircle(xx, yy, (int)((7 - i) * big * 0.7f) + 1, hhBlend(C_BG, col, 1.0f - i / 7.0f)); }
            canvas.fillCircle(x, y, (int)(6 * big), col); canvas.fillCircle(x - 1, y - 1, (int)(3 * big), C_WHITE);
        }
        return;
    }
    if (ik < 0) return;

    // ---- impact ----
    uint16_t fade = hhBlend(col, C_BG, ik);
    switch (fx) {
    case FX_BITE: {           // claw / jaw marks raking across the target
        int n = 3;
        for (int i = 0; i < n; i++) {
            float p = ik * 2.2f - i * 0.15f; if (p <= 0) continue; if (p > 1) p = 1;
            int ox = (i - 1) * 9, L = (int)(30 * big);
            int x0 = bx - dir * L / 2 + ox, y0 = by - L / 2, x1 = (int)hhLerp(x0, bx + dir * L / 2 + ox, p), y1 = (int)hhLerp(y0, by + L / 2, p);
            uint16_t c = ik < 0.6f ? C_WHITE : fade;
            canvas.drawLine(x0, y0, x1, y1, c); canvas.drawLine(x0 + 1, y0, x1 + 1, y1, c); canvas.drawLine(x0, y0 + 1, x1, y1 + 1, col);
        }
        break; }
    case FX_BOLT:
        if (ik < 0.6f) {
            hhBolt(bx + (int)((seed % 21)) - 10, 18, bx, by, seed + (t / 60), C_WHITE, 7);
            hhBolt(bx - 12, 18, bx - 4, by + 6, seed * 3 + (t / 50), 0xFFE0, 5);
            if ((t / 40) & 1) canvas.drawCircle(bx, by, 16, 0xFFE0);
        }
        break;
    case FX_GLITCH:           // the target's area tears into pixel blocks and scanlines
        for (int i = 0; i < 18; i++) { seed = hhRnd(seed + t / 70);
            int w = 4 + seed % 14, h = 2 + (seed >> 6) % 5;
            int xx = bx - 34 + (int)((seed >> 10) % 68), yy = by - 34 + (int)((seed >> 18) % 68);
            static const uint16_t G[] = { 0xF81F, 0x07FF, 0xFFE0, 0x07E0, 0xFFFF };
            if (ik < 0.8f) canvas.fillRect(xx, yy, w, h, G[(seed >> 3) % 5]); }
        if (ik < 0.5f) for (int y = by - 30; y < by + 30; y += 4) canvas.drawFastHLine(bx - 36, y, 72, hhBlend(C_BG, C_WHITE, 0.25f));
        break;
    case FX_FIRE:
        for (int i = 0; i < 12; i++) { seed = hhRnd(seed);
            float a = (seed % 628) / 100.0f; float r = ik * (14 + (seed >> 9) % 18) * big;
            int xx = bx + (int)(cosf(a) * r), yy = by + (int)(sinf(a) * r) - (int)(ik * 14);
            canvas.fillCircle(xx, yy, (int)((1 - ik) * 5) + 1, ik < 0.3f ? 0xFFE0 : ik < 0.6f ? 0xFC00 : 0xC800); }
        break;
    case FX_WATER:
        for (int i = 0; i < 12; i++) { seed = hhRnd(seed);
            float a = 3.4f + (seed % 280) / 100.0f; float r = ik * (16 + (seed >> 9) % 16) * big;
            int xx = bx + (int)(cosf(a) * r), yy = by + (int)(sinf(a) * r) + (int)(ik * ik * 30);
            canvas.fillCircle(xx, yy, 2, i & 1 ? 0x3D7F : 0xBF9F); }
        canvas.drawEllipse(bx, by + 18, (int)(10 + ik * 26), (int)(3 + ik * 5), fade);
        break;
    case FX_ICE:
        for (int i = 0; i < 6; i++) { float a = i * 1.047f; int r = (int)((8 + ik * 16) * big);
            int xx = bx + (int)(cosf(a) * r), yy = by + (int)(sinf(a) * r);
            canvas.drawLine(bx, by, xx, yy, ik < 0.7f ? 0xBFFF : fade);
            canvas.drawLine(xx, yy, xx + (int)(cosf(a + 0.6f) * 5), yy + (int)(sinf(a + 0.6f) * 5), 0xBFFF);
            canvas.drawLine(xx, yy, xx + (int)(cosf(a - 0.6f) * 5), yy + (int)(sinf(a - 0.6f) * 5), 0xBFFF); }
        if (ik < 0.4f) canvas.fillCircle(bx, by, 5, C_WHITE);
        break;
    case FX_LEAF: case FX_SPORE: case FX_SWARM:
        for (int i = 0; i < 10; i++) { float a = i * 0.628f + ik * 4 * (i & 1 ? 1 : -1); float r = (10 + ik * 22) * big;
            int xx = bx + (int)(cosf(a) * r), yy = by + (int)(sinf(a) * r * 0.7f);
            if (fx == FX_LEAF) hhLeaf(xx, yy, a + t * 0.01f, i & 1 ? 0x5FE8 : 0x2C64);
            else if (fx == FX_SPORE) canvas.fillCircle(xx, yy, 3, hhBlend(0xD6BA, C_BG, ik));
            else canvas.fillCircle(xx, yy, 2, 0xFFE0); }
        break;
    case FX_SOUND:
        for (int i = 0; i < 3; i++) { int r = (int)((8 + ik * 34 - i * 8) * big); if (r > 2) { canvas.drawCircle(bx, by, r, i == 0 ? C_WHITE : hhBlend(C_MAG, C_BG, ik)); canvas.drawCircle(bx, by, r - 1, hhBlend(C_MAG, C_BG, ik)); } }
        break;
    case FX_GEAR:
        for (int i = 0; i < 4; i++) { float a = i * 1.57f + ik * 2; int r = (int)(ik * 26);
            hhGearShape(bx + (int)(cosf(a) * r), by + (int)(sinf(a) * r), 4, t * 0.04f, 0xB596); }
        break;
    case FX_VOID:
        canvas.fillCircle(bx, by, (int)((1 - ik) * 16 * big), 0x4010);
        for (int i = 0; i < 8; i++) { float a = i * 0.785f - ik * 6; int r = (int)((1 - ik) * 30);
            canvas.fillCircle(bx + (int)(cosf(a) * r), by + (int)(sinf(a) * r), 2, C_MAG); }
        break;
    case FX_DROP:
        if (ik < 0.5f) for (int i = 0; i < 6; i++) canvas.drawLine(bx, by + 10, bx + (int)(cosf(3.4f + i * 0.5f) * 26 * ik * 2), by + 10 + (int)(sinf(3.4f + i * 0.5f) * 20 * ik * 2), C_WHITE);
        break;
    default: break;
    }
    // shared burst: ring + rays + flash, every attack
    int r = (int)((10 + ik * 30) * big);
    if (fx != FX_GLITCH) { canvas.drawCircle(bx, by, r, fade); canvas.drawCircle(bx, by, r - 1, fade); }
    if (fx == FX_SLAM || fx == FX_ORB || fx == FX_BEAM || fx == FX_DROP) {
        for (int i = 0; i < 8; i++) { float a = i * 0.785f + hhBattle.fxStart * 0.001f; int r0 = (int)(r * 0.6f), r1 = (int)(r * 1.15f);
            canvas.drawLine(bx + (int)(cosf(a) * r0), by + (int)(sinf(a) * r0), bx + (int)(cosf(a) * r1), by + (int)(sinf(a) * r1), ik < 0.4f ? C_WHITE : fade); }
        if (ik < 0.3f) hhStar(bx, by, (int)(16 * big), C_WHITE);
    }
    if (ik < 0.12f) canvas.fillCircle(bx, by, (int)(12 * big), C_WHITE);
}

// Physical moves: the attacker dashes at its rival and springs back (pixels toward the rival)
static int hhLungeOffset(bool mine, unsigned long now) {
    if (!hhBattle.fxStart || hhBattle.fxFrom < 0) return 0;
    if ((hhBattle.fxFrom == hhBattle.me) != mine) return 0;
    if (hhFxFor(hhBattle.move, hhBattle.fxElem) != FX_SLAM && hhFxFor(hhBattle.move, hhBattle.fxElem) != FX_BITE) return 0;
    long t = (long)(now - hhBattle.fxStart);
    const long A = HH_FX_LAUNCH, B = HH_FX_LAUNCH + HH_FX_TRAVEL, C = B + 260;
    if (t < A || t > C) return 0;
    float k = t < B ? (float)(t - A) / (B - A) : 1.0f - (float)(t - B) / (C - B);
    return (int)(k * k * 70);
}

static void hhScreenBattle(unsigned long now) {
    // diagonal arena backdrop
    canvas.fillTriangle(0, 17, 320, 17, 0, 140, 0x1006);
    canvas.fillTriangle(320, 17, 320, 211, 0, 211, 0x0846);
    canvas.drawLine(0, 140, 320, 17, C_LINE);
    for (int i = 0; i < 6; i++) canvas.drawLine(0, 150 + i * 12, 320, 27 + i * 12, hhBlend(0x0846, C_LINE, 0.4f));

    const HHBuddy* me = hhBattle.me >= 0 ? &hhBuddies[hhBattle.me] : nullptr;
    const HHBuddy* rv = hhBattle.rival >= 0 ? &hhBuddies[hhBattle.rival] : nullptr;
    unsigned long since = now - hhBattle.startedAt;

    // platforms
    canvas.fillEllipse(246, 132, 56, 10, 0x2149); canvas.drawEllipse(246, 132, 58, 11, C_MAG);
    canvas.fillEllipse(76, 196, 60, 10, 0x2149); canvas.drawEllipse(76, 196, 62, 11, C_CYAN);

    // slide-in on start
    int slide = since < 400 ? (int)((400 - since) * 0.5f) : 0;
    uint8_t meCtx = (hhBattle.resultShown && hhBattle.won) ? 2 : 1, rvCtx = (hhBattle.resultShown && !hhBattle.won) ? 2 : 1;
    // screen shake on impact
    int sx = 0, sy = 0;
    unsigned long land = hhBattle.fxStart + HH_FX_LAUNCH + HH_FX_TRAVEL;
    if (hhBattle.fxStart && now >= land && now < land + 220) { sx = (int)((now / 25) % 3) * 2 - 2; sy = (int)((now / 35) % 3) - 1; }
    if (rv) {
        int sh = (rv->hitAt && now >= rv->hitAt && now < rv->hitAt + 300) ? 6 - (int)(now - rv->hitAt) / 50 : 0;   // knock-back
        hhDrawBuddy(canvas, *rv, 182 + slide + sh + sx - hhLungeOffset(false, now), 8 + sy + hhLungeOffset(false, now) / 3, 128, now, false, -1, rvCtx);
        hhDamagePop(*rv, 246, 30, now);
    } else hhDrawMystery(canvas, "?", 182, 8, 128, now);
    if (me) {
        int sh = (me->hitAt && now >= me->hitAt && now < me->hitAt + 300) ? 6 - (int)(now - me->hitAt) / 50 : 0;
        hhDrawBuddy(canvas, *me, 12 - slide - sh + sx + hhLungeOffset(true, now), 72 + sy - hhLungeOffset(true, now) / 3, 128, now, false, +1, meCtx);
        hhDamagePop(*me, 76, 92, now);
    }
    hhBattleFx(now);
    if (rv) hhHpBox(*rv, 8, 24, false, now);
    if (me) hhHpBox(*me, 162, 150, true, now);

    // move banner
    canvas.fillRect(0, 198, 320, 14, C_BG);
    canvas.drawFastHLine(0, 198, 320, C_LINE);
    if (hhBattle.move[0]) {
        char t[64];
        bool skipped = hhBattle.movePower == 0;
        if (skipped) snprintf(t, sizeof(t), "%s %s is %s!", hhStatusEmoji(hhBattle.move), hhBattle.moveBy, hhBattle.move);
        else snprintf(t, sizeof(t), "%s %s used %s!", hhElementEmoji(hhBattle.fxElem), hhBattle.moveBy, hhBattle.move);
        for (char* c = t; *c; c++) if (*c == '_') *c = ' ';
        bool mine = me && strcmp(hhBattle.moveBy, me->name) == 0;
        hhTextE(t, 6, 201, &fonts::Font0, mine ? C_CYAN : C_MAG, top_left, 260);
        if (!skipped) { snprintf(t, sizeof(t), "PWR %u", hhBattle.movePower); hhText(t, 314, 201, &fonts::Font0, C_AMBER, top_right); }
    } else hhTextE("⚔ Battle engaged...", 6, 201, &fonts::Font0, C_DIM);
    hhRivalThinking(8, 67);

    // VS flash at the start
    if (since < 1200 && !hhBattle.resultShown) {
        float k = since / 1200.0f;
        int w = (int)(320 * (k < 0.2f ? k / 0.2f : 1));
        canvas.fillRect(160 - w / 2, 92, w, 34, k > 0.8f ? hhBlend(C_RED, C_BG, (k - 0.8f) / 0.2f) : C_RED);
        if (k > 0.15f && k < 0.9f) hhText("VS", 160, 109, &fonts::FreeSansBold18pt7b, C_WHITE, middle_center);
    }
    // result: big banner, then it shrinks to a ribbon at the top so the poses show
    if (hhBattle.resultShown) {
        unsigned long r = now - hhBattle.resultAt;
        uint16_t col = hhBattle.won ? C_AMBER : C_RED;
        const char* txt = hhBattle.won ? "VICTORY!" : "DEFEATED";
        float k = r < 300 ? r / 300.0f : 1;
        float m = r < 1500 ? 0 : r < 1900 ? (r - 1500) / 400.0f : 1;      // 0 = centre banner, 1 = top ribbon
        int cy = (int)(108 + (30 - 108) * m), h = (int)((44 - 16 * m) * k);
        canvas.fillRect(0, cy - h / 2, 320, h, C_BG);
        canvas.drawFastHLine(0, cy - h / 2, 320, col); canvas.drawFastHLine(0, cy + h / 2, 320, col);
        if (k >= 1) {
            hhText(txt, 160, cy, m < 0.5f ? &fonts::FreeSansBold18pt7b : &fonts::FreeSansBold12pt7b, col, middle_center);
            if (hhBattle.won) for (int i = 0; i < 6; i++) { float a = now * 0.004f + i; hhDiamond(160 + (int)(cosf(a) * 120), cy + (int)(sinf(a * 1.3f) * (12 - 6 * m)), 3, C_AMBER); }
        }
    }
    if (hhMyTurn.active) hhMoveMenu(4, 78, 312, 132, now);     // your move (manual battle) - on top of everything
}

#if HH_PORTRAIT
#include "hh_ui_portrait.h"
#endif

// ---- boot splash ----
void hhBootSplash() {
    unsigned long t0 = millis();
    while (millis() - t0 < 1700) {
        unsigned long e = millis() - t0;
        canvas.fillScreen(C_BLACK);
        float k = e / 1700.0f;
        // diamond logo grows in
        int r = (int)(42 * (k < 0.35f ? k / 0.35f : 1));
        const int cy = HH_H * 92 / 240, ty = HH_H / 2 + 28;
        hhDiamond(HH_CX, cy, r, C_MAG); hhDiamond(HH_CX, cy, r * 2 / 3, C_BLACK); hhDiamond(HH_CX, cy, r / 3, C_CYAN);
        if (k > 0.3f) hhDiamond(HH_CX, cy, r + 6, C_LINE, false);
        if (k > 0.4f) hhText("KHAOS", HH_CX, ty, &fonts::Orbitron_Light_24, C_WHITE, top_center);
        if (k > 0.55f) hhText("BATTLE BUDDIES LINK", HH_CX, ty + 30, &fonts::Font2, C_CYAN, top_center);
        if (k > 0.7f) hhText(HH_DEVICE_NAME "  |  owner " HH_OWNER, HH_CX, ty + 50, &fonts::Font0, C_DIM, top_center);
        // scanlines
        for (int y = (int)(e / 8) % 4; y < HH_H; y += 4) canvas.drawFastHLine(0, y, HH_W, 0x0841);
        hhDisplayPush();
        delay(16);
    }
}

// ---- touch ----
// Forgiving hit test: an exact hit wins; otherwise the nearest button within HH_TAP_SLOP px.
// Big background zones (log scroll, credits) only count on an exact hit.
#define HH_TAP_SLOP 20
static int hhBtnDist(const HHBtn& b, int x, int y) {
    int dx = x < b.x ? b.x - x : x >= b.x + b.w ? x - (b.x + b.w - 1) : 0;
    int dy = y < b.y ? b.y - y : y >= b.y + b.h ? y - (b.y + b.h - 1) : 0;
    return dx > dy ? dx : dy;
}
void hhUiTap(int x, int y) {
    if (y >= HH_TAB_Y - 8) y = max(y, HH_TAB_Y + 1);           // just above the tab bar (below every button) counts as the tab bar
    int pick = -1, best = HH_TAP_SLOP + 1;
    for (int i = hhBtnCount - 1; i >= 0; i--) {
        const HHBtn& b = hhBtns[i];
        bool zone = b.id == BTN_LOG_UP || b.id == BTN_LOG_DN || b.id == BTN_INFO;
        int d = hhBtnDist(b, x, y);
        if (d == 0 && !zone) { pick = i; best = 0; break; }
        if (d == 0 && zone && pick < 0) { pick = i; best = 0; }
        else if (!zone && d < best) { pick = i; best = d; }
    }
    if (pick >= 0) {
        const HHBtn& b = hhBtns[pick];
        hhPressedBtn = b.id; hhPressedAt = millis();
        hhSfx(b.id >= BTN_TAB0 && b.id < BTN_TAB0 + SCR_COUNT ? SFX_TAB : SFX_TAP);
        if (b.id >= BTN_TAB0 && b.id < BTN_TAB0 + SCR_COUNT) {
            hhScreen = b.id - BTN_TAB0;
            if (hhBattle.active) hhBattleDismissed = true;
        }
        else if (b.id >= BTN_STANCE0 && b.id < BTN_STANCE0 + 5) {
            static const char* const L[5] = { "Stance AGGRO", "Stance PASSIVE", "Stance FRIEND", "Stance PLAY", "Stance WILD" };
            hhSendCommand(KC_CMD_STANCE, HH_STANCE_VAL[b.id - BTN_STANCE0], L[b.id - BTN_STANCE0]);
        }
        else if (b.id == BTN_PET) hhSendCommand(KC_CMD_PET, 0, "Pet");
        else if (b.id == BTN_REPAIR) hhSendCommand(KC_CMD_ITEM, 1, "Repair Patch");
        else if (b.id == BTN_OVERCLOCK) hhSendCommand(KC_CMD_ITEM, 2, "Overclock");
        else if (b.id == BTN_PING) hhWildRequest(true);                       // EXPLORE
        else if (b.id == BTN_LOG_UP) hhLogScroll = max(0, hhLogScroll - 7);
        else if (b.id == BTN_LOG_DN) hhLogScroll += 7;
        else if (b.id >= BTN_MUS_PREV && b.id <= BTN_BUZ_UP && hhPartner >= 0) {
            HHBuddy& p = hhBuddies[hhPartner];
            if (b.id == BTN_MUS_PLAY) { hhSendCommand(KC_CMD_MUSIC, 1, p.musState == 1 ? "Pause" : "Play"); if (p.hasMusic && p.musState) { p.musCur = hhMusicPos(p); p.musAt = millis(); p.musState = p.musState == 1 ? 2 : 1; } }
            else if (b.id == BTN_MUS_NEXT) hhSendCommand(KC_CMD_MUSIC, 2, "Next track");
            else if (b.id == BTN_MUS_PREV) hhSendCommand(KC_CMD_MUSIC, 3, "Previous track");
            else if (b.id == BTN_MUS_STOP) { hhSendCommand(KC_CMD_MUSIC, 4, "Stop"); p.musState = 0; }
            else {            // volume: change locally right away, send the new absolute value
                bool spk = b.id == BTN_SPK_DN || b.id == BTN_SPK_UP; int d = (b.id == BTN_SPK_UP || b.id == BTN_BUZ_UP) ? 1 : -1;
                if (spk) { p.spkVol = constrain(p.spkVol + d, 0, 21); hhSendCommand(KC_CMD_VOLUME, p.spkVol, "Speaker volume"); }
                else     { p.buzVol = constrain(p.buzVol + d, 0, 10); hhSendCommand(KC_CMD_BUZZER, p.buzVol, "Buzzer volume"); }
            }
        }
        else if (b.id == BTN_INFO) hhCreditsPaused = !hhCreditsPaused;
        else if (b.id >= BTN_MOVE0 && b.id < BTN_MOVE0 + KC_TURN_MOVES && hhMyTurn.active && hhMyTurn.picked < 0) {
            int i = b.id - BTN_MOVE0;
            hhMyTurn.picked = i;
            char nm[17]; strlcpy(nm, hhMyTurn.moves[i].name, sizeof(nm));
            hhSendCommand(KC_CMD_MOVE, i, nm);
        }
        else if (b.id == BTN_BATTLE_AUTO || b.id == BTN_BATTLE_MANUAL)
            hhSendCommand(KC_CMD_BATTLE, b.id == BTN_BATTLE_MANUAL ? 1 : 0, b.id == BTN_BATTLE_MANUAL ? "Manual battles" : "Auto battles");
#ifndef KC_SIM
        else if (b.id == BTN_CAL) hhCalStart();
        else if (b.id == BTN_SFX_DN || b.id == BTN_SFX_UP) { hhSetSfxVol(hhSfxVol + (b.id == BTN_SFX_UP ? 1 : -1)); hhSfx(SFX_ACK); }
#endif
    }
}
// ---- button navigation (devices without touch): a highlight moves over the page's buttons ----
int8_t hhFocus = -1; static uint8_t hhFocusScreen = 255;
static bool hhNavable(const HHBtn& b) { return !(b.id >= BTN_TAB0 && b.id < BTN_TAB0 + SCR_COUNT) && b.id != BTN_LOG_UP && b.id != BTN_LOG_DN && b.id != BTN_INFO; }
static int hhNavCount() { int n = 0; for (int i = 0; i < hhBtnCount; i++) if (hhNavable(hhBtns[i])) n++; return n; }
static const HHBtn* hhNavAt(int k) { for (int i = 0; i < hhBtnCount; i++) if (hhNavable(hhBtns[i]) && k-- == 0) return &hhBtns[i]; return nullptr; }
void hhUiTab(int dir) {
    hhSfx(SFX_TAB);
    if (hhScreen == SCR_BATTLE) { hhBattleDismissed = true; hhScreen = SCR_BUDDY; return; }
    hhScreen = (hhScreen + SCR_COUNT + dir) % SCR_COUNT; hhFocus = -1;
}
void hhUiNav(int dir) {
    if (hhScreen == SCR_LOG) { hhLogScroll = max(0, hhLogScroll + dir * 3); hhSfx(SFX_TAP); return; }
    int n = hhNavCount(); if (n == 0) return;
    hhFocus = hhFocus < 0 ? (dir > 0 ? 0 : n - 1) : (hhFocus + dir + n) % n;
    hhSfx(SFX_TAP);
}
void hhUiSelect() {
    if (hhScreen == SCR_INFO && hhFocus < 0) { hhCreditsPaused = !hhCreditsPaused; return; }
    const HHBtn* b = hhFocus >= 0 ? hhNavAt(hhFocus) : nullptr;
    if (!b) { if (hhNavCount()) { hhFocus = 0; hhSfx(SFX_TAP); } return; }
    hhUiTap(b->x + b->w / 2, b->y + b->h / 2);
}
static void hhDrawFocus(unsigned long now) {
    if (hhFocusScreen != hhScreen) { hhFocusScreen = hhScreen; hhFocus = -1; }
    // a new manual turn: start the highlight on the AI's suggestion
    static uint8_t lastTurn = 0; static bool lastActive = false;
    if (hhMyTurn.active && (!lastActive || hhMyTurn.turnNo != lastTurn)) hhFocusWantId = BTN_MOVE0 + (hhMyTurn.aiPick < KC_TURN_MOVES ? hhMyTurn.aiPick : 0);
    lastActive = hhMyTurn.active; lastTurn = hhMyTurn.turnNo;
    if (hhFocusWantId >= 0) {
        int k = 0;
        for (int i = 0; i < hhBtnCount; i++) if (hhNavable(hhBtns[i])) { if (hhBtns[i].id == hhFocusWantId) { hhFocus = k; break; } k++; }
        hhFocusWantId = -1;
    }
    if (hhFocus < 0) return;
    int n = hhNavCount(); if (n == 0) { hhFocus = -1; return; }
    if (hhFocus >= n) hhFocus = n - 1;
    const HHBtn* b = hhNavAt(hhFocus);
    uint16_t c = (now / 300) & 1 ? C_WHITE : C_CYAN;
    canvas.drawRoundRect(b->x - 3, b->y - 3, b->w + 6, b->h + 6, 6, c);
    canvas.drawRoundRect(b->x - 2, b->y - 2, b->w + 4, b->h + 4, 5, c);
    canvas.fillTriangle(b->x - 9, b->y + b->h / 2 - 5, b->x - 9, b->y + b->h / 2 + 5, b->x - 4, b->y + b->h / 2, c);   // pointer
}

void hhUiNextScreen() {
    if (hhScreen == SCR_BATTLE) { hhBattleDismissed = true; hhScreen = SCR_BUDDY; return; }
    hhScreen = (hhScreen + 1) % SCR_COUNT;
}

// ---- one frame ----
void hhUiDraw(unsigned long now) {
    hhFrame++;
    hhBtnCount = 0;
    // battle takes over automatically (until the user taps away)
    static uint8_t screenBeforeBattle = SCR_BUDDY;
    if (hhBattle.active) {
        if (HH_AUTO_BATTLE_SCREEN && !hhBattleDismissed && hhScreen != SCR_BATTLE) { screenBeforeBattle = hhScreen; hhScreen = SCR_BATTLE; }
    } else {
        hhBattleDismissed = false;
        if (hhScreen == SCR_BATTLE) hhScreen = screenBeforeBattle;
    }

    hhBackground();
#if HH_PORTRAIT
    switch (hhScreen) {
        case SCR_BUDDY:  hhStatusBar("BUDDY");  hhScreenBuddyP(now); break;
        case SCR_RADAR:  hhStatusBar("RADAR");  hhScreenRadarP(now); break;
        case SCR_LOG:    hhStatusBar("EVENT LOG"); hhScreenLog(now); break;
        case SCR_CMD:    hhStatusBar("COMMAND"); hhScreenCmdP(now); break;
        case SCR_MUSIC:  hhStatusBar("MUSIC"); hhScreenMusicP(now); break;
        case SCR_INFO:   hhStatusBar("INFO"); hhScreenInfoP(now); break;
        case SCR_BATTLE: hhScreenBattleP(now); hhStatusBar("BATTLE"); break;
    }
#else
    switch (hhScreen) {
        case SCR_BUDDY:  hhStatusBar("BUDDY");  hhScreenBuddy(now); break;
        case SCR_RADAR:  hhStatusBar("RADAR");  hhScreenRadar(now); break;
        case SCR_LOG:    hhStatusBar("EVENT LOG"); hhScreenLog(now); break;
        case SCR_CMD:    hhStatusBar("COMMAND"); hhScreenCmd(now); break;
        case SCR_MUSIC:  hhStatusBar("MUSIC"); hhScreenMusic(now); break;
        case SCR_INFO:   hhStatusBar("INFO"); hhScreenInfo(now); break;
        case SCR_BATTLE: hhScreenBattle(now); hhStatusBar("BATTLE"); break;
    }
#endif
    hhTabBar();
#ifdef HH_NO_TOUCH
    hhDrawFocus(now);
#endif
    hhDrawToast(now);
    if (hhCalStep >= 0) {                     // touch calibration takes over the screen
        canvas.fillScreen(C_BG);
        hhText("TOUCH CALIBRATION", HH_CX, HH_H / 2 - 50, &fonts::FreeSansBold9pt7b, C_CYAN, top_center);
        char t[40]; snprintf(t, sizeof(t), "Tap the  +  (%d of 4)", hhCalStep + 1);
        hhText(t, HH_CX, HH_H / 2 - 20, &fonts::Font2, C_TEXT, top_center);
        hhText("use a fingertip, tap once", HH_CX, HH_H / 2 + 2, &fonts::Font0, C_DIM, top_center);
        for (int i = 0; i < 4; i++) {
            int x = HH_CAL_PTS[i][0], y = HH_CAL_PTS[i][1];
            uint16_t c = i == hhCalStep ? ((now / 250) & 1 ? C_MAG : C_WHITE) : i < hhCalStep ? C_GREEN : C_LINE;
            canvas.drawFastHLine(x - 12, y, 25, c); canvas.drawFastVLine(x, y - 12, 25, c);
            canvas.drawCircle(x, y, i == hhCalStep ? 7 + (int)((now / 120) % 4) : 6, c);
        }
    }
    if (hhTouchDebug && hhTouchLastX >= 0) {
        canvas.drawFastHLine(0, hhTouchLastY, HH_W, C_RED); canvas.drawFastVLine(hhTouchLastX, 0, HH_H, C_RED);
        char t[24]; snprintf(t, sizeof(t), "%d,%d", hhTouchLastX, hhTouchLastY);
        hhText(t, hhTouchLastX + 4, hhTouchLastY + 4, &fonts::Font0, C_RED);
    }
}
