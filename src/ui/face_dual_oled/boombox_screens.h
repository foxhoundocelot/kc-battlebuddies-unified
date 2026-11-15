// ========================================================================================
// FACE MODULE (dual OLED) :: ui/face_dual_oled/boombox_screens.h
// Lil Boom's "boombox" screens:
//   top (128x32):    radio tuner dial  |  now-playing card
//   bottom (128x64): cassette deck  |  LED level meters  |  spectrum analyser  |  analog VU needles
// Levels come in as 0..18000 (music VU or the microphone).
// ========================================================================================
#pragma once

// ---- shared level smoothing (fast attack, slow release) + "beat" energy for the face ----
struct LBLevels { float l, r, peakL, peakR; unsigned long peakLT, peakRT; } lbLv = { 0, 0, 0, 0, 0, 0 };

static void lbFeedLevels(uint16_t rawL, uint16_t rawR, unsigned long t) {
    float tl = min(1.0f, rawL / 18000.0f), tr = min(1.0f, rawR / 18000.0f);
    lbLv.l += (tl - lbLv.l) * (tl > lbLv.l ? 0.7f : 0.18f);
    lbLv.r += (tr - lbLv.r) * (tr > lbLv.r ? 0.7f : 0.18f);
    if (lbLv.l >= lbLv.peakL) { lbLv.peakL = lbLv.l; lbLv.peakLT = t; } else if (t - lbLv.peakLT > 700) lbLv.peakL = max(lbLv.l, lbLv.peakL - 0.02f);
    if (lbLv.r >= lbLv.peakR) { lbLv.peakR = lbLv.r; lbLv.peakRT = t; } else if (t - lbLv.peakRT > 700) lbLv.peakR = max(lbLv.r, lbLv.peakR - 0.02f);
    float e = (lbLv.l + lbLv.r) * 0.5f;
    lbBeat = oApproach(lbBeat, e, e > lbBeat ? 0.6f : 0.15f);
}

// ========================================================================================
// RADIO TUNER (top screen)
// ========================================================================================
struct LBStation { float mhz; const char* name; };
static const LBStation LB_STATIONS[] = {
    { 88.7f, "KHAOS FM" }, { 92.3f, "BOOM 92" }, { 95.5f, "LO-FI LAB" }, { 99.1f, "BASS DEPT" },
    { 101.7f, "RETRO 101" }, { 104.9f, "CHIPTUNE" }, { 107.3f, "STATIC X" },
};
#define LB_STATION_COUNT (sizeof(LB_STATIONS) / sizeof(LB_STATIONS[0]))

static inline int lbFreqX(float mhz) { return 6 + (int)((mhz - 88.0f) * (116.0f / 20.0f)); }

