// ========================================================================================
// FACE MODULE (ST7920 handheld) :: ui/face_st7920/menu_engine.h
// Cartridge table, score rewards, menu, settings, handheld state machine.
// ========================================================================================
#pragma once

// ========================================================================================
// 🎯 GAME LIST & ENGINE DISPATCHER (5 CARTRIDGES)
// ========================================================================================
typedef void (*GameInitFunc)();
typedef void (*GameUpdateFunc)(bool);

struct GameModule {
    GameInitFunc init;
    GameUpdateFunc update;
};

GameModule carts[5] = {
    { initInvaders,    updateInvaders    },
    { initPacMaze,     updatePacMaze     },
    { initPaddleGame,  updatePaddle      },
    { init3DGame,      update3DGame      },
    { initPokemonGame, updatePokemonGame }
};

// ========================================================================================
// 🏆 HIGH SCORES — kept in /arcade.dat on the SD card (separate from /save.dat, whose
// layout must never change). Falls back to RAM-only when there is no card.
// ========================================================================================
uint16_t arcadeHiScores[5] = { 0, 0, 0, 0, 0 };
bool arcadeHiLoaded = false;

void arcadeLoadHiScores() {
    arcadeHiLoaded = true;
#ifndef KC_SIM
    if (!sdAvailable || !KC_SD.exists("/arcade.dat")) return;
    File f = KC_SD.open("/arcade.dat", FILE_READ);
    if (!f) return;
    if (f.size() >= sizeof(arcadeHiScores)) f.read((uint8_t*)arcadeHiScores, sizeof(arcadeHiScores));
    f.close();
#endif
}
void arcadeSaveHiScores() {
#ifndef KC_SIM
    if (!sdAvailable) return;
    File f = KC_SD.open("/arcade.dat", FILE_WRITE);
    if (!f) return;
    f.write((const uint8_t*)arcadeHiScores, sizeof(arcadeHiScores));
    f.close();
#endif
}

// ---- results screen state ----
struct RewardInfo {
    unsigned long start;
    uint16_t score, hi, xp;
    uint8_t oldTrust, newTrust;
    char rank;
    bool newHi;
} reward;

void evaluatePlaySessionScore(uint16_t score) {
    currentSysState = STATE_SCORE_REWARD;
    rewardEndTime = millis() + 6000;

    uint16_t xpReward = 10;
    uint8_t trustReward = 1;
    char rank = 'C';

    if (score >= 250) {
        xpReward = 120; trustReward = 10; rank = 'S';
        myPet.itemHealCharges++;
        overrideExpr = EYE_VERY_HAPPY;
        uiSay("Overclocked! Keep up!", 4500);
        executeCoinVibration(300);
        sfx_victory_smug();
    } else if (score >= 120) {
        xpReward = 60; trustReward = 6; rank = 'A';
        overrideExpr = EYE_SMUG;
        uiSay("Finally, competent inputs.", 4000);
        executeCoinPulse(80); delay(40); executeCoinPulse(80);
        sfx_victory_smug();
    } else if (score >= 40) {
        xpReward = 25; trustReward = 3; rank = 'B';
        overrideExpr = EYE_HAPPY;
        uiSay("Not bad for a meatbag.", 3500);
        executeCoinPulse(60);
        sfx_happy_chitter();
    } else {
        overrideExpr = EYE_DISAPPOINTED;
        uiSay("Great, you got us killed!", 4500);
        executeCoinPulse(30);
        triggerBuzzerChirp(300, 80);
    }

    if (!arcadeHiLoaded) arcadeLoadHiScores();
    reward.start = millis();
    reward.score = score; reward.xp = xpReward; reward.rank = rank;
    reward.oldTrust = myPet.trustLevel;
    reward.newHi = (runningGameIndex < 5) && score > arcadeHiScores[runningGameIndex] && score > 0;
    if (reward.newHi) { arcadeHiScores[runningGameIndex] = score; arcadeSaveHiScores(); }
    reward.hi = (runningGameIndex < 5) ? arcadeHiScores[runningGameIndex] : score;

    myPet.trustLevel = constrain(myPet.trustLevel + trustReward, 0, 100);
    reward.newTrust = myPet.trustLevel;
    processPlayExperience(xpReward);
    myPet.totalPlayInteractions++;

    char telBuffer[64];
    snprintf(telBuffer, sizeof(telBuffer), "Score: %d | +%d Trust", score, trustReward);
    broadcastTelemetryPacket(telBuffer);
    saveGameData();
}

