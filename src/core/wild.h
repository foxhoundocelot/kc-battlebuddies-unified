// ========================================================================================
// KC BATTLE BUDDIES CORE :: core/wild.h      WILD ENCOUNTERS (single player)
// With nobody around, a buddy still meets creatures: wild Khaos Continuum creatures that
// live inside the firmware (src/wild/wild_roster.h, built by tools/wild2h.py).
//
// When does one show up?
//   * WILD stance (set it from the handheld or the buddy's button): the buddy rolls a random
//     timer (WILD_TIMER_MIN/MAX_SEC), AND your handheld counts your steps (motion sensor) and
//     every few hundred steps tells the buddy (KC_CMD_WILD) - whichever comes first
//   * any stance but PASSIVE: press EXPLORE on the handheld's CMD page
//   * Serial Monitor: "wild" (random) or "wild <n>" (that creature) - for testing
//
// How the fight works: it runs INSIDE this buddy with the normal battle code - same damage
// formula, status effects, AUTO or MANUAL control, XP, healing. Only the pictures go over the
// radio: every packet sent during a wild fight carries the KC_RULE_WILD flag, so handhelds
// draw the fight and other buddies ignore it (no stray hits on real buddies nearby).
// ========================================================================================
#pragma once
#include "../wild/wild_roster.h"

struct KCWild {
    bool active; int idx; char uid[8]; uint8_t level; int hp, maxHp; uint16_t atk, def, spd;
    unsigned long turnAt;          // when the wild creature acts next (0 = not its turn)
    unsigned long startedAt; unsigned long lastApplied;   // lastAttackSentTime we already counted
    uint8_t skipTurns; uint8_t dotTurns; uint8_t dotDmg;  // our status effects on it
    unsigned long nextHb; unsigned long nextTimerRoll;
    unsigned long fightMs, lastTick;   // time the fight has really run (not counting waits for the owner's pick)
};
static KCWild kcW = {};
bool kcWildActive() { return kcW.active; }

static unsigned long kcWildTurnMs(uint16_t spd) {
    long ms = (long)BALANCE_TURN_BASE_MS - (long)spd * BALANCE_TURN_PER_SPEED;
    return (unsigned long)max((long)BALANCE_TURN_MIN_MS + 600, ms) + random(0, 500);   // >= 1.8 s: never "crosses" our attack
}

// A packet as the wild creature (shown by handhelds, ignored by buddies)
static void kcWildPacket(BattlePacket& p, uint8_t type) {
    const WildDef& d = WILD_ROSTER[kcW.idx];
    memset(&p, 0, sizeof(p));
    p.packetType = type;
    strlcpy(p.petName, d.name, sizeof(p.petName));
    p.speciesType = d.element; p.currentLevel = kcW.level; p.outboundStance = AGGRESSIVE;
    p.remainingHP = (uint16_t)max(0, kcW.hp); p.maxHP = (uint16_t)kcW.maxHp;
    strlcpy(p.uniqueID, kcW.uid, sizeof(p.uniqueID));
    strlcpy(p.ownerID, "WILD", sizeof(p.ownerID));
    p.ruleFormat = STRICT_FIREWALL | KC_RULE_WILD;
    p.statAttack = kcW.atk; p.statDefense = kcW.def; p.statSpeed = kcW.spd;
}

static void kcWildHeartbeat() {
    BattlePacket hb; kcWildPacket(hb, 0);
    hb.interactionRound = 0x80;                          // "in combat" (handhelds show it fighting)
    strlcpy(hb.moveName, myPet.name, sizeof(hb.moveName));
    strlcpy(hb.telemetryMessage, "WILD", sizeof(hb.telemetryMessage));
    kcSend((uint8_t*)&hb, sizeof(hb));
    // its sprite: same announcement a buddy makes for its own pack
    const WildDef& d = WILD_ROSTER[kcW.idx];
    SpriteInfoPacket s; memset(&s, 0, sizeof(s));
    s.packetType = KC_PKT_SPRITE_INFO; strlcpy(s.uniqueID, kcW.uid, sizeof(s.uniqueID)); strlcpy(s.petName, d.name, sizeof(s.petName));
    s.spriteId = d.packId; s.size = d.packLen; s.chunks = (d.packLen + KC_SPRITE_CHUNK_BYTES - 1) / KC_SPRITE_CHUNK_BYTES;
    kcSend((uint8_t*)&s, sizeof(s));
}

