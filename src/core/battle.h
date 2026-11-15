// ========================================================================================
// KC BATTLE BUDDIES CORE :: core/battle.h   (shared by every creature — creature-specific stuff goes in profiles/)
// Creature brain: XP & levels, achievements, items, element/weather multipliers, status
// effects, battle AI, attacks, damage, victory/defeat, recovery, idle chatter.
// Personality reactions go through kcReact() — see core/hooks.h + the profile's reactions.
// ========================================================================================
#pragma once


void checkAndTriggerAchievements();
void checkLevelUp();
void transmitLiveAttack(int moveIndex, bool isResend);
void resolveIncomingAttack(BattlePacket *attack);
void processStatusEffectsAtTurnStart();
void transmitSkippedTurn(const char* why);

// Short blocking wait that keeps the buddy's animations alive (kcIdleTick).
void asyncWait(uint16_t dur) {
    unsigned long startMs = millis();
    while (millis() - startMs < dur) {
        kcIdleTick();
        delay(2);
    }
}

// ----------------------------------------------------------------------------------------
// Labels
// ----------------------------------------------------------------------------------------
const char* getElementStr(uint8_t elem) {
    switch(elem) {
        case FIRE: return "FIRE"; case WATER: return "WATER"; case PLANT: return "PLANT";
        case MACHINE: return "MACHINE"; case BUG: return "BUG"; case ICE: return "ICE";
        case MYSTICAL: return "MYSTICAL"; case MYST_MACH: return "MYSTICAL/MACHINE";
        case BUG_MACH: return "BUG/MACHINE"; case CYBORG: return "CYBORG"; default: return "NEUTRAL";
    }
}

const char* getStanceStr(uint8_t stance) {
    switch(stance) {
        case AGGRESSIVE: return "AGGRESSIVE"; case PASSIVE: return "PASSIVE";
        case FRIENDLY: return "FRIENDLY"; case PLAYFUL: return "PLAYFUL";
        case STANCE_DARK: return "DARK"; case STANCE_OFFLINE: return "OFFLINE"; case STANCE_WILD: return "WILD";
        default: return "UNKNOWN";
    }
}

// ----------------------------------------------------------------------------------------
// Profile, XP, levels, achievements
// ----------------------------------------------------------------------------------------
void assignElementalTrustMove() {
    switch(myPet.element) {
        case FIRE: strlcpy(movePool[4].name, "Flame_Heart", 16); break;
        case MACHINE: strlcpy(movePool[4].name, "Spark_Bond", 16); break;
        case MYSTICAL: strlcpy(movePool[4].name, "Void_Mend", 16); break;
        case WATER: strlcpy(movePool[4].name, "Aqua_Aegis", 16); break;
        case PLANT: strlcpy(movePool[4].name, "Bio_Regen", 16); break;
        case MYST_MACH: strlcpy(movePool[4].name, "Phantom_Drive", 16); break;
        case BUG_MACH: strlcpy(movePool[4].name, "Swarm_Surge", 16); break;
        case CYBORG: strlcpy(movePool[4].name, "Bio_Override", 16); break;
        default: strlcpy(movePool[4].name, "Core_Surge", 16); break;
    }
    movePool[4].element = myPet.element; movePool[4].basePower = 0;
    movePool[4].isHealingSkill = true; movePool[4].effect = STATUS_NONE; movePool[4].effectChance = 0;
}

void initializeCreatureProfile() {
    loadGameData(); generateUniqueID();
    // Identity always comes from the profile, even if an old save says otherwise.
    strlcpy(myPet.name, CONFIG_CREATURE_NAME, sizeof(myPet.name));
    strlcpy(myPet.ownerID, CONFIG_OWNER_NAME, sizeof(myPet.ownerID));
    myPet.element = CONFIG_ELEMENT_TYPE;
    if (myPet.maxHP <= 0) myPet.maxHP = CONFIG_BASE_HP;
    if (myPet.currentHP <= 0) myPet.currentHP = myPet.maxHP;
    if (myPet.level == 0) myPet.level = CONFIG_STARTING_LEVEL;
    if (movePool[4].name[0] == '\0') assignElementalTrustMove();   // buddies may name slot 5 themselves
    kcOnProfileLoaded();
    Serial.printf("\n[PROFILE LOADED] %s active (%d/%d HP, Lvl %d).\n", myPet.name, myPet.currentHP, myPet.maxHP, myPet.level);
}

uint32_t getXPForNextLevel(uint16_t lvl) { return (uint32_t)lvl * (uint32_t)lvl * 50; }

