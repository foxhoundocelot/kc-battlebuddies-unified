// ========================================================================================
// CREATURE PROFILE :: Auto Stop
// A haunted tape deck (machine + ghost = MYST_MACH) living in the SC Ghost Walkman. Its
// reels are its eyes and it hovers on a ghost tail. No face hardware of its own: the
// Walkman's screen (the built-in handheld, env:ghost_hybrid) is its face.
// ========================================================================================
#pragma once

// ---------------- Identity & stats ----------------
#define PROFILE_NAME            "Auto Stop"       // max 11 chars (radio packet limit)
#define PROFILE_SHORT_NAME      "AutoStop"
#define PROFILE_DEFAULT_OWNER   "CHARON"
#define PROFILE_ELEMENT         MYST_MACH
#define PROFILE_START_LEVEL     5
#define PROFILE_BASE_HP         110
#define PROFILE_BASE_ATTACK     18
#define PROFILE_BASE_DEFENSE    15
#define PROFILE_BASE_SPEED      17
#define PROFILE_START_STANCE    PASSIVE
#define PROFILE_TRUST_HEAL_PCT  25
#define PROFILE_USB_NAME        "GHOST_SD"

// ---------------- Hardware ----------------
#define PROFILE_BOARD_FILE      "boards/pins_scghost_s3cam.h"
#define FACE_MODULE             FACE_NONE         // the Walkman screen is driven by the built-in handheld
#define FEATURE_ARCADE          0
#define FEATURE_BOOMBOX         0
#define PROFILE_EMOJI           "📼"
#define PROFILE_SPRITE_PACK     "../profiles/sprites/autostop_pack.h"   // sent to handhelds on request (tools/sprite2h.py)

// ---------------- Moves (from master/moves.h) ----------------
const uint8_t PROFILE_MOVES[5] = { MV_STATIC_FEEDBACK, MV_SONIC_BOOM, MV_HEX_BOLT, MV_VOID_PULSE, MV_AUTO_TRUST };

// ---------------- Faces (shown on handhelds' logs; FACE_NONE prints them) ----------------
#define PROFILE_HOME_EXPR        EYE_SIDE_GLANCE
#define PROFILE_EXPR_COMBAT      EYE_DEVIOUS_GRIN
#define PROFILE_EXPR_HURT        EYE_GLITCH
#define PROFILE_EXPR_KNOCKED_OUT EYE_OFFLINE
const EyeExpression PROFILE_STANCE_EXPR[4] = { EYE_DEVIOUS_GRIN /*AGGRESSIVE*/, EYE_SIDE_GLANCE /*PASSIVE*/, EYE_CURIOUS /*FRIENDLY*/, EYE_PLAYFUL /*PLAYFUL*/ };
#define PROFILE_IDLE_LIST MASTER_IDLE_EXPRESSIONS
const SoundID PROFILE_IDLE_SOUNDS[] = { SFX_NONE };

const Reaction PROFILE_REACTIONS[] = {
    { KC_EVT_CHALLENGER, EYE_DEVIOUS_GRIN, 1500, SFX_NONE, "Boo. Press play." },
    { KC_EVT_VICTORY,    EYE_SMUG,         2500, SFX_NONE, "Side A: you lose." },
    { KC_EVT_DEFEAT,     EYE_GLITCH_TEAR,  2500, SFX_NONE, "Auto stop... engaged..." },
    { KC_EVT_RECOVERED,  NO_FACE,             0, SFX_NONE, "Rewound. Back again." },
};
#define PROFILE_HAS_REACTIONS

#define PROFILE_HAS_IDLE_QUOTES
const char* const PROFILE_IDLE_QUOTES[] = { "Rewinding the tape...", "Did you hear that hiss?", "Side B is haunted.", "Play it again." };

// Radio chatter (shown on handhelds)
const char as_ping0[] PROGMEM = "%s hums a song nobody recorded...";
const char as_ping1[] PROGMEM = "%s flickers between Side A and Side B...";
const char as_ping2[] PROGMEM = "%s hisses softly through its speakers...";
const char as_ping3[] PROGMEM = "%s spins its reels at nothing...";
const char* const AS_PING_TEXTS[] PROGMEM = { as_ping0, as_ping1, as_ping2, as_ping3 };
#define BUDDY_PING_TEXTS AS_PING_TEXTS
const char as_atk0[] PROGMEM = "%s whispers through the static: [%s]!";
const char as_atk1[] PROGMEM = "%s flickers out and strikes with [%s]!";
const char as_atk2[] PROGMEM = "%s fast-forwards into [%s]!";
const char* const AS_ATK_TEXTS[] PROGMEM = { as_atk0, as_atk1, as_atk2 };
#define BUDDY_ATK_TEXTS AS_ATK_TEXTS