static void kcWildEnd(const char* why) {
    if (!kcW.active) return;
    Serial.printf("[WILD] %s\n", why);
    kcW.active = false; kcW.turnAt = 0;
}

// Pick a creature: rarer ones (bosses) less often
static int kcWildPick() {
    int total = 0; for (int i = 0; i < WILD_COUNT; i++) total += WILD_ROSTER[i].weight;
    int r = random(0, total);
    for (int i = 0; i < WILD_COUNT; i++) { r -= WILD_ROSTER[i].weight; if (r < 0) return i; }
    return 0;
}

// Why a wild creature can't appear right now ("" = it can)
const char* kcWildBlocked() {
    if (kcW.active) return "already in a wild fight";
    if (inCombat) return "already fighting";
    if (currentRecoveryMode != ACTIVE_NORMAL) return "still recovering";
    if (myPet.currentHP < myPet.maxHP) return "not at full HP";
    if (myPet.currentStance == PASSIVE || myPet.currentStance == STANCE_OFFLINE || myPet.currentStance == STANCE_DARK) return "stance is passive/offline";
    return "";
}

bool kcWildStart(int idx, const char* how) {
    const char* no = kcWildBlocked();
    if (*no) { Serial.printf("[WILD] No encounter (%s).\n", no); return false; }
    if (idx < 0 || idx >= WILD_COUNT) idx = kcWildPick();
    const WildDef& d = WILD_ROSTER[idx];
    memset(&kcW, 0, sizeof(kcW));
    kcW.active = true; kcW.idx = idx;
    snprintf(kcW.uid, sizeof(kcW.uid), "W%02X%s", idx, myPet.uniqueID + 1);   // e.g. "W032FFC": unique per buddy
    kcW.level = (uint8_t)constrain((int)myPet.level + (int)random(-1, 2), 1, 99);
    // scale like a buddy of that level would (HP grows 4%/level, other stats 2%/level from Lv5)
    float lv = (float)kcW.level - 5.0f;
    kcW.maxHp = kcW.hp = max(30, (int)(d.hp * (1.0f + 0.04f * lv)));
    kcW.atk = (uint16_t)max(5, (int)(d.atk * (1.0f + 0.02f * lv)));
    kcW.def = (uint16_t)max(5, (int)(d.def * (1.0f + 0.02f * lv)));
    kcW.spd = d.spd; kcW.startedAt = kcW.lastTick = millis(); kcW.lastApplied = lastAttackSentTime;
    strlcpy(rivalName, d.name, sizeof(rivalName)); rivalHP = kcW.hp; rivalMaxHP = kcW.maxHp;

    Serial.printf("\n[WILD] %s (%s) - a wild %s appears! Lv%d HP %d ATK %d DEF %d SPD %d\n",
                  d.flavor, how, d.name, kcW.level, kcW.hp, kcW.atk, kcW.def, kcW.spd);
    readEnvironmentForBattle(); playRandomBattleMusic();
    inCombat = true; combatStartTime = millis(); lastCombatActivityTime = millis();
    kcReact(KC_EVT_CHALLENGER);
    kcWildHeartbeat();
    char msg[64]; snprintf(msg, sizeof(msg), "🌿 %s", d.flavor);
    broadcastTelemetryPacket(msg);
    // Faster one opens. We go first -> our normal turn path (AI or the owner's pick).
    if (myPet.speed >= kcW.spd) {
        pendingTargetElement = d.element; pendingCounterAttackTime = millis() + 1500; counterAttackPending = true;
    } else {
        kcW.turnAt = millis() + 1800;
    }
    return true;
}

