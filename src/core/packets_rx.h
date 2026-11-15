// ========================================================================================
// KC BATTLE BUDDIES CORE :: core/packets_rx.h   (shared by every creature — creature-specific stuff goes in profiles/)
// Everything a buddy RECEIVES over ESP-NOW (radar, attacks, defeats, handheld settings).
// ========================================================================================
#pragma once


#if defined(ESP_IDF_VERSION_MAJOR) && ESP_IDF_VERSION_MAJOR >= 5
void onDataReceive(const esp_now_recv_info_t *recvInfo, const uint8_t *incomingData, int len) {
#else
void onDataReceive(const uint8_t *mac, const uint8_t *incomingData, int len) {
#endif
    if (!linkTrackingAllowed || len <= 0) return;
    uint8_t incomingType = incomingData[0];

    if (incomingType == 6) return;   // another buddy's sensor packet — ignore

    // Type 7 — volume settings beamed from a handheld
    if (incomingType == 7) {
        SettingsPacket setPacket; memset(&setPacket, 0, sizeof(setPacket));
        memcpy(&setPacket, incomingData, min((size_t)len, sizeof(setPacket)));
        setPacket.targetID[sizeof(setPacket.targetID) - 1] = '\0';
        if (strcmp(setPacket.targetID, myPet.uniqueID) == 0 || strlen(setPacket.targetID) == 0) {
            kcApplyVolumes(min(setPacket.speakerVolume, (uint8_t)21), min(setPacket.buzzerVolume, (uint8_t)10));
            Serial.printf("\n[WIRELESS SETTINGS] Speaker: %d/21 | Buzzer: %d/10\n", sysVolumeSpeaker, kcBuzzerLevel());
            kcReact(KC_EVT_SETTINGS);
            saveGameData();
        }
        return;
    }

    // Types 10-12 — sprite sharing (we only answer requests for OUR sprite)
    if (incomingType == KC_PKT_SPRITE_REQ) { if (!kcWildSpriteRequest(incomingData, len)) kcSpriteOnRequest(incomingData, len); return; }
    if (incomingType == KC_PKT_SPRITE_INFO || incomingType == KC_PKT_SPRITE_CHUNK) return;

    // Type 9 — owner command from our handheld (queued; the main loop runs it)
    if (incomingType == KC_PKT_COMMAND) {
        CommandPacket c; memset(&c, 0, sizeof(c));
        memcpy(&c, incomingData, min((size_t)len, sizeof(c)));
        c.targetID[sizeof(c.targetID) - 1] = 0; c.ownerID[sizeof(c.ownerID) - 1] = 0;
        if (strcmp(c.targetID, myPet.uniqueID) != 0) return;
        if (strcmp(c.ownerID, CONFIG_OWNER_NAME) != 0) { Serial.printf("[HANDHELD] Ignored command from '%s' (not my owner)\n", c.ownerID); return; }
        kcOwnerHandheldAt = millis();                       // our owner's handheld is near
        if (c.cmd == KC_CMD_HELLO) return;                  // that's all a hello says
        if (!remoteCmdPending) { remoteCmd = c; remoteCmdPending = true; }
        return;
    }

    // Type 13 — a buddy choosing its move by hand. If it's our rival, it's still here: wait.
    if (incomingType == KC_PKT_TURN) {
        if (inCombat && len >= 13 && strncmp((const char*)incomingData + 1, rivalName, 11) == 0) lastCombatActivityTime = millis();
        return;
    }

    if (currentRecoveryMode != ACTIVE_NORMAL) return;

    BattlePacket packet; memset(&packet, 0, sizeof(packet));
    memcpy(&packet, incomingData, min((size_t)len, sizeof(BattlePacket)));
    packet.petName[sizeof(packet.petName) - 1] = '\0';
    packet.ownerID[sizeof(packet.ownerID) - 1] = '\0';

    if (strcmp(packet.ownerID, "DIAG_TOOL") == 0) return;
    if (packet.ruleFormat & KC_RULE_WILD) return;          // someone's wild encounter: not for us (core/wild.h)
    if (myPet.currentStance == PASSIVE || myPet.currentStance == STANCE_WILD) return;   // WILD: out hunting, ignores other buddies
    if (strcmp(packet.petName, myPet.name) == 0) return;

    // Type 0 — radar heartbeat from another buddy
    if (packet.packetType == 0) {
        kcLastRadarAt = millis();
        if (inCombat) return;   // battles are turn-based now: we only answer actual hits
        if (!has_handshaked) {
            Serial.println("[HANDSHAKE] Establishing connection...");
            has_handshaked = true;
            kcReact(KC_EVT_HANDSHAKE);
        }
        Serial.printf("[RADAR] Target found: '%s' (%s)\n", packet.petName, getStanceStr(packet.outboundStance));
        if (packet.maxHP > 0) { rivalHP = packet.remainingHP; rivalMaxHP = packet.maxHP; }
        memcpy(rivalName, packet.petName, sizeof(rivalName) - 1); rivalName[sizeof(rivalName) - 1] = 0;
        if (myPet.currentStance == AGGRESSIVE && packet.outboundStance == AGGRESSIVE) {
            // Only ONE side opens: the faster buddy (tie: lower ID). Old firmware that doesn't
            // send its speed (0) is treated as slower, so we open against it.
            packet.uniqueID[sizeof(packet.uniqueID) - 1] = '\0';
            bool weOpen = (myPet.speed > packet.statSpeed) ||
                          (myPet.speed == packet.statSpeed && strcmp(myPet.uniqueID, packet.uniqueID) < 0);
            // A rival below full HP is still regenerating after its last fight (and will ignore
            // us) — don't start a one-sided fight with it.
            bool rivalReady = (packet.maxHP == 0) || (packet.remainingHP >= packet.maxHP);
            if (weOpen && !rivalReady) {
                static unsigned long lastNote = 0;
                if (millis() - lastNote > 30000) { lastNote = millis(); Serial.printf("[RADAR] '%s' is still recovering (%d/%d HP) - holding fire.\n", packet.petName, packet.remainingHP, packet.maxHP); }
            } else if (weOpen && currentRecoveryMode == ACTIVE_NORMAL) {
                Serial.println("Initiating First Strike!");
                if (kcManualActive()) {
                    // This runs in the radio callback (other core): only queue the turn here, the
                    // main loop starts it - starting it here raced kcManualLoop() into an instant timeout.
                    readEnvironmentForBattle(); playRandomBattleMusic(); inCombat = true; lastCombatActivityTime = millis(); combatStartTime = millis();
                    pendingTargetElement = packet.speciesType; pendingCounterAttackTime = millis(); counterAttackPending = true;
                }
                else runBattleDecisionAI(packet.speciesType);
            }
            else Serial.println("[RADAR] Rival is faster - waiting for its opening move.");
        }
        return;
    }

    // Type 1 — incoming attack
    if (packet.packetType == 1) {
        if (STRICT_FIREWALL && !validateIncomingPacket(&packet)) {
            Serial.printf("\n[FIREWALL] Blocked illegal attack from '%s'!\n", packet.petName);
            kcReact(KC_EVT_FIREWALL);
            kcHaptic(200);
            broadcastTelemetryPacket("🚨 BLOCKED: CHEAT DETECTED");
            return;
        }
        rivalHP = packet.remainingHP; rivalMaxHP = packet.maxHP;
        memcpy(rivalName, packet.petName, sizeof(rivalName) - 1); rivalName[sizeof(rivalName) - 1] = 0;
        resolveIncomingAttack(&packet);
    }
    // Type 2 — rival knocked out: we won
    else if (packet.packetType == 2) {
        // The loser repeats its "knocked out" packet for reliability: only the first copy
        // (while we're still in the fight) counts, or the winner gets the XP several times.
        if (!inCombat) return;
        if (sdAvailable && !inMP3Mode) audio.stopSong();   // battle music only - never cut the owner's playlist
        inCombat = false; counterAttackPending = false; lastPacketValid = false;
        Serial.printf("[DEFEAT INTERCEPT] '%s' crashed out. You won!\n", packet.petName);
        awardExperience(packet.currentLevel, false);
    }
}

void onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) { }

// ---- HYBRID (a handheld screen built into this buddy, see core/hybrid_api.h) ----
void kcHybridCoreRecv(const uint8_t* mac, const uint8_t* data, int len) {
#if defined(ESP_IDF_VERSION_MAJOR) && ESP_IDF_VERSION_MAJOR >= 5
    esp_now_recv_info_t info = {}; info.src_addr = (uint8_t*)mac; onDataReceive(&info, data, len);
#else
    onDataReceive(mac, data, len);
#endif
}
const char* kcHybridBuddyName() { return myPet.name; }