void checkAndTriggerAchievements() {
    if (!myPet.milestoneFought5 && myPet.totalBattlesFought >= 5) {
        myPet.milestoneFought5 = true; if (sdAvailable && !inMP3Mode) audio.stopSong();   // battle music only - never cut the owner's playlist sfx_victory_smug();
        Serial.println("\n[ACHIEVEMENT UNLOCKED] 5 Battles Fought! +10 Max HP!");
        myPet.maxHP += 10; myPet.currentHP += 10; myPet.itemHealCharges++;
        kcReact(KC_EVT_ACHIEVEMENT);
    }
    if (!myPet.milestoneWon10 && myPet.totalBattlesWon >= 10) {
        myPet.milestoneWon10 = true; if (sdAvailable && !inMP3Mode) audio.stopSong();   // battle music only - never cut the owner's playlist sfx_victory_smug();
        Serial.println("\n[ACHIEVEMENT UNLOCKED] 10 Battles Won! +5 Atk & Overclock Chip!");
        myPet.attack += 5; myPet.itemOverclockCharges++;
        kcReact(KC_EVT_ACHIEVEMENT);
    }
    saveGameData();
}

void checkLevelUp() {
    uint32_t xpNeeded = getXPForNextLevel(myPet.level);
    bool leveledUp = false;
    while (myPet.currentXP >= xpNeeded) {
        myPet.currentXP -= xpNeeded; myPet.level++; myPet.availableSkillPoints++;
        myPet.maxHP += LEVELUP_HP; myPet.attack += LEVELUP_ATTACK; myPet.defense += LEVELUP_DEFENSE; myPet.currentHP = myPet.maxHP;
        leveledUp = true;
        sfx_victory_smug();
        char lvlMsg[64]; snprintf(lvlMsg, sizeof(lvlMsg), "🌟 Level Up! Reached Lvl %d!", myPet.level);
        Serial.printf("\n[LEVEL UP] %s reached Level %d!\n", myPet.name, myPet.level);
        broadcastTelemetryPacket(lvlMsg);
        kcReact(KC_EVT_LEVEL_UP);
        checkAndTriggerAchievements();
        xpNeeded = getXPForNextLevel(myPet.level);
    }
    if (leveledUp) saveGameData();
}

void processPlayExperience(uint16_t xpAmount) {
    myPet.playXP += xpAmount;
    uint32_t xpNeeded = myPet.trustMoveTier * 40;
    if (myPet.playXP >= xpNeeded && myPet.trustMoveTier < 5) {
        myPet.playXP -= xpNeeded; myPet.trustMoveTier++;
    }
    saveGameData();
}

// ----------------------------------------------------------------------------------------
// Items (serial: "use heal" / "use overclock")
// ----------------------------------------------------------------------------------------
void applyHandlerItem(String itemName) {
    itemName.trim(); itemName.toLowerCase();
    if (itemName == "heal" || itemName == "potion" || itemName == "repair") {
        if (myPet.itemHealCharges <= 0) { Serial.println("[INVENTORY] No Repair Patches remaining!"); return; }
        myPet.itemHealCharges--; myPet.currentHP += 25;
        if (myPet.currentHP > myPet.maxHP) myPet.currentHP = myPet.maxHP;
        sfx_heal(); kcHaptic(80);
        Serial.printf("\n[ITEM] Repair Patch used! (%d/%d HP) | Remaining: %d\n", myPet.currentHP, myPet.maxHP, myPet.itemHealCharges);
        broadcastTelemetryPacket("🛠 Repair Patch applied! +25 HP");
        kcReact(KC_EVT_ITEM);
    }
    else if (itemName == "overclock" || itemName == "boost" || itemName == "chip") {
        if (myPet.itemOverclockCharges <= 0) { Serial.println("[INVENTORY] No Overclock Chips remaining!"); return; }
        if (myPet.isOverclocked) { Serial.println("[INVENTORY] Core is already overclocked!"); return; }
        myPet.itemOverclockCharges--; myPet.isOverclocked = true; myPet.activeOverclockBonus = 15;
        myPet.attack += myPet.activeOverclockBonus;
        sfx_attack_laser(); kcHaptic(150);
        Serial.printf("\n[OVERCLOCK] Attack +15! (Atk: %d) | Remaining: %d\n", myPet.attack, myPet.itemOverclockCharges);
        broadcastTelemetryPacket("⚡ Overclock active! +15 Atk");
        kcReact(KC_EVT_ITEM);
    }
    else { Serial.println("[INVENTORY] Unknown item. Try: use heal | use overclock"); return; }
    saveGameData();
}

// ----------------------------------------------------------------------------------------
// Combat math
// ----------------------------------------------------------------------------------------
uint16_t getScaledMovePower(int moveIndex) {
    if (moveIndex < 0 || moveIndex > 3) return 0;
    float levelMultiplier = 1.0f + ((float)(myPet.level - 1) * 0.02f);
    if (myPet.evoTier == 2) levelMultiplier += 0.25f;
    if (myPet.evoTier == 3) levelMultiplier += 0.55f;
    return (uint16_t)(movePool[moveIndex].basePower * levelMultiplier);
}

float getElementMultiplier(uint8_t attackElem, uint8_t defenderElem) {
    if (defenderElem == MACHINE || defenderElem == MYST_MACH || defenderElem == BUG_MACH || defenderElem == CYBORG) {
        if (attackElem == WATER) return 1.5f;
        if (attackElem == BUG || attackElem == NEUTRAL || attackElem == PLANT) return 0.75f;
    }
    return 1.0f;
}