// ========================================================================================
// 🕹️ MINI-GAME MENU — cartridge carousel
// ========================================================================================
static const char* const MENU_TAGLINES[TOTAL_MENU_ITEMS] = {
    "THEY SWOOP. YOU SHOOT.",
    "EAT CHIPS. DODGE DRONES.",
    "SMASH THE FIREWALL.",
    "FIND THE PORTAL.",
    "CATCH 'EM IN THE GRASS.",
    "VOLUME, SYSTEM, CREDITS."
};
float menuSlide = 0;            // pixels; eases to 0 after a move
unsigned long menuEnterTime = 0;

// The art on each cartridge label (fits in 30 x 18 at x,y)
static void menuDrawCartArt(uint8_t idx, int x, int y, unsigned long now) {
    switch (idx) {
        case 0: {   // invaders + ship
            bool f = (now / 400) % 2;
            uiDrawXBMScaled(x + 7, y + 1, SPR_UFO_A_W, SPR_UFO_A_H, f ? SPR_UFO_A : SPR_UFO_B, 2);
            u8g2.drawXBMP(x + 11, y + 13, SPR_SHIP_W, SPR_SHIP_H, SPR_SHIP);
            if ((now / 150) % 4 != 0) u8g2.drawVLine(x + 14, y + 10 - (int)((now / 60) % 4), 2);
            break; }
        case 1: {   // maze corridor with chips and the hound
            u8g2.drawFrame(x + 1, y + 1, 28, 16);
            u8g2.drawHLine(x + 1, y + 6, 10); u8g2.drawHLine(x + 19, y + 6, 10);
            u8g2.drawFrame(x + 10, y + 10, 10, 3);
            int hx = (int)((now / 80) % 20);
            for (int i = 4; i < 26; i += 4) if (i > hx + 4) u8g2.drawPixel(x + i, y + 3);
            u8g2.drawXBMP(x + 1 + hx, y + 1, SPR_HOUND_R1_W, SPR_HOUND_R1_H, (now / 150) % 2 ? SPR_HOUND_R1 : SPR_HOUND_R2);
            break; }
        case 2: {   // bricks, ball, paddle
            for (int r = 0; r < 3; r++) for (int c = 0; c < 5; c++)
                if (!(r == 2 && c == 3)) { if (r == 0) u8g2.drawBox(x + 1 + c * 6, y + 1 + r * 4, 5, 3); else u8g2.drawFrame(x + 1 + c * 6, y + 1 + r * 4, 5, 3); }
            int t = (int)((now / 60) % 16);
            int bx = x + 8 + (t < 8 ? t : 16 - t) * 2, by = y + 15 - (t < 8 ? t : 16 - t) / 2;
            u8g2.drawBox(bx, by - 2, 2, 2);
            u8g2.drawBox(x + 9, y + 16, 12, 2);
            break; }
        case 3: {   // first-person corridor
            u8g2.drawFrame(x + 11, y + 5, 8, 7);
            u8g2.drawLine(x + 1, y, x + 11, y + 5);   u8g2.drawLine(x + 29, y, x + 19, y + 5);
            u8g2.drawLine(x + 1, y + 17, x + 11, y + 11); u8g2.drawLine(x + 29, y + 17, x + 19, y + 11);
            uiDither(x + 12, y + 6, 6, 5, 2);
            if ((now / 300) % 2) { u8g2.drawPixel(x + 6, y + 6); u8g2.drawPixel(x + 6, y + 7); }    // torch
            break; }
        case 4:     // monster
            u8g2.drawXBMP(x + 7, y + 1 + ((now / 300) % 2), SPR_RAPTOR_W, SPR_RAPTOR_H, SPR_RAPTOR);
            break;
        default:    // settings gear
            uiIconGear(x + 15, y + 9, 5, now / 400.0f);
            break;
    }
}

