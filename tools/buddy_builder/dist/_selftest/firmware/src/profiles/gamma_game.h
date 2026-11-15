// ========================================================================================
// CREATURE PROFILE :: Gamma Game
// A smug, trash-talking handheld arcade cabinet. ST7920 screen, 5 mini-game carts.
// A profile only PICKS things — moves, expressions, sounds come from the master/ lists.
// ========================================================================================
#pragma once

// ---------------- Identity & stats ----------------
#define PROFILE_NAME            "Gamma Game"      // max 11 chars (radio packet limit)
#define PROFILE_SHORT_NAME      "Gamma"
#define PROFILE_DEFAULT_OWNER   "HADES"
#define PROFILE_ELEMENT         MACHINE
#define PROFILE_START_LEVEL     5
#define PROFILE_BASE_HP         115
#define PROFILE_BASE_ATTACK     18
#define PROFILE_BASE_DEFENSE    16
#define PROFILE_BASE_SPEED      15
#define PROFILE_START_STANCE    PLAYFUL
#define PROFILE_TRUST_HEAL_PCT  35                // slot 5 "1_UP_Restore" heals 35%
#define PROFILE_USB_NAME        "GAMMA_READER"

// ---------------- Hardware ----------------
#define PROFILE_BOARD_FILE      "boards/pins_gamma_s3cam.h"
#define FACE_MODULE             FACE_ST7920_HANDHELD
#define FEATURE_ARCADE          1
#define FEATURE_BOOMBOX         0
#define PROFILE_EMOJI           "🎮"                 // in front of its idle chatter on handhelds
#define PROFILE_SPRITE_PACK     "../profiles/sprites/gamma_pack.h"   // sent to handhelds on request (tools/sprite2h.py)

// ---------------- Moves (from master/moves.h) ----------------
const uint8_t PROFILE_MOVES[5] = { MV_INSERT_COIN, MV_INVADER_DROP, MV_PIXEL_GLITCH, MV_KILL_SCREEN, MV_ONE_UP_RESTORE };

// ---------------- Faces (from master/expressions.h) ----------------
#define PROFILE_HOME_EXPR        EYE_SMUG
#define PROFILE_EXPR_COMBAT      EYE_DEVIOUS_GRIN
#define PROFILE_EXPR_HURT        EYE_DISAPPOINTED
#define PROFILE_EXPR_KNOCKED_OUT EYE_SLEEPING
const EyeExpression PROFILE_STANCE_EXPR[4] = { EYE_DEVIOUS_GRIN /*AGGRESSIVE*/, EYE_JUDGMENTAL /*PASSIVE*/, EYE_SMUG /*FRIENDLY*/, EYE_HAPPY /*PLAYFUL*/ };

// Idle face rotation (attract mode). { expression, minMs, maxMs, weight }
const IdleExpr GAMMA_IDLES[] = {
    { EYE_SMUG,         3000, 6000, 5 },
    { EYE_DEVIOUS_GRIN, 3000, 6000, 4 },
    { EYE_ANNOYED,      3000, 6000, 4 },
    { EYE_JUDGMENTAL,   3000, 6000, 3 },
    { EYE_SIDE_GLANCE,  3000, 6000, 2 },
    { EYE_HYPNO_SWIRL,  3000, 6000, 1 },
    { EYE_DISAPPOINTED, 3000, 6000, 1 },
};
#define PROFILE_IDLE_LIST GAMMA_IDLES

// Gamma talks on screen instead of beeping when idle.
const SoundID PROFILE_IDLE_SOUNDS[] = { SFX_NONE };

// ---------------- Reactions (only what differs from master/reactions.h) ----------------
const Reaction PROFILE_REACTIONS[] = {
    { KC_EVT_HANDSHAKE,   EYE_SIDE_GLANCE,  1500, SFX_CHIRP_HI,  nullptr },
    { KC_EVT_CHALLENGER,  EYE_DEVIOUS_GRIN, 1500, SFX_NONE,      "Challenger approaching!" },
    { KC_EVT_ATTACK,      EYE_DEVIOUS_GRIN,  800, SFX_NONE,      nullptr },
    { KC_EVT_HIT_SMALL,   EYE_ANNOYED,       900, SFX_NONE,      nullptr },
    { KC_EVT_HIT_BIG,     EYE_ANGRY,        1200, SFX_NONE,      nullptr },
    { KC_EVT_CRIT,        EYE_SHOCK,        1500, SFX_NONE,      "CRIT?! Lag. Total lag." },
    { KC_EVT_FIREWALL,    EYE_ANGRY,        3000, SFX_NONE,      "Cheater detected. Pathetic." },
    { KC_EVT_VICTORY,     EYE_DEVIOUS_GRIN, 2500, SFX_NONE,      "Target erased. GG EZ." },
    { KC_EVT_DEFEAT,      EYE_DISAPPOINTED, 2500, SFX_NONE,      "Great, you got us killed!" },
    { KC_EVT_LEVEL_UP,    EYE_VERY_HAPPY,   2000, SFX_NONE,      "LEVEL UP. Obviously." },
    { KC_EVT_ACHIEVEMENT, EYE_VERY_HAPPY,   2000, SFX_NONE,      "Achievement. You're welcome." },
    { KC_EVT_TRUST_HEAL,  EYE_HAPPY,        1500, SFX_NONE,      "1-UP! Extra life, baby!" },
    { KC_EVT_PLAY,        EYE_HAPPY,        1500, SFX_NONE,      nullptr },
    { KC_EVT_STANCE,      NO_FACE,             0, SFX_NONE,      "Stance: %s." },
    { KC_EVT_ITEM,        EYE_HAPPY,        1200, SFX_NONE,      nullptr },
    { KC_EVT_SETTINGS,    NO_FACE,             0, SFX_CHIRP_MID, nullptr },
    { KC_EVT_RECOVERED,   NO_FACE,             0, SFX_NONE,      "Back online. Miss me?" },
};
#define PROFILE_HAS_REACTIONS

