// ========================================================================================
// FEATURE :: features/boombox.h                         (FEATURE_BOOMBOX == 1)
// Lil Boom's boombox: MP3 player from /music, 4 buttons + volume pot, radio / cassette /
// VU screensaver modes, "hide" mode that the microphone wakes up.
//
//   MODE   tap = cycle display mode (or play/pause in MP3) | hold = enter/exit MP3 mode
//   NEXT / PREV = next / previous track (MP3 mode)
//   ACTION = pet / interact (or sync when busy), wakes him from hiding
// ========================================================================================
#pragma once

void buildTrackList() {
    totalTracks = 0;
    if (!sdAvailable) return;
    File dir = KC_SD.open("/music");
    if (!dir || !dir.isDirectory()) return;
    File file = dir.openNextFile();
    while (file && totalTracks < 50) {
        if (!file.isDirectory()) {
            String fname = String(file.name()); String low = fname; low.toLowerCase();
            if (low.endsWith(".mp3") || low.endsWith(".wav")) trackList[totalTracks++] = String("/music/") + fname;
        }
        file = dir.openNextFile();
    }
    dir.close();
    Serial.printf("[MP3] %d songs in /music\n", totalTracks);
}

void playCurrentTrack() {
    if (totalTracks == 0) return;
    audio.stopSong();
    isAudioPaused = false;
    audio.connecttoFS(KC_SD, trackList[currentTrackIndex].c_str());
    int lastSlash = trackList[currentTrackIndex].lastIndexOf('/');
    currentTrackName = (lastSlash != -1) ? trackList[currentTrackIndex].substring(lastSlash + 1) : trackList[currentTrackIndex];
    Serial.printf("[MP3] Now playing: %s\n", currentTrackName.c_str());
}

static void tripleClick() { executeTapticClick(60); delay(40); executeTapticClick(60); delay(40); executeTapticClick(60); }

void boomboxEnterMP3() {
    if (sdAvailable && totalTracks > 0) { isHiding = false; inMP3Mode = true; tripleClick(); Serial.println("[MP3] Player mode"); playCurrentTrack(); }
    else Serial.println("[MP3] Can't start: no SD card or no songs in /music.");
}
void boomboxExitMP3() { inMP3Mode = false; audio.stopSong(); isAudioPaused = false; tripleClick(); Serial.println("[MP3] Player off"); }
void boomboxTogglePause() { audio.pauseResume(); isAudioPaused = !isAudioPaused; Serial.println(isAudioPaused ? "[MP3] Paused" : "[MP3] Resumed"); }
void boomboxNext() { if (!inMP3Mode || totalTracks == 0) return; currentTrackIndex = (currentTrackIndex + 1) % totalTracks; executeTapticClick(80); playCurrentTrack(); }
void boomboxPrev() { if (!inMP3Mode || totalTracks == 0) return; currentTrackIndex = (currentTrackIndex - 1 + totalTracks) % totalTracks; executeTapticClick(80); delay(50); executeTapticClick(80); playCurrentTrack(); }

void boomboxCycleDisplay() {
    displayOverrideMode = (displayOverrideMode + 1) % 6;
    executeTapticClick(80);
    static const char* const MODES[] = { "AUTO", "FORCE FACE", "FORCE TAPE", "FORCE LED METERS", "FORCE SPECTRUM", "FORCE VU NEEDLES" };
    Serial.printf("[DISPLAY] Mode: %s\n", MODES[displayOverrideMode]);
    if (displayOverrideMode == 0) { inFaceMode = false; lastModeSwitchTime = millis(); nextToggleDeadline = millis() + 30000; }
}

void boomboxWake(const char* why) {
    isHiding = false;
    inFaceMode = true; lastModeSwitchTime = millis(); nextToggleDeadline = millis() + 15000;
    Serial.printf("[WAKE] %s - %s is out of hiding!\n", why, PROFILE_SHORT_NAME);
    executeTapticClick(150);
    sfx_happy_chitter();
    uiShowExpression(EYE_SURPRISED, 3000);
}

void boomboxAction() {
    executeTapticClick(100);
    if (isHiding) { boomboxWake("ACTION button"); return; }
    if (currentRecoveryMode == ACTIVE_NORMAL && !inCombat) { Serial.println("[ACTION] Interaction!"); handlePlayInteraction(); }
    else { Serial.println("[ACTION] Busy - broadcasting presence."); broadcastProximityHeartbeat(); }
}

void boomboxSetup() {
    pinMode(PIN_BTN_MODE, INPUT_PULLUP); pinMode(PIN_BTN_NEXT, INPUT_PULLUP);
    pinMode(PIN_BTN_PREV, INPUT_PULLUP); pinMode(PIN_BTN_ACTION, INPUT_PULLUP);
#ifdef PIN_VOL_POT
    pinMode(PIN_VOL_POT, INPUT);
#endif
    buildTrackList();
}

