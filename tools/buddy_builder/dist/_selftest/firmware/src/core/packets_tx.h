// ========================================================================================
// KC BATTLE BUDDIES CORE :: core/packets_tx.h   (shared by every creature — creature-specific stuff goes in profiles/)
// Everything a buddy SENDS over ESP-NOW + the firewall check on incoming attacks.
// ========================================================================================
#pragma once



// Text for handhelds: ASCII + KC emojis (sent as 2-byte codes, see core/emoji.h).
void sanitizeFlavorText(const char* input, char* output, size_t maxLen) {
    if (input == nullptr || strlen(input) == 0) { snprintf(output, maxLen, "Ready"); return; }
    kcEmojiEncode(input, output, maxLen);
}

// Rejects cheated / sandbox packets when STRICT_FIREWALL is on.
bool validateIncomingPacket(BattlePacket *packet) {
    if (STRICT_FIREWALL && packet->ruleFormat == 0) {
        Serial.println("[FIREWALL] Rejected Sandbox-mode packet in Official Rules mode!");
        return false;
    }
    if (!STRICT_FIREWALL) return true;
    if (packet->currentLevel > FIREWALL_MAX_LEVEL) return false;

    int enemyStatTotal = packet->maxHP + packet->statAttack + packet->statDefense + packet->statSpeed;
    int maxAllowedTotal = FIREWALL_BASE_BUDGET + (packet->currentLevel * FIREWALL_BUDGET_PER_LEVEL);
    if (enemyStatTotal > maxAllowedTotal) return false;
    if (packet->basePower > FIREWALL_MAX_MOVE_POWER) return false;
    return true;
}

static void fillBasePacket(BattlePacket &p, uint8_t type) {
    memset(&p, 0, sizeof(p));
    p.packetType = type;
    strlcpy(p.petName, myPet.name, sizeof(p.petName));
    p.speciesType = myPet.element; p.currentLevel = myPet.level;
    p.currentXP = myPet.currentXP; p.outboundStance = myPet.currentStance;
    p.remainingHP = myPet.currentHP; p.maxHP = myPet.maxHP;
    strlcpy(p.uniqueID, myPet.uniqueID, sizeof(p.uniqueID));
    strlcpy(p.ownerID, CONFIG_OWNER_NAME, sizeof(p.ownerID));
    p.ruleFormat = STRICT_FIREWALL | (kcWildActive() ? KC_RULE_WILD : 0);   // wild fight: buddies ignore it
    p.statAttack = myPet.attack; p.statDefense = myPet.defense; p.statSpeed = myPet.speed;   // lets rivals decide who strikes first
}

static bool radioSilent() {
    return (myPet.currentStance == STANCE_OFFLINE || myPet.currentStance == STANCE_DARK);
}

// Type 0 — "I'm here" heartbeat (every TIMING_HEARTBEAT_MS)
void broadcastProximityHeartbeat() {
    if (radioSilent()) return;
    BattlePacket hb; fillBasePacket(hb, 0);
    strlcpy(hb.telemetryMessage, PROFILE_SHORT_NAME " Nominal", sizeof(hb.telemetryMessage));
    // extras for handhelds (see types.h)
    hb.interactionRound = (uint8_t)(currentRecoveryMode & 0x0F) | (inCombat ? 0x80 : 0) | (kcManualMode ? 0x40 : 0);
    hb.attackType = (uint8_t)(min(myPet.itemHealCharges, 15) << 4 | min(myPet.itemOverclockCharges, 15));
    hb.statusInflicted = (uint8_t)myPet.activeStatus;
    hb.basePower = myPet.trustLevel;
    if (inCombat) strlcpy(hb.moveName, rivalName, sizeof(hb.moveName));
    kcSend((uint8_t*)&hb, sizeof(hb));
}

// Type 4 — presence ping (every TIMING_PRESENCE_PING_MS)
void broadcastPresencePing() {
    if (radioSilent()) return;
    BattlePacket pp; fillBasePacket(pp, 4);
    strlcpy(pp.telemetryMessage, "Presence Ping", sizeof(pp.telemetryMessage));
    kcSend((uint8_t*)&pp, sizeof(pp));
}

// Type 5 — event log text for the handheld's flavor box
void broadcastTelemetryPacket(const char* flavorText) {
    if (radioSilent()) return;
    BattlePacket tp; fillBasePacket(tp, 5);
    strlcpy(tp.telemetryMessage, "Event Log:", sizeof(tp.telemetryMessage));
    char safeText[64]; sanitizeFlavorText(flavorText, safeText, sizeof(safeText));
    strlcpy(tp.flavorMessage, safeText, sizeof(tp.flavorMessage));
    kcSend((uint8_t*)&tp, sizeof(tp));
}

// Type 5 reply to a handheld's owner command
void broadcastCommandAck(uint16_t seq, const char* text) {
    BattlePacket tp; fillBasePacket(tp, 5);
    snprintf(tp.telemetryMessage, sizeof(tp.telemetryMessage), "ACK %u", (unsigned)seq);
    char safeText[64]; sanitizeFlavorText(text, safeText, sizeof(safeText));
    strlcpy(tp.flavorMessage, safeText, sizeof(tp.flavorMessage));
    kcSend((uint8_t*)&tp, sizeof(tp));
}

// Type 6 — environment reading (neutral defaults until a weather sensor module exists)
void broadcastSensorPacket() {
    if (radioSilent()) return;
    SensorPacket sp; memset(&sp, 0, sizeof(sp));
    sp.packetType = 6;
    strlcpy(sp.petName, myPet.name, sizeof(sp.petName));
    strlcpy(sp.uniqueID, myPet.uniqueID, sizeof(sp.uniqueID));
    sp.temperature = battleTemp; sp.humidity = battleHumidity;
    kcSend((uint8_t*)&sp, sizeof(sp));
}

// Type 2 — "I've been knocked out" (sent 3x so the winner hears it)
void broadcastDefeatPacket() {
    BattlePacket lp; fillBasePacket(lp, 2);
    lp.remainingHP = 0;
    strlcpy(lp.telemetryMessage, "System Down", sizeof(lp.telemetryMessage));
    for (int i = 0; i < 3; i++) { kcSend((uint8_t*)&lp, sizeof(lp)); delay(25); }
}

// Type 3 — wireless play session (friendly interaction)
void transmitPlaySession(const char* targetName) {
    if (currentRecoveryMode == PLAY_COOLDOWN) return;
    BattlePacket pp; fillBasePacket(pp, 3);
    kcHaptic(60); sfx_happy_chitter();
    processPlayExperience(20); playRoundsInCurrentSession++; myPet.totalFriendlyEncounters++;
    Serial.printf("\n[WIRELESS PLAY] %s plays with %s!\n", myPet.name, targetName);
    kcSend((uint8_t*)&pp, sizeof(pp));
    kcReact(KC_EVT_PLAY);
}
