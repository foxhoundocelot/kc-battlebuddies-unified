// ========================================================================================
// MASTER LIST :: master/arcade_quips.h
// Commentary lines for the arcade carts (FEATURE_ARCADE) and default idle quotes.
// A profile can replace them with its own personality by defining PROFILE_HAS_ARCADE_QUIPS
// (and/or PROFILE_HAS_IDLE_QUOTES) and the same-named arrays — see profiles/gamma_game.h.
// Keep lines short (~26 chars) so they fit the 128 px bottom ticker.
// ========================================================================================
#pragma once

#ifndef PROFILE_HAS_ARCADE_QUIPS
const char* const QUIPS_LIFE_LOST[] = { "Ouch!", "Shake it off!", "Respawning...", "Try again!" };
const char* const QUIPS_GOOD[]      = { "Nice!", "Good one!", "Clean hit!", "Keep it up!" };
const char* const QUIPS_STREAK[]    = { "On fire!", "Combo!", "Unstoppable!", "We're a team!" };
const char* const QUIPS_BAD[]       = { "Whoops.", "Close one.", "Watch out!", "Focus up!" };
const char* const QUIPS_WORST[]     = { "Rough round...", "Let's regroup.", "Deep breaths." };
const char* const QUIPS_GAME_OVER[] = { "Game over!", "Good effort!", "One more go?" };
#endif

#ifndef PROFILE_HAS_IDLE_QUOTES
const char* const PROFILE_IDLE_QUOTES[] = {
    "Wanna play?", "Scanning for friends...", "Ready when you are!",
    "Battery's good!", "Poke me!", "Hello there!"
};
#endif
#define PROFILE_IDLE_QUOTE_COUNT (sizeof(PROFILE_IDLE_QUOTES) / sizeof(PROFILE_IDLE_QUOTES[0]))

#define QUIP_COUNT(a) (sizeof(a) / sizeof(a[0]))
const char* pickQuip(const char* const* pool, uint8_t count) {
    static const char* last = nullptr;
    uint8_t i = random(0, count);
    if (pool[i] == last && count > 1) i = (i + 1 + random(0, count - 1)) % count;
    last = pool[i];
    return pool[i];
}
#define QUIP(a) pickQuip(a, QUIP_COUNT(a))
