// ========================================================================================
// FACE MODULE (dual OLED) :: ui/face_dual_oled/boot.h
//   playBootSequence()      (uiBoot)     both tubes switch on, "LIL BOOM" drops in letter by
//                                         letter while the speaker cone on the mouth screen
//                                         thumps, then a big BOOM! shockwave.
//   playBootCheckSequence() (uiBootDone) real start-up results on the mouth screen while the
//                                         eyes "load", then he blinks awake.
// ========================================================================================
#pragma once

static unsigned long lbToneOff = 0;
static void lbNote(uint16_t hz, uint16_t ms) { startHardwareTone(hz); lbToneOff = millis() + ms; }
static void lbBootFrame() {
    if (topReady) topScreen.display();
    if (botReady) botScreen.display();
    delay(22);
    if (lbToneOff && millis() >= lbToneOff) { stopHardwareTone(); lbToneOff = 0; }
}

// Speaker cone; pump 0..1 pushes the cone out
static void lbSpeakerCone(Adafruit_GFX& d, float pump, int ringR) {
    const int cx = 64, cy = 32;
    int s = (int)(pump * 3);
    d.drawCircle(cx, cy, 27, OW); d.drawCircle(cx, cy, 26, OW);       // frame
    for (int i = 0; i < 8; i++) {                                       // mounting bolts
        float a = i * 0.785f;
        d.fillCircle(cx + (int)roundf(cosf(a) * 29), cy + (int)roundf(sinf(a) * 29), 1, OW);
    }
    d.drawCircle(cx, cy, 22 + s, OW);                                   // surround
    oDither(d, cx - 16 - s, cy - 16 - s, 32 + 2 * s, 32 + 2 * s, 0);
    d.drawCircle(cx, cy, 16 + s, OW);
    d.drawCircle(cx, cy, 11 + s, OW);
    d.fillCircle(cx, cy, 6 + s, OW);                                    // dust cap
    d.fillCircle(cx - 2, cy - 2, 1 + (s > 1), OB);                      // shine
    if (ringR > 28) { d.drawCircle(cx, cy, ringR, OW); if (ringR > 34) d.drawCircle(cx, cy, ringR - 5, OW); }
}

void playBootSequence() {
    if (!topReady && !botReady) return;
    unsigned long t0;

    // 1. both tubes switch on: a bright line that opens up
    t0 = millis();
    while (millis() - t0 < 300) {
        float k = (millis() - t0) / 300.0f;
        if (topReady) { topScreen.clearDisplay(); int w = (int)(oEaseOut(k * 1.6f) * 128); topScreen.fillRect(64 - w / 2, 15, max(2, w), 2, OW); }
        if (botReady) { botScreen.clearDisplay(); int w = (int)(oEaseOut(k * 1.6f) * 128); int h = k > 0.6f ? (int)((k - 0.6f) / 0.4f * 64) : 2; botScreen.fillRect(64 - w / 2, 32 - h / 2, max(2, w), max(2, h), OW); }
        lbBootFrame();
    }

    // 2. letters drop in, each one thumps the speaker
    const char* NAME = PROFILE_NAME;
    int len = strlen(NAME);
    topScreen.setFont(&FreeSansBold9pt7b);
    int totalW = oTextW(topScreen, NAME);
    int startX = 64 - totalW / 2;
    t0 = millis();
    int lastLetter = -1;
    unsigned long lastThump = 0;
    const unsigned long PER = 110, DROP = 1700;
    while (millis() - t0 < DROP) {
        unsigned long e = millis() - t0;
        int letter = min(len - 1, (int)(e / PER));
        if (letter != lastLetter && NAME[letter] != ' ') { lastThump = millis(); lbNote(523 + letter * 90, 25); executeTapticClick(25); }
        lastLetter = letter;
        if (topReady) {
            topScreen.clearDisplay();
            int x = startX;
            char ch[2] = { 0, 0 };
            for (int i = 0; i < len; i++) {
                ch[0] = NAME[i];
                int w = oTextW(topScreen, ch); if (NAME[i] == ' ') w = 5;
                long le = (long)e - (long)(i * PER);
                if (le > 0) {
                    float k = oEaseOutBack(le / 220.0f);
                    int y = (int)(-6 + k * 26);
                    oText(topScreen, x, y, ch, &FreeSansBold9pt7b);
                }
                x += w + 1;
            }
            // little EQ underline grows in once the name is complete
            if (e > (unsigned long)(len * PER)) {
                int bars = (int)min(16.0f, (e - len * PER) / 25.0f);
                for (int i = 0; i < bars; i++) { int h = 1 + (int)((sinf(e * 0.02f + i) * 0.5f + 0.5f) * 3); topScreen.fillRect(startX + i * (totalW / 16), 31 - h, totalW / 16 - 1, h, OW); }
            }
        }
        if (botReady) {
            botScreen.clearDisplay();
            float pump = oClamp01(1.0f - (millis() - lastThump) / 120.0f);
            int ring = 28 + (int)((millis() - lastThump) / 6);
            lbSpeakerCone(botScreen, pump, ring < 70 ? ring : 0);
        }
        lbBootFrame();
    }

    // 3. BOOM!
    lbNote(196, 120); executeTapticClick(120);
    t0 = millis();
    while (millis() - t0 < 700) {
        unsigned long e = millis() - t0;
        if (e > 130 && e < 160) lbNote(392, 200);
        if (botReady) {
            botScreen.clearDisplay();
            for (int r = 0; r < 3; r++) { int rr = (int)(e / 5) - r * 14; if (rr > 4 && rr < 90) botScreen.drawCircle(64, 32, rr, OW); }
            float k = oEaseOutBack(e / 260.0f);
            botScreen.setFont(&FreeSansBold9pt7b);
            int w = oTextW(botScreen, "BOOM!");
            int bw = (int)((w + 14) * k), bh = (int)(22 * k);
            if (bw > 4 && bh > 4) {
                botScreen.fillRoundRect(64 - bw / 2, 32 - bh / 2, bw, bh, 5, OW);
                if (k > 0.8f) oText(botScreen, 64 - w / 2, 38, "BOOM!", &FreeSansBold9pt7b, OB);
            }
            if (e < 50) botScreen.fillRect(0, 0, 128, 64, OI);              // flash
        }
        lbBootFrame();
    }
    stopHardwareTone();

    // 4. dissolve both screens
    for (int lvl = 1; lvl <= 4; lvl++) {
        if (topReady) oDither(topScreen, 0, 0, 128, 32, lvl, OB);
        if (botReady) oDither(botScreen, 0, 0, 128, 64, lvl, OB);
        lbBootFrame(); delay(30);
    }
}