// ---------------- Personality text ----------------
#define PROFILE_HAS_IDLE_QUOTES
const char* const PROFILE_IDLE_QUOTES[] = {
    "C'mon noob, let's play!", "Looking for a good match!", "Insert coin, meatbag.",
    "Laggy inputs detected!", "Skill not found. Retry?", "Don't just stand there.",
    "Clock speed wasting away.", "Are you admiring me?", "I'm not bored. You're boring.",
    "Press a button. Any button.", "My high score misses you.", "Still here. Still better.",
    "Idle hands lose matches.", "I could beat you blindfolded.", "Warming up my smug face.",
    "Touch grass? I AM the grass.", "Battery's fine. Ego's great."
};

// Radio flavor text (sent to handhelds). "%s" = name, 2nd "%s" = move.
const char gg_atk0[] PROGMEM = "%s cackles and drops [%s]. GG.";
const char gg_atk1[] PROGMEM = "%s blows on the cartridge: [%s]!";
const char gg_atk2[] PROGMEM = "%s overclocks to launch [%s]!";
const char gg_atk3[] PROGMEM = "%s speedruns straight into [%s]!";
const char* const GAMMA_ATK_TEXTS[] PROGMEM = { gg_atk0, gg_atk1, gg_atk2, gg_atk3 };
#define BUDDY_ATK_TEXTS GAMMA_ATK_TEXTS
const char gg_play0[] PROGMEM = "%s flashes a smug grin on its LCD.";
const char gg_play1[] PROGMEM = "%s hums a chiptune. Grudgingly happy.";
const char gg_play2[] PROGMEM = "%s pretends it didn't enjoy that.";
const char* const GAMMA_PLAY_TEXTS[] PROGMEM = { gg_play0, gg_play1, gg_play2 };
#define BUDDY_PLAY_TEXTS GAMMA_PLAY_TEXTS
const char gg_ping0[] PROGMEM = "%s is rigging the high-score table...";
const char gg_ping1[] PROGMEM = "%s scans for a worthy opponent...";
const char gg_ping2[] PROGMEM = "%s blows dust out of its cartridge slot.";
const char gg_ping3[] PROGMEM = "%s is judging your last run. Silently.";
const char gg_ping4[] PROGMEM = "%s defragments its memory drives...";
const char* const GAMMA_PING_TEXTS[] PROGMEM = { gg_ping0, gg_ping1, gg_ping2, gg_ping3, gg_ping4 };
#define BUDDY_PING_TEXTS GAMMA_PING_TEXTS

#define PROFILE_HAS_ARCADE_QUIPS
const char* const QUIPS_LIFE_LOST[] = {
    "That one's on you.", "Respawning... reluctantly.", "Wow. Bold strategy.",
    "I'd blame lag. I won't.", "Insert another coin, champ.", "My grandma dodges better.",
    "Was that on purpose?", "Pain. For both of us."
};
const char* const QUIPS_GOOD[] = {
    "Finally, good inputs.", "Okay. That was clean.", "Don't get cocky.",
    "Acceptable. Barely.", "See? You CAN do it.", "Statistically lucky.",
    "Fine. I'm mildly impressed.", "Keep that up. Please."
};
const char* const QUIPS_STREAK[] = {
    "Target erased. Next?", "Overclocked! Keep up!", "We're unstoppable. Mostly me.",
    "Combo! Write that down.", "This is MY highlight reel."
};
const char* const QUIPS_BAD[] = {
    "Did your D-pad stick?", "Oof. Even I felt that.", "I'm not mad. I'm judging.",
    "Bold of you to miss that.", "Reaction time: dial-up.", "Thumbs. Use your thumbs.",
    "Cute attempt.", "I've seen toasters aim better."
};
const char* const QUIPS_WORST[] = {
    "You're killing my stats...", "I'm filing a complaint.", "Uninstalling you. Kidding.",
    "This is why I don't trust people."
};
const char* const QUIPS_GAME_OVER[] = {
    "Great, you got us killed!", "GAME OVER. Shocking.", "Saved replay as 'fail.mp4'.",
    "I'll pretend that didn't happen."
};