void readEnvironmentForBattle() {
    battleTemp = 25.0f;        // no weather sensor read yet — neutral weather for everyone
    battleHumidity = 50.0f;
}

float getEnvironmentalAttackMultiplier(uint8_t element) {
    float mult = 1.0f;
    if (battleTemp > 30.0f && element == FIRE) mult += 0.2f;
    if (battleTemp < 15.0f && element == ICE) mult += 0.2f;
    if (battleTemp > 30.0f && element == ICE) mult -= 0.2f;
    if (battleTemp < 15.0f && element == PLANT) mult -= 0.2f;
    if (battleHumidity > 65.0f && (element == WATER || element == BUG || element == BUG_MACH)) mult += 0.2f;
    return mult;
}

float getEnvironmentalDefenseMultiplier(uint8_t element) {
    float mult = 1.0f;
    if (battleHumidity > 65.0f && (element == MACHINE || element == MYST_MACH || element == BUG_MACH || element == CYBORG)) mult -= 0.2f;
    return mult;
}

void resetMoveCharges() {
    for (int i = 0; i < 4; i++) {
        if (movePool[i].basePower >= 40) myPet.moveCharges[i] = 5;
        else if (movePool[i].basePower >= 35) myPet.moveCharges[i] = 10;
        else if (movePool[i].basePower >= 25) myPet.moveCharges[i] = 20;
        else myPet.moveCharges[i] = -1;
    }
    myPet.moveCharges[4] = 1; myPet.usedTrustSkill = false; myPet.usedBattleHealSkill = false;
    myPet.activeStatus = STATUS_NONE; myPet.statusTurnsRemaining = 0;
    counterAttackPending = false; lastPacketValid = false;
    rivalHP = 0; rivalMaxHP = 0; lastAttackSentTime = 0;
}

// ----------------------------------------------------------------------------------------
// Recovery
// ----------------------------------------------------------------------------------------
void enterRegenMode(const char* reasonStr, bool wasDefeated) {
    if (sdAvailable && !inMP3Mode) audio.stopSong();   // battle music only - never cut the owner's playlist
    inCombat = false; counterAttackPending = false; lastPacketValid = false;
    currentRecoveryMode = RECOVERING_REGEN; recoveryCooldownStartTime = millis();
    lastRegenTickTime = millis(); lastBattleWasDefeat = wasDefeated;

    if (!wasDefeated) {
        if (myPet.currentHP >= myPet.maxHP) {
            myPet.currentHP = myPet.maxHP; currentRecoveryMode = ACTIVE_NORMAL; resetMoveCharges();
            Serial.printf("\n[READY] %s is at full HP - no recovery needed.\n", myPet.name);
            broadcastTelemetryPacket("✅ 100% HP! Ready!"); return;
        }
        float hpFraction = (float)myPet.currentHP / (float)myPet.maxHP;
        unsigned long maxVar = TIMING_REST_VICTORY_MAX_MS; unsigned long minVar = TIMING_REST_VICTORY_MIN_MS;
        unsigned long targetDuration = maxVar - (unsigned long)(hpFraction * (float)(maxVar - minVar));
        int hpToHeal = myPet.maxHP - myPet.currentHP; int regenAmount = 1 + (myPet.level / 3);
        int ticksNeeded = (hpToHeal + regenAmount - 1) / regenAmount;
        currentRegenTickInterval = (ticksNeeded > 0) ? (targetDuration / ticksNeeded) : 2500;
    } else {
        currentRegenTickInterval = 2000; activeRestDuration = TIMING_REST_DEFEAT_MS;
    }
    Serial.printf("\n[REGEN MODE] %s | Holding HP: %d/%d\n", reasonStr, myPet.currentHP, myPet.maxHP);
    broadcastTelemetryPacket(reasonStr);
}

void processStatusEffectsAtTurnStart() {
    if (myPet.activeStatus == STATUS_NONE || myPet.statusTurnsRemaining == 0) return;
    if (myPet.activeStatus == STATUS_BURN || myPet.activeStatus == STATUS_DRAIN) {
        // Burn: 3 HP a turn. Drain (power leech): 2 HP a turn.
        bool burn = (myPet.activeStatus == STATUS_BURN);
        int burnDamage = burn ? 3 : 2; myPet.currentHP -= burnDamage; if (myPet.currentHP < 0) myPet.currentHP = 0;
        sfx_damage_hit();
        Serial.printf("[STATUS DoT] %s took %d %s damage! (%d/%d HP)\n", myPet.name, burnDamage, burn ? "Burn" : "Drain", myPet.currentHP, myPet.maxHP);
        broadcastTelemetryPacket("🔥 Taking DoT damage!"); asyncWait(1500);
        if (myPet.currentHP == 0) {
            sfx_death_cry(); kcReact(KC_EVT_DEFEAT);
            broadcastDefeatPacket();
            enterRegenMode("DEFEAT RECOVERY", true); return;
        }
    }
    myPet.statusTurnsRemaining--;
    if (myPet.statusTurnsRemaining == 0) myPet.activeStatus = STATUS_NONE;
}

