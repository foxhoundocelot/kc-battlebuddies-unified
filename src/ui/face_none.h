// ========================================================================================
// FACE MODULE :: ui/face_none.h                       (FACE_MODULE == FACE_NONE)
// For creatures with no screen (sound + haptics only). Expressions and speech are
// logged to the Serial Monitor so you can still see what the creature "feels".
// ========================================================================================
#pragma once

EyeExpression overrideExpr = PROFILE_HOME_EXPR;
unsigned long overrideExprEndTime = 0;

void uiSetup() { }
void uiBoot()  { }
#ifdef KC_HYBRID
void uiBootDone() { hhHybridStart(); }     // the built-in handheld screen is this buddy's face
#else
void uiBootDone() { }
#endif
void uiUpdate() { }
void uiTick()  { }
void uiShowExpression(EyeExpression e, uint16_t ms) { overrideExpr = e; overrideExprEndTime = millis() + ms; Serial.printf("[%s] (%s)\n", PROFILE_SHORT_NAME, exprName(e)); }
void uiSay(const char* text, uint16_t durationMs) { Serial.printf("[%s] \"%s\"\n", PROFILE_SHORT_NAME, text); }
void uiShowMessage(const char* l1, const char* l2, const char* l3) { Serial.printf("[%s] %s | %s | %s\n", PROFILE_SHORT_NAME, l1, l2, l3); }
void uiDeviceHelp() { }
void uiDeviceStatus() { Serial.println(" Screen: none"); }
const char* uiDebugTag() { return "no screen"; }
bool uiCommand(const String& cmd) { return false; }
