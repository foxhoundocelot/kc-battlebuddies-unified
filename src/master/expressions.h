// ========================================================================================
// MASTER LIST :: master/expressions.h
// Every face expression any Battle Buddy can show. ALL creatures share this one list.
//
// A profile may use ANY expression here, even ones its screen can't draw exactly —
// each face module (ui/face_*) maps unsupported expressions to the closest one it has
// (see faceResolve() in that module). So you never need a per-creature expression enum.
//
// To add a new expression: add it at the END (before EYE_COUNT), give it a name in
// EXPR_NAMES, then teach the face modules that should draw it. Old modules fall back.
// ========================================================================================
#pragma once

enum EyeExpression : uint8_t {
    // --- Basic moods ---
    EYE_NEUTRAL = 0,
    EYE_HAPPY,
    EYE_VERY_HAPPY,
    EYE_SAD,
    EYE_ANGRY,            // was EYE_MAD on Gamma
    EYE_ANNOYED,
    EYE_SURPRISED,
    EYE_SHOCK,
    EYE_CONFUSED,
    EYE_SQUINT,
    EYE_SLEEPY,
    EYE_SLEEPING,
    EYE_DIZZY,
    // --- Attitude (Gamma) ---
    EYE_SMUG,
    EYE_DEVIOUS_GRIN,
    EYE_SIDE_GLANCE,
    EYE_HYPNO_SWIRL,
    EYE_JUDGMENTAL,
    EYE_DISAPPOINTED,
    // --- Machine / glitch (Lil Boom) ---
    EYE_GLITCH,
    EYE_STATIC,
    EYE_GLITCH_TEAR,
    EYE_MATRIX,
    EYE_SCANNER,
    EYE_LOADING,
    EYE_DATA_PARSING,
    EYE_OFFLINE,
    // --- Music / affection (Lil Boom) ---
    EYE_HEART,
    EYE_ROCKING,
    EYE_CHILL_NOD,
    // --- Anime set (DAZI) ---
    EYE_SUSPICIOUS,
    EYE_CURIOUS,
    EYE_STARTLED,
    EYE_PLAYFUL,

    EYE_COUNT              // keep last
};

static const char* const EXPR_NAMES[EYE_COUNT] = {
    "neutral", "happy", "very_happy", "sad", "angry", "annoyed", "surprised", "shock",
    "confused", "squint", "sleepy", "sleeping", "dizzy",
    "smug", "devious_grin", "side_glance", "hypno_swirl", "judgmental", "disappointed",
    "glitch", "static", "glitch_tear", "matrix", "scanner", "loading", "data_parsing", "offline",
    "heart", "rocking", "chill_nod",
    "suspicious", "curious", "startled", "playful"
};

const char* exprName(uint8_t e) { return (e < EYE_COUNT) ? EXPR_NAMES[e] : "?"; }

// Look up an expression by name (serial command "face <name>").
int exprFromName(const String& n) {
    for (uint8_t i = 0; i < EYE_COUNT; i++) if (n.equalsIgnoreCase(EXPR_NAMES[i])) return i;
    return -1;
}