// One cartridge. scale 1 = selected, 0 = small neighbour (outline only)
static void menuDrawCart(uint8_t idx, int cx, int top, bool selected, unsigned long now) {
    int w = selected ? 40 : 30, h = selected ? 30 : 24;
    int x = cx - w / 2, y = top + (selected ? 0 : 4);
    if (selected) {
        u8g2.setDrawColor(0); u8g2.drawBox(x - 1, y - 1, w + 3, h + 3); u8g2.setDrawColor(1);
        u8g2.drawRFrame(x, y, w, h, 3);
        u8g2.drawHLine(x + 3, y + h, w - 3); u8g2.drawVLine(x + w, y + 3, h - 3);     // shadow
        u8g2.setDrawColor(0); u8g2.drawBox(x + w - 6, y, 6, 3); u8g2.setDrawColor(1);  // corner notch
        u8g2.drawLine(x + w - 6, y, x + w - 3, y + 3); u8g2.drawHLine(x + w - 3, y + 3, 3);
        u8g2.drawRFrame(x + 4, y + 4, 32, 20, 2);                                       // label
        menuDrawCartArt(idx, x + 5, y + 5, now);
        for (int i = 0; i < 5; i++) u8g2.drawVLine(x + 12 + i * 4, y + h - 4, 2);       // grip ridges
    } else {
        u8g2.drawRFrame(x, y, w, h, 3);
        u8g2.setDrawColor(0); u8g2.drawBox(x + w - 5, y, 5, 3); u8g2.setDrawColor(1);
        uiDither(x + 3, y + 3, w - 6, h - 9, 1);
    }
}

void renderMenu() {
    unsigned long now = millis();
    if (!arcadeHiLoaded) arcadeLoadHiScores();
    menuSlide = uiApproach(menuSlide, 0, 0.32f);
    if (fabsf(menuSlide) < 0.5f) menuSlide = 0;
    int slide = (int)menuSlide;

    u8g2.clearBuffer();
    char right[12];
    if (selectedMenuIndex < 5 && arcadeHiScores[selectedMenuIndex]) snprintf(right, sizeof(right), "HI %u", arcadeHiScores[selectedMenuIndex]);
    else snprintf(right, sizeof(right), "%d/%d", selectedMenuIndex + 1, TOTAL_MENU_ITEMS);
    uiTitleBar("GAMMA ARCADE", right);

    // neighbours, then the selected cart on top
    int prev = (selectedMenuIndex + TOTAL_MENU_ITEMS - 1) % TOTAL_MENU_ITEMS;
    int next = (selectedMenuIndex + 1) % TOTAL_MENU_ITEMS;
    menuDrawCart(prev, 14 + slide, 12, false, now);
    menuDrawCart(next, 114 + slide, 12, false, now);
    menuDrawCart(selectedMenuIndex, 64 + slide, 11, true, now);

    // bobbing arrows
    int bob = ((now / 250) % 2) ? 1 : 0;
    u8g2.drawTriangle(36 - bob, 26, 40 - bob, 22, 40 - bob, 30);
    u8g2.drawTriangle(92 + bob, 26, 88 + bob, 22, 88 + bob, 30);

    // title + page dots
    u8g2.setFont(u8g2_font_6x10_tr);
    uiCenterStr(64 + slide / 2, 51, menuTitles[selectedMenuIndex]);
    for (int i = 0; i < TOTAL_MENU_ITEMS; i++) {
        int dx = 64 - (TOTAL_MENU_ITEMS * 5) / 2 + i * 5;
        if (i == selectedMenuIndex) u8g2.drawBox(dx, 53, 3, 2); else u8g2.drawPixel(dx + 1, 54);
    }

    // A pulse ring on first entry so the eye lands on the cart
    if (now - menuEnterTime < 300) { int r = (int)((now - menuEnterTime) / 12); u8g2.setDrawColor(2); u8g2.drawRFrame(44 - r / 2, 9 - r / 4, 40 + r, 34 + r / 2, 4); u8g2.setDrawColor(1); }

    drawGameBottomHUD(MENU_TAGLINES[selectedMenuIndex]);
    u8g2.sendBuffer();
}

