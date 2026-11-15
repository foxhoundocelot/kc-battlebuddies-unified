// ========================================================================================
// FACE MODULE :: ui/face_dual_oled/eyes.h          (FACE_MODULE == FACE_DUAL_OLED)
// Two SSD1306 OLEDs on one I2C bus: "eyes" screen (128x32) + "mouth" screen (128x64).
// This file: screens, shared state and the scheduler that decides what each screen shows.
//   face_anime.h       - eyes + mouth for every master expression
//   boombox_screens.h  - radio dial, now-playing, cassette, LED meters, spectrum, VU needles
//   boot.h             - boot animation + start-up check
// ========================================================================================
#pragma once
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#ifndef OLED_EYES_ADDR
  #define OLED_EYES_ADDR  0x3C
#endif
#ifndef OLED_MOUTH_ADDR
  #define OLED_MOUTH_ADDR 0x3D
#endif

Adafruit_SSD1306 topScreen(OLED_SCREEN_WIDTH, OLED_EYES_HEIGHT, &Wire, -1);
Adafruit_SSD1306 botScreen(OLED_SCREEN_WIDTH, OLED_MOUTH_HEIGHT, &Wire, -1);

bool topReady = false;
bool botReady = false;

bool inFaceMode = false;
unsigned long lastModeSwitchTime = 0;
unsigned long nextToggleDeadline = 30000;

int radioBotMode = 0;
unsigned long nextBotToggleTime = 10000;

unsigned long lastBlinkTime = 0;
unsigned long blinkInterval = 3000;
bool isBlinking = false;
int currentLookOffset = 0;
unsigned long nextEyeLookTime = 0;

void setupEyes() {
    delay(250);
    Wire.setPins(I2C_SDA_PIN, I2C_SCL_PIN);
    Wire.begin();
    Wire.setClock(400000);
    topReady = topScreen.begin(SSD1306_SWITCHCAPVCC, OLED_EYES_ADDR, false, false);
    botReady = botScreen.begin(SSD1306_SWITCHCAPVCC, OLED_MOUTH_ADDR, false, false);
    if (topReady) { topScreen.clearDisplay(); topScreen.display(); }
    if (botReady) { botScreen.clearDisplay(); botScreen.display(); }
}

#include "oled_gfx.h"
#include "face_anime.h"
#include "boombox_screens.h"
#include "boot.h"

#ifndef PROFILE_EXPR_WILD
#define PROFILE_EXPR_WILD EYE_CURIOUS     // WILD stance face (a profile can pick its own)
#endif
EyeExpression getStanceExpression() {
    if (myPet.currentHP <= 0 || (currentRecoveryMode == RECOVERING_REGEN && lastBattleWasDefeat)) return PROFILE_EXPR_KNOCKED_OUT;
    if (myPet.currentHP <= (myPet.maxHP * 0.25) || currentRecoveryMode != ACTIVE_NORMAL) return PROFILE_EXPR_HURT;
    if (inCombat) return PROFILE_EXPR_COMBAT;
    if (myPet.currentStance < 4) return PROFILE_STANCE_EXPR[myPet.currentStance];
    if (myPet.currentStance == STANCE_WILD) return PROFILE_EXPR_WILD;
    return PROFILE_HOME_EXPR;
}

// How long each phase lasts in auto mode (face share = face / (face + hide) ~ 30%)
#ifndef LB_FACE_MIN_MS
  #define LB_FACE_MIN_MS  10000
  #define LB_FACE_MAX_MS  16000
  #define LB_HIDE_MIN_MS  20000
  #define LB_HIDE_MAX_MS  30000
#endif

// Bottom-screen modes (also displayOverrideMode 2..5)
enum LBBotMode { LB_TAPE = 0, LB_LEDS, LB_SPECTRUM, LB_NEEDLES, LB_BOT_COUNT };

// A short burst of "channel change" static when the bottom screen switches mode
static unsigned long lbStaticUntil = 0;
static bool lbDrawStaticBurst(unsigned long t) {
    if (t >= lbStaticUntil || !botReady) return false;
    botScreen.clearDisplay();
    for (int i = 0; i < 500; i++) botScreen.drawPixel(random(0, 128), random(0, 64), OW);
    int band = random(0, 56); botScreen.fillRect(0, band, 128, 3, OI);
    botScreen.display();
    return true;
}
static void lbDrawBottom(int mode, uint16_t l, uint16_t r, unsigned long t) {
    static int lastMode = -1;
    if (mode != lastMode) { if (lastMode >= 0) lbStaticUntil = t + 160; lastMode = mode; }
    if (lbDrawStaticBurst(t)) { lbFeedLevels(l, r, t); return; }
    switch (mode) {
        case LB_TAPE:     drawCassetteTape(t); lbFeedLevels(l, r, t); break;
        case LB_LEDS:     drawVUMeterHorizontal(l, r); break;
        case LB_SPECTRUM: drawVUMeterVertical(l, r); break;
        default:          drawVUNeedles(l, r); break;
    }
}

static void lbBlinkTick(unsigned long t) {
    if (!isBlinking && t - lastBlinkTime > blinkInterval) { isBlinking = true; lastBlinkTime = t; }
    if (isBlinking && t - lastBlinkTime > 150) {
        isBlinking = false; lastBlinkTime = t;
        blinkInterval = (random(0, 5) == 0) ? 180 : random(2000, 6000);    // sometimes a double blink
    }
}