// Damage the wild creature takes from one of OUR attack packets: exactly resolveIncomingAttack's maths
static int kcWildDamage(const BattlePacket* a) {
    const WildDef& d = WILD_ROSTER[kcW.idx];
    float variance = (1.0f - BALANCE_DAMAGE_VARIANCE) + ((float)(esp_random() % 1001) / 1000.0f) * 2.0f * BALANCE_DAMAGE_VARIANCE;
    float typeMult = getElementMultiplier(a->attackType, d.element);
    float atk = (float)a->basePower + (float)a->statAttack;
    float levelFactor = BALANCE_LEVEL_BASE + BALANCE_LEVEL_STEP * (float)a->currentLevel;
    int dmg = (int)((atk / max(1.0f, (float)kcW.def)) * levelFactor * typeMult * variance * BALANCE_DAMAGE_SCALE);
    if (millis() - kcW.startedAt < 4000) dmg = (int)(dmg * BALANCE_OPENER_MULT);
    if (random(0, 100) < BALANCE_CRIT_CHANCE) { dmg = (int)(dmg * BALANCE_CRIT_MULT); Serial.println("[WILD] Critical hit!"); }
    if (typeMult > 1.0f) Serial.println("[WILD] It's super effective!");
    return max(1, dmg);
}

// kcSend() hands us every packet WE send while a wild fight is on (radio_bridge.h)
void kcWildOnOwnPacket(const uint8_t* data, size_t len) {
    if (!kcW.active || len < sizeof(BattlePacket) - 64) return;
    BattlePacket a; memset(&a, 0, sizeof(a)); memcpy(&a, data, min(len, sizeof(a)));
    if (strncmp(a.uniqueID, myPet.uniqueID, sizeof(a.uniqueID)) != 0) return;     // only our own packets
    const WildDef& d = WILD_ROSTER[kcW.idx];
    if (a.packetType == 2) {                                   // we were knocked out
        char msg[64]; snprintf(msg, sizeof(msg), "🌿 The wild %s wins and wanders off.", d.name);
        broadcastTelemetryPacket(msg);
        kcWildEnd("We lost - the wild creature wandered off.");
        return;
    }
    if (a.packetType != 1) return;
    lastCombatActivityTime = millis();
    if (a.moveName[0] == '~') {                                // we lost our turn: its go
        kcW.turnAt = millis() + kcWildTurnMs(kcW.spd);
        return;
    }
    if (lastAttackSentTime == kcW.lastApplied) return;        // a resend of an attack we already counted
    kcW.lastApplied = lastAttackSentTime;
    int dmg = kcWildDamage(&a);
    kcW.hp = max(0, kcW.hp - dmg); rivalHP = kcW.hp;
    Serial.printf("[WILD] %s takes %d from [%s] - %d/%d HP\n", d.name, dmg, a.moveName, kcW.hp, kcW.maxHp);
    if (a.statusInflicted == STATUS_PARALYZE || a.statusInflicted == STATUS_FREEZE || a.statusInflicted == STATUS_SLEEP) {
        if (!kcW.skipTurns) { kcW.skipTurns = 1; Serial.println("[WILD] It can't move next turn!"); }
    } else if (a.statusInflicted == STATUS_BURN || a.statusInflicted == STATUS_DRAIN) {
        kcW.dotTurns = 3; kcW.dotDmg = a.statusInflicted == STATUS_BURN ? 3 : 2;
    }
    kcWildHeartbeat();                                        // handhelds: new HP bar
    if (kcW.hp == 0) {
        BattlePacket ko; kcWildPacket(ko, 2); strlcpy(ko.telemetryMessage, "System Down", sizeof(ko.telemetryMessage));
        for (int i = 0; i < 2; i++) { kcSend((uint8_t*)&ko, sizeof(ko)); delay(20); }
        char msg[64]; snprintf(msg, sizeof(msg), "🌿 The wild %s was defeated!", d.name);
        broadcastTelemetryPacket(msg);
        uint8_t lvl = kcW.level;
        kcWildEnd("Victory over a wild creature.");
        awardExperience(lvl, false);
        return;
    }
    kcW.turnAt = millis() + kcWildTurnMs(kcW.spd);
}

