// ========================================================================================
// KC BATTLE BUDDIES CORE :: core/core_loop.h   (shared by every creature — creature-specific stuff goes in profiles/)
// Radio start-up and the network/battle/recovery half of loop(). A buddy's main.cpp calls:
//   setup():  ... initializeCreatureProfile(); resetMoveCharges(); kcCoreSetupRadio();
//   loop():   kcCoreSerialPoll(); <buddy UI/hardware>; kcCoreLoop();
// ========================================================================================
#pragma once

void kcCoreSetupRadio() {
    kcManualLoad();
    WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.disconnect(); delay(100);
    esp_wifi_set_ps(WIFI_PS_NONE);
    esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
    esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_11B);

    Serial.printf("BUDDY CORE v%s: %s (%s) | Owner: %s | ID: %s\n", KC_CORE_VERSION, myPet.name, getElementStr(myPet.element), CONFIG_OWNER_NAME, myPet.uniqueID);
    Serial.printf("HARDWARE MAC: %s\n", WiFi.macAddress().c_str());
    Serial.printf("FIREWALL MODE: %s\n", STRICT_FIREWALL ? "ACTIVE (Official Rules)" : "DISABLED (Sandbox)");

    if (esp_now_init() == ESP_OK) {
        esp_now_register_recv_cb(onDataReceive);
        esp_now_register_send_cb(onDataSent);
        esp_now_peer_info_t peerInfo = {};
        memset(&peerInfo, 0, sizeof(peerInfo));
        for (int i = 0; i < 6; i++) peerInfo.peer_addr[i] = 0xFF;
        peerInfo.channel = 1; peerInfo.encrypt = false; peerInfo.ifidx = WIFI_IF_STA;
        if (esp_now_add_peer(&peerInfo) == ESP_OK) Serial.println("ESP-NOW broadcast peer ready on Channel 1.");
    } else {
        Serial.println("ESP-NOW init FAILED!");
    }
    Serial.println("Type 'help' in the Serial Monitor for commands.\n");
    setupStabilizationStartTime = millis();
    linkTrackingAllowed = false;
}

static void kcPrintDebugHeartbeat(unsigned long loopMaxMs) {
    static const char* const REC[] = { "ACTIVE", "REGEN", "REST", "PLAY_CD" };
    Serial.printf("[DBG] up %lus | %s | HP %d/%d Lv%d %s %s | stance %s | heap %u | slowest loop %lums | SD %s\n",
        millis() / 1000, kcDebugTag(), myPet.currentHP, myPet.maxHP, myPet.level, REC[currentRecoveryMode],
        inCombat ? "COMBAT" : "calm", getStanceStr(myPet.currentStance), (unsigned)ESP.getFreeHeap(), loopMaxMs,
        sdAvailable ? "ok" : "none");
}