// ========================================================================================
// ⚙️ SETTINGS: volumes, system info, credits
// ========================================================================================
void renderSettingsScreen() {
    unsigned long now = millis();
    u8g2.clearBuffer();
    uiTitleBar("SETTINGS", "B:SAVE");

    static const char* const TABS[TOTAL_SETTINGS_ITEMS] = { "SOUND FX", "SPEAKER", "SYSTEM", "CREDITS" };
    u8g2.setFont(u8g2_font_4x6_tr);
    for (int i = 0; i < TOTAL_SETTINGS_ITEMS; i++) {
        int y = 12 + i * 11;
        bool sel = (i == selectedSettingIndex);
        if (sel) { u8g2.drawRBox(1, y, 54, 10, 2); u8g2.setDrawColor(0); }
        switch (i) {
            case 0: uiIconNote(4, y + 1); break;
            case 1: uiIconSpeaker(3, y + 1, true); break;
            case 2: uiIconChip(4, y + 1); break;
            default: uiIconStar(4, y + 1); break;
        }
        u8g2.drawStr(15, y + 7, TABS[i]);
        if (sel) { u8g2.drawStr(49, y + 7, ">"); u8g2.setDrawColor(1); }
    }
    uiDither(57, 11, 1, 44, 2);

    int px = 61;
    char buf[28];
    if (selectedSettingIndex == 0 || selectedSettingIndex == 1) {
        bool piezo = (selectedSettingIndex == 0);
        int val = piezo ? buzzerVolumeLevel : sysVolumeSpeaker, mx = piezo ? 10 : 21;
        u8g2.drawStr(px, 17, piezo ? "PIEZO BUZZER" : "I2S SPEAKER");
        u8g2.setFont(u8g2_font_7x14B_tr);
        if (val == 0) u8g2.drawStr(px, 33, "MUTE");
        else { snprintf(buf, sizeof(buf), "%d", val); u8g2.drawStr(px, 33, buf);
               u8g2.setFont(u8g2_font_4x6_tr); snprintf(buf, sizeof(buf), "/%d", mx); u8g2.drawStr(px + 2 + (val >= 10 ? 14 : 7), 33, buf); }
        u8g2.setFont(u8g2_font_4x6_tr);
        if (piezo) uiSegBar(px, 38, 10, val, 5, 6);
        else       uiSegBar(px, 38, 21, val, 2, 6);
        int ab = ((now / 300) % 2);
        u8g2.drawStr(px, 53, "<"); u8g2.drawStr(px + 58, 53, ">");
        u8g2.drawStr(px + 10 + ab, 53, "ADJUST");
        uiIconSpeaker(px + 40, 47, val > 0);
    } else if (selectedSettingIndex == 2) {
        uint32_t need = getXPForNextLevel(myPet.level);
        snprintf(buf, sizeof(buf), "%s  LV%u", PROFILE_SHORT_NAME, (unsigned)myPet.level); u8g2.drawStr(px, 17, buf);
        uiBar(px, 19, 64, 5, need ? (float)myPet.currentXP / need : 0);
        snprintf(buf, sizeof(buf), "XP %lu/%lu", (unsigned long)myPet.currentXP, (unsigned long)need); u8g2.drawStr(px, 30, buf);
        snprintf(buf, sizeof(buf), "W%u L%u  PLAYS %u", myPet.totalBattlesWon, myPet.totalBattlesLost, myPet.totalPlayInteractions); u8g2.drawStr(px, 37, buf);
        snprintf(buf, sizeof(buf), "SD %s  ID %s", sdAvailable ? "OK" : "--", myPet.uniqueID); u8g2.drawStr(px, 44, buf);
        u8g2.drawStr(px, 51, "ESP32-S3  ST7920");
    } else {
        u8g2.drawStr(px, 17, "KHAOS CONTINUUM");
        uiDither(px, 19, 62, 1, 2);
        snprintf(buf, sizeof(buf), "BUDDY  %s", PROFILE_SHORT_NAME); u8g2.drawStr(px, 27, buf);
        snprintf(buf, sizeof(buf), "OWNER  %s", CONFIG_OWNER_NAME);   u8g2.drawStr(px, 34, buf);
        u8g2.drawStr(px, 41, "STUDIO CWP");
        snprintf(buf, sizeof(buf), "CORE %s", KC_CORE_VERSION);       u8g2.drawStr(px, 48, buf);
        { int ph = (int)((now / 120) % 8); int sz = ph < 4 ? ph : 7 - ph; if (sz) uiTwinkle(122, 49, sz > 2 ? 2 : sz); }
    }

    drawGameBottomHUD("UP/DN TAB   < > ADJUST   B SAVE");
    u8g2.sendBuffer();
}