void drawRadioTuner(unsigned long t) {
    if (!topReady) return;
    Adafruit_SSD1306& d = topScreen;
    static float freq = 95.5f, target = 95.5f, vel = 0;
    static unsigned long nextTune = 0;
    static int8_t station = 2;
    if (t > nextTune) {
        if (random(0, 10) < 7) { station = random(0, LB_STATION_COUNT); target = LB_STATIONS[station].mhz; }
        else { station = -1; target = 88.0f + random(0, 200) / 10.0f; }
        nextTune = t + random(3500, 9000);
    }
    // spring-damped needle (overshoots a hair, then settles)
    vel = vel * 0.78f + (target - freq) * 0.06f;
    freq += vel;
    bool moving = fabsf(vel) > 0.02f;
    bool locked = !moving && station >= 0 && fabsf(freq - LB_STATIONS[station].mhz) < 0.15f;

    d.clearDisplay();

    // ---- status row ----
    d.fillRoundRect(0, 0, 13, 8, 2, OW);
    oText(d, 2, 6, "FM", &TomThumb, OB);
    if (locked) { oText(d, 16, 6, "ST", &TomThumb); d.drawCircle(26, 3, 2, OW); d.fillCircle(26, 3, ((t / 400) % 2) ? 1 : 0, OW); }
    char buf[16];
    if (locked) oText(d, 32, 6, LB_STATIONS[station].name, &TomThumb);
    else if ((t / 250) % 2) oText(d, 32, 6, moving ? "TUNING" : "SEEK...", &TomThumb);
    snprintf(buf, sizeof(buf), "%.1f", freq);
    d.setFont(&Org_01);
    oText(d, 116 - oTextW(d, buf), 7, buf, &Org_01);
    // signal strength
    int sig = locked ? 4 : (moving ? random(0, 2) : random(0, 3));
    for (int i = 0; i < 4; i++) { int h = 2 + i * 2; if (i < sig) d.fillRect(120 + i * 2, 8 - h, 1, h, OW); else d.drawPixel(120 + i * 2, 7, OW); }

    // ---- dial glass ----
    d.drawRoundRect(0, 10, 128, 22, 3, OW);
    for (int mhz = 88; mhz <= 108; mhz++) {
        int x = lbFreqX(mhz);
        int h = (mhz % 4 == 0) ? 4 : (mhz % 2 == 0 ? 3 : 2);
        d.drawFastVLine(x, 11, h, OW);
        if (mhz % 4 == 0) { snprintf(buf, sizeof(buf), "%d", mhz); oText(d, x - (mhz >= 100 ? 5 : 3), 21, buf, &TomThumb); }
    }
    // LB_AM_LBL row along the bottom
    static const int LB_AM_LBL[] = { 53, 60, 70, 90, 120, 160 };
    for (int i = 0; i < 6; i++) {
        int x = 10 + i * 21;
        snprintf(buf, sizeof(buf), "%d", LB_AM_LBL[i]);
        int w = oTextW(d, buf);
        oText(d, x - w / 2, 30, buf, &TomThumb);
        if (i < 5) { d.drawPixel(x + 7, 28, OW); d.drawPixel(x + 14, 28, OW); }
    }
    // station markers (tiny dots under the scale)
    for (unsigned i = 0; i < LB_STATION_COUNT; i++) d.drawPixel(lbFreqX(LB_STATIONS[i].mhz), 23, OW);

    // ---- needle with glow ----
    int nx = lbFreqX(freq);
    oDither(d, nx - 3, 11, 2, 20, 1); oDither(d, nx + 2, 11, 2, 20, 1);
    d.drawFastVLine(nx, 11, 20, OW);
    d.drawFastVLine(nx + 1, 11, 20, OB);
    d.fillTriangle(nx - 2, 10, nx + 2, 10, nx, 13, OW);
    d.display();
}

// ========================================================================================
// NOW PLAYING card (top screen, a few seconds per track in MP3 mode)
// ========================================================================================
void drawNowPlaying(unsigned long t) {
    if (!topReady) return;
    Adafruit_SSD1306& d = topScreen;
    d.clearDisplay();
    d.fillRoundRect(0, 0, 62, 8, 2, OW);
    oText(d, 3, 6, isAudioPaused ? "PAUSED" : "NOW PLAYING", &TomThumb, OB);
    char buf[16];
    snprintf(buf, sizeof(buf), "%d/%d", currentTrackIndex + 1, totalTracks);
    oText(d, 128 - oTextW(d, buf) - 1, 6, buf, &TomThumb);
    // little bouncing EQ next to the header
    for (int i = 0; i < 4; i++) { int h = isAudioPaused ? 1 : 1 + (int)((sinf(t * 0.02f + i * 1.7f) * 0.5f + 0.5f) * 6 * (0.4f + lbBeat)); d.fillRect(66 + i * 3, 8 - min(h, 8), 2, min(h, 8), OW); }

    // title (strip the extension), scrolls when too long
    String name = currentTrackName;
    int dot = name.lastIndexOf('.'); if (dot > 0) name = name.substring(0, dot);
    d.setFont(nullptr); d.setTextSize(1); d.setTextWrap(false);
    int tw = name.length() * 6;
    int x = 2;
    if (tw > 124) { int span = tw - 124 + 20; int ph = (int)((t / 35) % (span + 60)); x = 2 - constrain(ph - 30, 0, span); }
    d.setCursor(x, 11); d.setTextColor(OW); d.print(name);

    // progress
    uint32_t cur = 0, tot = 0;
    if (audio.isRunning()) { cur = audio.getAudioCurrentTime(); tot = audio.getAudioFileDuration(); }
    float p = tot ? (float)cur / tot : 0;
    d.drawRoundRect(24, 24, 80, 5, 2, OW);
    int pw = (int)(76 * oClamp01(p));
    if (pw > 0) d.fillRect(26, 26, pw, 1, OW);
    d.fillCircle(26 + pw, 26, 2, OW);
    snprintf(buf, sizeof(buf), "%lu:%02lu", (unsigned long)(cur / 60), (unsigned long)(cur % 60)); oText(d, 0, 29, buf, &TomThumb);
    snprintf(buf, sizeof(buf), "%lu:%02lu", (unsigned long)(tot / 60), (unsigned long)(tot % 60)); oText(d, 128 - oTextW(d, buf), 29, buf, &TomThumb);
    d.display();
}

