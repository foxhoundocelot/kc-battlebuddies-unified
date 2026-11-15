// ========================================================================================
// KC BATTLE BUDDIES CORE :: core/hooks.h
// The personality "glue". Instead of every buddy hand-writing kcReact() etc., this file
// does it ONCE from the active profile's data (reactions, idle sounds, faces) and the
// selected face/feature modules. A new creature never needs to touch this.
// ========================================================================================
#pragma once

// ---- Reactions: profile override first, else master default ----
const Reaction* lookupReaction(KCEvent e) {
#ifdef PROFILE_HAS_REACTIONS
    const Reaction* r = findReaction(PROFILE_REACTIONS, sizeof(PROFILE_REACTIONS) / sizeof(PROFILE_REACTIONS[0]), e);
    if (r) return r;
#endif
    return findReaction(MASTER_REACTIONS, sizeof(MASTER_REACTIONS) / sizeof(MASTER_REACTIONS[0]), e);
}

void kcReact(KCEvent e) {
    const Reaction* r = lookupReaction(e);
    if (!r) return;
    if (r->expr != NO_FACE) uiShowExpression(r->expr, r->ms);
    if (r->say) {
        if (e == KC_EVT_STANCE && strstr(r->say, "%s")) {
            static char msg[40]; snprintf(msg, sizeof(msg), r->say, getStanceStr(myPet.currentStance));
            uiSay(msg, 3200);
        } else {
            uiSay(r->say, 3800);
        }
    }
    if (r->sfx != SFX_NONE) playSfx(r->sfx);
}

// Idle face pick used by the face modules.
EyeExpression pickIdleExpression(uint16_t& outMs) {
    return pickFromIdleList(PROFILE_IDLE_LIST, sizeof(PROFILE_IDLE_LIST) / sizeof(PROFILE_IDLE_LIST[0]), outMs);
}

void kcHaptic(uint16_t ms) { executeTapticClick(ms); }   // taptic if fitted, else coin motor

void kcIdleTick() { buzzerService(); uiTick(); }

void kcIdleSound() {
#if FEATURE_BOOMBOX
    if (inMP3Mode) return;               // don't beep over the music
#endif
    const size_t n = sizeof(PROFILE_IDLE_SOUNDS) / sizeof(PROFILE_IDLE_SOUNDS[0]);
    if (n == 0) return;
    playSfx(PROFILE_IDLE_SOUNDS[random(0, n)]);
}

void kcApplyVolumes(uint8_t speaker0to21, uint8_t buzzer0to10) {
    sysVolumeSpeaker = speaker0to21;
    if (sdAvailable) audio.setVolume(sysVolumeSpeaker);
    applyBuzzerVolume(buzzer0to10);
}

uint8_t kcBuzzerLevel() { return buzzerVolumeLevel; }

void kcOnProfileLoaded() { }

// ---- Serial console extras (every creature) ----
bool kcDeviceCommand(String command) {
    if (command == "profile") {
        Serial.printf("\n[PROFILE] %s (%s) | board: %s | element %s\n", PROFILE_NAME, PROFILE_SHORT_NAME, BOARD_NAME, getElementStr(PROFILE_ELEMENT));
        Serial.printf(" Base: HP %d ATK %d DEF %d SPD %d @ Lv%d | budget %d/%d\n", PROFILE_BASE_HP, PROFILE_BASE_ATTACK, PROFILE_BASE_DEFENSE, PROFILE_BASE_SPEED,
                      PROFILE_START_LEVEL, PROFILE_BASE_HP + PROFILE_BASE_ATTACK + PROFILE_BASE_DEFENSE + PROFILE_BASE_SPEED,
                      FIREWALL_BASE_BUDGET + PROFILE_START_LEVEL * FIREWALL_BUDGET_PER_LEVEL);
        for (int i = 0; i < 5; i++) Serial.printf(" Move %d: %-15s %-8s pow %3d%s\n", i + 1, movePool[i].name, getElementStr(movePool[i].element),
                                                  movePool[i].basePower, movePool[i].isHealingSkill || i == 4 ? " (heal)" : "");
        return true;
    }
    if (command == "moves") {
        Serial.println("\n[MASTER MOVE LIST]");
        for (int i = 0; i < MV_COUNT; i++) Serial.printf(" %2d %-15s %-8s pow %3d\n", i, MASTER_MOVES[i].name[0] ? MASTER_MOVES[i].name : "(auto trust)",
                                                         getElementStr(MASTER_MOVES[i].element), MASTER_MOVES[i].basePower);
        return true;
    }
    if (command == "faces") {
        Serial.print("\n[MASTER EXPRESSIONS] ");
        for (int i = 0; i < EYE_COUNT; i++) { Serial.print(EXPR_NAMES[i]); Serial.print(i + 1 < EYE_COUNT ? ", " : "\n"); }
        return true;
    }
    if (command.startsWith("face ")) {
        int e = exprFromName(command.substring(5));
        if (e < 0) { Serial.println("Unknown face. Type 'faces' for the list."); return true; }
        uiShowExpression((EyeExpression)e, 4000);
        Serial.printf("[FACE] %s for 4 s\n", EXPR_NAMES[e]);
        return true;
    }
    if (command == "sfx") {
        Serial.print("\n[MASTER SOUNDS] ");
        for (int i = 1; i < SFX_COUNT; i++) { Serial.print(SFX_NAMES[i]); Serial.print(i + 1 < SFX_COUNT ? ", " : "\n"); }
        return true;
    }
    if (command.startsWith("sfx ")) {
        int s = sfxFromName(command.substring(4));
        if (s <= 0) { Serial.println("Unknown sound. Type 'sfx' for the list."); return true; }
        Serial.printf("[SFX] %s\n", SFX_NAMES[s]); playSfx((SoundID)s);
        return true;
    }
    if (command.startsWith("say ")) { uiSay(command.substring(4).c_str(), 4000); return true; }
    if (command == "sdprobe") { sdProbe(); return true; }
    if (command == "buzz" || command == "b" || command == "tone") return false;   // core handles
    if (hapticsCommand(command)) return true;
    if (uiCommand(command)) return true;
#if FEATURE_BOOMBOX
    if (boomboxCommand(command)) return true;
#endif
    return false;
}

void kcDeviceHelp() {
    Serial.println(" --- Creature tools ---");
    Serial.println(" profile               - this creature's stats + moves");
    Serial.println(" moves | faces | sfx   - master lists");
    Serial.println(" face <name>           - show an expression (e.g. face smug)");
    Serial.println(" sfx <name>            - play a sound (e.g. sfx modem)");
    Serial.println(" say <text>            - speech bubble / log line");
    Serial.println(" t [us] | coin | combo - haptic tests");
    Serial.println(" sdprobe               - find the SD card on any known wiring");
    uiDeviceHelp();
#if FEATURE_BOOMBOX
    boomboxHelp();
#endif
#ifdef PIN_USB_DRIVE_BTN
    Serial.println(" (hold the USB-drive button at power-on = SD card as a USB drive)");
#endif
}

void kcDeviceStatus() {
    Serial.printf(" Profile: %s on %s | Buzzer %d/10 | Speaker %d/21\n", PROFILE_NAME, BOARD_NAME, buzzerVolumeLevel, sysVolumeSpeaker);
    uiDeviceStatus();
#if FEATURE_BOOMBOX
    boomboxStatus();
#endif
}

const char* kcDebugTag() { return uiDebugTag(); }
