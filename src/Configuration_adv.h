// ========================================================================================
//  KHAOS BATTLE BUDDIES — ADVANCED CONFIGURATION
//  Timings and tuning shared by every creature. Changing radio timings affects how this
//  buddy plays with others, so keep them the same across a group.
// ========================================================================================
#pragma once

// ---- Radio / battle pacing (ms) ----
#define TIMING_HEARTBEAT_MS         3000
#define TIMING_PRESENCE_PING_MS     10000
#define TIMING_SENSOR_PING_MS       10000
#define TIMING_IDLE_FLAVOR_MIN_MS   4000
#define TIMING_IDLE_FLAVOR_MAX_MS   8000
#define TIMING_COMBAT_TIMEOUT_MS    45000
// Manual battles (you pick each move on your handheld): how long you get per turn before the
// buddy's AI moves for you, and how recently your handheld must have said hello for the buddy
// to wait for you at all (no handheld near = it just fights by itself, no waiting).
// ---- Wild encounters (core/wild.h): single-player battles vs creatures built into the firmware ----
// Automatic encounters only happen in the WILD stance: a random timer on the buddy AND the
// handheld's step counter (whichever comes first). Other stances: EXPLORE on the handheld only.
#define WILD_TIMER_ENABLED          1       // WILD stance: a wild creature shows up on a random timer
#define WILD_TIMER_MIN_SEC          120     // ...every 2-5 minutes (BENCH TEST values -
#define WILD_TIMER_MAX_SEC          300     //    for release try 600-1500 = 10-25 min)
#define WILD_RETRY_SEC              30      // timer went off while busy/healing: try again this soon
#define WILD_MAX_FIGHT_MS           240000  // a wild creature leaves after 4 minutes
#define TIMING_MANUAL_TURN_MS       20000
#define TIMING_MANUAL_AWAY_MS       5000    // ...after 2 turns in a row with no pick: the owner is away, quick turns
#define TIMING_HANDHELD_PRESENT_MS  12000
#define TIMING_REST_VICTORY_MIN_MS  120000
#define TIMING_REST_VICTORY_MAX_MS  180000
#define TIMING_REST_DEFEAT_MS       300000
#define TIMING_PLAY_COOLDOWN_MS     120000

// ---- Debug ----
#define DEBUG_HEARTBEAT_DEFAULT     true    // 15 s "[DBG]" status line in the Serial Monitor ("dbg" toggles)

// ---- Firewall stat budget (must match every other buddy!) ----
// A creature's HP+ATK+DEF+SPD may not exceed 200 + level*30. SanityCheck.h refuses to
// build a profile that breaks this, and the firewall rejects packets that break it.
#define FIREWALL_BASE_BUDGET        200
#define FIREWALL_BUDGET_PER_LEVEL   30
#define FIREWALL_MAX_LEVEL          100
#define FIREWALL_MAX_MOVE_POWER     250
// Fresh creatures must start at or below this level (no level-100 starters).
#define MAX_STARTING_LEVEL          5

// ---- Combat balance (applied by the DEFENDER, so every buddy on this firmware agrees) ----
// Damage = (movePower + ATK) / DEF * levelFactor * typeBonus * variance * BALANCE_DAMAGE_SCALE
//   levelFactor = BALANCE_LEVEL_BASE + BALANCE_LEVEL_STEP * attackerLevel   (= 5.0 at Lv5)
// Tuned with a 20,000-fight simulation: even buddies ~50/50, +1 level ~73%, +2 ~90%, +3 ~98%.
// 1.0 = original numbers (a fight was ~4 hits / 10 s). 0.45 -> ~8-10 hits each.
#define BALANCE_DAMAGE_SCALE        0.45f
#define BALANCE_LEVEL_BASE          4.0f
#define BALANCE_LEVEL_STEP          0.2f    // each level adds +4% damage (was +20%)
#define BALANCE_DAMAGE_VARIANCE     0.20f   // each hit lands at 80%..120%
#define BALANCE_OPENER_MULT         0.75f   // first hit of a fight - going first is an edge, not a win
#define BALANCE_CRIT_CHANCE         15      // % chance a hit is critical
// Stats gained per level-up
#define LEVELUP_HP                  5
#define LEVELUP_ATTACK              1
#define LEVELUP_DEFENSE             0
#define BALANCE_CRIT_MULT           1.35f
// Turn pacing: after being hit you answer after this delay. Faster creatures answer sooner.
//   delay = max(BALANCE_TURN_MIN_MS, BALANCE_TURN_BASE_MS - SPD * BALANCE_TURN_PER_SPEED) + 0..400 ms
#define BALANCE_TURN_BASE_MS        3600
#define BALANCE_TURN_PER_SPEED      60
#define BALANCE_TURN_MIN_MS         1200
// Battle AI personality
#define BALANCE_AI_RANDOM_PCT       20      // % of turns it just picks any usable move
#define BALANCE_AI_SAVE_BIG_PCT     50      // while the rival is above 50% HP, % chance to hold back its best move

// ---- Boombox (Lil Boom) audio meters ----
#define BOOMBOX_MUSIC_VU_GAIN       160    // music VU: library level 0..127 x this (141 = exact full scale)
#define BOOMBOX_MIC_VU_GAIN         1.0f    // mic VU sensitivity (raise if the bars barely move)
#define BOOMBOX_WAKE_LEVEL          4200    // mic level that wakes him from hiding (same feel as before)
