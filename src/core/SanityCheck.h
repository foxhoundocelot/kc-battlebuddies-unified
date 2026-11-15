// ========================================================================================
// KC BATTLE BUDDIES CORE :: core/SanityCheck.h
// Refuses to build a creature that is broken or breaks the rules — at COMPILE time, with
// a plain-English message — instead of letting you flash a buddy that bootloops or gets
// rejected by every other buddy's firewall.
// ========================================================================================
#pragma once

// ---- Profile must define these ----
#if !defined(PROFILE_NAME) || !defined(PROFILE_ELEMENT) || !defined(PROFILE_START_LEVEL) || !defined(PROFILE_BASE_HP) \
 || !defined(PROFILE_BASE_ATTACK) || !defined(PROFILE_BASE_DEFENSE) || !defined(PROFILE_BASE_SPEED) || !defined(PROFILE_DEFAULT_OWNER)
  #error "Profile is missing identity/stats. Copy them from profiles/_TEMPLATE_new_buddy.h."
#endif
#ifndef PROFILE_BOARD_FILE
  #error "Profile must set PROFILE_BOARD_FILE (a pin map in boards/)."
#endif

// ---- Names fit the radio packets ----
static_assert(sizeof(PROFILE_NAME) <= 12,          "PROFILE_NAME is too long (max 11 characters).");
static_assert(sizeof(PROFILE_NAME) > 1,            "PROFILE_NAME can't be empty.");
static_assert(sizeof(PROFILE_DEFAULT_OWNER) <= 12, "PROFILE_DEFAULT_OWNER is too long (max 11 characters).");
static_assert(sizeof(OWNER_NAME_OVERRIDE) <= 12,   "OWNER_NAME_OVERRIDE is too long (max 11 characters).");
static_assert(sizeof(PROFILE_SHORT_NAME " Nominal") <= 32, "PROFILE_SHORT_NAME is too long (max 23 characters).");

// ---- Fair-play budget (the Khaos Firewall) ----
static_assert(PROFILE_START_LEVEL >= 1 && PROFILE_START_LEVEL <= MAX_STARTING_LEVEL,
              "PROFILE_START_LEVEL must be 1..MAX_STARTING_LEVEL - creatures can't start over-levelled.");
static_assert(PROFILE_BASE_HP + PROFILE_BASE_ATTACK + PROFILE_BASE_DEFENSE + PROFILE_BASE_SPEED
              <= FIREWALL_BASE_BUDGET + PROFILE_START_LEVEL * FIREWALL_BUDGET_PER_LEVEL,
              "Stats are over the fair-play budget (HP+ATK+DEF+SPD <= 200 + level*30). Other buddies would reject this creature.");
static_assert(PROFILE_BASE_HP > 0 && PROFILE_BASE_ATTACK > 0 && PROFILE_BASE_DEFENSE > 0 && PROFILE_BASE_SPEED > 0,
              "All base stats must be above 0.");
static_assert(PROFILE_TRUST_HEAL_PCT >= 0 && PROFILE_TRUST_HEAL_PCT <= 50, "PROFILE_TRUST_HEAL_PCT must be 0-50.");

// ---- Pins that crash an ESP32-S3 N16R8 (flash + octal PSRAM) ----
#define KC_BAD_PIN(p) ((p) >= 26 && (p) <= 37)
#if defined(PIN_PIEZO_BUZZER) && KC_BAD_PIN(PIN_PIEZO_BUZZER)
  #error "PIN_PIEZO_BUZZER uses GPIO 26-37 (flash/PSRAM) - pick another pin."
#endif
#if defined(PIN_COIN_IN3) && (KC_BAD_PIN(PIN_COIN_IN3) || KC_BAD_PIN(PIN_COIN_IN4))
  #error "Coin motor pins use GPIO 26-37 (flash/PSRAM) - pick other pins."