// ========================================================================================
// 🏁 RESULTS SCREEN — score counts up, rank stamps down, trust bar fills
// ========================================================================================
void renderScoreRewardScreen() {
    unsigned long now = millis();
    unsigned long e = now - reward.start;
    u8g2.clearBuffer();
    uiTitleBar(runningGameIndex < 5 ? menuTitles[runningGameIndex] : "RESULTS", "RESULTS");

    // score count-up (ticks while counting)
    float countT = uiEaseOut(e / 1100.0f);
    unsigned shownScore = (unsigned)(reward.score * countT + 0.5f);
    static unsigned lastTick = 0;
    if (shownScore != lastTick && e < 1100 && (e / 40) % 2) { triggerBuzzerChirp(1800 + (shownScore % 5) * 60, 6); }
    lastTick = shownScore;

    u8g2.setFont(u8g2_font_4x6_tr);
    u8g2.drawStr(42, 17, "SCORE");
    u8g2.setFont(u8g2_font_7x14B_tr);
    char buf[16]; snprintf(buf, sizeof(buf), "%05u", shownScore);
    u8g2.drawStr(42, 31, buf);
    u8g2.setFont(u8g2_font_4x6_tr);
    snprintf(buf, sizeof(buf), "HI %05u", reward.hi);
    u8g2.drawStr(86, 17, buf);
    if (reward.newHi && e > 1200 && (now / 200) % 3) {
        u8g2.drawRBox(86, 21, 38, 9, 2);
        u8g2.setDrawColor(0); u8g2.drawStr(89, 28, "NEW HI!"); u8g2.setDrawColor(1);
    }

    // rank stamp: drops in big, settles with a thump
    if (e > 1150) {
        static bool thumped = false;
        if (e < 1250) thumped = false;
        float s = uiEaseOut((e - 1150) / 220.0f);
        int box = (int)(34 - s * 8);           // 34 -> 26
        int bx = 20 - box / 2, by = 30 - box / 2;
        u8g2.drawRBox(bx, by, box, box, 3);
        u8g2.setDrawColor(0);
        u8g2.setFont(u8g2_font_helvB18_tr);
        char r[2] = { reward.rank, 0 };
        u8g2.drawStr(20 - u8g2.getStrWidth(r) / 2, 30 + 9, r);
        u8g2.setDrawColor(1);
        u8g2.drawRFrame(bx - 2, by - 2, box + 4, box + 4, 4);
        if (s >= 1 && !thumped) { thumped = true; executeCoinPulse(50); triggerBuzzerChirp(reward.rank == 'C' ? 330 : 990, 60); }
        if (reward.rank == 'S' || reward.rank == 'A') {
            for (int i = 0; i < 4; i++) {
                int ph = (int)((now / 100 + i * 2) % 8), sz = ph < 4 ? ph : 7 - ph;
                static const int8_t P[4][2] = { { 4, 14 }, { 36, 13 }, { 3, 46 }, { 37, 47 } };
                if (sz) uiTwinkle(P[i][0], P[i][1], sz > 2 ? 2 : sz);
            }
        }
    } else {
        u8g2.drawRFrame(7, 17, 26, 26, 3);
        u8g2.setFont(u8g2_font_7x14B_tr); u8g2.drawStr(16, 35, "?");
    }

    // XP + trust
    if (e > 1500) {
        u8g2.setFont(u8g2_font_4x6_tr);
        snprintf(buf, sizeof(buf), "+%u XP", reward.xp);
        u8g2.drawStr(42, 41, buf);
        float tt = uiEaseInOut((e - 1500) / 900.0f);
        float trust = (reward.oldTrust + (reward.newTrust - reward.oldTrust) * tt) / 100.0f;
        uiIconHeart(42, 45);
        uiBar(52, 45, 60, 7, trust);
        snprintf(buf, sizeof(buf), "%u", (unsigned)(trust * 100 + 0.5f));
        u8g2.drawStr(115, 51, buf);
        if (reward.newTrust > reward.oldTrust) { snprintf(buf, sizeof(buf), "+%u TRUST", reward.newTrust - reward.oldTrust); u8g2.drawStr(78, 41, buf); }
    }

    drawGameBottomHUD(e > 2500 ? "A: CONTINUE" : "");
    u8g2.sendBuffer();
}

