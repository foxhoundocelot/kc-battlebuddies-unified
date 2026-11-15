// ========================================================================================
//  KC BATTLE BUDDIES — WATCH CONFIGURATION   (env:watch_amoled)
//  Same handheld firmware, on the Waveshare ESP32-S3-Touch-AMOLED-2.06 watch.
//  Portrait 410x502 AMOLED: the UI is laid out on a 274x335 canvas and drawn at 4/3 scale
//  inside a margin so the bezel doesn't hide anything.
// ========================================================================================
#pragma once

// ----------------------------------------------------------------------------------------
// [ 1 ] OWNER + PARTNER
// ----------------------------------------------------------------------------------------
#define HH_OWNER              "CHARON"
#define HH_PARTNER_NAME       "Lil Boom"
#define HH_DEVICE_NAME        "KC Watch"
#define HH_BOARD_NAME         "Waveshare S3 AMOLED 2.06"

// ----------------------------------------------------------------------------------------
// [ 2 ] BOARD   (CO5300 410x502 QSPI AMOLED, FT3168 touch, AXP2101 power)
// ----------------------------------------------------------------------------------------
#define HH_BOARD_FILE         "hh_board_co5300.h"
#define HH_PIN_QSPI_CS        12
#define HH_PIN_QSPI_SCLK      11
#define HH_PIN_QSPI_D0        4
#define HH_PIN_QSPI_D1        5
#define HH_PIN_QSPI_D2        6
#define HH_PIN_QSPI_D3        7
#define HH_PIN_LCD_RST        8
#define HH_LCD_PHYS_W         410
#define HH_LCD_PHYS_H         502
#define HH_LCD_COL_OFFSET     22
#define HH_QSPI_HZ            40000000 // 40 MHz quad = ~20 MB/s (a full frame in ~20 ms)

#define HH_PIN_TOUCH_SDA      15       // shared I2C: touch, AXP2101 PMU, RTC, IMU, codec
#define HH_PIN_TOUCH_SCL      14
#define HH_TOUCH_ADDR         0x38     // FT3168
#define HH_PIN_TOUCH_INT      38       // FT3168 TP_INT (Waveshare docs)
#define HH_TOUCH_INT_GATED    1        // only read the chip while a finger is down
#define HH_HAS_IMU            1        // QMI8658 at 0x6B: counts steps for wild encounters
#define HH_PIN_TOUCH_RST      9
#define HH_TOUCH_SWAP_XY      0
#define HH_TOUCH_FLIP_X       0
#define HH_TOUCH_FLIP_Y       0
#define HH_TOUCH_OFF_X        HH_LCD_OFF_X   // touch panel -> UI: subtract the margin, then scale
#define HH_TOUCH_OFF_Y        HH_LCD_OFF_Y
#define HH_TOUCH_RAW_W        (HH_W * HH_LCD_SCALE_NUM / HH_LCD_SCALE_DEN)
#define HH_TOUCH_RAW_H        (HH_H * HH_LCD_SCALE_NUM / HH_LCD_SCALE_DEN)
#define HH_TOUCH_KEEP_AWAKE   0
#define HH_TOUCH_FT_ACTIVE    1        // FT3168: keep it out of monitor mode (it stops answering there)
#define HH_TOUCH_CAL_DEFAULT  { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f }
#define HH_TOUCH_NUDGE_X      0
#define HH_TOUCH_NUDGE_Y      0
#define HH_PIN_BOOT_BTN       0
#define HH_BRIGHTNESS         180      // 0..255 (AMOLED: lower = longer life + battery)

#define HH_W                  274      // UI canvas
#define HH_H                  335
#define HH_PORTRAIT           1
// The watch glass/bezel hides the outer edge of the panel, so the UI is drawn at 4/3 scale
// (366x446) inside a safe area. Nudge these if anything is still cut off (keep them EVEN):
#define HH_LCD_SCALE_NUM      4
#define HH_LCD_SCALE_DEN      3
#define HH_LCD_OFF_X          26       // left margin, px (right margin = whatever is left: 18)
#define HH_LCD_OFF_Y          28       // top margin, px (bottom margin: 28)

// Battery comes from the AXP2101
#define HH_BAT_ADC_PIN        -1
#define HH_HAS_BATTERY        1

// ----------------------------------------------------------------------------------------
// [ 3 ] BEHAVIOUR
// ----------------------------------------------------------------------------------------
#define HH_BUDDY_TIMEOUT_MS   12000
#define HH_BATTLE_LINGER_MS   6000
#define HH_AUTO_BATTLE_SCREEN 1
#define HH_DIM_AFTER_MS       45000    // AMOLED: dim sooner
#define HH_CMD_RETRIES        3
#define HH_BUILTIN_SPRITES    0

// ----------------------------------------------------------------------------------------
// [ 4 ] MUSIC
// ----------------------------------------------------------------------------------------
#define HH_LOCAL_AUDIO        0        // music still plays on the buddy (the watch speaker is small)

// Sound effects through the watch's own speaker (ES8311 codec + NS4150 amp). hh_audio.h
#define HH_HAS_SPEAKER        1
#define HH_PIN_I2S_MCLK       16
#define HH_PIN_I2S_BCLK       41
#define HH_PIN_I2S_LRCK       45
#define HH_PIN_I2S_DOUT       40       // -> codec DSDIN
#define HH_PIN_PA_EN          46       // speaker amp enable
