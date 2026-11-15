// ========================================================================================
// KC BATTLE BUDDIES CORE :: core/module_ids.h
// Names for the selectable modules. Profiles and boards use these words.
// ========================================================================================
#pragma once

// ---- SD card wiring (board file: SD_INTERFACE) ----
#define SD_IF_NONE   0
#define SD_IF_MMC    1      // on-board TF slot, SDMMC 1-bit (S3-CAM boards)
#define SD_IF_SPI    2      // SD breakout on SPI (HSPI)

// ---- Face / screen module (profile: FACE_MODULE) ----
#define FACE_NONE             0   // no screen (sound + haptics only, e.g. small animal buddies)
#define FACE_ST7920_HANDHELD  1   // 128x64 ST7920 LCD + 6 buttons: full face, mini HUD, menu, arcade carts (Gamma)
#define FACE_DUAL_OLED        2   // 2x SSD1306 eyes + mouth (Lil Boom, DAZI)
