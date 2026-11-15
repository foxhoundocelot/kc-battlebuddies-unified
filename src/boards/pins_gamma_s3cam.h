// ========================================================================================
// BOARD :: boards/pins_gamma_s3cam.h
// ESP32-S3-CAM style board (N16R8, camera NOT used) as wired in Gamma Game:
// ST7920 128x64 LCD, 6-button pad, on-board TF slot (SDMMC), MAX98357A, piezo, coin motor.
// ========================================================================================
#pragma once
#define BOARD_NAME          "ESP32-S3-CAM (no cam)"

// ---- What's fitted ----
#define HAS_BUZZER          1
#define HAS_COIN_MOTOR      1
#define HAS_TAPTIC          0
#define HAS_I2S_AMP         1
#define HAS_MIC             0
#define SD_INTERFACE        SD_IF_MMC

// ---- 6-button pad ----
#define PIN_PAD_UP          1
#define PIN_PAD_DOWN        2
#define PIN_PAD_LEFT        3
#define PIN_PAD_RIGHT       4
#define PIN_BTN_A           7
#define PIN_BTN_B           8
#define PIN_USB_DRIVE_BTN   PIN_BTN_B      // hold at power-on = SD card as USB drive

// ---- ST7920 12864 LCD (3-wire serial) ----
#define LCD_CS_PIN          41
#define LCD_MOSI_PIN        42
#define LCD_SCK_PIN         10

// ---- On-board MicroSD (SDMMC 1-bit) ----
#define SD_MMC_CMD_PIN      38
#define SD_MMC_CLK_PIN      39
#define SD_MMC_D0_PIN       40

// ---- MAX98357A I2S amp ----
#define I2S_BCLK            15
#define I2S_LRC             16
#define I2S_DOUT            17

// ---- Piezo + coin motor (H-bridge, active braking) ----
#define PIN_PIEZO_BUZZER    9
#define PIN_COIN_IN3        12
#define PIN_COIN_IN4        13