#endif
#if defined(PIN_TAPTIC_IN1) && (KC_BAD_PIN(PIN_TAPTIC_IN1) || KC_BAD_PIN(PIN_TAPTIC_IN2))
  #error "Taptic pins use GPIO 26-37 (flash/PSRAM) - pick other pins."
#endif
#if HAS_I2S_AMP && (KC_BAD_PIN(I2S_BCLK) || KC_BAD_PIN(I2S_LRC) || KC_BAD_PIN(I2S_DOUT))
  #error "I2S pins use GPIO 26-37 (flash/PSRAM) - pick other pins."
#endif
#if defined(I2C_SDA_PIN) && (KC_BAD_PIN(I2C_SDA_PIN) || KC_BAD_PIN(I2C_SCL_PIN))
  #error "I2C pins use GPIO 26-37 (flash/PSRAM) - pick other pins."
#endif
#if defined(LCD_CS_PIN) && (KC_BAD_PIN(LCD_CS_PIN) || KC_BAD_PIN(LCD_MOSI_PIN) || KC_BAD_PIN(LCD_SCK_PIN))
  #error "LCD pins use GPIO 26-37 (flash/PSRAM) - pick other pins."
#endif

// ---- Modules have the hardware they need ----
#if HAS_COIN_MOTOR && !defined(PIN_COIN_IN3)
  #error "HAS_COIN_MOTOR is 1 but PIN_COIN_IN3/IN4 aren't defined in the board file."
#endif
#if HAS_TAPTIC && !defined(PIN_TAPTIC_IN1)
  #error "HAS_TAPTIC is 1 but PIN_TAPTIC_IN1/IN2 aren't defined in the board file."
#endif
#if HAS_BUZZER && !defined(PIN_PIEZO_BUZZER)
  #error "HAS_BUZZER is 1 but PIN_PIEZO_BUZZER isn't defined in the board file."
#endif
#if HAS_MIC && !defined(I2S_DIN)
  #error "HAS_MIC is 1 but I2S_DIN isn't defined in the board file."
#endif
#if SD_INTERFACE == SD_IF_MMC && !defined(SD_MMC_CMD_PIN)
  #error "SD_INTERFACE is SD_IF_MMC but SD_MMC_CMD/CLK/D0 pins aren't defined."
#endif
#if SD_INTERFACE == SD_IF_SPI && !defined(SD_CS)
  #error "SD_INTERFACE is SD_IF_SPI but SD_CS/MOSI/SCK/MISO pins aren't defined."
#endif
#if FACE_MODULE == FACE_ST7920_HANDHELD && !(defined(LCD_CS_PIN) && defined(PIN_PAD_UP) && defined(PIN_BTN_A) && defined(PIN_BTN_B))
  #error "FACE_ST7920_HANDHELD needs LCD_*_PIN and the 6-button pad pins in the board file."
#endif
#if FACE_MODULE == FACE_DUAL_OLED && !(defined(I2C_SDA_PIN) && defined(OLED_EYES_HEIGHT) && defined(OLED_MOUTH_HEIGHT))
  #error "FACE_DUAL_OLED needs I2C_SDA/SCL_PIN and OLED_EYES_HEIGHT / OLED_MOUTH_HEIGHT in the board file."
#endif
#if FEATURE_ARCADE && FACE_MODULE != FACE_ST7920_HANDHELD
  #error "FEATURE_ARCADE (the 5 cartridges) currently needs FACE_ST7920_HANDHELD."
#endif
#if FACE_MODULE == FACE_ST7920_HANDHELD && !FEATURE_ARCADE
  #error "FACE_ST7920_HANDHELD's menu is built around the arcade carts - set FEATURE_ARCADE 1."
#endif
#if FEATURE_BOOMBOX && !(FACE_MODULE == FACE_DUAL_OLED && defined(PIN_BTN_MODE) && defined(PIN_BTN_ACTION) && HAS_I2S_AMP)
  #error "FEATURE_BOOMBOX needs FACE_DUAL_OLED, the boombox buttons (PIN_BTN_MODE/NEXT/PREV/ACTION) and an I2S amp."
#endif
