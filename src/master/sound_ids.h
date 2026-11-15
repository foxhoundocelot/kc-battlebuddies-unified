// ========================================================================================
// MASTER LIST :: master/sound_ids.h
// Every procedural sound effect (piezo + haptic) in the Khaos Continuum. Profiles refer to
// sounds by these IDs (reactions, idle sounds). The actual sound code is master/sounds.h.
//
// To add a sound: add an ID here (before SFX_COUNT), a name in SFX_NAMES, a function in
// master/sounds.h and a line in playSfx(). Test it from the Serial Monitor: "sfx <name>".
// ========================================================================================
#pragma once

enum SoundID : uint8_t {
    SFX_NONE = 0,
    // ---- Core battle set (every buddy) ----
    SFX_BOOT, SFX_HAPPY, SFX_ANGRY, SFX_LASER, SFX_HIT, SFX_VICTORY, SFX_DEATH, SFX_HEAL,
    // ---- Short UI chirps (non-blocking) ----
    SFX_CHIRP_HI, SFX_CHIRP_MID, SFX_CHIRP_LOW,
    // ---- Machine idle set (Lil Boom) ----
    SFX_MODEM, SFX_HDD_GRIND, SFX_DATA_STREAM, SFX_IDLE_HAPPY, SFX_IDLE_ANGRY, SFX_IDLE_SCAN,
    // ---- Animal set ----
    SFX_DOG_BARK, SFX_DOG_GROWL, SFX_DOG_WHINE, SFX_BIRD_TWEET, SFX_BUNNY_SQUEAK, SFX_WOLF_HOWL, SFX_PURR,

    SFX_COUNT    // keep last
};

static const char* const SFX_NAMES[SFX_COUNT] = {
    "none",
    "boot", "happy", "angry", "laser", "hit", "victory", "death", "heal",
    "chirp_hi", "chirp_mid", "chirp_low",
    "modem", "hdd_grind", "data_stream", "idle_happy", "idle_angry", "idle_scan",
    "dog_bark", "dog_growl", "dog_whine", "bird_tweet", "bunny_squeak", "wolf_howl", "purr"
};

int sfxFromName(const String& n) {
    for (uint8_t i = 0; i < SFX_COUNT; i++) if (n.equalsIgnoreCase(SFX_NAMES[i])) return i;
    return -1;
}

void playSfx(SoundID id);   // defined in master/sounds.h
