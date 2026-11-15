// ========================================================================================
// KC BATTLE BUDDIES CORE :: core/manual_battle.h
// MANUAL battle control: instead of the AI, the owner picks each move on a handheld.
//
//   AUTO   (default) the buddy fights by itself, exactly as before
//   MANUAL on its turn the buddy sends a TurnPacket (types.h, type 13) with its 4 moves + trust
//          skill, charges and type advantage, and waits up to TIMING_MANUAL_TURN_MS for a
//          KC_CMD_MOVE from its owner's handheld. Time up -> the AI's pick (so a fight never
//          stalls). Turn packets repeat every 1.5 s: the rival buddy hears them as "still
//          thinking" and waits instead of timing the fight out, so human vs AI and human vs
//          human both work at a human pace.
// MANUAL only waits when the owner's handheld is near (it says hello every few seconds); with
// no handheld around the buddy fights on its own, even if MANUAL is set.
// Set it from a handheld (CMD page) or the Serial Monitor: "battle manual" / "battle auto".
// ========================================================================================
#pragma once
#include <Preferences.h>

struct KCManualTurn { bool active; unsigned long deadline, nextSend; uint8_t rivalEl; int aiPick; uint8_t turnNo;
                      uint8_t missed; unsigned long fight; };   // missed: turns in a row the owner let run out
#ifndef TIMING_MANUAL_AWAY_MS
#define TIMING_MANUAL_AWAY_MS 5000      // owner missed 2 turns in a row: they've put the handheld down - quick turns
#endif
static KCManualTurn kcTurn = {};

void kcManualLoad() { Preferences p; p.begin("kcbattle", false); kcManualMode = p.getBool("manual", false); p.end(); }   // read-write: creates it on first boot (read-only logs an error)
void kcSetManualMode(bool on) {
    kcManualMode = on;
    Preferences p; p.begin("kcbattle", false); p.putBool("manual", on); p.end();
    Serial.printf("[BATTLE] Control: %s\n", on ? "MANUAL - your handheld picks the moves" : "AUTO - the buddy fights by itself");
}
bool kcOwnerHandheldNear() { return kcOwnerHandheldAt && millis() - kcOwnerHandheldAt < TIMING_HANDHELD_PRESENT_MS; }
bool kcConsoleDriving = false;           // "battle console": you pick moves in the Serial Monitor (testing)
bool kcManualActive() { return kcManualMode && (kcOwnerHandheldNear() || kcConsoleDriving); }
bool kcManualTurnActive() { return kcTurn.active; }

static bool kcMoveUsable(int i) {
    if (i == 4) return myPet.hasLearnedTrustMove && !myPet.usedTrustSkill;
    if (i < 0 || i > 3) return false;
    if (movePool[i].isHealingSkill) return !myPet.usedBattleHealSkill;
    return myPet.moveCharges[i] != 0;
}

void kcSendTurnPacket(uint8_t state) {
    TurnPacket t; memset(&t, 0, sizeof(t));
    t.packetType = KC_PKT_TURN;
    strlcpy(t.petName, myPet.name, sizeof(t.petName)); strlcpy(t.uniqueID, myPet.uniqueID, sizeof(t.uniqueID));
    strlcpy(t.ownerID, CONFIG_OWNER_NAME, sizeof(t.ownerID)); strlcpy(t.rivalName, rivalName, sizeof(t.rivalName));
    t.state = state;
    long left = (long)(kcTurn.deadline - millis());
    t.secondsLeft = (state && left > 0) ? (uint8_t)min(255L, (left + 999) / 1000) : 0;
    t.aiPick = kcTurn.aiPick < 0 ? 255 : (uint8_t)kcTurn.aiPick; t.turnNo = kcTurn.turnNo;
    for (int i = 0; i < KC_TURN_MOVES; i++) {
        TurnMove& m = t.moves[i];
        strlcpy(m.name, movePool[i].name, sizeof(m.name));
        m.element = movePool[i].element;
        bool heal = i == 4 || movePool[i].isHealingSkill;
        m.power = heal ? (uint16_t)(i == 4 ? CONFIG_TRUST_HEAL_PCT : 30) : (uint16_t)getScaledMovePower(i);
        m.charges = i == 4 ? (kcMoveUsable(4) ? 1 : 0) : (int8_t)constrain(myPet.moveCharges[i], -1, 99);
        m.flags = (kcMoveUsable(i) ? 1 : 0) | (heal ? 2 : 0);
        if (!heal) { float mult = getElementMultiplier(movePool[i].element, kcTurn.rivalEl); m.edge = mult > 1.01f ? 1 : mult < 0.99f ? -1 : 0; }
    }
    kcSend((const uint8_t*)&t, sizeof(t));
}

// Called instead of runBattleDecisionAI() when it's our turn and a human is driving
void kcBeginManualTurn(uint8_t rivalEl) {
    if (!kcTurnStart()) return;                       // status effects may take the turn
    kcTurn.rivalEl = rivalEl; kcTurn.turnNo++;
    kcTurn.aiPick = kcAiPick(rivalEl);
    if (kcTurn.fight != combatStartTime) { kcTurn.fight = combatStartTime; kcTurn.missed = 0; }   // a new fight
    // Nobody picking? After 2 missed turns the clock gets short, so an unattended fight still
    // ends (a pick from the handheld brings the full time back).
    unsigned long ms = kcTurn.missed >= 2 ? TIMING_MANUAL_AWAY_MS : TIMING_MANUAL_TURN_MS;
    kcTurn.deadline = millis() + ms; kcTurn.nextSend = 0;
    kcTurn.active = true;                             // last: the clock must be set before the turn counts
    lastCombatActivityTime = millis();
    Serial.printf("[MANUAL] Your move! %lu s (AI suggests %s)%s\n", ms / 1000, kcTurn.aiPick >= 0 ? movePool[kcTurn.aiPick].name : "-",
                  kcTurn.missed >= 2 ? " - quick turn, owner seems away" : "");
}

static void kcFinishTurn(int slot, const char* why) {
    kcTurn.active = false;
    kcSendTurnPacket(0);
    if (!kcMoveUsable(slot)) slot = kcTurn.aiPick;
    Serial.printf("[MANUAL] %s -> %s\n", why, slot >= 0 ? (slot == 4 ? movePool[4].name : movePool[slot].name) : "(nothing usable)");
    kcPerformMove(slot);
}

// KC_CMD_MOVE from the owner's handheld
bool kcManualChoose(int slot) {
    if (!kcTurn.active) return false;
    if (!kcMoveUsable(slot)) return false;
    kcTurn.missed = 0;
    kcFinishTurn(slot, "Owner picked");
    return true;
}

// Every loop: keep the rival + handhelds posted, auto-move when the clock runs out
void kcManualLoop() {
    if (!kcTurn.active) return;
    if (!inCombat || myPet.currentHP <= 0 || currentRecoveryMode != ACTIVE_NORMAL) { kcTurn.active = false; kcSendTurnPacket(0); return; }
    lastCombatActivityTime = millis();                // we're thinking, not gone
    if ((long)(millis() - kcTurn.deadline) >= 0) { if (kcTurn.missed < 255) kcTurn.missed++; kcFinishTurn(kcTurn.aiPick, "Time's up - auto move"); return; }
    if ((long)(millis() - kcTurn.nextSend) >= 0) { kcTurn.nextSend = millis() + 1500; kcSendTurnPacket(1); }
}
