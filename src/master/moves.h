// ========================================================================================
// MASTER LIST :: master/moves.h
// Every battle move in the Khaos Continuum. ALL creatures pick their 5 moves from here
// by ID (see PROFILE_MOVES in each profile).
//
// Rules (also enforced over the air by the Khaos Firewall — see core/packets_tx.h):
//   * name: max 15 characters, no spaces (underscores are fine)
//   * basePower: 0-250. Charges are auto-assigned from power in resetMoveCharges():
//       >=40 -> 5 uses | >=35 -> 10 | >=25 -> 20 | below 25 -> unlimited
//   * slot 5 of every creature is its TRUST skill (heal). Use MV_AUTO_TRUST to get the
//     element's default trust move name, or pick a heal move (isHealingSkill = true).
//
// To add a move: add an ID to the enum AND a row at the same position in MASTER_MOVES.
// The boot check (validateMasterMoves) prints an error if the two get out of step.
// ========================================================================================
#pragma once

enum MoveID : uint8_t {
    // ---- Generic / starter (any element) ----
    MV_TACKLE = 0, MV_QUICK_STRIKE, MV_FOCUS_BLAST,
    // ---- MACHINE ----
    MV_INSERT_COIN, MV_INVADER_DROP, MV_PIXEL_GLITCH, MV_KILL_SCREEN,        // Gamma Game
    MV_BASS_DROP, MV_STATIC_FEEDBACK, MV_OVERCLOCK, MV_SONIC_BOOM,          // Lil Boom
    MV_STATIC_BARK, MV_GEAR_GRIND, MV_SERVO_SLAM,
    // ---- CYBORG ----
    MV_CYBER_BITE, MV_ALLOY_LUNGE,                                         // Phido
    // ---- FIRE / WATER / PLANT / ICE / BUG / MYSTICAL ----
    MV_EMBER_SNAP, MV_HEAT_WAVE,
    MV_AQUA_JET, MV_TIDAL_CRASH,
    MV_VINE_LASH, MV_SPORE_CLOUD,
    MV_FROST_NIP, MV_GLACIER_PIN,
    MV_STINGER, MV_SWARM_BUZZ,
    MV_HEX_BOLT, MV_VOID_PULSE,
    // ---- Animal buddies (bird / wolf / bunny) ----
    MV_PECK, MV_WING_GUST, MV_HOWL, MV_FERAL_BITE, MV_THUMP, MV_BURROW_DASH,
    // ---- Trust / heal skills (slot 5) ----
    MV_AUTO_TRUST,          // core names it from the creature's element (Spark_Bond, Flame_Heart, ...)
    MV_ONE_UP_RESTORE,      // Gamma Game
    MV_PATCH_UP,

    MV_COUNT                // keep last
};