// ----------------------------------------------------------------------------------------
// Play & stance
// ----------------------------------------------------------------------------------------
void handlePlayInteraction() {
    if (currentRecoveryMode == PLAY_COOLDOWN) return;
    kcHaptic(60); sfx_happy_chitter();
    if (myPet.trustLevel < 100) { myPet.trustLevel += 2; if (myPet.trustLevel > 100) myPet.trustLevel = 100; }
    processPlayExperience(15); playRoundsInCurrentSession++; myPet.totalPlayInteractions++;
    checkAndTriggerAchievements();

    const char* const* arr; int count; KC_PLAY_LIST(arr, count);
    char tmpl[96]; strcpy_P(tmpl, (char*)pgm_read_ptr(&(arr[random(0, count)])));
    char finalStr[128]; snprintf(finalStr, sizeof(finalStr), tmpl, myPet.name);
    Serial.println(finalStr);
    Serial.printf("[TRUST] %d/100 | Round %d/%d\n", myPet.trustLevel, playRoundsInCurrentSession, maxPlayRoundsPerSession);
    char withEmoji[140]; snprintf(withEmoji, sizeof(withEmoji), "💖 %s", finalStr);
    broadcastTelemetryPacket(withEmoji);
    kcReact(KC_EVT_PLAY);

    if (playRoundsInCurrentSession >= maxPlayRoundsPerSession) {
        playRoundsInCurrentSession = 0; currentRecoveryMode = PLAY_COOLDOWN;
        recoveryCooldownStartTime = millis(); sfx_angry_chitter();
    }
}

// Stance order for the button / "stance": AGGRESSIVE > PASSIVE > FRIENDLY > PLAYFUL > WILD > ...
uint8_t kcNextStance(uint8_t s) {
    switch (s) { case AGGRESSIVE: return PASSIVE; case PASSIVE: return FRIENDLY; case FRIENDLY: return PLAYFUL;
                 case PLAYFUL: return STANCE_WILD; default: return AGGRESSIVE; }
}
bool kcValidStance(int s) { return (s >= AGGRESSIVE && s <= PLAYFUL) || s == STANCE_WILD; }
const char* kcStanceEmoji(uint8_t s) {
    switch (s) { case AGGRESSIVE: return "⚔"; case PASSIVE: return "🛡"; case FRIENDLY: return "🤝"; case PLAYFUL: return "🎉";
                 case STANCE_WILD: return "🌿"; default: return "•"; }
}

void kcSetStance(uint8_t s) {
    if (!kcValidStance(s)) return;
    myPet.currentStance = s;
    kcHaptic(120); sfx_happy_chitter();
    char buffer[96];
    switch (myPet.currentStance) {
        case AGGRESSIVE: strcpy_P(buffer, st_aggro); break; case PASSIVE: strcpy_P(buffer, st_pass); break;
        case FRIENDLY: strcpy_P(buffer, st_friend); break; case STANCE_WILD: strcpy_P(buffer, st_wild); break;
        default: strcpy_P(buffer, st_play); break;
    }
    Serial.println("\n[STANCE SHIFT]"); Serial.println(buffer);
    char withEmoji[110]; snprintf(withEmoji, sizeof(withEmoji), "%s %s", kcStanceEmoji(myPet.currentStance), buffer);
    broadcastTelemetryPacket(withEmoji);
    kcReact(KC_EVT_STANCE);
    saveGameData();
}
void cycleNextStance() { kcSetStance(kcNextStance(myPet.currentStance)); }

// Idle radar chatter that feeds the handheld's flavor box.
void printPingFlavorText() {
    kcIdleSound();
    const char* const* arr; int count; KC_PING_LIST(arr, count);
    char tmpl[96]; strcpy_P(tmpl, (char*)pgm_read_ptr(&(arr[random(0, count)])));
    char finalStr[128]; snprintf(finalStr, sizeof(finalStr), tmpl, myPet.name);
    strlcpy(currentFlavorText, finalStr, sizeof(currentFlavorText));
    char withEmoji[140]; snprintf(withEmoji, sizeof(withEmoji), "%s %s", PROFILE_EMOJI, finalStr);
    Serial.println(withEmoji); broadcastTelemetryPacket(withEmoji);
}

// ----------------------------------------------------------------------------------------
// Battle music: /music/battle/*.mp3|wav on the SD card (falls back to /music)
// ----------------------------------------------------------------------------------------
String getRandomFileFromFolder(const char* folderPath) {
    File dir = KC_SD.open(folderPath);
    if (!dir || !dir.isDirectory()) return "";
    String files[20]; int count = 0; File file = dir.openNextFile();
    while (file && count < 20) {
        if (!file.isDirectory()) {
            String fname = String(file.name()); fname.toLowerCase();
            if (fname.endsWith(".wav") || fname.endsWith(".mp3")) files[count++] = String(file.name());
        }
        file = dir.openNextFile();
    }
    dir.close();
    if (count == 0) return "";
    return String(folderPath) + "/" + files[random(0, count)];
}

