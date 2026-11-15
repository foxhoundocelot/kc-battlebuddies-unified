// ========================================================================================
// KC BATTLE BUDDIES CORE :: core/console.h   (shared by every creature — creature-specific stuff goes in profiles/)
// Serial Monitor commands (115200). Buddy-only commands come from kcDeviceCommand().
// ========================================================================================
#pragma once



void printConsoleHelp() {
    Serial.println("\n=== KC BUDDY CONSOLE ===");
    Serial.println(" status | view        - show stats");
    Serial.println(" stance | m           - cycle stance (stance aggressive|passive|friendly|playful)");
    Serial.println(" attack 1-4           - fire a move");
    Serial.println(" pet                  - bonding interaction");
    Serial.println(" use heal|overclock   - use an item");
    Serial.println(" music play|next|prev|stop - MP3s from /music (handhelds use this too)");
    Serial.println(" revive | r           - full HP, skip recovery");
    Serial.println(" rebuild [level]      - recompute stats from the profile (or roll back a level)");
    Serial.println(" freshstart           - wipe battle progress (level/XP/record) - keeps trust & items");
    Serial.println(" sync                 - push all packets to handheld");
    Serial.println(" win                  - force a victory (testing)");
    Serial.println(" battle manual|auto   - MANUAL: your handheld picks each move (battle = show)");
    Serial.println(" wild [n] | wild list | wild end - a wild creature encounter (single player)");
    Serial.println(" battle console       - pick moves here with 'move 1'..'move 5' (testing)");
    Serial.println(" vol <spk 0-21> <buz 0-10>");
    Serial.println(" coin | buzz          - hardware tests");
    Serial.println(" cal                  - pause/resume idle chatter");
    Serial.println(" dbg                  - toggle 15s debug heartbeat");
    kcDeviceHelp();
    Serial.println("=====================\n");
}