// Runs a command our handheld queued (type 9). Uses the same paths as the Serial console.
static void kcRunRemoteCommand() {
    if (!remoteCmdPending) return;
    CommandPacket c = remoteCmd; remoteCmdPending = false;
    static const char* const STANCES[] = { "aggressive", "passive", "friendly", "playful" };
    static uint16_t lastSeq = 0; static char ack[64] = "";
    if (c.seq == lastSeq && c.seq != 0) { broadcastCommandAck(c.seq, ack); return; }   // a retry: we already did it
    lastSeq = c.seq;
    Serial.printf("\n[HANDHELD] %s sent command %u (arg %u)\n", c.ownerID, c.cmd, c.arg);
    switch (c.cmd) {
        case KC_CMD_PING:
            snprintf(ack, sizeof(ack), "📡 %s here! HP %d/%d", myPet.name, myPet.currentHP, myPet.maxHP);
            break;
        case KC_CMD_STANCE:
            if (c.arg > PLAYFUL) { snprintf(ack, sizeof(ack), "Unknown stance"); break; }
            processStatChangeCommand(String("stance ") + STANCES[c.arg]);
            static const char* const SE[] = { "⚔", "🛡", "🤝", "🎉" };
            snprintf(ack, sizeof(ack), "%s Stance: %s", SE[myPet.currentStance & 3], getStanceStr(myPet.currentStance));
            break;
        case KC_CMD_PET:
            if (currentRecoveryMode == PLAY_COOLDOWN) { snprintf(ack, sizeof(ack), "💤 Too tired to play right now"); break; }
            if (inCombat) { snprintf(ack, sizeof(ack), "⚔ Busy fighting!"); break; }
            processStatChangeCommand("pet");
            snprintf(ack, sizeof(ack), "💖 Loved the attention! Trust %d", myPet.trustLevel);
            break;
        case KC_CMD_ITEM: {
            int before = c.arg == 1 ? myPet.itemHealCharges : myPet.itemOverclockCharges;
            if (before <= 0) { snprintf(ack, sizeof(ack), "❌ No %s left!", c.arg == 1 ? "Repair Patches" : "Overclock Chips"); break; }
            processStatChangeCommand(c.arg == 1 ? "use heal" : "use overclock");
            snprintf(ack, sizeof(ack), c.arg == 1 ? "🛠 Repaired! HP %d/%d" : "⚡ Overclocked! ATK %d", c.arg == 1 ? myPet.currentHP : myPet.attack, myPet.maxHP);
            break; }
        case KC_CMD_MUSIC:
#if HAS_I2S_AMP
            if (!sdAvailable) { snprintf(ack, sizeof(ack), "❌ No SD card - no music"); break; }
            if (c.arg >= 1 && c.arg <= 3 && totalTracks == 0) buildTrackList();
            if (c.arg >= 1 && c.arg <= 3 && totalTracks == 0) { snprintf(ack, sizeof(ack), "❓ No songs in /music on the SD card"); break; }
            if (c.arg == 1) kcMusicToggle(); else if (c.arg == 2) kcMusicSkip(+1); else if (c.arg == 3) kcMusicSkip(-1); else if (c.arg == 4) kcMusicStop();
            snprintf(ack, sizeof(ack), "🎵 %s", !inMP3Mode ? "Music off" : isAudioPaused ? "Paused" : currentTrackName.c_str());
#else
            snprintf(ack, sizeof(ack), "❌ No speaker on %s", myPet.name);
#endif
            break;
        case KC_CMD_VOLUME:
            kcApplyVolumes((uint8_t)min((int)c.arg, 21), kcBuzzerLevel()); saveGameData();
            snprintf(ack, sizeof(ack), "🔊 Speaker %u/21", sysVolumeSpeaker);
            break;
        case KC_CMD_BUZZER:
            kcApplyVolumes(sysVolumeSpeaker, (uint8_t)min((int)c.arg, 10)); saveGameData();
            snprintf(ack, sizeof(ack), "🔊 Buzzer %u/10", kcBuzzerLevel());
            break;
        case KC_CMD_MOVE:
            if (kcManualChoose(c.arg)) snprintf(ack, sizeof(ack), "🎯 %s!", movePool[min((int)c.arg, 4)].name);
            else snprintf(ack, sizeof(ack), kcManualTurnActive() ? "❌ Can't use that move" : "⏳ Not your turn");
            break;
        case KC_CMD_BATTLE:
            kcSetManualMode(c.arg == 1);
            snprintf(ack, sizeof(ack), c.arg == 1 ? "🎮 Manual battles: you pick the moves" : "🤖 Auto battles: I fight by myself");
            break;
        case KC_CMD_WILD: {
            const char* no = kcWildBlocked();
            if (*no) snprintf(ack, sizeof(ack), "🌿 Nothing here (%s)", no);
            else if (kcWildStart(-1, c.arg == 1 ? "explore" : "steps")) snprintf(ack, sizeof(ack), "🌿 A wild %s appeared!", rivalName);
            else snprintf(ack, sizeof(ack), "🌿 Nothing here");
            break; }
        default: snprintf(ack, sizeof(ack), "Unknown command %u", c.cmd); break;
    }
    broadcastCommandAck(c.seq, ack);
    delay(15);
    if (c.cmd == KC_CMD_MUSIC || c.cmd == KC_CMD_VOLUME || c.cmd == KC_CMD_BUZZER) { kcMusicBroadcast(); delay(15); }
    broadcastProximityHeartbeat();
}

