// ========================================================================================
//  KHAOS BATTLE BUDDIES — HANDHELD   (env:handheld_waveshare)
//  Companion screen for your buddy. Same radio + packet formats as the creatures
//  (core/types.h), its own screens. Configure in hh_config.h.
//
//   hh_config.h            <- START HERE: owner, partner, pins, behaviour
//   hh_config_watch.h      the same, for the AMOLED watch (env:watch_amoled)
//   hh_board_*.h           display driver: waveshare2 (LovyanGFX ST7789) / co5300 (watch QSPI)
//   hh_model.h             what the handheld knows (buddies, battle, log, commands)
//   hh_radio.h             ESP-NOW receive queue + signal strength
//   hh_sprites.h           creature sprites (regenerate data with tools/sprite2h.py)
//   hh_spriteshare.h       download buddy sprites over ESP-NOW (cached in flash)
//   hh_touch.h             CST816 touch over Wire (+ tap logging)
//   hh_ui.h                screens
//   hh_console.h           Serial Monitor commands
// ========================================================================================
#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <pgmspace.h>

// USB-CDC Serial can be told not to stall; a UART Serial (CH340 port) doesn't need it
#if ARDUINO_USB_CDC_ON_BOOT
#define HH_SERIAL_TIMEOUT(ms) Serial.setTxTimeoutMs(ms)
#else
#define HH_SERIAL_TIMEOUT(ms) ((void)0)
#endif
#include "../core/types.h"
#include "../core/emoji.h"
#if defined(HH_TARGET_WATCH)
#include "hh_config_watch.h"
#elif defined(HH_TARGET_GHOST)
#include "hh_config_ghost.h"
#else
#include "hh_config.h"
#endif
#include HH_BOARD_FILE
#include "hh_audio.h"
#include "hh_model.h"
#include "hh_steps.h"               // step counter -> wild encounters
#include "hh_radio.h"
#include "hh_sprites.h"
#include "hh_spriteshare.h"
#include "hh_touch.h"
#include "hh_emoji.h"
#include "hh_ui.h"

#ifndef HH_TARGET_WATCH
HH_Display lcd;
#endif
#ifndef HH_TARGET_GHOST
inline bool hhBoardCommand(const String&) { return false; }
#endif
#include "hh_console.h"

static unsigned long lastTouchMs = 0;
static bool dimmed = false;

static void hhReadBattery() {
#if HH_HAS_BATTERY
    static unsigned long next = 0;
    if (millis() < next) return;
    next = millis() + 5000;
    float v = hhBoardBatteryV();
    hhBatteryV = (hhBatteryV == 0) ? v : hhBatteryV * 0.7f + v * 0.3f;
#endif
}

static void wake() {
    lastTouchMs = millis();
    if (dimmed) { dimmed = false; hhDisplayBrightness(hhBrightness); }
}

#ifdef KC_HYBRID
// HYBRID: the buddy (main.cpp) owns setup()/loop(); this screen runs as its own task.
#define HH_SETUP static void hhSetupBody
#define HH_LOOP  static void hhLoopBody
#else
#define HH_SETUP void setup
#define HH_LOOP  void loop
#endif

