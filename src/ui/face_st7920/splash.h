// ========================================================================================
// FACE MODULE (ST7920 handheld) :: ui/face_st7920/splash.h
// Boot sequence, in two halves:
//   uiBoot()     -> playKCSplashSequence(): CRT power-on, the Khaos Continuum diamond draws
//                   itself to the chime, then the creature's cartridge logo drops in.
//                   (Runs before the SD card / radio come up; the logo stays on screen.)
//   uiBootDone() -> playBootCheckSequence(): system-check panel with the real results,
//                   then the face wakes up.
// ========================================================================================
#pragma once

#define SPLASH_FRAME_MS 25

// Tone that stops on its own a few frames later (keeps the animation smooth)
static unsigned long splashToneOff = 0;
static void splashNote(uint16_t hz, uint16_t ms, uint16_t coin = 0) {
    startHardwareTone(hz);
    splashToneOff = millis() + ms;
    if (coin) executeCoinPulse(coin);
}
static void splashFrame() {
    u8g2.sendBuffer();
    delay(SPLASH_FRAME_MS);
    if (splashToneOff && millis() >= splashToneOff) { stopHardwareTone(); splashToneOff = 0; }
}

// Draw the first part of a path through `n` points (the diamond "tracing" itself)
static void splashTracePath(const int8_t (*pts)[2], int n, int ox, int oy, float frac) {
    float total = 0, seg[8];
    for (int i = 0; i < n - 1; i++) {
        float dx = pts[i + 1][0] - pts[i][0], dy = pts[i + 1][1] - pts[i][1];
        seg[i] = sqrtf(dx * dx + dy * dy); total += seg[i];
    }
    float left = total * uiClamp01(frac);
    for (int i = 0; i < n - 1 && left > 0; i++) {
        float f = left >= seg[i] ? 1.0f : left / seg[i];
        int x1 = ox + pts[i][0], y1 = oy + pts[i][1];
        int x2 = ox + pts[i][0] + (int)((pts[i + 1][0] - pts[i][0]) * f);
        int y2 = oy + pts[i][1] + (int)((pts[i + 1][1] - pts[i][1]) * f);
        u8g2.drawLine(x1, y1, x2, y2);
        if (f < 1.0f) u8g2.drawDisc(x2, y2, 1);       // bright "pen tip"
        left -= seg[i];
    }
}

static const int8_t KC_DIAMOND_OUT[5][2] = { { 0, -17 }, { 17, 0 }, { 0, 17 }, { -17, 0 }, { 0, -17 } };
static const int8_t KC_DIAMOND_IN[5][2]  = { { 0, -13 }, { 13, 0 }, { 0, 13 }, { -13, 0 }, { 0, -13 } };

static void splashCorners(float t) {          // corner brackets slide in from the edges
    int o = (int)((1 - uiEaseOut(t)) * 14);
    u8g2.drawHLine(3 - o, 3 - o, 12);   u8g2.drawVLine(3 - o, 3 - o, 10);
    u8g2.drawHLine(113 + o, 3 - o, 12); u8g2.drawVLine(124 + o, 3 - o, 10);
    u8g2.drawHLine(3 - o, 60 + o, 12);  u8g2.drawVLine(3 - o, 51 + o, 10);
    u8g2.drawHLine(113 + o, 60 + o, 12); u8g2.drawVLine(124 + o, 51 + o, 10);
}

static void splashLogoScene(float diamond, float inner, float title, float corners, float sub, bool kcFilled, int glintX) {
    const int cx = 64, cy = 32;
    u8g2.clearBuffer();
    if (corners > 0) splashCorners(corners);
    splashTracePath(KC_DIAMOND_OUT, 5, cx, cy, diamond);
    splashTracePath(KC_DIAMOND_IN, 5, cx, cy, inner);
    if (kcFilled) {
        u8g2.drawTriangle(cx, cy - 12, cx + 12, cy, cx - 12, cy);
        u8g2.drawTriangle(cx, cy + 12, cx + 12, cy, cx - 12, cy);
        u8g2.setDrawColor(0);
        u8g2.setFont(u8g2_font_7x14B_tr); u8g2.drawStr(cx - 7, cy + 5, "KC");
        u8g2.setDrawColor(1);
        if (glintX > -20 && glintX < 20) {                 // shine sweeping across the gem (clipped to it)
            u8g2.setDrawColor(2);
            for (int dy = -11; dy <= 11; dy++) {
                int base = glintX - (dy + 12) * 10 / 24;
                for (int k = 0; k < 3; k++) { int dx = base + k; if (abs(dx) + abs(dy) <= 11) u8g2.drawPixel(cx + dx, cy + dy); }
            }
            u8g2.setDrawColor(1);
        }
    }
    // title: letters resolve from scrambled glyphs, left to right
    if (title > 0) {
        static const char* T = "KHAOS CONTINUUM";
        u8g2.setFont(u8g2_font_5x8_tr);
        int len = strlen(T), shown = (int)(title * (len + 4));
        int x = 64 - (len * 5) / 2;
        for (int i = 0; i < len; i++) {
            char c = T[i];
            if (i > shown) break;
            if (i > shown - 4 && c != ' ') c = "#%&@$*+=?"[(i * 7 + millis() / 40) % 9];
            char s[2] = { c, 0 };
            u8g2.drawStr(x + i * 5, 10, s);
        }
    }
    if (sub > 0) {
        u8g2.setFont(u8g2_font_4x6_tr);
        uiCenterStr(64, 60, "GAMING HARDWARE");
        if (sub < 1) {                                   // dither the text in
            u8g2.setDrawColor(0);
            uiDither(30, 54, 68, 7, (uint8_t)(4 - (int)(sub * 4)));
            u8g2.setDrawColor(1);
        }
    }
}