void playRandomBattleMusic() {
    if (!sdAvailable || inMP3Mode) return;     // the owner's playlist keeps playing through the fight
    String trackPath = getRandomFileFromFolder("/music/battle");
    if (trackPath.length() == 0) trackPath = getRandomFileFromFolder("/music");   // no battle folder: any song will do
    if (trackPath.length() > 0) {
        audio.connecttoFS(KC_SD, trackPath.c_str());
        Serial.printf("[AUDIO] Battle track: %s\n", trackPath.c_str());
    }
}

// ----------------------------------------------------------------------------------------
// Attacking
// ----------------------------------------------------------------------------------------
// A turn has three steps, shared by the AI and by a human on a handheld (core/manual_battle.h):
//   kcTurnStart()  status effects - may cost the turn (frozen / asleep / paralysed)
//   kcAiPick()     the AI's choice (0-3 attack, 4 trust skill, -1 nothing usable)
//   kcPerformMove()  do it - and ALWAYS hand the turn over, so a fight never stalls
bool kcTurnStart() {
    if (myPet.currentHP <= 0 || currentRecoveryMode != ACTIVE_NORMAL) return false;
    // A frozen / paralysed buddy loses its turn — but it still tells the rival, so the
    // fight carries on instead of stalling until the auto-resync.
    if (myPet.activeStatus == STATUS_FREEZE && myPet.statusTurnsRemaining > 0) { processStatusEffectsAtTurnStart(); transmitSkippedTurn("~FROZEN"); return false; }
    if (myPet.activeStatus == STATUS_SLEEP && myPet.statusTurnsRemaining > 0) { processStatusEffectsAtTurnStart(); transmitSkippedTurn("~ASLEEP"); return false; }
    if (myPet.activeStatus == STATUS_PARALYZE && myPet.statusTurnsRemaining > 0) {
        if (random(0, 100) < 50) { processStatusEffectsAtTurnStart(); transmitSkippedTurn("~PARALYZED"); return false; }
    }
    processStatusEffectsAtTurnStart();
    return myPet.currentHP > 0;
}

int kcAiPick(uint8_t rivalElement) {
    if (myPet.hasLearnedTrustMove && !myPet.usedTrustSkill && (myPet.currentHP < (myPet.maxHP * 0.40))) return 4;
    // Rank usable attacks by (power x type bonus)
    int idx[4]; float score[4]; int n = 0;
    for (int i = 0; i < 4; i++) {
        if (movePool[i].isHealingSkill || myPet.moveCharges[i] == 0) continue;
        idx[n] = i; score[n] = ((float)getScaledMovePower(i)) * getElementMultiplier(movePool[i].element, rivalElement); n++;
    }
    if (n == 0) return -1;
    for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++)
        if (score[b] > score[a]) { float t = score[a]; score[a] = score[b]; score[b] = t; int u = idx[a]; idx[a] = idx[b]; idx[b] = u; }
    int pick = 0;                                                        // default: strongest
    bool rivalHealthy = (rivalMaxHP > 0) ? (rivalHP * 2 > rivalMaxHP) : true;
    if (random(0, 100) < BALANCE_AI_RANDOM_PCT) pick = random(0, n);     // unpredictable
    else if (n > 1 && rivalHealthy && myPet.moveCharges[idx[0]] > 0 && myPet.moveCharges[idx[0]] <= 5
             && random(0, 100) < BALANCE_AI_SAVE_BIG_PCT) pick = 1;      // save the big move for the finish
    return idx[pick];
}

void kcPerformMove(int slot) {
    if (slot < 0) { Serial.println("[TURN] No usable moves left!"); transmitSkippedTurn("~OUT_OF_MOVES"); return; }
    bool heal = (slot == 4) || movePool[slot].isHealingSkill;
    executeMove(slot);
    // A heal doesn't hit the rival - tell it the turn is over, or it would wait for the resync.
    if (heal && myPet.currentHP > 0) transmitSkippedTurn("~HEALING");
}

void runBattleDecisionAI(uint8_t rivalElement) {
    if (!kcTurnStart()) return;
    sfx_angry_chitter();
    int pick = kcAiPick(rivalElement);
    if (pick >= 0) Serial.printf("[AI] %s (rival %d/%d HP)\n", movePool[pick].name, rivalHP, rivalMaxHP);
    kcPerformMove(pick);
}

