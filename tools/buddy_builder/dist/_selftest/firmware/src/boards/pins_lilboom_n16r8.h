// ========================================================================================
// BOARD :: boards/pins_lilboom_n16r8.h
// ESP32-S3 N16R8 DevKit as wired in Lil Boom:
// two SSD1306 OLEDs (I2C), SPI SD card, MAX98357A + INMP441 mic, taptic + coin motor,
// piezo, 4 buttons and a volume pot.
// ========================================================================================
#pragma once
#define BOARD_NAME          "ESP32-S3 N16R8 DevKit"

// ---- What's fitted ----
#define HAS_BUZZER          1
#define HAS_COIN_MOTOR      1
#define HAS_TAPTIC          1
#define HAS_I2S_AMP         1
#define HAS_MIC             1
#define SD_INTERFACE        SD_IF_SPI

// ---- I2C: dual OLED (eyes 128x32 @0x3C, mouth 128x64 @0x3D) ----
#define I2C_SCL_PIN         1
#define I2C_SDA_PIN         2
#define OLED_SCREEN_WIDTH   128
#define OLED_EYES_HEIGHT    32
#define OLED_MOUTH_HEIGHT   64
#define OLED_EYES_ADDR      0x3C
#define OLED_MOUTH_ADDR     0x3D

// ---- SD card on SPI (HSPI) ----
#define SD_CS               10
#define SD_MOSI             11
#define SD_SCK              12
#define SD_MISO             13

// ---- I2S: amp out + INMP441 mic in (shared clocks) ----
#define I2S_BCLK            46
#define I2S_LRC             41
#define I2S_DOUT            4
#define I2S_DIN             5

// ---- Haptics + piezo ----
#define PIN_TAPTIC_IN1      15
#define PIN_TAPTIC_IN2      16
#define PIN_COIN_IN3        21
#define PIN_COIN_IN4        47
#define PIN_PIEZO_BUZZER    9

// ---- Boombox controls ----
#define PIN_BTN_MODE        7
#define PIN_BTN_NEXT        8
#define PIN_BTN_PREV        14
#define PIN_BTN_ACTION      17
#define PIN_VOL_POT         6
#define PIN_USB_DRIVE_BTN   PIN_BTN_ACTION  // hold at power-on = SD card as USB drive