// The wild creature's turn: build its attack and let the normal code hit us with it
static void kcWildAttack() {
    const WildDef& d = WILD_ROSTER[kcW.idx];
    BattlePacket a; kcWildPacket(a, 1);
    if (kcW.dotTurns) {
        kcW.dotTurns--; kcW.hp = max(0, kcW.hp - kcW.dotDmg);
        Serial.printf("[WILD] %s is hurt by its condition (%d/%d)\n", d.name, kcW.hp, kcW.maxHp);
        if (kcW.hp == 0) {
            BattlePacket ko; kcWildPacket(ko, 2); kcSend((uint8_t*)&ko, sizeof(ko));
            uint8_t lvl = kcW.level; kcWildEnd("It fainted from its condition."); awardExperience(lvl, false); return;
        }
    }
    if (kcW.skipTurns) {
        kcW.skipTurns--;
        strlcpy(a.moveName, "~STUNNED", sizeof(a.moveName));
        snprintf(a.flavorMessage, sizeof(a.flavorMessage), "🌿 %s can't move!", d.name);
    } else {
        // weaker move most of the time, the big one now and then (more often when we're low)
        bool big = random(0, 100) < (myPet.currentHP * 2 < myPet.maxHP ? 55 : 30);
        const WildMove& m = d.moves[big ? 1 : 0];
        strlcpy(a.moveName, m.name, sizeof(a.moveName));
        a.attackType = d.element;
        a.basePower = (uint16_t)(m.power * (1.0f + 0.02f * ((float)kcW.level - 1.0f)));
        a.statusInflicted = (m.status != STATUS_NONE && random(0, 100) < m.chance) ? m.status : STATUS_NONE;
        snprintf(a.flavorMessage, sizeof(a.flavorMessage), "🌿 Wild %s uses [%s]!", d.name, m.name);
    }
    strlcpy(a.telemetryMessage, "Combat Engaged!", sizeof(a.telemetryMessage));
    kcSend((uint8_t*)&a, sizeof(a));                         // pictures for the handhelds (flagged)
    Serial.println(a.flavorMessage);
    resolveIncomingAttack(&a);                                // the hit itself, exactly like a real rival's
}

// Main loop
void kcWildLoop() {
    if (kcW.active) {
        lastCombatActivityTime = millis();                    // the creature is right here: no timeouts
        lastPacketValid = false;                              // never auto-resend at a wild creature
        if (!inCombat) { kcWildEnd("Fight ended."); return; }
        unsigned long now = millis();
        if (!kcManualTurnActive()) kcW.fightMs += now - kcW.lastTick;
        kcW.lastTick = now;
        if (kcW.fightMs > WILD_MAX_FIGHT_MS) {
            const WildDef& d = WILD_ROSTER[kcW.idx];
            char msg[64]; snprintf(msg, sizeof(msg), "🌿 The wild %s got bored and left.", d.name);
            broadcastTelemetryPacket(msg);
            kcWildEnd("It got bored and left."); inCombat = false; counterAttackPending = false;
            if (sdAvailable && !inMP3Mode) audio.stopSong();
            enterRegenMode("WILD FIGHT OVER", false);
            return;
        }
        if (millis() >= kcW.nextHb) { kcW.nextHb = millis() + 2000; kcWildHeartbeat(); }
        if (kcW.turnAt && millis() >= kcW.turnAt && !counterAttackPending && !kcManualTurnActive()) {
            kcW.turnAt = 0;
            kcWildAttack();
        }
        return;
    }
    // WILD stance: random-timer encounters (the handheld's steps can bring one sooner)
#if WILD_TIMER_ENABLED
    static uint8_t lastStance = 255;
    bool wildStance = myPet.currentStance == STANCE_WILD;
    if (myPet.currentStance != lastStance) {
        lastStance = myPet.currentStance; kcW.nextTimerRoll = 0;
        if (!wildStance) return;
    }
    if (!wildStance) return;
    if (kcW.nextTimerRoll == 0) {
        kcW.nextTimerRoll = millis() + (unsigned long)random(WILD_TIMER_MIN_SEC, WILD_TIMER_MAX_SEC + 1) * 1000UL;
        Serial.printf("[WILD] Exploring... next encounter in %lus\n", (kcW.nextTimerRoll - millis()) / 1000);
    }
    if ((long)(millis() - kcW.nextTimerRoll) >= 0) {
        const char* no = kcWildBlocked();
        if (*no) {                                    // busy or healing: look again soon, not a whole interval later
            kcW.nextTimerRoll = millis() + WILD_RETRY_SEC * 1000UL;
            static unsigned long lastNote = 0;
            if (millis() - lastNote > 60000) { lastNote = millis(); Serial.printf("[WILD] Encounter due, waiting (%s)\n", no); }
            return;
        }
        kcW.nextTimerRoll = 0;                        // next roll starts after this fight ends
        kcWildStart(-1, "random encounter");
    }
#endif
}

