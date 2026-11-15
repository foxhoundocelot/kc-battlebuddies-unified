// ========================================================================================
// FACE MODULE :: ui/face_dual_oled/module.h          (FACE_MODULE == FACE_DUAL_OLED)
// Two SSD1306 OLEDs: anime eyes + mouth. Lil Boom / DAZI style.
// Implements the face-module API from core/api.h.
// ========================================================================================
#pragma once

// ---- Shared face state ----
EyeExpression overrideExpr = PROFILE_HOME_EXPR;
unsigned long overrideExprEndTime = 0;

#include "eyes.h"

// ---------------- Face-module API ----------------
void uiSetup() { setupEyes(); }
void uiBoot()  { playBootSequence(); }
void uiBootDone() { playBootCheckSequence(); }
void uiUpdate() { updateEyes(); }
void uiTick()  { updateEyes(); }      // updateEyes() throttles itself to ~25 fps

// Show an expression for a while. Reactions may pull the face up from the radio/tape screens,
// but the same reaction repeating (e.g. radar handshakes every few seconds) is ignored for
// 30 s, and a reaction only keeps the face up for its own duration — so he still spends
// most of his time on the boombox screens (see LB_FACE_SHARE in eyes.h).
void uiShowExpression(EyeExpression e, uint16_t ms) {
    unsigned long now = millis();
    static unsigned long lastPull = 0;
    static EyeExpression lastExpr = EYE_COUNT;
    if (e == lastExpr && now - lastPull < 30000) return;
    lastExpr = e; lastPull = now;
    overrideExpr = e;
    overrideExprEndTime = now + ms;
    if (!inFaceMode && ms >= 1500) {
        inFaceMode = true;
        lastModeSwitchTime = now;
        nextToggleDeadline = now + max((unsigned long)ms + 2000UL, 6000UL);
    }
}

// No text area on the eyes: speech goes to the Serial Monitor, and the mouth "talks".
void uiSay(const char* text, uint16_t durationMs) {
    Serial.printf("[%s] \"%s\"\n", PROFILE_SHORT_NAME, text);
    lbTalkUntil = millis() + 200 + strlen(text) * 55UL;
}

void uiShowMessage(const char* l1, const char* l2, const char* l3) {
    Serial.printf("[%s] %s | %s | %s\n", PROFILE_SHORT_NAME, l1, l2, l3);
    if (botReady) {
        botScreen.clearDisplay();
        botScreen.fillRoundRect(0, 0, 128, 12, 3, OW);
        oTextC(botScreen, 64, 9, l1, &Org_01, OB);
        botScreen.drawRoundRect(0, 14, 128, 50, 4, OW);
        oTextC(botScreen, 64, 32, l2, &Org_01);
        oTextC(botScreen, 64, 46, l3, &Org_01);
        botScreen.display();
    }
}

void uiDeviceHelp() { }
void uiDeviceStatus() { Serial.printf(" OLEDs: eyes %s | mouth %s\n", topReady ? "ok" : "MISSING", botReady ? "ok" : "MISSING"); }

const char* uiDebugTag() {
    static char tag[48];
#if FEATURE_BOOMBOX
    snprintf(tag, sizeof(tag), "MP3 %s | disp %d%s", inMP3Mode ? "on" : "off", displayOverrideMode, isHiding ? " | hiding" : "");
#else
    snprintf(tag, sizeof(tag), "face %s", exprName(overrideExpr));
#endif
    return tag;
}

bool uiCommand(const String& cmd) { return false; }
