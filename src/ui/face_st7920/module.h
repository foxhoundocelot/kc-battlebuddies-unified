// ========================================================================================
// FACE MODULE :: ui/face_st7920/module.h            (FACE_MODULE == FACE_ST7920_HANDHELD)
// 128x64 ST7920 LCD + 6-button pad: full-screen face, mini HUD face, speech bubbles,
// mini-game menu, settings and the arcade carts (games/). Gamma Game's screen.
// Implements the face-module API from core/api.h.
// ========================================================================================
#pragma once
#include <U8g2lib.h>

U8G2_ST7920_128X64_F_SW_SPI u8g2(U8G2_R0, LCD_SCK_PIN, LCD_MOSI_PIN, LCD_CS_PIN, /* reset=*/ U8X8_PIN_NONE);

// ---- Shared face state ----
EyeExpression overrideExpr = PROFILE_HOME_EXPR;   // full-screen face expression
unsigned long overrideExprEndTime = 0;
int16_t currentStreak = 0;
uint8_t consecutiveDamage = 0;
unsigned long lastGoodPlayTime = 0;
unsigned long lastBadPlayTime  = 0;
char currentSpeech[40] = "";
unsigned long speechBubbleEndTime = 0;
unsigned long nextPeriodicChatterTime = 0;

// Forward declarations used across the tabs below
void setMiniFaceReaction(EyeExpression expr, uint16_t durationMs);
void triggerLossSequence();
void checkPeriodicChatter(unsigned long now);
void drawGameBottomHUD(const char* defaultText = nullptr);
void renderFaceSpeechBubble(int anchorX, int anchorY, const char* text);
void recordGoodPlay(int streakAdd = 1);
void recordBadPlay();
void evaluatePlaySessionScore(uint16_t score);

#include "gfx.h"
#include "face.h"
#include "speech.h"
#include "splash.h"
#include "../../games/arcade_common.h"
#include "../../games/cart1_invaders.h"
#include "../../games/cart2_maze.h"
#include "../../games/cart3_paddle.h"
#include "../../games/cart4_crawler3d.h"
#include "../../games/cart5_monster_battle.h"
#include "menu_engine.h"

// ---------------- Face-module API ----------------
void uiSetup() {
    pinMode(PIN_PAD_UP, INPUT_PULLUP);   pinMode(PIN_PAD_DOWN, INPUT_PULLUP);
    pinMode(PIN_PAD_LEFT, INPUT_PULLUP); pinMode(PIN_PAD_RIGHT, INPUT_PULLUP);
    pinMode(PIN_BTN_A, INPUT_PULLUP);    pinMode(PIN_BTN_B, INPUT_PULLUP);
    delay(400);
    u8g2.begin();
}

void uiBoot() {
    playKCSplashSequence();          // logo stays up while SD / radio start
    nextPeriodicChatterTime = millis() + 4000;
    carts[0].init();
}

// Called at the end of setup(): system check with the real results, then the face wakes.
void uiBootDone() {
    arcadeLoadHiScores();
    playBootCheckSequence();
    currentSysState = STATE_IDLE_FACE;          // say hello before the attract demos start
    nextStateCycleTime = millis() + 6000;
    nextPeriodicChatterTime = millis() + 8000;
}

void uiUpdate() { handheldUpdate(); }

void uiTick() { }   // the LCD redraws from uiUpdate(); short waits only need the buzzer serviced

// Short reactions show on the mini HUD face; long ones also change the full-screen face.
void uiShowExpression(EyeExpression e, uint16_t ms) {
    setMiniFaceReaction(e, ms);
    if (ms >= 2500) overrideExpr = e;
}

void uiShowMessage(const char* l1, const char* l2, const char* l3) {
    u8g2.clearBuffer();
    uiTitleBar(PROFILE_SHORT_NAME, myPet.uniqueID);
    uiPanel(4, 13, 119, 46);
    u8g2.setFont(u8g2_font_6x10_tr); uiCenterStr(64, 27, l1);
    uiDither(14, 30, 100, 1, 2);
    u8g2.setFont(u8g2_font_4x6_tr);  uiCenterStr(64, 41, l2); uiCenterStr(64, 50, l3);
    u8g2.sendBuffer();
}

static const char* const UI_SYS_NAMES[] = { "IDLE_FACE", "DEMO", "MENU", "PLAYING", "REWARD", "SETTINGS" };

void uiDeviceHelp() { Serial.println(" (screen: any button opens the mini-game menu; hold B in a game = quit)"); }

void uiDeviceStatus() {
    Serial.printf(" Screen: %s | Cart %d | Score %u | Lives %d\n",
        UI_SYS_NAMES[currentSysState], runningGameIndex + 1, (unsigned)activeSessionScore, arcadeLives);
}

const char* uiDebugTag() {
    static char tag[48];
    snprintf(tag, sizeof(tag), "%s game %d score %u lives %d", inCombat ? "BATTLE" : UI_SYS_NAMES[currentSysState],
             runningGameIndex + 1, (unsigned)activeSessionScore, arcadeLives);
    return tag;
}

bool uiCommand(const String& cmd) { return false; }
