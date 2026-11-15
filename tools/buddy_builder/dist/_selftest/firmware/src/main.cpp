// ========================================================================================
//  KHAOS BATTLE BUDDIES — UNIFIED FIRMWARE   (Khaos Continuum)
//  One codebase for every creature. Marlin-style: you configure, you don't rewrite.
//
//  TABS (in the order they are pasted into this one build — later tabs use earlier ones)
//   Configuration.h          <- START HERE: which creature, owner, firewall
//   Configuration_adv.h      timings, debug, fair-play budget
//   profiles/                one file per creature: stats, moves, faces, sounds, reactions
//   boards/                  pin maps (a profile picks one)
//   master/                  THE MASTER LISTS every creature shares:
//                              moves.h, expressions.h, sound_ids.h + sounds.h,
//                              idles.h, reactions.h, flavor_text.h, arcade_quips.h
//   core/                    battle brain, radio packets, console, save format, SanityCheck
//   hal/                     hardware: buzzer, haptics (coin/taptic), SD + USB drive, I2S + mic
//   ui/                      face modules: face_st7920 (Gamma), face_dual_oled (Lil Boom), face_none
//   features/                optional extras: boombox (MP3 + radio screens + mic wake)
//   games/                   arcade carts (FEATURE_ARCADE)
//   main.cpp                 setup() / loop() — the same for every creature
// ========================================================================================

// ---------- 1. Libraries ----------
#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <pgmspace.h>
#include <SPI.h>
#include <SD.h>
#include <SD_MMC.h>
#include <Wire.h>
#include "Audio.h"
#include <USB.h>
#include <USBMSC.h>
#include <driver/i2s.h>
extern "C" {
    #include "ff.h"
    #include "diskio.h"
    #include "esp_vfs_fat.h"
}

// ---------- 2. Configuration ----------
#include "Configuration.h"
#include "core/module_ids.h"

// ---------- 3. Shared types + master lists (before the profile, which picks from them) ----------
#include "core/types.h"
#include "core/emoji.h"
#include "master/expressions.h"
#include "master/moves.h"
#include "master/sound_ids.h"
#include "master/reactions.h"
#include "master/idles.h"

// ---------- 4. The creature ----------
#include "profiles/profiles.h"
#include PROFILE_BOARD_FILE
#include "core/derived.h"
#include "core/SanityCheck.h"
#include "master/arcade_quips.h"

// ---------- 5. Core state + API ----------
#include "core/state.h"
#include "core/api.h"
#include "core/hybrid_api.h"          // only used by KC_HYBRID builds (buddy + built-in screen)

// ---------- 6. Hardware ----------
#include "hal/buzzer.h"
#include "hal/haptics.h"
#include "hal/audio_i2s.h"
#include "master/sounds.h"
#include "features/boombox_state.h"

// ---------- 7. Face module (screen) ----------
#if   FACE_MODULE == FACE_ST7920_HANDHELD
  #include "ui/face_st7920/module.h"
#elif FACE_MODULE == FACE_DUAL_OLED
  #include "ui/face_dual_oled/module.h"
#else
  #include "ui/face_none.h"
#endif

#include "hal/storage.h"

// ---------- 8. Features ----------
#if FEATURE_BOOMBOX
  #include "features/boombox.h"
#endif

// ---------- 9. Battle core + personality glue ----------
#include "core/kc_core.h"
#include "core/hooks.h"

// ========================================================================================
// SETUP
// ========================================================================================
void setup() {
    Serial.begin(SERIAL_BAUD);
#if ARDUINO_USB_CDC_ON_BOOT && ARDUINO_USB_MODE
    Serial.setTxTimeoutMs(0);   // never stall when no PC is listening
#endif
    delay(300);

    hapticsInit();
    buzzerInit();
    uiSetup();
    uiBoot();

    Serial.println("\n==========================================");
    Serial.printf ("   KC BATTLE BUDDY: %s\n", PROFILE_NAME);
    Serial.printf ("   board: %s | core %s\n", BOARD_NAME, KC_CORE_VERSION);
    Serial.println("==========================================");

    if (!validateMasterMoves()) Serial.println("[MOVES] Master move list has problems (see above).");
    loadProfileMoves(PROFILE_MOVES);

#if HAS_MIC
    initMic();
#endif
    initSDCard();
    checkUSBDriveModeAtBoot();          // hold the drive button at power-on

    initializeCreatureProfile();        // load save, then lock identity to the profile
    resetMoveCharges();
    audioStartTask();

#if FEATURE_BOOMBOX
    boomboxSetup();
#endif

    sfx_ibm_boot();
    kcCoreSetupRadio();                 // WiFi + ESP-NOW
    uiBootDone();                       // boot check screen + wake-up face
}

// ========================================================================================
// LOOP
// ========================================================================================
// Names any part of the loop that blocks for 250 ms+ (at most one line per 15 s)
#define KC_TIME(name, call) do { unsigned long _t = millis(); call; unsigned long _d = millis() - _t; \
    static unsigned long _last = 0; if (_d >= 250 && millis() - _last > 15000) { _last = millis(); Serial.printf("[SLOW] %s took %lums\n", name, _d); } } while (0)

void loop() {
    KC_TIME("buzzer", buzzerService());          // end non-blocking chirps
    KC_TIME("serial", kcCoreSerialPoll());       // Serial Monitor commands ("help")
#if FEATURE_BOOMBOX
    KC_TIME("boombox", boomboxLoop());           // buttons, volume knob, mic
#endif
    KC_TIME("ui", uiUpdate());                   // screen / face / menus / games
    KC_TIME("core", kcCoreLoop());               // radio, battles, recovery, idle chatter
    delay(2);
}