void transmitLiveAttack(int moveIndex, bool isResend) {
    if (moveIndex < 0 || moveIndex > 3 || myPet.currentHP <= 0 || currentRecoveryMode != ACTIVE_NORMAL) return;

    if (!inCombat) { readEnvironmentForBattle(); combatStartTime = millis(); playRandomBattleMusic(); }
    inCombat = true; lastCombatActivityTime = millis();
    if (!isResend) sfx_attack_laser();

    const Move activeMove = movePool[moveIndex];
    fillBasePacket(lastOutboundAttack, 1);
    strlcpy(lastOutboundAttack.moveName, activeMove.name, sizeof(lastOutboundAttack.moveName));
    lastOutboundAttack.attackType = activeMove.element;

    float envMult = getEnvironmentalAttackMultiplier(activeMove.element);
    lastOutboundAttack.basePower = (uint16_t)((float)getScaledMovePower(moveIndex) * envMult);
    lastOutboundAttack.statAttack = myPet.attack;
    lastOutboundAttack.statDefense = myPet.defense;
    lastOutboundAttack.statSpeed = myPet.speed;
    lastOutboundAttack.specialAbility = myPet.specialAbility;

    if (activeMove.effect != STATUS_NONE && (random(0, 100) < activeMove.effectChance)) lastOutboundAttack.statusInflicted = activeMove.effect;
    else lastOutboundAttack.statusInflicted = STATUS_NONE;

    strlcpy(lastOutboundAttack.telemetryMessage, "Combat Engaged!", sizeof(lastOutboundAttack.telemetryMessage));

    const char* const* arr; int count; KC_ATK_LIST(arr, count);
    char tmpl[96]; strcpy_P(tmpl, (char*)pgm_read_ptr(&(arr[random(0, count)])));
    char finalAtkStr[128]; finalAtkStr[0] = 0;
    strcpy(finalAtkStr, "💥 "); snprintf(finalAtkStr + strlen(finalAtkStr), sizeof(finalAtkStr) - strlen(finalAtkStr), tmpl, myPet.name, activeMove.name);
    char safeText[64]; sanitizeFlavorText(finalAtkStr, safeText, sizeof(safeText));
    strlcpy(lastOutboundAttack.flavorMessage, safeText, sizeof(lastOutboundAttack.flavorMessage));

    lastPacketValid = true;
    if (!isResend) kcReact(KC_EVT_ATTACK);
    Serial.println(isResend ? "\n[MESH RETRANSMIT]" : "\n[MESH TRANSMIT]");
    Serial.println(finalAtkStr);

    if (!isResend) lastAttackSentTime = millis();
    esp_err_t result = kcSend((uint8_t *)&lastOutboundAttack, sizeof(lastOutboundAttack));
    for (int retry = 0; retry < 12 && result == ESP_ERR_ESPNOW_NO_MEM; retry++) {   // send queue briefly full
        asyncWait(30);
        result = esp_now_send(broadcastAddress, (uint8_t *)&lastOutboundAttack, sizeof(lastOutboundAttack));
    }
    if (result != ESP_OK) {
        Serial.printf("[TX ERROR] Transmission failed code: %d - retrying in 2 s\n", result);
        lastCombatActivityTime = millis() - 18000;      // auto-resync fires in ~2 s instead of 20 s
    }
}

// "I lost my turn" — a normal attack packet with zero power and a move name starting with '~'.
// Same packet layout as always, so handhelds just show the text; buddies take no damage.
void transmitSkippedTurn(const char* why) {
    if (myPet.currentHP <= 0 || currentRecoveryMode != ACTIVE_NORMAL) return;
    inCombat = true; lastCombatActivityTime = millis();
    fillBasePacket(lastOutboundAttack, 1);
    strlcpy(lastOutboundAttack.moveName, why, sizeof(lastOutboundAttack.moveName));
    lastOutboundAttack.attackType = myPet.element;
    lastOutboundAttack.basePower = 0;
    lastOutboundAttack.statAttack = myPet.attack; lastOutboundAttack.statDefense = myPet.defense;
    lastOutboundAttack.statSpeed = myPet.speed;   lastOutboundAttack.statusInflicted = STATUS_NONE;
    strlcpy(lastOutboundAttack.telemetryMessage, "Turn lost!", sizeof(lastOutboundAttack.telemetryMessage));
    char msg[64];
    if (strcmp(why, "~HEALING") == 0) snprintf(msg, sizeof(msg), "%s patches itself up - your turn!", myPet.name);
    else snprintf(msg, sizeof(msg), "%s is %s and loses a turn!", myPet.name, why + 1);
    strlcpy(lastOutboundAttack.flavorMessage, msg, sizeof(lastOutboundAttack.flavorMessage));
    lastPacketValid = true; lastAttackSentTime = millis();
    Serial.printf("\n[TURN LOST] %s\n", msg);
    esp_err_t result = kcSend((uint8_t *)&lastOutboundAttack, sizeof(lastOutboundAttack));
    if (result != ESP_OK) Serial.printf("[TX ERROR] Transmission failed code: %d\n", result);
}

