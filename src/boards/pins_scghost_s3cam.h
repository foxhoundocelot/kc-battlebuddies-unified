// ========================================================================================
// BOARD :: boards/pins_scghost_s3cam.h
// SC Ghost "Auto Stop System" Walkman: ESP32-S3-CAM (N16R8, camera not used) with a 3.5"
// SPI screen and 5 front keys - those belong to the built-in handheld (handheld/
// hh_config_ghost.h). This file is only what the CREATURE half uses.
// ========================================================================================
#pragma once
#define BOARD_NAME          "SC Ghost ESP32-S3-CAM"

// ---- What's fitted ----
#define HAS_BUZZER          0
#define HAS_COIN_MOTOR      0
#define HAS_TAPTIC          0
#define HAS_I2S_AMP         0      // MAX98357A: set 1 + the pins below once they're confirmed
#define HAS_MIC             0
#define SD_INTERFACE        SD_IF_MMC

// ---- On-board MicroSD (SDMMC 1-bit) ----
#define SD_MMC_CMD_PIN      38
#define SD_MMC_CLK_PIN      39
#define SD_MMC_D0_PIN       40

// ---- MAX98357A I2S amp (TO CONFIRM) ----
// #define I2S_BCLK         15
// #define I2S_LRC          16
// #define I2S_DOUT         17
