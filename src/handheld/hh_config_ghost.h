// ========================================================================================
//  KC BATTLE BUDDIES — SC GHOST "AUTO STOP SYSTEM" WALKMAN   (env:ghost_walkman)
//  ESP32-S3-CAM N16R8 + 3.5" 320x480 SPI panel (ST7796 or ILI9486 - pick with the
//  "panel" console command, saved in flash), 5 front buttons, SD_MMC slot, MAX98357 amp.
//  Bring-up stage: runs the handheld UI (landscape 320x240 drawn 1.5x = 480x320).
//  env:ghost_hybrid = the HI-FI HERO buddy + this screen on one board (KC_HYBRID).
// ========================================================================================
#pragma once

// [ 1 ] OWNER + PARTNER
#ifdef KC_HYBRID
#define HH_OWNER              "SYS-GHOST"        // HI-FI HERO's owner (its own, third owner)
#else
#define HH_OWNER              "CHARON"
#endif
#ifdef KC_HYBRID
#define HH_PARTNER_NAME       "HI-FI HERO"       // the buddy living on this board
#else
#define HH_PARTNER_NAME       ""                 // "" = first buddy owned by HH_OWNER
#endif
#define HH_DEVICE_NAME        "KC Ghost"
#define HH_BOARD_NAME         "SC Ghost ESP32-S3-CAM 3.5in"

// [ 2 ] BOARD
#define HH_BOARD_FILE         "hh_board_ghost.h"
#define HH_PIN_SCLK           12
#define HH_PIN_MOSI           11
#define HH_PIN_DC             13
#define HH_PIN_CS             10
#define HH_PIN_RST            14
#define HH_SPI_HZ             40000000           // drop to 20000000 if the picture shows noise
#define HH_ROTATION           3                  // landscape 480x320, flipped to suit the case (1 = the other way up)
#define HH_BRIGHTNESS         200                // backlight is wired to 3.3V: always full

// Front keys (to GND, internal pull-ups) - same jobs as the original SC Ghost firmware.
// Every press is logged as "[BTN] gpio N (NAME)".
#define HH_PIN_BTN_SELECT     1        // press the highlighted button
#define HH_PIN_BTN_PREV       2        // previous page
#define HH_PIN_BTN_NEXT       3        // next page
#define HH_PIN_BTN_DOWN       4        // move the highlight down (LOG: older)
#define HH_PIN_BTN_UP         5        // move the highlight up   (LOG: newer)
#define HH_PIN_BOOT_BTN       0

// No touch panel on this screen
#define HH_NO_TOUCH           1
#define HH_PIN_TOUCH_SDA      -1
#define HH_PIN_TOUCH_SCL      -1
#define HH_TOUCH_ADDR         0x00
#define HH_PIN_TOUCH_INT      -1
#define HH_PIN_TOUCH_RST      -1
#define HH_TOUCH_SWAP_XY      0
#define HH_TOUCH_FLIP_X       0
#define HH_TOUCH_FLIP_Y       0
#define HH_TOUCH_RAW_W        320
#define HH_TOUCH_RAW_H        240
#define HH_TOUCH_KEEP_AWAKE   0
#define HH_TOUCH_CAL_DEFAULT  { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f }
#define HH_TOUCH_NUDGE_X      0
#define HH_TOUCH_NUDGE_Y      0

#define HH_W                  320                // UI canvas, shown at 1.5x
#define HH_H                  240
#define HH_PORTRAIT           0

#define HH_BAT_ADC_PIN        -1
#define HH_HAS_BATTERY        0

// [ 3 ] BEHAVIOUR
#define HH_BUDDY_TIMEOUT_MS   12000
#define HH_BATTLE_LINGER_MS   6000
#define HH_AUTO_BATTLE_SCREEN 1
#define HH_DIM_AFTER_MS       0                  // backlight can't dim (wired to 3.3V)
#define HH_CMD_RETRIES        3
#define HH_BUILTIN_SPRITES    0

// [ 4 ] MUSIC
#define HH_LOCAL_AUDIO        0