void kcCoreLoop() {
    // Loop timing + 15 s debug line
    static unsigned long loopStart = 0, loopMax = 0, nextDbg = 15000;
    unsigned long nowMs = millis();
    if (loopStart) loopMax = max(loopMax, nowMs - loopStart);
    loopStart = nowMs;
    if (debugHeartbeat && nowMs >= nextDbg) { kcPrintDebugHeartbeat(loopMax); loopMax = 0; nextDbg = nowMs + 15000; }

    // Radio warm-up window after boot
    if (!linkTrackingAllowed) {
        if (millis() - setupStabilizationStartTime >= stabilizationDelayWindow) {
            linkTrackingAllowed = true;
            Serial.printf("\nNode '%s' armed. Scanning Channel 1...\n\n", myPet.name);
            nextIdleActionTime   = millis() + random(TIMING_IDLE_FLAVOR_MIN_MS, TIMING_IDLE_FLAVOR_MAX_MS);
            nextHeartbeatTime    = millis() + TIMING_HEARTBEAT_MS;
            nextPresencePingTime = millis() + TIMING_PRESENCE_PING_MS;
            nextSensorPingTime   = millis() + TIMING_SENSOR_PING_MS;
            // A save from mid-recovery boots with partial HP: keep healing, or the buddy would
            // stay hurt forever (and rivals never attack a buddy below full HP).
            if (currentRecoveryMode == ACTIVE_NORMAL && myPet.currentHP < myPet.maxHP)
                enterRegenMode("🔧 Rebooted hurt - repairing", false);
        }
        return;
    }

    kcRunRemoteCommand();
    kcMusicLoop();
    kcSpriteShareLoop();
    kcWildSpriteLoop();
    kcWildLoop();                       // wild encounters (core/wild.h)

    if (!inCombat && has_handshaked && millis() - kcLastRadarAt > 60000) has_handshaked = false;   // rival gone a minute: greet it again next time

    // Periodic broadcasts
    if (millis() >= nextHeartbeatTime)    { nextHeartbeatTime = millis() + TIMING_HEARTBEAT_MS; broadcastProximityHeartbeat(); }
    if (millis() >= nextPresencePingTime) { nextPresencePingTime = millis() + TIMING_PRESENCE_PING_MS; broadcastPresencePing(); delay(5); kcSpriteInfoBroadcast(); }
    if (!inCombat && millis() >= nextSensorPingTime) { nextSensorPingTime = millis() + TIMING_SENSOR_PING_MS; broadcastSensorPacket(); }

    // Battle: counter-attack, stalled-turn resend, timeout
    if (counterAttackPending && millis() >= pendingCounterAttackTime) {
        counterAttackPending = false;
        if (myPet.currentHP > 0 && currentRecoveryMode == ACTIVE_NORMAL) {
            if (kcManualActive()) kcBeginManualTurn(pendingTargetElement);      // the owner picks
            else { Serial.println("[AI COUNTER] Launching tactical response..."); runBattleDecisionAI(pendingTargetElement); }
        }
    }
    kcManualLoop();
    if (inCombat && !kcManualTurnActive() && (millis() - lastCombatActivityTime >= 20000) && lastPacketValid) {
        Serial.println("[AUTO-RESYNC] Stalled turn. Resending last attack...");
        kcSend((uint8_t *)&lastOutboundAttack, sizeof(lastOutboundAttack));
        lastCombatActivityTime = millis(); lastPacketValid = false;
    }
    if (inCombat && (millis() - lastCombatActivityTime >= TIMING_COMBAT_TIMEOUT_MS)) {
        if (myPet.currentHP >= myPet.maxHP) {           // rival never answered: just stand down
            Serial.println("[COMBAT TIMEOUT] Rival stopped answering - standing down.");
            if (sdAvailable && !inMP3Mode) audio.stopSong();   // battle music only - never cut the owner's playlist
            inCombat = false; counterAttackPending = false; lastPacketValid = false;
            broadcastTelemetryPacket("📡 Rival went silent.");
        } else {
            Serial.println("[COMBAT TIMEOUT] Signal dropped mid-fight - regenerating.");
            enterRegenMode("RF TIMEOUT DISCONNECT", false);
        }
    }

    // Recovery states
    if (currentRecoveryMode == RECOVERING_REGEN && (millis() - lastRegenTickTime >= currentRegenTickInterval)) {
        lastRegenTickTime = millis();
        int regenAmount = 1 + (myPet.level / 3);
        myPet.currentHP = min(myPet.maxHP, myPet.currentHP + regenAmount);
        if (myPet.currentHP >= myPet.maxHP) {
            resetMoveCharges();
            if (lastBattleWasDefeat) {
                currentRecoveryMode = POST_BATTLE_REST; recoveryCooldownStartTime = millis();
                Serial.printf("[RESTORED] Core rebuilt. Cooling down for %lu s.\n", activeRestDuration / 1000);
            } else {
                currentRecoveryMode = ACTIVE_NORMAL;
                Serial.printf("[100%% RESTORED] %s is combat ready!\n", myPet.name);
                kcReact(KC_EVT_RECOVERED);
            }
            sfx_heal();
            saveGameData();
        }
    }
    if (currentRecoveryMode == POST_BATTLE_REST && millis() - recoveryCooldownStartTime >= activeRestDuration) {
        currentRecoveryMode = ACTIVE_NORMAL; sfx_ibm_boot();
        Serial.printf("[REST OVER] %s is back on the radar!\n", myPet.name);
        kcReact(KC_EVT_RECOVERED);
    }
    if (currentRecoveryMode == PLAY_COOLDOWN && millis() - recoveryCooldownStartTime >= TIMING_PLAY_COOLDOWN_MS) {
        currentRecoveryMode = ACTIVE_NORMAL; sfx_happy_chitter();
        Serial.printf("[PLAY COOLDOWN OVER] %s wants to play again.\n", myPet.name);
    }

    // Idle chatter to the handhelds
    if (currentRecoveryMode == ACTIVE_NORMAL && !inCombat && !isCalibrating && millis() >= nextIdleActionTime) {
        nextIdleActionTime = millis() + random(TIMING_IDLE_FLAVOR_MIN_MS, TIMING_IDLE_FLAVOR_MAX_MS);
        esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
        printPingFlavorText();
    }
}
