// ========================================================================================
// PROFILE SELECTOR :: profiles/profiles.h
// Loads the creature chosen by BUDDY_PROFILE (Configuration.h / platformio.ini env).
// Adding a creature: give it an ID in Configuration.h and a line here.
// ========================================================================================
#pragma once

#if   BUDDY_PROFILE == PROFILE_GAMMA_GAME
  #include "gamma_game.h"
#elif BUDDY_PROFILE == PROFILE_LIL_BOOM
  #include "lil_boom.h"
#elif BUDDY_PROFILE == PROFILE_HIFI_HERO
  #include "hifi_hero.h"
#elif BUDDY_PROFILE == PROFILE_CUSTOM
  #include "my_buddy.h"            // copy _TEMPLATE_new_buddy.h to my_buddy.h
#else
  #error "Unknown BUDDY_PROFILE - add it to Configuration.h and profiles/profiles.h."
#endif