void boomboxLoop() {
    unsigned long now = millis();

#ifdef PIN_VOL_POT
    // Volume knob (wins over handheld volume settings)
    static unsigned long lastVolCheck = 0;
    if (now - lastVolCheck > 150) {
        lastVolCheck = now;
        int raw = analogRead(PIN_VOL_POT);
        int spk = map(raw, 0, 4095, 0, 21);
        if (spk != sysVolumeSpeaker && sdAvailable) { sysVolumeSpeaker = spk; audio.setVolume(sysVolumeSpeaker); }
        int pz = map(raw, 0, 4095, 0, 127); if (pz < 5) pz = 0;
        sysVolumeBuzzer = pz;
        buzzerVolumeLevel = (uint8_t)((pz * 10 + 63) / 127);
    }
#endif

    // MODE button: tap / double-tap window / long press
    static unsigned long b1Down = 0, b1Up = 0; static int b1Taps = 0; static bool b1Last = HIGH, b1LongDone = false;
    bool b1 = digitalRead(PIN_BTN_MODE);
    if (b1 == LOW && b1Last == HIGH) { b1Down = now; b1LongDone = false; }
    if (b1 == LOW && !b1LongDone && now - b1Down > 800) { b1LongDone = true; executeTapticClick(150); if (!inMP3Mode) boomboxEnterMP3(); else boomboxExitMP3(); }
    if (b1 == HIGH && b1Last == LOW && !b1LongDone && now - b1Down > 40) { b1Taps++; b1Up = now; }
    if (b1 == HIGH && b1Taps > 0 && now - b1Up > 300) {
        if (!inMP3Mode) boomboxCycleDisplay(); else { executeTapticClick(80); boomboxTogglePause(); }
        b1Taps = 0;
    }
    b1Last = b1;

    // NEXT / PREV / ACTION (simple edge + 300 ms debounce)
    static bool b2Last = HIGH, b3Last = HIGH, b4Last = HIGH; static unsigned long b2T = 0, b3T = 0, b4T = 0;
    bool b2 = digitalRead(PIN_BTN_NEXT), b3 = digitalRead(PIN_BTN_PREV), b4 = digitalRead(PIN_BTN_ACTION);
    if (b2 == LOW && b2Last == HIGH && now - b2T > 300) { b2T = now; boomboxNext(); }
    if (b3 == LOW && b3Last == HIGH && now - b3T > 300) { b3T = now; boomboxPrev(); }
    if (b4 == LOW && b4Last == HIGH && now - b4T > 300) { b4T = now; boomboxAction(); }
    b2Last = b2; b3Last = b3; b4Last = b4;

    // Microphone: feeds the VU screens and wakes him from hiding on a tap/clap
    if (!inMP3Mode || isAudioPaused) {
        // getMicAmplitude() is already 0..18000 (the meters' full range). The old code squashed
        // it again (x0.36), so the mic VU barely moved. Gain is tunable in Configuration_adv.h.
        uint32_t lvl = (uint32_t)(getMicAmplitude() * BOOMBOX_MIC_VU_GAIN);
        ambientMicLevel = (lvl > 18000) ? 18000 : lvl;
        if (isHiding && ambientMicLevel > BOOMBOX_WAKE_LEVEL) boomboxWake("Mic heard a tap");
    }
}

bool boomboxCommand(const String& command) {
    if (command == "hide") {
        isHiding = true; inMP3Mode = false; audio.stopSong(); isAudioPaused = false;
        Serial.println("[HIDE] Hiding in radio mode. Tap the mic (or press ACTION) to wake him.");
        return true;
    }
    if (command == "1")  { if (!inMP3Mode) boomboxCycleDisplay(); else { executeTapticClick(80); boomboxTogglePause(); } return true; }
    if (command == "1l") { executeTapticClick(150); if (!inMP3Mode) boomboxEnterMP3(); else boomboxExitMP3(); return true; }
    if (command == "2" || command == "2l") { boomboxNext(); return true; }
    if (command == "3" || command == "3l") { boomboxPrev(); return true; }
    if (command == "4" || command == "4l") { boomboxAction(); return true; }
    if (command == "play") { if (!sdAvailable) { Serial.println("[MP3] No SD card."); return true; } isHiding = false; inMP3Mode = true; playCurrentTrack(); return true; }
    if (command == "stop") { audio.stopSong(); inMP3Mode = false; Serial.println("[MP3] Stopped."); return true; }
    if (command == "vu") {      // 2 s of meter readings, for testing
        for (int i = 0; i < 10; i++) {
            uint16_t v = audio.getVUlevel();
            Serial.printf("[VU] music L %3u R %3u | mic %5lu\n", (v >> 8) & 0xFF, v & 0xFF, (unsigned long)getMicAmplitude());
            asyncWait(200);
        }
        return true;
    }
    return false;
}

void boomboxHelp() {
    Serial.println(" --- Boombox ---");
    Serial.println(" 1 / 1l / 2 / 3 / 4    - virtual buttons (mode, MP3 on/off, next, prev, action)");
    Serial.println(" play / stop           - MP3 player");
    Serial.println(" hide                  - hide in radio mode (mic tap wakes)");
    Serial.println(" vu                    - print music + mic meter levels for 2 s");
}

void boomboxStatus() {
    Serial.printf(" MP3: %s (%d tracks, #%d) | Display mode %d | Hiding: %s | Mic %lu\n",
        inMP3Mode ? (isAudioPaused ? "PAUSED" : "PLAYING") : "off", totalTracks, currentTrackIndex + 1,
        displayOverrideMode, isHiding ? "yes" : "no", (unsigned long)ambientMicLevel);
}