void playKCSplashSequence() {
    unsigned long t0;

    // ---- 1. CRT power-on: a line, then the tube opens and fades ----
    t0 = millis();
    while (millis() - t0 < 360) {
        float t = (millis() - t0) / 360.0f;
        u8g2.clearBuffer();
        if (t < 0.45f) { int w = (int)(uiEaseOut(t / 0.45f) * 128); u8g2.drawBox(64 - w / 2, 31, max(w, 2), 2); }
        else if (t < 0.75f) { int h = (int)(uiEaseOut((t - 0.45f) / 0.3f) * 64); u8g2.drawBox(0, 32 - h / 2, 128, max(h, 2)); }
        else uiDither(0, 0, 128, 64, (uint8_t)(4 - (int)((t - 0.75f) / 0.25f * 4)));
        splashFrame();
    }

    // ---- 2. Diamond traces itself, one chime note per edge ----
    static const uint16_t NOTES[6] = { 1046, 1318, 1568, 2093, 2637, 3136 };
    int noteIdx = 0;
    t0 = millis();
    while (millis() - t0 < 900) {
        float t = (millis() - t0) / 900.0f;
        float outer = uiClamp01(t / 0.7f), inner = uiClamp01((t - 0.3f) / 0.7f);
        int edge = (int)(outer * 4);
        if (edge > noteIdx && noteIdx < 4) { splashNote(NOTES[noteIdx], 30, 10); noteIdx++; }
        splashLogoScene(outer, inner, 0, uiClamp01(t * 1.5f), 0, false, -99);
        splashFrame();
    }

    // ---- 3. Gem fills with a flash, title decodes, glint sweeps ----
    t0 = millis();
    bool flashed = false;
    while (millis() - t0 < 1100) {
        unsigned long e = millis() - t0;
        float t = e / 1100.0f;
        if (!flashed) { flashed = true; splashNote(NOTES[4], 40, 12); }
        if (e > 90 && noteIdx == 4) { splashNote(NOTES[5], 40, 12); noteIdx++; }
        if (e > 200 && noteIdx == 5) { splashNote(4186, 180, 45); noteIdx++; }
        splashLogoScene(1, 1, uiClamp01(t / 0.6f), 1, uiClamp01((t - 0.55f) / 0.35f), true, -24 + (int)(t * 60));
        if (e < 60) { u8g2.setDrawColor(2); u8g2.drawBox(0, 0, 128, 64); u8g2.setDrawColor(1); }   // flash
        splashFrame();
    }
    t0 = millis();
    while (millis() - t0 < 500) { splashLogoScene(1, 1, 1, 1, 1, true, -99); splashFrame(); }

    // ---- 4. Shutter wipe, then the cartridge logo drops in (Game Boy style "pling") ----
    t0 = millis();
    while (millis() - t0 < 260) {
        float t = (millis() - t0) / 260.0f;
        splashLogoScene(1, 1, 1, 1, 1, true, -99);
        u8g2.setDrawColor(0);
        int h = (int)(uiEaseInOut(t) * 33);
        u8g2.drawBox(0, 0, 128, h); u8g2.drawBox(0, 64 - h, 128, h);
        u8g2.setDrawColor(1);
        splashFrame();
    }
    stopHardwareTone();

    t0 = millis();
    bool pling = false, pling2 = false;
    while (millis() - t0 < 1100) {
        unsigned long e = millis() - t0;
        float drop = uiEaseOut(e / 520.0f);
        int y = (int)(-14 + drop * 42) + ((e > 520 && e < 620) ? -2 : 0);   // small bounce
        u8g2.clearBuffer();
        u8g2.setFont(u8g2_font_helvB12_tr);
        int w = u8g2.getStrWidth(PROFILE_NAME);
        if (w > 124) { u8g2.setFont(u8g2_font_7x14B_tr); w = u8g2.getStrWidth(PROFILE_NAME); }
        u8g2.drawStr(64 - w / 2, y, PROFILE_NAME);
        if (e > 560) {
            if (!pling)  { pling = true;  splashNote(1046, 70, 30); }
            if (!pling2 && e > 650) { pling2 = true; splashNote(2093, 260); }
            u8g2.drawHLine(64 - w / 2, y + 3, w);
            { int ph = (int)((e - 560) / 70); int sz = ph < 3 ? ph + 1 : (ph < 6 ? 6 - ph : 0); if (sz) uiTwinkle(64 + w / 2 + 3, y - 10, sz); }
            u8g2.setFont(u8g2_font_4x6_tr);
            uiCenterStr(64, 44, "A KHAOS CONTINUUM BATTLE BUDDY");
            char own[32]; snprintf(own, sizeof(own), "PROPERTY OF %s", CONFIG_OWNER_NAME);
            uiCenterStr(64, 59, own);
            uiDither(14, 50, 100, 1, 2);
        }
        splashFrame();
    }
    stopHardwareTone();
}

