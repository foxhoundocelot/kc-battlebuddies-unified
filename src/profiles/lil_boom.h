// ========================================================================================
// CREATURE PROFILE :: Lil Boom
// The "boombox in disguise": dual OLED eyes, MP3 player with cassette/VU screens, mic
// that wakes him from hiding, taptic engine.
// A profile only PICKS things — moves, expressions, sounds come from the master/ lists.
// ========================================================================================
#pragma once

// ---------------- Identity & stats ----------------
#define PROFILE_NAME            "Lil Boom"        // max 11 chars (radio packet limit)
#define PROFILE_SHORT_NAME      "Lil Boom"
#define PROFILE_DEFAULT_OWNER   "CHARON"
#define PROFILE_ELEMENT         MACHINE
#define PROFILE_START_LEVEL     5
#define PROFILE_BASE_HP         115    // +10 (balance pass: stat total now matches Gamma)
#define PROFILE_BASE_ATTACK     18
#define PROFILE_BASE_DEFENSE    16
#define PROFILE_BASE_SPEED      18
#define PROFILE_START_STANCE    FRIENDLY
#define PROFILE_TRUST_HEAL_PCT  25
#define PROFILE_USB_NAME        "SD_READER"

// ---------------- Hardware ----------------
#define PROFILE_BOARD_FILE      "boards/pins_lilboom_n16r8.h"
#define FACE_MODULE             FACE_DUAL_OLED
#define FEATURE_BOOMBOX         1                  // MP3 player, radio/cassette/VU screens, mic wake, 4 buttons + pot
#define FEATURE_ARCADE          0
#define PROFILE_EMOJI           "🎵"                 // in front of its idle chatter on handhelds
#define PROFILE_SPRITE_PACK     "../profiles/sprites/lilboom_pack.h"   // sent to handhelds on request (tools/sprite2h.py)

// ---------------- Moves (from master/moves.h) ----------------
// Slot 5 MV_AUTO_TRUST -> named by element (MACHINE = "Spark_Bond").
const uint8_t PROFILE_MOVES[5] = { MV_BASS_DROP, MV_STATIC_FEEDBACK, MV_OVERCLOCK, MV_SONIC_BOOM, MV_AUTO_TRUST };

// ---------------- Faces (from master/expressions.h) ----------------
#define PROFILE_HOME_EXPR        EYE_NEUTRAL
#define PROFILE_EXPR_COMBAT      EYE_ANGRY
#define PROFILE_EXPR_HURT        EYE_SAD
#define PROFILE_EXPR_KNOCKED_OUT EYE_OFFLINE
const EyeExpression PROFILE_STANCE_EXPR[4] = { EYE_ANGRY /*AGGRESSIVE*/, EYE_NEUTRAL /*PASSIVE*/, EYE_HAPPY /*FRIENDLY*/, EYE_HEART /*PLAYFUL*/ };

// Idle eye flicks. { expression, minMs, maxMs, weight }
const IdleExpr LILBOOM_IDLES[] = {
    { EYE_HAPPY,        1000, 2500, 1 },
    { EYE_ANGRY,        1000, 2500, 1 },
    { EYE_SURPRISED,    1000, 2500, 1 },
    { EYE_SLEEPY,       1000, 2500, 1 },
    { EYE_SQUINT,       1000, 2500, 1 },
    { EYE_CONFUSED,     1000, 2000, 1 },
    { EYE_GLITCH,       1000, 2000, 1 },
    { EYE_STATIC,        400,  800, 1 },
    { EYE_GLITCH_TEAR,  1000, 2000, 1 },
    { EYE_MATRIX,       3500, 5000, 1 },
    { EYE_SCANNER,      4500, 6000, 1 },
    { EYE_HEART,        1500, 3000, 1 },
    { EYE_LOADING,      2000, 4000, 1 },
    { EYE_SHOCK,        1000, 2000, 1 },
    { EYE_DATA_PARSING, 2000, 5000, 1 },
};
#define PROFILE_IDLE_LIST LILBOOM_IDLES

// Little machine noises with the idle radar chatter (skipped while music plays).
const SoundID PROFILE_IDLE_SOUNDS[] = { SFX_DATA_STREAM, SFX_IDLE_HAPPY, SFX_IDLE_ANGRY, SFX_HDD_GRIND };

// ---------------- Reactions (only what differs from master/reactions.h) ----------------
const Reaction PROFILE_REACTIONS[] = {
    { KC_EVT_HANDSHAKE,   EYE_DATA_PARSING, 3000, SFX_MODEM,      nullptr },
    { KC_EVT_ACHIEVEMENT, EYE_ROCKING,      4000, SFX_NONE,       "Achievement!" },
    { KC_EVT_LEVEL_UP,    EYE_HEART,        4000, SFX_NONE,       "Level up!" },
    { KC_EVT_SETTINGS,    NO_FACE,             0, SFX_IDLE_HAPPY, nullptr },
};
#define PROFILE_HAS_REACTIONS

// ---------------- Radio flavor text (sent to handhelds) ----------------
const char lb_atk0[] PROGMEM = "%s cranks the bass: [%s]!";
const char lb_atk1[] PROGMEM = "%s drops the beat with [%s]!";
const char lb_atk2[] PROGMEM = "%s blasts [%s] at full volume!";
const char lb_atk3[] PROGMEM = "%s spins the tape and fires [%s]!";
const char* const LILBOOM_ATK_TEXTS[] PROGMEM = { lb_atk0, lb_atk1, lb_atk2, lb_atk3 };
#define BUDDY_ATK_TEXTS LILBOOM_ATK_TEXTS
const char lb_ping0[] PROGMEM = "%s is tuning the radio dial...";
const char lb_ping1[] PROGMEM = "%s rewinds a cassette with a pencil.";
const char lb_ping2[] PROGMEM = "%s hums along to static...";
const char lb_ping3[] PROGMEM = "%s scans the airwaves for rivals...";
const char* const LILBOOM_PING_TEXTS[] PROGMEM = { lb_ping0, lb_ping1, lb_ping2, lb_ping3 };
#define BUDDY_PING_TEXTS LILBOOM_PING_TEXTS