void processStatChangeCommand(String command) {
    command.trim();
    if (command.length() == 0) return;
    command.toLowerCase();

#ifdef KC_HYBRID
    if (command.startsWith("ui ")) { hhHybridConsole(command.substring(3)); return; }   // the built-in screen
#endif
    if (kcDeviceCommand(command)) return;   // buddy-specific commands get first pick
    if (command == "help" || command == "?") { printConsoleHelp(); return; }
    if (command == "dbg") { debugHeartbeat = !debugHeartbeat; Serial.printf("[DBG] heartbeat %s\n", debugHeartbeat ? "ON" : "OFF"); return; }

    if (command == "cal") {
        isCalibrating = !isCalibrating;
        Serial.println(isCalibrating ? "\n[CALIBRATION MODE ENABLED]" : "\n[CALIBRATION COMPLETE] Resuming...");
        return;
    }

    if (command == "win") { Serial.println("\n[MANUAL WIN] Awarding victory XP..."); awardExperience(myPet.level, false); return; }

    if (command == "coin" || command == "c") {
        Serial.println("\n[HARDWARE TEST] Coin motor 1 second...");
        kcHaptic(1000);
        Serial.println("Coin test complete!");
        return;
    }

    if (command == "buzz" || command == "b" || command == "tone") {
        Serial.println("\n[AUDIO TEST] Piezo buzzer sweep...");
        for (int f = 400; f <= 2400; f += 400) { playTone(f, 150); asyncWait(50); }
        Serial.println("Audio test complete!");
        return;
    }

    if (command.startsWith("vol ")) {
        int s = -1, b = -1;
        sscanf(command.c_str() + 4, "%d %d", &s, &b);
        kcApplyVolumes((uint8_t)constrain(s >= 0 ? s : sysVolumeSpeaker, 0, 21), (uint8_t)constrain(b >= 0 ? b : kcBuzzerLevel(), 0, 10));
        Serial.printf("[VOLUME] Speaker %d/21 | Buzzer %d/10\n", sysVolumeSpeaker, kcBuzzerLevel());
        saveGameData();
        return;
    }

    if (command == "sync") {
        myPet.currentHP = myPet.maxHP; currentRecoveryMode = ACTIVE_NORMAL; inCombat = false;
        Serial.println("\n[MANUAL SYNC] Core revived. Pushing all packet types...");
        broadcastProximityHeartbeat(); delay(50); broadcastPresencePing(); delay(50);
        broadcastTelemetryPacket("🔄 Manual Sync Triggered!"); saveGameData(); return;
    }

    // Wild encounters: "wild" (random) | "wild 3" (that one) | "wild list" | "wild end"
    if (command == "wild list") { kcWildList(); return; }
    if (command == "wild end") { if (kcWildActive()) { kcWildEnd("Ended from the console."); inCombat = false; counterAttackPending = false; } return; }
    if (command == "wild" || command.startsWith("wild ")) { int n = command.length() > 5 ? command.substring(5).toInt() : -1; kcWildStart(command.length() > 5 ? n : -1, "console"); return; }
    // Manual battles: "battle manual" / "battle auto" | "move N" picks slot N (1-5) on a manual turn
    if (command == "battle manual" || command == "battle auto") { kcSetManualMode(command == "battle manual"); if (command == "battle auto") kcConsoleDriving = false; return; }
    if (command == "battle console") { kcSetManualMode(true); kcConsoleDriving = true; Serial.println("[BATTLE] You drive from the Serial Monitor: 'move 1'..'move 5' on your turn."); return; }
    if (command == "battle") { Serial.printf("[BATTLE] Control: %s | handheld %s | turn %s\n", kcManualMode ? "MANUAL" : "AUTO", kcOwnerHandheldNear() ? "near" : "not seen", kcManualTurnActive() ? "WAITING FOR YOU" : "-"); return; }
    if (command.startsWith("move ")) { int s = command.substring(5).toInt() - 1; if (!kcManualChoose(s)) Serial.println(kcManualTurnActive() ? "[MANUAL] Can't use that move." : "[MANUAL] Not your turn."); return; }

    if (command.startsWith("attack ")) {
        int mIdx = command.substring(7).toInt() - 1;
        if (mIdx >= 0 && mIdx <= 3) executeMove(mIdx);
        else Serial.println("Invalid move slot! Use 'attack 1' through 'attack 4'.");
        return;
    }

    if (command == "pet") { handlePlayInteraction(); return; }

    // music play | pause | next | prev | stop | status   (the same player a handheld drives)
    if (command == "music" || command.startsWith("music ")) {
        String a = command.length() > 6 ? command.substring(6) : String("status"); a.trim();
        if (a == "play" || a == "pause" || a == "toggle") kcMusicToggle();
        else if (a == "next") kcMusicSkip(+1);
        else if (a == "prev") kcMusicSkip(-1);
        else if (a == "stop") kcMusicStop();
#if HAS_I2S_AMP
        Serial.printf("[MUSIC] %s | track %d/%d %s | speaker %u/21\n", !inMP3Mode ? "off" : isAudioPaused ? "paused" : "playing",
                      totalTracks ? currentTrackIndex + 1 : 0, totalTracks, currentTrackName.c_str(), sysVolumeSpeaker);
#else
        Serial.println("[MUSIC] this buddy has no speaker");
#endif
        kcMusicBroadcast();
        return;
    }

    if (command.startsWith("use ")) { applyHandlerItem(command.substring(4)); return; }

    if (command == "view" || command == "status") {
        Serial.println("\n=== BUDDY CORE STATE ===");
        Serial.printf(" %s (%s) | Owner %s | ID %s | Lvl %d\n", myPet.name, getElementStr(myPet.element), CONFIG_OWNER_NAME, myPet.uniqueID, myPet.level);
        Serial.printf(" Stance: %s | Trust: %d/100 | Play XP: %lu | Trust tier: %d\n", getStanceStr(myPet.currentStance), myPet.trustLevel, (unsigned long)myPet.playXP, myPet.trustMoveTier);
        Serial.printf(" HP %d/%d | Atk %d Def %d Spd %d | XP %lu/%lu\n", myPet.currentHP, myPet.maxHP, myPet.attack, myPet.defense, myPet.speed,
                      (unsigned long)myPet.currentXP, (unsigned long)getXPForNextLevel(myPet.level));
        Serial.printf(" Items: Repair %d | Overclock %d\n", myPet.itemHealCharges, myPet.itemOverclockCharges);
        if (kcWildActive()) Serial.println(" Wild: in a fight");
        else if (kcWildTimerLeft() >= 0) Serial.printf(" Wild: exploring - next encounter in %lds\n", kcWildTimerLeft());
        Serial.printf(" Record: Fought %d | Won %d | Lost %d | Plays %d\n", myPet.totalBattlesFought, myPet.totalBattlesWon, myPet.totalBattlesLost, myPet.totalPlayInteractions);
        Serial.printf(" Mode: %s | Firewall: %s\n",
            currentRecoveryMode == ACTIVE_NORMAL ? "ACTIVE" : currentRecoveryMode == RECOVERING_REGEN ? "REGEN" :
            currentRecoveryMode == POST_BATTLE_REST ? "REST" : "PLAY COOLDOWN", STRICT_FIREWALL ? "ON" : "OFF");
        kcDeviceStatus();
        Serial.println("========================"); return;
    }

    if (command == "stance" || command == "m") { cycleNextStance(); return; }
    if (command.startsWith("stance ")) {           // stance aggressive | passive | friendly | playful
        String w = command.substring(7); w.trim();
        int target = (w == "aggressive") ? AGGRESSIVE : (w == "passive") ? PASSIVE : (w == "friendly") ? FRIENDLY : (w == "playful") ? PLAYFUL : (w == "wild") ? STANCE_WILD : -1;
        if (target < 0) { Serial.println("Use: stance aggressive | passive | friendly | playful | wild"); return; }
        kcSetStance((uint8_t)target);
        return;
    }

    // rebuild [level] — recompute stats from the profile (base + per-level growth + earned
    // achievement bonuses). Applies profile balance changes to an existing save, and can roll
    // a creature back to a lower level (XP restarts at 0 for that level).
    if (command == "rebuild" || command.startsWith("rebuild ")) {
        int lv = (command.length() > 8) ? command.substring(8).toInt() : myPet.level;
        if (lv < 1 || lv > myPet.level) { Serial.println("Use: rebuild [level]  (keeps or LOWERS the level)"); return; }
        bool lowered = lv < myPet.level;
        int ups = lv - CONFIG_STARTING_LEVEL; if (ups < 0) ups = 0;
        myPet.level   = lv;
        myPet.maxHP   = CONFIG_BASE_HP + ups * LEVELUP_HP + (myPet.milestoneFought5 ? 10 : 0);
        myPet.attack  = CONFIG_BASE_ATTACK + ups * LEVELUP_ATTACK + (myPet.milestoneWon10 ? 5 : 0);
        myPet.defense = CONFIG_BASE_DEFENSE + ups * LEVELUP_DEFENSE;
        myPet.speed   = CONFIG_BASE_SPEED;
        if (lowered) myPet.currentXP = 0;
        myPet.currentHP = myPet.maxHP; currentRecoveryMode = ACTIVE_NORMAL; inCombat = false; resetMoveCharges();
        saveGameData();
        Serial.printf("[REBUILD] %s Lv%d: HP %d ATK %d DEF %d SPD %d | XP %lu/%lu\n", myPet.name, myPet.level, myPet.maxHP, myPet.attack,
                      myPet.defense, myPet.speed, (unsigned long)myPet.currentXP, (unsigned long)getXPForNextLevel(myPet.level));
        return;
    }

    // record <fought> <won> <lost> — correct the battle record (e.g. after a counting bug)
    if (command.startsWith("record ")) {
        int f = -1, w = -1, l = -1;
        sscanf(command.c_str() + 7, "%d %d %d", &f, &w, &l);
        if (f < 0 || w < 0 || l < 0 || w + l > f) { Serial.println("Use: record <fought> <won> <lost>"); return; }
        myPet.totalBattlesFought = f; myPet.totalBattlesWon = w; myPet.totalBattlesLost = l;
        saveGameData();
        Serial.printf("[RECORD] Fought %d | Won %d | Lost %d\n", f, w, l);
        return;
    }

    // freshstart — wipe battle progress (level, XP, record, battle achievements) back to the
    // profile's starting point. Trust, play progress, items and settings are kept.
    if (command == "freshstart") {
        myPet.level = CONFIG_STARTING_LEVEL; myPet.currentXP = 0; myPet.availableSkillPoints = 0;
        myPet.totalBattlesFought = 0; myPet.totalBattlesWon = 0; myPet.totalBattlesLost = 0;
        myPet.milestoneFought5 = false; myPet.milestoneWon10 = false;
        myPet.maxHP = CONFIG_BASE_HP; myPet.attack = CONFIG_BASE_ATTACK; myPet.defense = CONFIG_BASE_DEFENSE; myPet.speed = CONFIG_BASE_SPEED;
        myPet.currentHP = myPet.maxHP; currentRecoveryMode = ACTIVE_NORMAL; inCombat = false; resetMoveCharges();
        saveGameData();
        Serial.printf("[FRESH START] %s Lv%d: HP %d ATK %d DEF %d SPD %d | record cleared\n", myPet.name, myPet.level, myPet.maxHP, myPet.attack, myPet.defense, myPet.speed);
        return;
    }

    if (command == "revive" || command == "r") {
        myPet.currentHP = myPet.maxHP; currentRecoveryMode = ACTIVE_NORMAL; inCombat = false;
        playRoundsInCurrentSession = 0; resetMoveCharges(); sfx_heal();
        Serial.println("Recovery bypassed. System fully online."); saveGameData();
        return;
    }

    Serial.printf("Unknown command '%s'. Type help.\n", command.c_str());
}

void kcCoreSerialPoll() {
    if (Serial.available() > 0) {
        String consoleInput = Serial.readStringUntil('\n');
        consoleInput.trim();
        if (consoleInput.length() > 0) processStatChangeCommand(consoleInput);
    }
}