// ========================================================================================
// Second half: system check with the real results, then the face wakes up.
// ========================================================================================
void playBootCheckSequence() {
    struct Row { const char* label; const char* result; bool ok; };
    char saveTxt[12]; snprintf(saveTxt, sizeof(saveTxt), "LV%u", (unsigned)myPet.level);
    const Row rows[5] = {
        { "DISPLAY  ST7920", "OK", true },
        { "SD CARD",         sdAvailable ? "OK" : "NONE", sdAvailable },
        { "AUDIO    I2S",    sdAvailable ? "OK" : "OFF",  sdAvailable },
        { "RADIO    ESP-NOW", "OK", true },
        { "SAVE DATA",       saveTxt, true },
    };

    unsigned long t0 = millis();
    const unsigned long ROW_MS = 150, TOTAL = 5 * ROW_MS + 450;
    int beeped = -1;
    while (millis() - t0 < TOTAL) {
        unsigned long e = millis() - t0;
        u8g2.clearBuffer();
        uiTitleBar("SYSTEM CHECK", myPet.uniqueID);
        u8g2.setFont(u8g2_font_4x6_tr);
        int shown = min(5, (int)(e / ROW_MS) + 1);
        for (int i = 0; i < shown; i++) {
            int y = 17 + i * 7;
            u8g2.drawStr(4, y, rows[i].label);
            for (int x = 4 + u8g2.getStrWidth(rows[i].label) + 2; x < 100; x += 3) u8g2.drawPixel(x, y - 1);   // dot leaders
            bool done = e > (unsigned long)(i * ROW_MS + 90);
            if (done) {
                int rw = u8g2.getStrWidth(rows[i].result) + 4;
                if (rows[i].ok) { u8g2.drawRBox(124 - rw, y - 6, rw, 7, 1); u8g2.setDrawColor(0); u8g2.drawStr(126 - rw, y, rows[i].result); u8g2.setDrawColor(1); }
                else { u8g2.drawRFrame(124 - rw, y - 6, rw, 7, 1); u8g2.drawStr(126 - rw, y, rows[i].result); }
                if (beeped < i) { beeped = i; splashNote(rows[i].ok ? 2093 : 523, 25); }
            } else if ((e / 60) % 2) u8g2.drawStr(112, y, "..");
        }
        float prog = uiClamp01(e / (float)(5 * ROW_MS + 100));
        uiBar(4, 53, 100, 7, prog);
        char pct[6]; snprintf(pct, sizeof(pct), "%d%%", (int)(prog * 100));
        u8g2.drawStr(108, 59, pct);
        splashFrame();
    }
    stopHardwareTone();

    // Wake up: closed eyes, a startled pop open, then the eyes ease into the home face
    t0 = millis();
    while (millis() - t0 < 700) { drawFullScreenFace(EYE_SLEEPING, 0); delay(SPLASH_FRAME_MS); }
    splashNote(1568, 40, 20);
    t0 = millis();
    while (millis() - t0 < 380) { drawFullScreenFace(EYE_STARTLED, 0); delay(SPLASH_FRAME_MS); }
    stopHardwareTone();
    overrideExpr = PROFILE_HOME_EXPR;
    uiSay("Booted. Miss me?", 3500);
}