// ========================================================================================
// CASSETTE DECK (bottom screen)
// ========================================================================================
static void lbReel(Adafruit_GFX& d, int cx, int cy, int packR, float ang) {
    // tape pack with grooves
    d.fillCircle(cx, cy, packR, OW);
    for (int r = packR - 2; r > 5; r -= 3) d.drawCircle(cx, cy, r, OB);
    // hub
    d.fillCircle(cx, cy, 5, OB);
    d.drawCircle(cx, cy, 5, OW);
    d.drawCircle(cx, cy, 2, OW);
    for (int i = 0; i < 6; i++) {          // drive teeth
        float a = ang + i * 1.0472f;
        d.drawLine(cx + (int)roundf(cosf(a) * 2), cy + (int)roundf(sinf(a) * 2), cx + (int)roundf(cosf(a) * 4), cy + (int)roundf(sinf(a) * 4), OW);
    }
}

void drawCassetteTape(unsigned long t) {
    if (!botReady) return;
    Adafruit_SSD1306& d = botScreen;
    d.clearDisplay();

    bool playing = inMP3Mode && !isAudioPaused;
    float progress;
    if (inMP3Mode && audio.isRunning() && audio.getAudioFileDuration() > 0)
        progress = (float)audio.getAudioCurrentTime() / (float)audio.getAudioFileDuration();
    else progress = (float)(t % 90000) / 90000.0f;
    progress = oClamp01(progress);

    // shell + screws
    d.drawRoundRect(0, 0, 128, 64, 6, OW);
    d.drawRoundRect(2, 2, 124, 60, 5, OW);
    static const int8_t LB_SCREWS[5][2] = { { 7, 7 }, { 120, 7 }, { 7, 56 }, { 120, 56 }, { 64, 58 } };
    for (int i = 0; i < 5; i++) { d.drawCircle(LB_SCREWS[i][0], LB_SCREWS[i][1], 2, OW); d.drawPixel(LB_SCREWS[i][0], LB_SCREWS[i][1], OW); }

    // label
    d.fillRoundRect(12, 4, 104, 36, 3, OW);
    d.fillRect(14, 6, 9, 9, OB); oText(d, 16, 13, "A", &Org_01);
    char label[24];
    if (inMP3Mode && currentTrackName.length()) {
        String n = currentTrackName; int dot = n.lastIndexOf('.'); if (dot > 0) n = n.substring(0, dot);
        n.toUpperCase();
        strlcpy(label, n.c_str(), sizeof(label));
    } else strlcpy(label, PROFILE_NAME " MIX", sizeof(label));
    d.setFont(&Picopixel);
    int lw = oTextW(d, label);
    if (lw > 78) {                              // scroll the handwritten title inside the label
        int span = lw - 78 + 10, ph = (int)((t / 60) % (span + 40));
        int sx = 26 - constrain(ph - 20, 0, span);
        for (int y = 6; y <= 14; y++) d.drawFastHLine(25, y, 80, OW);
        oText(d, sx, 12, label, &Picopixel, OB);
        d.fillRect(12, 6, 13, 9, OW); d.fillRect(14, 6, 9, 9, OB); oText(d, 16, 13, "A", &Org_01);
        d.fillRect(102, 6, 14, 9, OW);
    } else oText(d, 26, 12, label, &Picopixel, OB);
    oText(d, 106, 12, "C60", &TomThumb, OB);
    d.drawFastHLine(26, 15, 86, OB);
    // window cut-out
    d.fillRoundRect(26, 18, 76, 20, 9, OB);
    d.drawRoundRect(26, 18, 76, 20, 9, OW);

    // reels: the supply reel empties as the take-up reel fills; small reel spins faster
    const int lx = 42, rx = 86, ry = 28, minR = 6, maxR = 9;
    int rL = (int)(maxR - progress * (maxR - minR) + 0.5f), rR = (int)(minR + progress * (maxR - minR) + 0.5f);
    static float angL = 0, angR = 0;
    static unsigned long lastT = 0;
    float dt = lastT ? (t - lastT) / 1000.0f : 0; lastT = t;
    float speed = playing ? 9.0f : 1.2f;          // "tape speed" in px/s at the rim
    angL += dt * speed / max(rL, 1) * 6.0f;
    angR += dt * speed / max(rR, 1) * 6.0f;
    d.setTextWrap(false);
    lbReel(d, lx, ry, rL, angL);
    lbReel(d, rx, ry, rR, angR);
    d.drawRoundRect(26, 18, 76, 20, 9, OW);          // re-crisp the window edge over the packs
    // tape counter window between the reels
    d.fillRect(58, 24, 12, 9, OB); d.drawRect(58, 24, 12, 9, OW);
    for (int i = 0; i < 3; i++) d.drawFastHLine(60, 26 + i * 2, 8 - (int)(progress * 6), OW);

    // counter + transport status under the label
    unsigned long counter = inMP3Mode && audio.isRunning() ? audio.getAudioCurrentTime() : (t / 1000) % 1000;
    char cbuf[8]; snprintf(cbuf, sizeof(cbuf), "%03lu", counter % 1000);
    oPlayIcon(d, 14, 42, playing ? 1 : (inMP3Mode ? 2 : 0));
    oText(d, 22, 47, playing ? "PLAY" : (inMP3Mode ? "PAUSE" : "STBY"), &TomThumb);
    d.drawRect(98, 41, 19, 8, OW); oText(d, 100, 47, cbuf, &TomThumb);

    // bottom bevel with tape path + heads
    d.drawLine(26, 63, 34, 50, OW); d.drawLine(34, 50, 94, 50, OW); d.drawLine(94, 50, 102, 63, OW);
    d.fillRect(43, 54, 5, 5, OW); d.fillRect(80, 54, 5, 5, OW);         // guide holes
    d.drawRect(57, 53, 14, 6, OW); d.fillRect(60, 55, 8, 2, OW);       // pressure pad
    d.drawCircle(37, 57, 2, OW); d.drawCircle(91, 57, 2, OW);
    // tape running across the bottom when playing
    if (playing) for (int x = 36; x < 92; x += 4) d.drawPixel(x + (int)((t / 40) % 4), 51, OW);
    d.display();
}

