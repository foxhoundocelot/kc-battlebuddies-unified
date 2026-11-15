// ========================================================================================
// CREATURE PROFILE TEMPLATE — copy this to profiles/my_buddy.h and edit.
//
//  1. Copy:   profiles/_TEMPLATE_new_buddy.h  ->  profiles/my_buddy.h
//  2. Edit the values below (everything is PICKED from the master/ lists).
//  3. Pick a board file in boards/ (or copy one and change the pins).
//  4. Build the "my_buddy" environment in PlatformIO (it sets BUDDY_PROFILE=PROFILE_CUSTOM).
//
//  Want a second custom creature? Give it its own ID in Configuration.h, a line in
//  profiles/profiles.h and an [env:...] in platformio.ini.
//
//  The build REFUSES (core/SanityCheck.h) if the stats break the fair-play budget,
//  the name is too long, or a pin would crash the ESP32-S3.
// ========================================================================================
#pragma once

// ---------------- Identity & stats ----------------
#define PROFILE_NAME            "New Buddy"       // max 11 characters (radio packet limit), must be unique
#define PROFILE_SHORT_NAME      "Buddy"           // used on small screens / heartbeat text
#define PROFILE_DEFAULT_OWNER   "HADES"           // your handle (max 11). Configuration.h can override.
#define PROFILE_ELEMENT         NEUTRAL           // NEUTRAL FIRE WATER PLANT MACHINE BUG ICE MYSTICAL MYST_MACH BUG_MACH CYBORG
#define PROFILE_START_LEVEL     5                 // 1..5
// Fair-play budget: HP + ATK + DEF + SPD <= 200 + level*30  (level 5 -> 350)
#define PROFILE_BASE_HP         105
#define PROFILE_BASE_ATTACK     17
#define PROFILE_BASE_DEFENSE    15
#define PROFILE_BASE_SPEED      18
#define PROFILE_START_STANCE    FRIENDLY          // AGGRESSIVE PASSIVE FRIENDLY PLAYFUL STANCE_WILD
#define PROFILE_TRUST_HEAL_PCT  25                // slot-5 trust skill heals this % of max HP (0-50)
#define PROFILE_USB_NAME        "BUDDY_SD"        // name of the SD card in USB drive mode

// ---------------- Hardware ----------------
#define PROFILE_BOARD_FILE      "boards/pins_lilboom_n16r8.h"   // pin map for your wiring
#define FACE_MODULE             FACE_DUAL_OLED    // FACE_NONE | FACE_DUAL_OLED | FACE_ST7920_HANDHELD
#define FEATURE_BOOMBOX         0                 // MP3 player + radio screens (needs Lil Boom style buttons)
#define FEATURE_ARCADE          0                 // the 5 arcade carts (needs FACE_ST7920_HANDHELD)

// ---------------- Moves: pick 5 IDs from master/moves.h ----------------
// Slot 5 is the trust skill: MV_AUTO_TRUST (named by element) or a heal move.
const uint8_t PROFILE_MOVES[5] = { MV_TACKLE, MV_QUICK_STRIKE, MV_GEAR_GRIND, MV_FOCUS_BLAST, MV_AUTO_TRUST };

// ---------------- Faces: any expressions from master/expressions.h ----------------
#define PROFILE_HOME_EXPR        EYE_NEUTRAL
#define PROFILE_EXPR_COMBAT      EYE_ANGRY
#define PROFILE_EXPR_HURT        EYE_SAD
#define PROFILE_EXPR_KNOCKED_OUT EYE_OFFLINE
const EyeExpression PROFILE_STANCE_EXPR[4] = { EYE_ANGRY /*AGGRESSIVE*/, EYE_NEUTRAL /*PASSIVE*/, EYE_HAPPY /*FRIENDLY*/, EYE_PLAYFUL /*PLAYFUL*/ };

// Idle face flicks: use the master list...
#define PROFILE_IDLE_LIST MASTER_IDLE_EXPRESSIONS
// ...or make your own and point PROFILE_IDLE_LIST at it:
// const IdleExpr MY_IDLES[] = { { EYE_CURIOUS, 1000, 2500, 3 }, { EYE_SLEEPY, 2000, 4000, 1 } };
// #define PROFILE_IDLE_LIST MY_IDLES

// Sounds played with idle chatter (from master/sound_ids.h). { SFX_NONE } = quiet.
const SoundID PROFILE_IDLE_SOUNDS[] = { SFX_IDLE_HAPPY, SFX_IDLE_SCAN };

// ---------------- Reactions: only list events you want DIFFERENT from master/reactions.h ----
// { event, expression (NO_FACE = leave face), ms, sound, "speech" or nullptr }
const Reaction PROFILE_REACTIONS[] = {
    { KC_EVT_VICTORY, EYE_HEART, 4000, SFX_VICTORY, "We did it!" },
};
#define PROFILE_HAS_REACTIONS

// ---------------- Optional personality text ----------------
// Idle quotes (shown on screens that can show text):
// #define PROFILE_HAS_IDLE_QUOTES
// const char* const PROFILE_IDLE_QUOTES[] = { "Hi!", "Pet me!" };
//
// Radio flavor text sent to handhelds (PROGMEM, "%s" = name, 2nd "%s" = move for attacks):
// const char my_atk0[] PROGMEM = "%s pounces with [%s]!";
// const char* const BUDDY_ATK_TEXTS[] PROGMEM = { my_atk0 };
// #define BUDDY_ATK_TEXTS BUDDY_ATK_TEXTS     (same idea for BUDDY_PLAY_TEXTS / BUDDY_PING_TEXTS)