void handheldUpdate() {
    unsigned long now = millis();

    bool upPress    = (digitalRead(PIN_PAD_UP) == LOW);
    bool downPress  = (digitalRead(PIN_PAD_DOWN) == LOW);
    bool leftPress  = (digitalRead(PIN_PAD_LEFT) == LOW);
    bool rightPress = (digitalRead(PIN_PAD_RIGHT) == LOW);
    bool aPress     = (digitalRead(PIN_BTN_A) == LOW);
    bool bPress     = (digitalRead(PIN_BTN_B) == LOW);

    bool anyInput = upPress || downPress || leftPress || rightPress || aPress || bPress;

    // ---- A fight takes over the screen. Games / menus pause and pick up where they were. ----
    static bool wasFighting = false;
    bool recovering = (currentRecoveryMode == RECOVERING_REGEN || currentRecoveryMode == POST_BATTLE_REST);
    if (inCombat && currentSysState != STATE_SETTINGS) {
        if (!wasFighting) { wasFighting = true; uiSay(rivalName[0] ? "Challenger! Let's go." : "Incoming!", 2500); }
        EyeExpression e = (myPet.currentHP * 4 < myPet.maxHP) ? PROFILE_EXPR_HURT : PROFILE_EXPR_COMBAT;
        if (now < miniExprResetTime) e = miniFaceExpr;          // live reactions (hit, crit, attack...)
        drawFullScreenFace(e, (int)(sin(now * 0.004f) * 3.0f));
        return;
    }
    if (wasFighting) {
        wasFighting = false;
        if (currentSysState == STATE_ATTRACT_DEMO || currentSysState == STATE_MENU) currentSysState = STATE_IDLE_FACE;
        nextStateCycleTime = now + 8000;
    }
    // While recovering he stays on his face (no attract demos) and shows REGEN / REST.
    if (recovering && currentSysState == STATE_ATTRACT_DEMO) currentSysState = STATE_IDLE_FACE;

    if (anyInput) {
        lastActivityTime = now;
        if (currentSysState == STATE_ATTRACT_DEMO || currentSysState == STATE_IDLE_FACE) {
            currentSysState = STATE_MENU;
            menuEnterTime = now; menuSlide = 0;
            uiSay("Pick your poison.", 3200);
            executeCoinPulse(40);
            triggerBuzzerChirp(1200, 30);
            delay(150);
            return;
        }
    }

    switch (currentSysState) {
        case STATE_MENU: {
            static unsigned long lastNav = 0;
            if (now - lastNav > 160) {
                if (upPress || leftPress) {
                    selectedMenuIndex--;
                    if (selectedMenuIndex < 0) selectedMenuIndex = TOTAL_MENU_ITEMS - 1;
                    menuSlide = -44;
                    executeCoinPulse(25);
                    triggerBuzzerChirp(1500, 15);
                    lastNav = now;
                } else if (downPress || rightPress) {
                    selectedMenuIndex++;
                    if (selectedMenuIndex >= TOTAL_MENU_ITEMS) selectedMenuIndex = 0;
                    menuSlide = 44;
                    executeCoinPulse(25);
                    triggerBuzzerChirp(1300, 15);
                    lastNav = now;
                }
            }

            if (aPress) {
                if (selectedMenuIndex == 5) {
                    currentSysState = STATE_SETTINGS;
                    selectedSettingIndex = 0;
                    executeCoinPulse(60);
                    triggerBuzzerChirp(1800, 30);
                    delay(200);
                    return;
                } else {
                    runningGameIndex = selectedMenuIndex;
                    activeSessionScore = 0;
                    carts[runningGameIndex].init();
                    currentSysState = STATE_GAME_PLAY;
                    uiSay("Let's go, good match!", 3600);
                    executeCoinPulse(80);
                    triggerBuzzerChirp(2000, 50);
                    delay(200);
                    return;
                }
            }

            if (bPress) {
                currentSysState = STATE_IDLE_FACE;
                nextStateCycleTime = now + 6000;
                executeCoinPulse(30);
                delay(200);
                return;
            }

            if (now - lastActivityTime > MENU_TIMEOUT_MS) {
                currentSysState = STATE_ATTRACT_DEMO;
                runningGameIndex = random(0, 5);
                carts[runningGameIndex].init();
            }

            renderMenu();
            break;
        }

        case STATE_SETTINGS: {
            static unsigned long lastSetNav = 0;
            if (now - lastSetNav > 160) {
                if (upPress) {
                    selectedSettingIndex--;
                    if (selectedSettingIndex < 0) selectedSettingIndex = TOTAL_SETTINGS_ITEMS - 1;
                    executeCoinPulse(20);
                    triggerBuzzerChirp(1200, 15);
                    lastSetNav = now;
                } else if (downPress) {
                    selectedSettingIndex++;
                    if (selectedSettingIndex >= TOTAL_SETTINGS_ITEMS) selectedSettingIndex = 0;
                    executeCoinPulse(20);
                    triggerBuzzerChirp(1000, 15);
                    lastSetNav = now;
                }

                if (selectedSettingIndex == 0) {
                    if (leftPress && buzzerVolumeLevel > 0) {
                        applyBuzzerVolume(buzzerVolumeLevel - 1);
                        triggerBuzzerChirp(1200, 20);
                        lastSetNav = now;
                    }
                    if (rightPress && buzzerVolumeLevel < 10) {
                        applyBuzzerVolume(buzzerVolumeLevel + 1);
                        triggerBuzzerChirp(1600, 20);
                        lastSetNav = now;
                    }
                } else if (selectedSettingIndex == 1) {
                    if (leftPress && sysVolumeSpeaker > 0) {
                        sysVolumeSpeaker--;
                        if (sdAvailable) audio.setVolume(sysVolumeSpeaker);
                        triggerBuzzerChirp(800, 15);
                        lastSetNav = now;
                    }
                    if (rightPress && sysVolumeSpeaker < 21) {
                        sysVolumeSpeaker++;
                        if (sdAvailable) audio.setVolume(sysVolumeSpeaker);
                        triggerBuzzerChirp(1400, 15);
                        lastSetNav = now;
                    }
                }
            }

            if (bPress) {
                currentSysState = STATE_MENU;
                menuEnterTime = now;
                saveGameData();
                executeCoinPulse(40);
                triggerBuzzerChirp(900, 30);
                delay(200);
                return;
            }

            renderSettingsScreen();
            break;
        }

        case STATE_GAME_PLAY: {
            static unsigned long bHoldStart = 0;
            if (bPress) {
                if (bHoldStart == 0) bHoldStart = now;
                if (now - bHoldStart > 1200) {
                    bHoldStart = 0;
                    evaluatePlaySessionScore(activeSessionScore);
                    return;
                }
            } else {
                bHoldStart = 0;
            }

            carts[runningGameIndex].update(false);
            break;
        }

        case STATE_ATTRACT_DEMO: {
            carts[runningGameIndex].update(true);

            if (now >= nextStateCycleTime) {
                currentSysState = STATE_IDLE_FACE;
                nextStateCycleTime = now + random(7000, 11000);

                if (random(0, 3) == 0) {
                    uiSay(PROFILE_IDLE_QUOTES[random(0, PROFILE_IDLE_QUOTE_COUNT)], 4200);
                }

                uint16_t holdMs; overrideExpr = pickIdleExpression(holdMs);   // profile idle list
            }
            break;
        }

        case STATE_IDLE_FACE: {
            int slowOffset = (int)(sin(now * 0.0012f) * 5.0f);
            EyeExpression faceNow = overrideExpr;
            if (recovering && now >= miniExprResetTime) faceNow = lastBattleWasDefeat ? PROFILE_EXPR_HURT : EYE_SLEEPY;
            drawFullScreenFace(faceNow, slowOffset);

            if (now >= nextStateCycleTime && !recovering) {
                currentSysState = STATE_ATTRACT_DEMO;
                runningGameIndex = random(0, 5);
                carts[runningGameIndex].init();
                nextStateCycleTime = now + IDLE_CYCLE_MS;
            }
            break;
        }

        case STATE_SCORE_REWARD: {
            renderScoreRewardScreen();
            if ((aPress || bPress) && now - reward.start > 1600) rewardEndTime = now;   // skip
            if (now >= rewardEndTime) {
                currentSysState = STATE_IDLE_FACE;
                nextStateCycleTime = now + 6000;
            }
            break;
        }
    }
}