void executeMove(int moveIndex) {
    if (moveIndex < 0 || moveIndex > 4 || myPet.currentHP <= 0 || currentRecoveryMode != ACTIVE_NORMAL) return;

    // Slot 5: trust skill (heal). Its name comes from movePool[4].
    if (moveIndex == 4) {
        if (!myPet.hasLearnedTrustMove) { Serial.println("Trust skill locked! Play more to unlock it."); return; }
        if (myPet.usedTrustSkill) { Serial.println("Trust skill already used this battle!"); return; }
        myPet.usedTrustSkill = true;
        int healAmount = (int)(myPet.maxHP * (CONFIG_TRUST_HEAL_PCT / 100.0f));
        myPet.currentHP = min(myPet.maxHP, myPet.currentHP + healAmount);
        sfx_heal(); kcHaptic(120);
        kcReact(KC_EVT_TRUST_HEAL);
        char buff[64]; snprintf(buff, sizeof(buff), "%s! +%d HP", movePool[4].name, healAmount);
        Serial.printf("\n[TRUST SKILL] %s (%d/%d)\n", buff, myPet.currentHP, myPet.maxHP);
        broadcastTelemetryPacket(buff);
        return;
    }

    if (movePool[moveIndex].isHealingSkill) {
        if (myPet.usedBattleHealSkill) return;
        myPet.usedBattleHealSkill = true; myPet.currentHP += 30; if (myPet.currentHP > myPet.maxHP) myPet.currentHP = myPet.maxHP;
        broadcastTelemetryPacket("🔋 Recovered core integrity!"); return;
    }

    if (myPet.moveCharges[moveIndex] == 0) { Serial.println("[ERROR] Move out of charges!"); return; }
    if (myPet.moveCharges[moveIndex] > 0) myPet.moveCharges[moveIndex]--;

    Serial.printf("\n[ATTACK] Slot %d | %s | Charges left: %d\n", moveIndex + 1, movePool[moveIndex].name, myPet.moveCharges[moveIndex]);
    transmitLiveAttack(moveIndex, false);
}

// ----------------------------------------------------------------------------------------
// Victory / defeat
// ----------------------------------------------------------------------------------------
void awardExperience(uint16_t opponentLevel, bool triggeredCloseCall) {
    if (sdAvailable && !inMP3Mode) audio.stopSong();   // battle music only - never cut the owner's playlist
    lastPacketValid = false; inCombat = false; counterAttackPending = false;

    float scaledXP = 300.0f * ((float)max((int)opponentLevel, 1) / (float)max((int)myPet.level, 1));
    uint32_t xpGained = (uint32_t)(scaledXP * (triggeredCloseCall ? 1.5f : 1.0f));
    myPet.currentXP += xpGained;
    myPet.totalBattlesFought++; myPet.totalBattlesWon++; checkAndTriggerAchievements();

    sfx_victory_smug();
    kcReact(KC_EVT_VICTORY);
    Serial.printf("\n[VICTORY] +%lu XP | %lu/%lu\n", (unsigned long)xpGained, (unsigned long)myPet.currentXP, (unsigned long)getXPForNextLevel(myPet.level));
    broadcastTelemetryPacket("🏆 Victory! XP Gained!");

    int healAmount = myPet.maxHP / 4; myPet.currentHP += healAmount;
    if (myPet.currentHP > myPet.maxHP) myPet.currentHP = myPet.maxHP;

    checkLevelUp(); enterRegenMode("VICTORY RECOVERY", false); saveGameData();
}

void awardDefeatXP(uint16_t opponentLevel, int rivalRemainingHP, int rivalMaxHP) {
    if (sdAvailable && !inMP3Mode) audio.stopSong();   // battle music only - never cut the owner's playlist
    lastPacketValid = false; inCombat = false; counterAttackPending = false;

    float scaledXP = 100.0f * ((float)max((int)opponentLevel, 1) / (float)max((int)myPet.level, 1));
    unsigned long fightDurationSec = (combatStartTime > 0) ? ((millis() - combatStartTime) / 1000) : 5;
    float durationFactor = 0.10f + min((float)fightDurationSec * 0.005f, 0.15f);
    float rivalHPRatio = (rivalMaxHP > 0) ? ((float)rivalRemainingHP / (float)rivalMaxHP) : 1.0f;
    float totalDefeatFactor = durationFactor + 0.25f * (1.0f - rivalHPRatio);
    if (totalDefeatFactor > 0.50f) totalDefeatFactor = 0.50f;

    uint32_t xpGained = (uint32_t)(scaledXP * totalDefeatFactor); if (xpGained < 3) xpGained = 3;
    myPet.currentXP += xpGained;
    myPet.totalBattlesFought++; myPet.totalBattlesLost++;
    checkAndTriggerAchievements();

    Serial.printf("\n[DEFEAT] +%lu consolation XP | %lu/%lu\n", (unsigned long)xpGained, (unsigned long)myPet.currentXP, (unsigned long)getXPForNextLevel(myPet.level));
    broadcastTelemetryPacket("💀 Defeat! Recovery active...");
    checkLevelUp(); enterRegenMode("DEFEAT RECOVERY", true); saveGameData();
}

