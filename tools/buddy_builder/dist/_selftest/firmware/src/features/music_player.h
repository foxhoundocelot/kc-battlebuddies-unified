// ========================================================================================
// FEATURE :: features/music_player.h          (any buddy with HAS_I2S_AMP + an SD card)
// The MP3 player a handheld drives remotely (owner commands KC_CMD_MUSIC / VOLUME / BUZZER).
// Plays /music/*.mp3|wav. Lil Boom's boombox (FEATURE_BOOMBOX) already has the track list
// and player — this file reuses it there and supplies its own copy for everyone else.
//
//   kcMusicToggle()      start / pause / resume
//   kcMusicSkip(+1|-1)   next / previous track
//   kcMusicStop()
//   kcMusicBroadcast()   tells handhelds what's playing (telemetry "NP ...", see types.h)
// ========================================================================================
#pragma once

#if HAS_I2S_AMP

static unsigned long kcMusicStartedAt = 0;
static unsigned long kcMusicNextBroadcast = 0;

#if !FEATURE_BOOMBOX
// Same behaviour as the boombox versions (features/boombox.h)
// /music/*.mp3|wav plus one level of subfolders (e.g. /music/battle)
static void kcAddTracksFrom(const String& path) {
    File dir = KC_SD.open(path);
    if (!dir || !dir.isDirectory()) return;
    File file = dir.openNextFile();
    while (file && totalTracks < 50) {
        String fname = String(file.name()); int sl = fname.lastIndexOf('/'); if (sl >= 0) fname = fname.substring(sl + 1);
        if (file.isDirectory()) { if (path == "/music") { file.close(); kcAddTracksFrom(path + "/" + fname); } }
        else { String low = fname; low.toLowerCase(); if (low.endsWith(".mp3") || low.endsWith(".wav")) trackList[totalTracks++] = path + "/" + fname; }
        file = dir.openNextFile();
    }
    dir.close();
}
void buildTrackList() {
    totalTracks = 0;
    if (!sdAvailable) return;
    kcAddTracksFrom("/music");
    Serial.printf("[MUSIC] %d songs in /music (and its folders)\n", totalTracks);
}
void playCurrentTrack() {
    if (totalTracks == 0) return;
    audio.stopSong();
    isAudioPaused = false;
    audio.connecttoFS(KC_SD, trackList[currentTrackIndex].c_str());
    int lastSlash = trackList[currentTrackIndex].lastIndexOf('/');
    currentTrackName = (lastSlash != -1) ? trackList[currentTrackIndex].substring(lastSlash + 1) : trackList[currentTrackIndex];
    Serial.printf("[MUSIC] Now playing: %s\n", currentTrackName.c_str());
}
#endif

void kcMusicBroadcast() {
    if (myPet.currentStance == STANCE_OFFLINE || myPet.currentStance == STANCE_DARK) return;
    BattlePacket tp; fillBasePacket(tp, 5);
    uint8_t state = !inMP3Mode ? 0 : isAudioPaused ? 2 : 1;
    unsigned long cur = 0, dur = 0;
    if (inMP3Mode && audio.isRunning()) { cur = audio.getAudioCurrentTime(); dur = audio.getAudioFileDuration(); }
    snprintf(tp.telemetryMessage, sizeof(tp.telemetryMessage), "NP %u %d %d %u %u %lu %lu",
             state, totalTracks ? currentTrackIndex + 1 : 0, totalTracks, sysVolumeSpeaker, kcBuzzerLevel(), cur, dur);
    char safe[64]; sanitizeFlavorText(currentTrackName.length() ? currentTrackName.c_str() : "-", safe, sizeof(safe));
    strlcpy(tp.flavorMessage, safe, sizeof(tp.flavorMessage));
    kcSend((uint8_t*)&tp, sizeof(tp));
    kcMusicNextBroadcast = millis() + 15000;
}

static bool kcMusicReady() {
    if (!sdAvailable) return false;
    if (totalTracks == 0) buildTrackList();
    return totalTracks > 0;
}
void kcMusicStart() {
    if (!kcMusicReady()) return;
    inMP3Mode = true; isHiding = false;
    playCurrentTrack(); kcMusicStartedAt = millis();
}
void kcMusicToggle() {
    if (!inMP3Mode) { kcMusicStart(); return; }
    audio.pauseResume(); isAudioPaused = !isAudioPaused;
    Serial.println(isAudioPaused ? "[MUSIC] Paused" : "[MUSIC] Resumed");
}
void kcMusicSkip(int dir) {
    if (!kcMusicReady()) return;
    if (!inMP3Mode) { kcMusicStart(); return; }
    currentTrackIndex = (currentTrackIndex + dir + totalTracks) % totalTracks;
    playCurrentTrack(); kcMusicStartedAt = millis();
}
void kcMusicStop() { inMP3Mode = false; isAudioPaused = false; audio.stopSong(); Serial.println("[MUSIC] Stopped"); }

// Called every loop: auto-advance at the end of a song + periodic now-playing for handhelds
void kcMusicLoop() {
    if (!inMP3Mode) return;
#if !FEATURE_BOOMBOX
    if (!isAudioPaused && !audio.isRunning() && millis() - kcMusicStartedAt > 2000) { kcMusicSkip(+1); kcMusicBroadcast(); return; }
#endif
    if (millis() >= kcMusicNextBroadcast) kcMusicBroadcast();
}

#else   // no speaker: the handheld shows "no speaker"
void kcMusicBroadcast() {}
void kcMusicToggle() {}
void kcMusicSkip(int) {}
void kcMusicStop() {}
void kcMusicLoop() {}
#endif