//                       name              element   power heal   status            chance
const Move MASTER_MOVES[MV_COUNT] = {
    /* MV_TACKLE          */ {"Tackle",          NEUTRAL,   25, false, STATUS_NONE,      0},
    /* MV_QUICK_STRIKE    */ {"Quick_Strike",    NEUTRAL,   30, false, STATUS_NONE,      0},
    /* MV_FOCUS_BLAST     */ {"Focus_Blast",     NEUTRAL,   60, false, STATUS_NONE,      5},

    /* MV_INSERT_COIN     */ {"Insert_Coin",     MACHINE,   30, false, STATUS_NONE,      0},
    /* MV_INVADER_DROP    */ {"Invader_Drop",    MACHINE,   45, false, STATUS_PARALYZE, 20},
    /* MV_PIXEL_GLITCH    */ {"Pixel_Glitch",    MACHINE,   40, false, STATUS_DRAIN,    15},
    /* MV_KILL_SCREEN     */ {"Kill_Screen",     MACHINE,   70, false, STATUS_NONE,      5},
    /* MV_BASS_DROP       */ {"Bass_Drop",       MACHINE,   30, false, STATUS_NONE,      0},
    /* MV_STATIC_FEEDBACK */ {"Static_Feedback", MACHINE,   45, false, STATUS_PARALYZE, 20},
    /* MV_OVERCLOCK       */ {"Overclock",       MACHINE,   40, false, STATUS_NONE,      0},
    /* MV_SONIC_BOOM      */ {"Sonic_Boom",      MACHINE,   70, false, STATUS_NONE,      5},
    /* MV_STATIC_BARK     */ {"Static_Bark",     MACHINE,   40, false, STATUS_PARALYZE, 15},
    /* MV_GEAR_GRIND      */ {"Gear_Grind",      MACHINE,   35, false, STATUS_NONE,      0},
    /* MV_SERVO_SLAM      */ {"Servo_Slam",      MACHINE,   55, false, STATUS_NONE,      5},

    /* MV_CYBER_BITE      */ {"Cyber_Bite",      CYBORG,    30, false, STATUS_NONE,      0},
    /* MV_ALLOY_LUNGE     */ {"Alloy_Lunge",     CYBORG,    65, false, STATUS_NONE,      5},

    /* MV_EMBER_SNAP      */ {"Ember_Snap",      FIRE,      30, false, STATUS_BURN,     10},
    /* MV_HEAT_WAVE       */ {"Heat_Wave",       FIRE,      55, false, STATUS_BURN,     20},
    /* MV_AQUA_JET        */ {"Aqua_Jet",        WATER,     30, false, STATUS_NONE,      0},
    /* MV_TIDAL_CRASH     */ {"Tidal_Crash",     WATER,     60, false, STATUS_NONE,      5},
    /* MV_VINE_LASH       */ {"Vine_Lash",       PLANT,     30, false, STATUS_NONE,      0},
    /* MV_SPORE_CLOUD     */ {"Spore_Cloud",     PLANT,     35, false, STATUS_SLEEP,    20},
    /* MV_FROST_NIP       */ {"Frost_Nip",       ICE,       30, false, STATUS_FREEZE,   10},
    /* MV_GLACIER_PIN     */ {"Glacier_Pin",     ICE,       55, false, STATUS_FREEZE,   15},
    /* MV_STINGER         */ {"Stinger",         BUG,       30, false, STATUS_DRAIN,    10},
    /* MV_SWARM_BUZZ      */ {"Swarm_Buzz",      BUG,       45, false, STATUS_PARALYZE, 15},
    /* MV_HEX_BOLT        */ {"Hex_Bolt",        MYSTICAL,  35, false, STATUS_DRAIN,    15},
    /* MV_VOID_PULSE      */ {"Void_Pulse",      MYSTICAL,  60, false, STATUS_NONE,      5},

    /* MV_PECK            */ {"Peck",            NEUTRAL,   25, false, STATUS_NONE,      0},
    /* MV_WING_GUST       */ {"Wing_Gust",       NEUTRAL,   40, false, STATUS_NONE,      0},
    /* MV_HOWL            */ {"Howl",            NEUTRAL,   20, false, STATUS_PARALYZE, 20},
    /* MV_FERAL_BITE      */ {"Feral_Bite",      NEUTRAL,   50, false, STATUS_NONE,      5},
    /* MV_THUMP           */ {"Thump",           NEUTRAL,   30, false, STATUS_NONE,      0},
    /* MV_BURROW_DASH     */ {"Burrow_Dash",     NEUTRAL,   45, false, STATUS_NONE,      0},

    /* MV_AUTO_TRUST      */ {"",                NEUTRAL,    0, false, STATUS_NONE,      0},
    /* MV_ONE_UP_RESTORE  */ {"1_UP_Restore",    MACHINE,    0, true,  STATUS_NONE,      0},
    /* MV_PATCH_UP        */ {"Patch_Up",        NEUTRAL,    0, true,  STATUS_NONE,      0},
};

// Runtime copy of the creature's 5 equipped moves (the core reads/writes this).
Move movePool[5];

// Copy the profile's chosen move IDs out of the master list into movePool.
void loadProfileMoves(const uint8_t* ids) {
    for (int i = 0; i < 5; i++) {
        uint8_t id = ids[i];
        if (id >= MV_COUNT) { Serial.printf("[MOVES] Slot %d has bad move id %d - using Tackle\n", i + 1, id); id = MV_TACKLE; }
        movePool[i] = MASTER_MOVES[id];
    }
}

// Boot-time check: power within firewall limits, names fit, no empty names except AUTO_TRUST.
bool validateMasterMoves() {
    bool ok = true;
    for (int i = 0; i < MV_COUNT; i++) {
        const Move& m = MASTER_MOVES[i];
        if (m.basePower > 250) { Serial.printf("[MOVES] '%s' power %d > 250 (firewall will reject it)\n", m.name, m.basePower); ok = false; }
        if (i != MV_AUTO_TRUST && m.name[0] == '\0') { Serial.printf("[MOVES] Move id %d has no name - enum and table out of step?\n", i); ok = false; }
    }
    return ok;
}