// ----------------------------------------------------------------------------------------
// Taking a hit
// ----------------------------------------------------------------------------------------
void resolveIncomingAttack(BattlePacket *attack) {
    if (myPet.currentHP <= 0 || myPet.currentStance == PASSIVE || currentRecoveryMode != ACTIVE_NORMAL) return;

    bool wasInCombatBeforeThisHit = inCombat;
    if (!inCombat) {
        readEnvironmentForBattle(); combatStartTime = millis(); playRandomBattleMusic();
        kcReact(KC_EVT_CHALLENGER);
    }
    inCombat = true; lastCombatActivityTime = millis();

    // Rival lost its turn (frozen / paralysed): no damage, we just take our turn.
    if (attack->moveName[0] == '~') {
        Serial.printf("\n[TURN] %s is %s - our move!\n", attack->petName, attack->moveName + 1);
        long skipMs = (long)BALANCE_TURN_BASE_MS - (long)myPet.speed * BALANCE_TURN_PER_SPEED;
        if (skipMs < BALANCE_TURN_MIN_MS) skipMs = BALANCE_TURN_MIN_MS;
        counterAttackPending = true; pendingCounterAttackTime = millis() + skipMs + random(0, 400);
        pendingTargetElement = attack->speciesType;
        return;
    }

    bool openingHit = !wasInCombatBeforeThisHit;
    float variance = (1.0f - BALANCE_DAMAGE_VARIANCE) + ((float)(esp_random() % 1001) / 1000.0f) * 2.0f * BALANCE_DAMAGE_VARIANCE;
    float typeMultiplier = getElementMultiplier(attack->attackType, myPet.element);
    float envDefMult = getEnvironmentalDefenseMultiplier(myPet.element);
    float activeDef = (float)myPet.defense * envDefMult; if (activeDef < 1.0f) activeDef = 1.0f;

    float calculatedAtk = ((float)attack->basePower + (float)attack->statAttack);
    float levelFactor = BALANCE_LEVEL_BASE + BALANCE_LEVEL_STEP * (float)attack->currentLevel;
    int finalDamage = (int)((calculatedAtk / activeDef) * levelFactor * typeMultiplier * variance * BALANCE_DAMAGE_SCALE);
    if (openingHit) finalDamage = (int)(finalDamage * BALANCE_OPENER_MULT);
    if (finalDamage < 1) finalDamage = 1;

    bool isCrit = (random(0, 100) < BALANCE_CRIT_CHANCE);
    if (isCrit) finalDamage = (int)(finalDamage * BALANCE_CRIT_MULT);

    myPet.currentHP -= finalDamage;
    if (myPet.currentHP < 0) myPet.currentHP = 0;

    float damagePercent = (float)finalDamage / (float)max(1, myPet.maxHP);
    if (isCrit) {
        for (int i = 0; i < 3; i++) { playToneWithTaptic(random(80, 150), 30); asyncWait(5); }
        char critBuf[96]; strcpy_P(critBuf, (char*)pgm_read_ptr(&(CRIT_TEXTS[random(0, CRIT_TEXT_COUNT)])));
        Serial.println(critBuf);
        kcReact(KC_EVT_CRIT);
    } else if (damagePercent >= 0.20f) {
        kcHaptic(120);
        kcReact(KC_EVT_HIT_BIG);
    } else {
        sfx_damage_hit();
        kcReact(KC_EVT_HIT_SMALL);
    }

    Serial.printf("\n[DAMAGE] Took %d from %s's [%s]!\n", finalDamage, attack->petName, attack->moveName);
    if (typeMultiplier > 1.0f) Serial.println("It's SUPER EFFECTIVE!");
    else if (typeMultiplier < 1.0f) Serial.println("The armor resists the attack!");

    if (attack->statusInflicted != STATUS_NONE && myPet.activeStatus == STATUS_NONE) {
        myPet.activeStatus = (StatusEffect)attack->statusInflicted;
        // turn-skipping effects are short (they hand the rival free hits); damage-over-time lasts longer
        myPet.statusTurnsRemaining = (myPet.activeStatus == STATUS_FREEZE || myPet.activeStatus == STATUS_PARALYZE || myPet.activeStatus == STATUS_SLEEP) ? 2 : 3;
        Serial.println("[STATUS] Status condition applied to core!");
    }
    Serial.printf("   Core Stability: %d/%d HP\n", myPet.currentHP, myPet.maxHP);

    if (myPet.currentHP == 0) {
        if (sdAvailable && !inMP3Mode) audio.stopSong();   // battle music only - never cut the owner's playlist
        sfx_death_cry(); kcReact(KC_EVT_DEFEAT);
        broadcastDefeatPacket();
        awardDefeatXP(attack->currentLevel, attack->remainingHP, attack->maxHP);
        return;
    }
    if (myPet.combatMode == 0) {
        // Two attacks crossed in the air (both fired at once) -> only the lower ID keeps
        // the exchange going, so there's always exactly one "ball" in play.
        bool crossed = (lastAttackSentTime > 0 && millis() - lastAttackSentTime < 1500);
        if (crossed && strcmp(myPet.uniqueID, attack->uniqueID) > 0) {
            Serial.println("[TURN] Attacks crossed - letting the rival's exchange lead.");
            return;
        }
        long turnMs = (long)BALANCE_TURN_BASE_MS - (long)myPet.speed * BALANCE_TURN_PER_SPEED;
        if (turnMs < BALANCE_TURN_MIN_MS) turnMs = BALANCE_TURN_MIN_MS;
        counterAttackPending = true; pendingCounterAttackTime = millis() + turnMs + random(0, 400);
        pendingTargetElement = attack->speciesType;
    }
}