HH_SETUP() {
#ifndef KC_HYBRID
    Serial.begin(115200);
    HH_SERIAL_TIMEOUT(20);          // short: never stall long when no USB host is listening
    delay(300);
#endif
    Serial.printf("\n=== %s | owner %s | core %s ===\n", HH_DEVICE_NAME, HH_OWNER, KC_CORE_VERSION);

    pinMode(HH_PIN_BOOT_BTN, INPUT_PULLUP);
    hhDisplayBegin();
    canvas.setColorDepth(16);
    canvas.setPsram(true);
    if (!canvas.createSprite(HH_W, HH_H)) Serial.println("[UI] screen buffer alloc FAILED");
    Serial.printf("[UI] %dx%d buffer in PSRAM | free PSRAM %u\n", HH_W, HH_H, (unsigned)ESP.getFreePsram());
    canvas.fillScreen(TFT_BLACK); hhDisplayPush();
    hhDisplayBrightness(hhBrightness);

    hhTouchBegin();
    hhStepsBegin();
    hhAudioBegin();
    hhBootSplash();
    hhCmdSeq = (uint16_t)(esp_random() & 0x7FFF) + 1;   // buddies de-dupe by seq: start somewhere new each boot
    hhSprBegin();
#ifdef KC_HYBRID
    hhRadioBeginHybrid();
    hhAddLog(HHC_INFO, "👻 Screen online - linked to %s", kcHybridBuddyName());
#else
    hhRadioBegin();
    hhAddLog(HHC_INFO, "🚀 Handheld online - scanning ch 1");
#endif
    lastTouchMs = millis();
}

HH_LOOP() {
    unsigned long now = millis();
#ifndef KC_HYBRID
    hhConsolePoll();                // (hybrid: the buddy's console forwards "ui ..." commands)
#endif
    hhRadioPoll();
    hhModelTick();
    hhSprTick();
    hhReadBattery();
    hhBoardTick();
    hhStepsTick();
    hhAudioTick();

    // touch: act on the press edge
    static bool wasDown = false;
    int tx, ty;
    bool down = hhTouchRead(tx, ty, HH_W, HH_H);
    if (down && !wasDown) {
        bool wasDim = dimmed;
        wake();
        if (!wasDim) hhUiTap(tx, ty);
    }
    wasDown = down;

    // BOOT button: next screen
    static bool btnWas = false; static unsigned long btnAt = 0;
    bool btn = digitalRead(HH_PIN_BOOT_BTN) == LOW;
#ifdef HH_TARGET_GHOST
    // front keys: PREV / NEXT = page, UP / DOWN = move the highlight, SELECT = press it
    if (hhBtnEvent) {
        uint8_t e = hhBtnEvent; hhBtnEvent = 0; wake();
        if (e == HHB_NEXT) hhUiTab(+1);
        else if (e == HHB_PREV) hhUiTab(-1);
        else if (e == HHB_DOWN) hhUiNav(+1);
        else if (e == HHB_UP) hhUiNav(-1);
        else if (e == HHB_SELECT) hhUiSelect();
    }
#endif
#ifdef HH_TARGET_WATCH
    if (hhPwrKeyPressed) { hhPwrKeyPressed = false; bool wasDim = dimmed; wake(); if (!wasDim) hhUiNextScreen(); }
#endif
    if (btn && !btnWas && now - btnAt > 200) { btnAt = now; bool wasDim = dimmed; wake(); if (!wasDim) hhUiNextScreen(); }
    btnWas = btn;

    // a battle or a command answer wakes the screen
    if (hhBattle.active || now < hhToastUntil) wake();
    // (millis() again, not `now`: wake() above may have stamped lastTouchMs after `now` was read,
    //  and now - lastTouchMs would wrap to a huge number = "idle forever" = dim right after every tap)
    if (HH_DIM_AFTER_MS && !dimmed && (long)(millis() - lastTouchMs) > (long)HH_DIM_AFTER_MS) { dimmed = true; hhDisplayBrightness(hhBrightness / 8); }

    // ~30 fps
    static unsigned long nextFrame = 0;
    if (now >= nextFrame) {
        nextFrame = now + 33;
        hhUiDraw(now);
        hhDisplayPush();
    }
}

#ifdef KC_HYBRID
static void hhHybridTask(void*) {
    hhSetupBody();
    for (;;) { hhLoopBody(); vTaskDelay(1); }
}
void hhHybridStart() { xTaskCreatePinnedToCore(hhHybridTask, "screen", 12288, nullptr, 1, nullptr, 1); }
void hhHybridConsole(const String& cmd) { hhConsoleCommand(cmd); }
#endif
