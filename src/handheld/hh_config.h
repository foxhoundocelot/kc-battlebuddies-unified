// ========================================================================================
//  KC BATTLE BUDDIES — HANDHELD CONFIGURATION   (env:handheld_waveshare)
//  The handheld is a companion screen: it listens to every buddy on channel 1, shows YOUR
//  buddy's stats / fights / events, and sends it owner commands (stance, pet, items).
// ========================================================================================
#pragma once

// ----------------------------------------------------------------------------------------
// [ 1 ] OWNER + PARTNER
// ----------------------------------------------------------------------------------------
// Buddies whose owner matches HH_OWNER are "yours". Only they obey this handheld.
#define HH_OWNER              "HADES"
// The buddy this handheld follows. "" = the first buddy found that belongs to HH_OWNER.
#define HH_PARTNER_NAME       "Gamma Game"
#define HH_DEVICE_NAME        "KC Handheld"      // what the Serial console / bench calls it
#define HH_BOARD_NAME         "Waveshare S3 Touch LCD 2"

// ----------------------------------------------------------------------------------------
// [ 2 ] BOARD   (Waveshare ESP32-S3-Touch-LCD-2: ST7789 240x320 + CST816D touch)
// ----------------------------------------------------------------------------------------
#define HH_PIN_SCLK           39
#define HH_PIN_MOSI           38
#define HH_PIN_MISO           40
#define HH_PIN_DC             42
#define HH_PIN_CS             45
#define HH_PIN_BL             1
#define HH_PIN_TOUCH_SDA      48
#define HH_PIN_TOUCH_SCL      47
#define HH_TOUCH_ADDR         0x15
#define HH_PIN_TOUCH_INT      -1       // not needed (polled)
#define HH_HAS_IMU            1        // QMI8658 at 0x6B on the touch bus: counts steps for wild encounters
#define HH_PIN_TOUCH_RST      -1
// Touch -> screen mapping for HH_ROTATION 1 (landscape). If taps land in the wrong place,
// type "touchdbg" in the Serial Monitor, tap the corners and flip these.
#define HH_TOUCH_SWAP_XY      1
#define HH_TOUCH_FLIP_X       0
#define HH_TOUCH_FLIP_Y       1
// Default touch calibration (affine, from this board's 4-point calibration on 2026-10-30).
// Redo on the device: INFO page > TOUCH CAL, or "calibrate" in the Serial Monitor (saved in flash).
#define HH_TOUCH_CAL_DEFAULT  { 1.0088f, 0.0728f, -10.77f, -0.1057f, 1.2574f, -7.27f }
// Extra nudge in pixels if taps still land a little off (+ moves the tap point down/right)
#define HH_TOUCH_NUDGE_X      0
#define HH_TOUCH_NUDGE_Y      0
#define HH_PIN_BOOT_BTN       0        // BOOT button: short press = next screen
#define HH_SPI_HZ             40000000 // drop to 20000000 if the picture shows noise
#define HH_ROTATION           1        // 1 = landscape 320x240 (3 for upside down)
#define HH_BRIGHTNESS         200      // 0..255
#define HH_BOARD_FILE         "hh_board_waveshare2.h"
// UI canvas size (what the screens are laid out for) and how raw touch maps onto it
#define HH_W                  320
#define HH_H                  240
#define HH_PORTRAIT           0
#define HH_TOUCH_RAW_W        320      // touch panel range after HH_TOUCH_SWAP_XY
#define HH_TOUCH_RAW_H        240
#define HH_TOUCH_KEEP_AWAKE   1        // CST816: write 0xFE=1 so it never naps

// Battery sense (set HH_BAT_ADC_PIN to -1 to hide the battery icon)
#define HH_BAT_ADC_PIN        5
#define HH_BAT_DIVIDER        3.0f     // voltage divider ratio on the board
#define HH_HAS_BATTERY        (HH_BAT_ADC_PIN >= 0)

// ----------------------------------------------------------------------------------------
// [ 3 ] BEHAVIOUR
// ----------------------------------------------------------------------------------------
#define HH_BUDDY_TIMEOUT_MS   12000    // drop a buddy from the radar after this long silent
#define HH_BATTLE_LINGER_MS   6000     // keep the battle screen up this long after the last hit
#define HH_AUTO_BATTLE_SCREEN 1        // jump to the battle screen when your buddy fights
#define HH_DIM_AFTER_MS       90000    // dim the backlight when untouched (0 = never)
#define HH_CMD_RETRIES        3        // owner commands are re-sent until the buddy ACKs
// 0 = no creature art built in: every buddy's sprite is downloaded from the buddy itself
//     over ESP-NOW (once - then cached in flash). 1 = also build in Gamma + Lil Boom.
#define HH_BUILTIN_SPRITES    0

// ----------------------------------------------------------------------------------------
// [ 4 ] MUSIC
// ----------------------------------------------------------------------------------------
// 0 = the MUSIC page plays through your buddy's speaker (remote control).
// 1 = this handheld has its own I2S amp + SD card (set the pins below) - not wired yet.
#define HH_LOCAL_AUDIO        0