void playBootCheckSequence() {
    if (!botReady && !topReady) return;
    char songs[12]; snprintf(songs, sizeof(songs), "%d", totalTracks);
    char lv[8];     snprintf(lv, sizeof(lv), "LV%u", (unsigned)myPet.level);
    struct Row { const char* label; const char* val; bool ok; };
    const Row rows[5] = {
        { "SD CARD", sdAvailable ? "OK" : "NONE", sdAvailable },
        { "SONGS",   songs, totalTracks > 0 },
        { "MIC",     "OK",  true },
        { "RADIO",   "OK",  true },
        { "SAVE",    lv,    true },
    };
    unsigned long t0 = millis();
    int beeped = -1;
    while (millis() - t0 < 1250) {
        unsigned long e = millis() - t0;
        if (botReady) {
            botScreen.clearDisplay();
            botScreen.fillRoundRect(0, 0, 128, 10, 2, OW);
            oText(botScreen, 3, 7, "SYSTEM CHECK", &TomThumb, OB);
            oText(botScreen, 128 - oTextW(botScreen, myPet.uniqueID) - 3, 7, myPet.uniqueID, &TomThumb, OB);
            int shown = min(5, (int)(e / 140) + 1);
            for (int i = 0; i < shown; i++) {
                int y = 19 + i * 9;
                oText(botScreen, 4, y, rows[i].label, &Org_01);
                for (int x = 44; x < 96; x += 3) botScreen.drawPixel(x, y - 1, OW);
                if (e > (unsigned long)(i * 140 + 80)) {
                    int w = oTextW(botScreen, rows[i].val) + 6;
                    if (rows[i].ok) { botScreen.fillRoundRect(124 - w, y - 6, w, 8, 2, OW); oText(botScreen, 127 - w, y, rows[i].val, &Org_01, OB); }
                    else { botScreen.drawRoundRect(124 - w, y - 6, w, 8, 2, OW); oText(botScreen, 127 - w, y, rows[i].val, &Org_01); }
                    if (beeped < i) { beeped = i; lbNote(rows[i].ok ? 2093 : 523, 20); }
                }
            }
        }
        if (topReady) {                      // eyes "load" meanwhile
            topScreen.clearDisplay();
            lbAnim.init = false;
            lbDrawEye(topScreen, LB_EYE_LX, LB_EYE_Y, false, LB_STYLES[EYE_LOADING], 0, millis());
            lbDrawEye(topScreen, LB_EYE_RX, LB_EYE_Y, true,  LB_STYLES[EYE_LOADING], 0, millis());
        }
        lbBootFrame();
    }
    stopHardwareTone();
    // wake: eyes ease open into a happy face
    lbAnim.init = false;
    overrideExpr = EYE_VERY_HAPPY;
    overrideExprEndTime = millis() + 1800;
    inFaceMode = true; lastModeSwitchTime = millis(); nextToggleDeadline = millis() + 12000;
    executeTapticClick(60);
}
