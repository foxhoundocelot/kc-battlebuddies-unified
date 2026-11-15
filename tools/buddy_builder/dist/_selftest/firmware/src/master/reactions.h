// ========================================================================================
// MASTER LIST :: master/reactions.h
// What a creature does when something happens (battle hit, victory, level up...).
// MASTER_REACTIONS is the default for every creature. A profile only lists the events it
// wants to do differently in PROFILE_REACTIONS — anything it leaves out uses the default.
//
//   { event,            expression,     ms,   sound,       "speech (or nullptr)" }
//   expression EYE_COUNT = don't change the face; sound SFX_NONE = silent.
//   For KC_EVT_STANCE a "%s" in the speech is replaced with the new stance name.
// ========================================================================================
#pragma once

struct Reaction {
    KCEvent       evt;
    EyeExpression expr;
    uint16_t      ms;
    SoundID       sfx;
    const char*   say;
};

#define NO_FACE EYE_COUNT

const Reaction MASTER_REACTIONS[] = {
    { KC_EVT_HANDSHAKE,   EYE_DATA_PARSING, 3000, SFX_CHIRP_HI,  nullptr },
    { KC_EVT_CHALLENGER,  EYE_ANGRY,        4000, SFX_NONE,      "Challenger approaching!" },
    { KC_EVT_ATTACK,      EYE_ANGRY,        1500, SFX_NONE,      nullptr },
    { KC_EVT_HIT_SMALL,   EYE_SQUINT,       1000, SFX_NONE,      nullptr },
    { KC_EVT_HIT_BIG,     EYE_DIZZY,        1500, SFX_NONE,      nullptr },
    { KC_EVT_CRIT,        EYE_SHOCK,        2000, SFX_NONE,      "Critical hit!" },
    { KC_EVT_FIREWALL,    EYE_ANGRY,        4000, SFX_NONE,      "Cheater detected." },
    { KC_EVT_VICTORY,     EYE_HEART,        4000, SFX_NONE,      "Victory!" },
    { KC_EVT_DEFEAT,      EYE_OFFLINE,      5000, SFX_NONE,      "Knocked out..." },
    { KC_EVT_LEVEL_UP,    EYE_VERY_HAPPY,   4000, SFX_NONE,      "Level up!" },
    { KC_EVT_ACHIEVEMENT, EYE_VERY_HAPPY,   4000, SFX_NONE,      "Achievement!" },
    { KC_EVT_TRUST_HEAL,  EYE_HAPPY,        3000, SFX_NONE,      nullptr },
    { KC_EVT_PLAY,        EYE_HAPPY,        3000, SFX_NONE,      nullptr },
    { KC_EVT_STANCE,      EYE_SCANNER,      2000, SFX_NONE,      "Stance: %s." },
    { KC_EVT_ITEM,        EYE_LOADING,      2000, SFX_NONE,      nullptr },
    { KC_EVT_SETTINGS,    NO_FACE,             0, SFX_CHIRP_MID, nullptr },
    { KC_EVT_RECOVERED,   EYE_HAPPY,        3000, SFX_NONE,      "Back online!" },
};

const Reaction* findReaction(const Reaction* list, size_t count, KCEvent e) {
    for (size_t i = 0; i < count; i++) if (list[i].evt == e) return &list[i];
    return nullptr;
}
