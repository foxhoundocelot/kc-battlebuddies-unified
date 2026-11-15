// ========================================================================================
// KC BATTLE BUDDIES CORE :: core/derived.h
// Fills in defaults for anything a profile/board left out, and bridges PROFILE_* names to
// the CONFIG_* names the battle core uses. You shouldn't need to edit this.
// ========================================================================================
#pragma once

// ---- Board defaults ----
#ifndef HAS_BUZZER
  #define HAS_BUZZER 0
#endif
#ifndef HAS_COIN_MOTOR
  #define HAS_COIN_MOTOR 0
#endif
#ifndef HAS_TAPTIC
  #define HAS_TAPTIC 0
#endif
#ifndef HAS_I2S_AMP
  #define HAS_I2S_AMP 0
#endif
#ifndef HAS_MIC
  #define HAS_MIC 0
#endif
#ifndef SD_INTERFACE
  #define SD_INTERFACE SD_IF_NONE
#endif
#if SD_INTERFACE == SD_IF_MMC
  #define KC_SD SD_MMC
#else
  #define KC_SD SD
#endif
#ifndef I2S_BCLK
  #define I2S_BCLK -1
#endif
#ifndef I2S_LRC
  #define I2S_LRC  -1
#endif
#ifndef I2S_DOUT
  #define I2S_DOUT -1
#endif

// ---- Profile defaults ----
#ifndef PROFILE_SHORT_NAME
  #define PROFILE_SHORT_NAME PROFILE_NAME
#endif
#ifndef PROFILE_USB_NAME
  #define PROFILE_USB_NAME "BUDDY_SD"
#endif
#ifndef PROFILE_START_STANCE
  #define PROFILE_START_STANCE FRIENDLY
#endif
#ifndef PROFILE_TRUST_HEAL_PCT
  #define PROFILE_TRUST_HEAL_PCT 25
#endif
#ifndef FACE_MODULE
  #define FACE_MODULE FACE_NONE
#endif
// Emoji in front of this buddy's idle chatter on handhelds (see core/emoji.h)
#ifndef PROFILE_EMOJI
  #define PROFILE_EMOJI "📡"
#endif

#ifndef FEATURE_BOOMBOX
  #define FEATURE_BOOMBOX 0
#endif
#ifndef FEATURE_ARCADE
  #define FEATURE_ARCADE 0
#endif
#ifndef PROFILE_HOME_EXPR
  #define PROFILE_HOME_EXPR EYE_NEUTRAL
#endif
#ifndef PROFILE_EXPR_COMBAT
  #define PROFILE_EXPR_COMBAT EYE_ANGRY
#endif
#ifndef PROFILE_EXPR_HURT
  #define PROFILE_EXPR_HURT EYE_SAD
#endif
#ifndef PROFILE_EXPR_KNOCKED_OUT
  #define PROFILE_EXPR_KNOCKED_OUT EYE_OFFLINE
#endif
#ifndef PROFILE_IDLE_LIST
  #define PROFILE_IDLE_LIST MASTER_IDLE_EXPRESSIONS
#endif

// ---- Bridge to the names the battle core uses ----
#define CONFIG_CREATURE_NAME   PROFILE_NAME
#define CONFIG_ELEMENT_TYPE    PROFILE_ELEMENT
#define CONFIG_STARTING_LEVEL  PROFILE_START_LEVEL
#define CONFIG_BASE_HP         PROFILE_BASE_HP
#define CONFIG_BASE_ATTACK     PROFILE_BASE_ATTACK
#define CONFIG_BASE_DEFENSE    PROFILE_BASE_DEFENSE
#define CONFIG_BASE_SPEED      PROFILE_BASE_SPEED
#define CONFIG_START_STANCE    PROFILE_START_STANCE
#define CONFIG_TRUST_HEAL_PCT  PROFILE_TRUST_HEAL_PCT

// Owner: Configuration.h override, else the profile's default owner.
#define KC_OWNER_IS_OVERRIDDEN (sizeof(OWNER_NAME_OVERRIDE) > 1)
#define CONFIG_OWNER_NAME (KC_OWNER_IS_OVERRIDDEN ? OWNER_NAME_OVERRIDE : PROFILE_DEFAULT_OWNER)
