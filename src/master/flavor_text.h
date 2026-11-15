// ========================================================================================
// KC BATTLE BUDDIES CORE :: kc_core/flavor_text.h   (IDENTICAL IN EVERY BUDDY — don't fork)
// Default text sent to handhelds. Buddies can override with BUDDY_*_TEXTS.
// ========================================================================================
#pragma once


// --- Attack lines (%s = creature name, %s = move name) ---
const char atk_mach_0[] PROGMEM = "%s revs actuators, firing [%s]!";
const char atk_mach_1[] PROGMEM = "%s surges servos with [%s]!";
const char atk_mach_2[] PROGMEM = "%s overclocks to launch [%s]!";
const char atk_cy_0[] PROGMEM = "%s pushes bio-limits with [%s]!";
const char atk_cy_1[] PROGMEM = "%s executes tactical [%s]!";
const char atk_cy_2[] PROGMEM = "%s bridges flesh & steel: [%s]!";
const char* const ATK_TEXTS_CYBORG[] PROGMEM = { atk_cy_0, atk_cy_1, atk_cy_2 };

const char* const ATK_TEXTS_MACHINE[] PROGMEM = { atk_mach_0, atk_mach_1, atk_mach_2 };

const char atk_gen_0[] PROGMEM = "%s charges forward using [%s]!";
const char atk_gen_1[] PROGMEM = "%s unleashes power via [%s]!";
const char* const ATK_TEXTS_GENERIC[] PROGMEM = { atk_gen_0, atk_gen_1 };

// --- Play / bonding lines (%s = creature name) ---
const char play_mach_0[] PROGMEM = "%s whirs happily.";
const char play_mach_1[] PROGMEM = "%s hums a little chiptune.";
const char play_mach_2[] PROGMEM = "%s's LEDs flicker with joy.";
const char play_cy_0[] PROGMEM = "%s offers a very human-like high-five!";
const char play_cy_1[] PROGMEM = "%s's organic eye blinks warmly at you.";
const char play_cy_2[] PROGMEM = "%s hums a half-vocal, half-synth tune.";
const char* const PLAY_TEXTS_CYBORG[] PROGMEM = { play_cy_0, play_cy_1, play_cy_2 };

const char* const PLAY_TEXTS_MACHINE[] PROGMEM = { play_mach_0, play_mach_1, play_mach_2 };

const char play_gen_0[] PROGMEM = "%s responds happily to your interaction!";
const char play_gen_1[] PROGMEM = "%s seems more attached to you now!";
const char* const PLAY_TEXTS_GENERIC[] PROGMEM = { play_gen_0, play_gen_1 };

// --- Idle radar ping lines (%s = creature name) ---
const char ping_mach_0[] PROGMEM = "%s defragments its memory drives...";
const char ping_mach_1[] PROGMEM = "%s pings the nearest router...";
const char ping_cy_0[] PROGMEM = "%s exhales, cooling its processors...";
const char ping_cy_1[] PROGMEM = "%s syncs bio-rhythms with its clock...";
const char ping_cy_2[] PROGMEM = "%s eats nutrient-paste for fuel...";
const char* const PING_TEXTS_CYBORG[] PROGMEM = { ping_cy_0, ping_cy_1, ping_cy_2 };

const char* const PING_TEXTS_MACHINE[] PROGMEM = { ping_mach_0, ping_mach_1 };

const char ping_gen_0[] PROGMEM = "%s scans the surrounding area...";
const char ping_gen_1[] PROGMEM = "%s is waiting for a command...";
const char* const PING_TEXTS_GENERIC[] PROGMEM = { ping_gen_0, ping_gen_1 };

// --- Critical hits ---
const char crit_0[] PROGMEM = "CRITICAL HIT! System overload deals massive damage!";
const char crit_1[] PROGMEM = "MAXIMUM OUTPUT! A devastating strike connects!";
const char* const CRIT_TEXTS[] PROGMEM = { crit_0, crit_1 };
const int CRIT_TEXT_COUNT = 2;

// --- Stance changes ---
const char st_aggro[]  PROGMEM = "Stance set to AGGRESSIVE! Combat protocols locked on target!";
const char st_pass[]   PROGMEM = "Stance set to PASSIVE! Shields up, ignoring airwave pings.";
const char st_friend[] PROGMEM = "Stance set to FRIENDLY! Ready to connect and network.";
const char st_play[]   PROGMEM = "Stance set to PLAYFUL! Looking for games and interactions!";
const char st_wild[]   PROGMEM = "Stance set to WILD! Off exploring - wild creatures, beware!";

// Picks the right list for the creature's element. A buddy can supply its OWN lines by
// defining BUDDY_ATK_TEXTS / BUDDY_PLAY_TEXTS / BUDDY_PING_TEXTS (PROGMEM arrays) in its
// buddy_text.h before the core is included.
#define KC_PICK_TEXTS(cyborgArr, machineArr, genericArr, outArr, outCount) \
    do { \
        if (myPet.element == CYBORG) { outArr = cyborgArr; outCount = sizeof(cyborgArr) / sizeof(cyborgArr[0]); } \
        else if (myPet.element == MACHINE || myPet.element == MYST_MACH || myPet.element == BUG_MACH) { \
            outArr = machineArr; outCount = sizeof(machineArr) / sizeof(machineArr[0]); \
        } else { outArr = genericArr; outCount = sizeof(genericArr) / sizeof(genericArr[0]); } \
    } while (0)

#ifdef BUDDY_ATK_TEXTS
  #define KC_ATK_LIST(a, c)  do { a = BUDDY_ATK_TEXTS;  c = sizeof(BUDDY_ATK_TEXTS)  / sizeof(BUDDY_ATK_TEXTS[0]); } while (0)
#else
  #define KC_ATK_LIST(a, c)  KC_PICK_TEXTS(ATK_TEXTS_CYBORG, ATK_TEXTS_MACHINE, ATK_TEXTS_GENERIC, a, c)
#endif
#ifdef BUDDY_PLAY_TEXTS
  #define KC_PLAY_LIST(a, c) do { a = BUDDY_PLAY_TEXTS; c = sizeof(BUDDY_PLAY_TEXTS) / sizeof(BUDDY_PLAY_TEXTS[0]); } while (0)
#else
  #define KC_PLAY_LIST(a, c) KC_PICK_TEXTS(PLAY_TEXTS_CYBORG, PLAY_TEXTS_MACHINE, PLAY_TEXTS_GENERIC, a, c)
#endif
#ifdef BUDDY_PING_TEXTS
  #define KC_PING_LIST(a, c) do { a = BUDDY_PING_TEXTS; c = sizeof(BUDDY_PING_TEXTS) / sizeof(BUDDY_PING_TEXTS[0]); } while (0)
#else
  #define KC_PING_LIST(a, c) KC_PICK_TEXTS(PING_TEXTS_CYBORG, PING_TEXTS_MACHINE, PING_TEXTS_GENERIC, a, c)
#endif