// ========================================================================================
// LED LEVEL METERS (bottom screen) — segmented stereo bars with peak hold
// ========================================================================================
static float lbDb(float lin) { return lin <= 0.001f ? -30 : 20.0f * log10f(lin) + 3.0f; }   // 1.0 -> +3 dB
static int lbSegFromLin(float lin, int segs) {            // -27..+3 dB mapped onto the segments
    float db = lbDb(lin);
    return constrain((int)((db + 27.0f) / 30.0f * segs + 0.5f), 0, segs);
}

void drawVUMeterHorizontal(uint16_t rawL, uint16_t rawR) {
    if (!botReady) return;
    unsigned long t = millis();
    lbFeedLevels(rawL, rawR, t);
    Adafruit_SSD1306& d = botScreen;
    d.clearDisplay();
    const int segs = 26, x0 = 12, segW = 3, gap = 1;
    const int redFrom = 22;              // last 4 segments = over 0 dB

    for (int ch = 0; ch < 2; ch++) {
        float v = ch ? lbLv.r : lbLv.l, pk = ch ? lbLv.peakR : lbLv.peakL;
        int y = ch ? 38 : 12;
        oText(d, 2, y + 7, ch ? "R" : "L", &Org_01);
        int lit = lbSegFromLin(v, segs), peak = lbSegFromLin(pk, segs);
        for (int i = 0; i < segs; i++) {
            int x = x0 + i * (segW + gap);
            bool red = i >= redFrom;
            int h = red ? 12 : 8, yy = red ? y - 2 : y;
            if (i < lit) d.fillRect(x, yy, segW, h, OW);
            else if (i == peak - 1 && peak > 0) d.fillRect(x, yy, segW, h, OW);
            else { d.drawPixel(x + 1, y + 7, OW); if (red) d.drawPixel(x + 1, y - 2, OW); }
        }
    }
    // dB scale between the two meters
    static const int LB_DB_MARK[] = { -20, -10, -5, 0, 3 };
    char buf[6];
    for (int i = 0; i < 5; i++) {
        int seg = (int)((LB_DB_MARK[i] + 27.0f) / 30.0f * segs);
        int x = x0 + seg * (segW + gap) - 1;
        d.drawFastVLine(x + 1, 23, 2, OW); d.drawFastVLine(x + 1, 34, 2, OW);
        snprintf(buf, sizeof(buf), LB_DB_MARK[i] > 0 ? "+%d" : "%d", LB_DB_MARK[i]);
        oText(d, x + 2 - oTextW(d, buf) / 2, 32, buf, &TomThumb);
    }
    // footer
    bool clip = lbDb(max(lbLv.l, lbLv.r)) > 0.5f;
    d.drawFastHLine(0, 54, 128, OW);
    oText(d, 2, 62, inMP3Mode ? "STEREO" : "MIC IN", &TomThumb);
    if (inMP3Mode) { d.drawCircle(30, 59, 2, OW); d.drawCircle(34, 59, 2, OW); }
    if (clip) { d.fillRoundRect(100, 56, 27, 8, 2, OW); oText(d, 104, 62, "PEAK", &TomThumb, OB); }
    else { d.drawRoundRect(100, 56, 27, 8, 2, OW); oText(d, 104, 62, "PEAK", &TomThumb); }
    char lvl[12]; snprintf(lvl, sizeof(lvl), "%+.0fdB", lbDb(max(lbLv.l, lbLv.r)));
    oText(d, 64 - oTextW(d, lvl) / 2, 62, lvl, &TomThumb);
    d.display();
}

