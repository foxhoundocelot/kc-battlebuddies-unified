// ========================================================================================
// KC BATTLE BUDDIES CORE :: core/hybrid_api.h
// The few calls that join a buddy and a built-in handheld on one board (KC_HYBRID builds).
// The buddy (main.cpp) and the handheld (handheld/hh_main.cpp) are separate .cpp files, so
// this header is the only thing they share.
// ========================================================================================
#pragma once
#include <Arduino.h>

// --- provided by the buddy side (core) ---
extern void (*kcTxTap)(const uint8_t* data, int len);                 // handheld hooks in here
void kcHybridCoreRecv(const uint8_t* mac, const uint8_t* data, int len); // feed a packet to the buddy
const char* kcHybridBuddyName();

// --- provided by the handheld side ---
void hhHybridStart();                         // after the buddy's radio is up
void hhHybridConsole(const String& cmd);      // "ui <command>" from the Serial Monitor