void updateEyes() {
    if (!topReady && !botReady) return;
    unsigned long t = millis();
    static unsigned long lastDrawTime = 0;
    if (t - lastDrawTime < 40) return;          // ~25 fps
    lastDrawTime = t;

    EyeExpression currentExpr = getStanceExpression();
    if (currentExpr == EYE_OFFLINE || currentExpr == EYE_SLEEPING) overrideExprEndTime = 0;
    else if (t < overrideExprEndTime) currentExpr = overrideExpr;

    bool combatOverride = inCombat || (myPet.currentStance == PLAYFUL);
    if (combatOverride && !inMP3Mode) { inFaceMode = true; lastModeSwitchTime = t; }

    // ---------------- MP3 mode: eyes groove, mouth screen shows the deck / meters ----------------
    if (inMP3Mode) {
        uint16_t vu = isAudioPaused ? 0 : audio.getVUlevel();
        // ESP32-audioI2S packs both channels: high byte = LEFT, low byte = RIGHT (0..127 each)
        uint16_t leftVU  = (uint16_t)min(18000UL, (unsigned long)((vu >> 8) & 0xFF) * BOOMBOX_MUSIC_VU_GAIN);
        uint16_t rightVU = (uint16_t)min(18000UL, (unsigned long)(vu & 0xFF) * BOOMBOX_MUSIC_VU_GAIN);

        // now-playing card: 4 s whenever the track changes, and 4 s out of every 25 s
        static String lastTrack = "";
        static unsigned long cardUntil = 0;
        if (!(currentTrackName == lastTrack)) { lastTrack = currentTrackName; cardUntil = t + 4000; }
        if (t < cardUntil || t % 25000 < 4000) drawNowPlaying(t);
        else {
            static EyeExpression mp3Expr = EYE_ROCKING;
            static unsigned long nextMp3ExprTime = 0;
            if (t > nextMp3ExprTime) {
                int r = random(0, 4);
                mp3Expr = r == 0 ? EYE_ROCKING : r == 1 ? EYE_CHILL_NOD : r == 2 ? EYE_HAPPY : EYE_HEART;
                if (isAudioPaused) mp3Expr = EYE_SLEEPY;
                nextMp3ExprTime = t + random(3000, 8000);
            }
            lbBlinkTick(t);
            drawAnimeFace(t, mp3Expr, 0, isBlinking, false);
        }

        static unsigned long nextMp3BotToggleTime = 0;
        static int mp3BotMode = LB_LEDS;
        if (displayOverrideMode >= 2) mp3BotMode = displayOverrideMode - 2;
        else if (t > nextMp3BotToggleTime) { mp3BotMode = (mp3BotMode + 1) % LB_BOT_COUNT; nextMp3BotToggleTime = t + 15000; }
        lbDrawBottom(mp3BotMode, leftVU, rightVU, t);
        return;
    }

#if FEATURE_BOOMBOX
    if (displayOverrideMode == 0 && !combatOverride) {
        if (t > nextToggleDeadline) {
            inFaceMode = !inFaceMode;
            lastModeSwitchTime = t;
            // Face about 30% of the time: ~11 s of face, then ~26 s of radio / tape / meters
            if (inFaceMode) {
                nextToggleDeadline = t + random(LB_FACE_MIN_MS, LB_FACE_MAX_MS + 1);
                uint16_t ms; overrideExpr = pickIdleExpression(ms); overrideExprEndTime = t + ms;   // fresh face each time
            } else nextToggleDeadline = t + random(LB_HIDE_MIN_MS, LB_HIDE_MAX_MS + 1);
        }
    }
    bool showFace = combatOverride || (displayOverrideMode == 1) || (displayOverrideMode == 0 && inFaceMode);
    if (isHiding) showFace = false;
#else
    bool showFace = true;
#endif

    if (showFace) {
        if (!isCalibrating && t >= overrideExprEndTime && t > nextEyeLookTime) {
            currentLookOffset = random(-4, 5);
            if (random(0, 5) < 2) { uint16_t ms; overrideExpr = pickIdleExpression(ms); overrideExprEndTime = t + ms; }
            nextEyeLookTime = t + random(800, 3500);
        }
        lbBlinkTick(t);
        lbBeat = oApproach(lbBeat, min(1.0f, ambientMicLevel / 18000.0f), 0.3f);
        drawAnimeFace(t, currentExpr, currentLookOffset, isBlinking, true);
    } else {
        drawRadioTuner(t);
        if (displayOverrideMode > 1) lbDrawBottom(displayOverrideMode - 2, ambientMicLevel, ambientMicLevel, t);
        else {
            if (t > nextBotToggleTime) {
                int r = random(0, 10);
                radioBotMode = r < 5 ? LB_TAPE : r < 7 ? LB_LEDS : r < 9 ? LB_SPECTRUM : LB_NEEDLES;
                nextBotToggleTime = t + random(10000, 25000);
            }
            lbDrawBottom(radioBotMode, ambientMicLevel, ambientMicLevel, t);
        }
    }
}