// For "status": seconds until the timer encounter (-1 = not exploring)
long kcWildTimerLeft() {
    if (myPet.currentStance != STANCE_WILD || kcW.active || !kcW.nextTimerRoll) return -1;
    return max(0L, (long)(kcW.nextTimerRoll - millis()) / 1000L);
}

// Sprite requests for the wild creature's pack (handhelds ask like they would a buddy)
static volatile int kcWSprNext = -1, kcWSprEnd = -1;
bool kcWildSpriteRequest(const uint8_t* data, int len) {
    if (!kcW.active) return false;
    SpriteReqPacket r; memset(&r, 0, sizeof(r)); memcpy(&r, data, min((size_t)len, sizeof(r))); r.targetID[7] = 0;
    const WildDef& d = WILD_ROSTER[kcW.idx];
    if (strcmp(r.targetID, kcW.uid) != 0 || r.spriteId != d.packId) return false;
    int chunks = (d.packLen + KC_SPRITE_CHUNK_BYTES - 1) / KC_SPRITE_CHUNK_BYTES;
    int first = r.first, end = min((int)r.first + (int)r.count, chunks);
    if (first >= end) return true;
    if (kcWSprNext < 0) { kcWSprNext = first; kcWSprEnd = end; }
    else { if (first < kcWSprNext) kcWSprNext = first; if (end > kcWSprEnd) kcWSprEnd = end; }
    return true;
}
void kcWildSpriteLoop() {
    static unsigned long last = 0;
    if (kcWSprNext < 0 || !kcW.active || millis() - last < 6) { if (!kcW.active) kcWSprNext = kcWSprEnd = -1; return; }
    last = millis();
    const WildDef& d = WILD_ROSTER[kcW.idx];
    int total = (d.packLen + KC_SPRITE_CHUNK_BYTES - 1) / KC_SPRITE_CHUNK_BYTES, i = kcWSprNext;
    SpriteChunkPacket c; memset(&c, 0, sizeof(c));
    c.packetType = KC_PKT_SPRITE_CHUNK; strlcpy(c.uniqueID, kcW.uid, sizeof(c.uniqueID));
    c.spriteId = d.packId; c.index = i; c.total = total;
    int off = i * KC_SPRITE_CHUNK_BYTES, n = min((int)KC_SPRITE_CHUNK_BYTES, (int)d.packLen - off);
    c.len = n; memcpy_P(c.data, d.pack + off, n);
    kcSend((uint8_t*)&c, sizeof(c) - KC_SPRITE_CHUNK_BYTES + n);
    if (++kcWSprNext >= kcWSprEnd) kcWSprNext = kcWSprEnd = -1;
}

// Serial Monitor
void kcWildList() {
    for (int i = 0; i < WILD_COUNT; i++) {
        const WildDef& d = WILD_ROSTER[i];
        Serial.printf("  %2d %-11s %-8s HP%3d ATK%2d DEF%2d SPD%2d  %s / %s\n", i, d.name, getElementStr(d.element),
                      d.hp, d.atk, d.def, d.spd, d.moves[0].name, d.moves[1].name);
    }
}
