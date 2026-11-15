// ========================================================================================
// MASTER LIST :: master/idles.h
// Idle behaviour: random expressions the face flicks to, idle sounds and idle quotes.
// MASTER_IDLE_EXPRESSIONS is the default set; a profile can supply its own
// PROFILE_IDLE_EXPRESSIONS (any expressions from the master list, with weights).
//
//   { expression, minMs, maxMs, weight }   higher weight = picked more often
// ========================================================================================
#pragma once

struct IdleExpr {
    EyeExpression expr;
    uint16_t      minMs;
    uint16_t      maxMs;
    uint8_t       weight;
};

const IdleExpr MASTER_IDLE_EXPRESSIONS[] = {
    { EYE_HAPPY,        1000, 2500, 3 },
    { EYE_ANGRY,        1000, 2500, 1 },
    { EYE_SURPRISED,    1000, 2500, 2 },
    { EYE_SLEEPY,       1000, 2500, 2 },
    { EYE_SQUINT,       1000, 2500, 2 },
    { EYE_CONFUSED,     1000, 2000, 2 },
    { EYE_CURIOUS,      1000, 2500, 2 },
    { EYE_SUSPICIOUS,   1000, 2500, 1 },
    { EYE_HEART,        1500, 3000, 1 },
    { EYE_SHOCK,        1000, 2000, 1 },
};

// Weighted random pick from a list. Returns the expression; outMs = how long to hold it.
EyeExpression pickFromIdleList(const IdleExpr* list, size_t count, uint16_t& outMs) {
    uint16_t total = 0;
    for (size_t i = 0; i < count; i++) total += list[i].weight;
    if (total == 0) { outMs = 1500; return EYE_NEUTRAL; }
    uint16_t r = random(0, total);
    for (size_t i = 0; i < count; i++) {
        if (r < list[i].weight) { outMs = random(list[i].minMs, list[i].maxMs + 1); return list[i].expr; }
        r -= list[i].weight;
    }
    outMs = 1500; return list[0].expr;
}