// ========================================================================================
// SPECTRUM ANALYSER (bottom screen) — 16 bands with falling peak caps
// The library only gives L/R loudness, so bands are shaped from it (bass-heavy curve,
// per-band wobble) — it moves with the music like a real one, it's just not an FFT.
// ========================================================================================
void drawVUMeterVertical(uint16_t rawL, uint16_t rawR) {
    if (!botReady) return;
    unsigned long t = millis();
    lbFeedLevels(rawL, rawR, t);
    Adafruit_SSD1306& d = botScreen;
    d.clearDisplay();
    const int bands = 16, bw = 6, gap = 2, top = 2, bottom = 54;
    static float bandV[16], capV[16];
    static unsigned long capT[16];
    float e = (lbLv.l + lbLv.r) * 0.5f;
    for (int b = 0; b < bands; b++) {
        float shape = 1.0f - 0.45f * b / bands;                        // a bit more bass
        float wob = 0.55f + 0.45f * sinf(t * (0.006f + b * 0.0013f) + b * 2.1f) * sinf(t * 0.0021f + b);
        float side = (b < bands / 2) ? lbLv.l : lbLv.r;
        float target = oClamp01((e * 0.6f + side * 0.4f) * shape * (0.6f + wob * 0.7f) * 1.25f);
        bandV[b] += (target - bandV[b]) * (target > bandV[b] ? 0.6f : 0.2f);
        if (bandV[b] >= capV[b]) { capV[b] = bandV[b]; capT[b] = t; } else if (t - capT[b] > 350) capV[b] = max(bandV[b], capV[b] - 0.03f);
        int x = 1 + b * (bw + gap);
        int hMax = bottom - top;
        int h = (int)(bandV[b] * hMax);
        for (int y = bottom - 2; y > bottom - h; y -= 3) d.fillRect(x, y, bw, 2, OW);     // segmented bar
        int cy = bottom - (int)(capV[b] * hMax) - 2;
        if (capV[b] > 0.02f) d.drawFastHLine(x, cy, bw, OW);
    }
    d.drawFastHLine(0, 56, 128, OW);
    static const char* LB_HZ_LBL[] = { "60", "250", "1K", "4K", "16K" };
    for (int i = 0; i < 5; i++) oText(d, 2 + i * 30 - (i == 4 ? 8 : 0), 63, LB_HZ_LBL[i], &TomThumb);
    d.display();
}

// ========================================================================================
// ANALOG VU NEEDLES (bottom screen) — twin meters with damped needles
// ========================================================================================
static void lbNeedleMeter(Adafruit_GFX& d, int x0, float v, const char* ch) {
    const int w = 62, cx = x0 + w / 2, py = 58;           // pivot below the face
    d.drawRoundRect(x0, 0, w, 55, 4, OW);
    const float R = 38, a0 = -2.25f, a1 = -0.89f;         // arc from left to right (radians)
    // scale arc + ticks
    for (int i = 0; i <= 40; i++) {
        float a = a0 + (a1 - a0) * i / 40.0f;
        d.drawPixel(cx + (int)roundf(cosf(a) * R), py + (int)roundf(sinf(a) * R), OW);
        if (i >= 30) d.drawPixel(cx + (int)roundf(cosf(a) * (R + 1)), py + (int)roundf(sinf(a) * (R + 1)), OW);   // red zone thicker
    }
    static const float LB_VU_TICK[] = { 0, 0.25f, 0.45f, 0.6f, 0.75f, 0.87f, 1.0f };
    static const char* LB_VU_LBL[] = { "20", "10", "7", "5", "3", "0", "+3" };
    for (int i = 0; i < 7; i++) {
        float a = a0 + (a1 - a0) * LB_VU_TICK[i];
        int x1 = cx + (int)roundf(cosf(a) * (R + 1)), y1 = py + (int)roundf(sinf(a) * (R + 1));
        int x2 = cx + (int)roundf(cosf(a) * (R + 4)), y2 = py + (int)roundf(sinf(a) * (R + 4));
        d.drawLine(x1, y1, x2, y2, OW);
        if (i % 2 == 0 || i == 5) oText(d, x2 - 3 + (i >= 5 ? 1 : 0), y2 - 1, LB_VU_LBL[i], &TomThumb);
    }
    oText(d, cx - 4, 42, "VU", &Org_01);
    oText(d, x0 + 4, 52, ch, &TomThumb);
    // needle
    float a = a0 + (a1 - a0) * oClamp01(v);
    int nx = cx + (int)roundf(cosf(a) * (R - 2)), ny = py + (int)roundf(sinf(a) * (R - 2));
    d.drawLine(cx, py, nx, ny, OW);
    d.drawLine(cx + 1, py, nx + 1, ny, OW);
    d.fillRect(x0 + 1, 55, w - 2, 9, OB);             // hide the pivot area
    d.fillRoundRect(cx - 7, 52, 14, 5, 2, OW);
}

void drawVUNeedles(uint16_t rawL, uint16_t rawR) {
    if (!botReady) return;
    unsigned long t = millis();
    lbFeedLevels(rawL, rawR, t);
    // needle physics: a little inertia and overshoot like a real meter
    static float pL = 0, pR = 0, vL = 0, vR = 0;
    float tL = oClamp01((lbDb(lbLv.l) + 20.0f) / 23.0f), tR = oClamp01((lbDb(lbLv.r) + 20.0f) / 23.0f);
    vL = vL * 0.7f + (tL - pL) * 0.25f; pL += vL;
    vR = vR * 0.7f + (tR - pR) * 0.25f; pR += vR;
    Adafruit_SSD1306& d = botScreen;
    d.clearDisplay();
    lbNeedleMeter(d, 1, pL, "L");
    lbNeedleMeter(d, 65, pR, "R");
    d.fillRect(0, 57, 128, 7, OB);
    oText(d, 2, 63, inMP3Mode ? "LINE" : "MIC", &TomThumb);
    if (max(pL, pR) > 0.88f) { d.fillCircle(122, 60, 2, OW); oText(d, 104, 63, "PEAK", &TomThumb); }
    d.display();
}
