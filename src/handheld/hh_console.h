// ========================================================================================
// HANDHELD :: hh_console.h      Serial Monitor commands (also used by tools/kc_bench.py)
//   status            identity line + link summary
//   buddies           everyone in range with stats
//   log [n]           last n events
//   tab buddy|radar|log|cmd     switch screen        tap X Y   simulate a touch
//   cmd ping|pet|repair|boost|stance <0-3|wild>          send an owner command
//   bright N          backlight 0..255
//   shot              dump the screen (base64 RGB565 rows) for bench screenshots
//   vol N             sound-effect volume 0..10 (devices with a speaker)
//   sfx NAME          play a sound effect (tap tab send ack err appear sprite battle attack hit ...)
// ========================================================================================
#pragma once
#include "mbedtls/base64.h"

static uint8_t hhBrightness = HH_BRIGHTNESS;

static void hhPrintStatus() {
    Serial.printf(" %s (HANDHELD) | Owner %s | MAC %s\n", HH_DEVICE_NAME, HH_OWNER, WiFi.macAddress().c_str());
    if (hhPartner >= 0) {
        const HHBuddy& b = hhBuddies[hhPartner];
        Serial.printf(" Partner: %s [%s] %s | Lv%u HP %d/%d | %s | %s | rssi %d | seen %lus ago\n", b.name, b.id,
                      hhPartnerOnline() ? "ONLINE" : "LOST", b.level, b.hp, b.maxHp, hhStanceStr(b.stance), hhModeStr(b), b.rssi, (millis() - b.lastSeen) / 1000);
    } else Serial.printf(" Partner: searching for '%s' (owner %s)\n", HH_PARTNER_NAME, HH_OWNER);
    Serial.printf(" Buddies in range: %d | packets %lu | screen %u | battle %s | uptime %lus | bat %.2fV | heap %u psram %u\n",
                  hhBuddyCount(), hhPacketsSeen, hhScreen, hhBattle.active ? "YES" : "no", millis() / 1000, hhBoardBatteryV(), (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram());
}

static void hhPrintBuddies() {
    for (int i = 0; i < HH_MAX_BUDDIES; i++) {
        const HHBuddy& b = hhBuddies[i];
        if (!b.used) continue;
        Serial.printf(" %c %-11s [%s] owner %-8s Lv%-3u HP %3d/%-3d ATK %u DEF %u SPD %u | %-10s %-6s | items %u/%u trust %u | rssi %d | %lus ago\n",
                      i == hhPartner ? '*' : ' ', b.name, b.id, b.owner, b.level, b.hp, b.maxHp, b.atk, b.def, b.spd,
                      hhStanceStr(b.stance), hhModeStr(b), b.heal, b.oc, b.trust, b.rssi, (millis() - b.lastSeen) / 1000);
    }
}

static void hhScreenshot() {
    const int W = canvas.width(), H = canvas.height();
    const uint16_t* buf = (const uint16_t*)canvas.getBuffer();
    static uint8_t row[HH_W * 2];
    static unsigned char out[900];
    Serial.printf("SHOT %d %d\n", W, H);
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) { uint16_t v = buf[y * W + x]; row[x * 2] = v & 0xFF; row[x * 2 + 1] = v >> 8; }   // big-endian 565
        size_t olen = 0;
        mbedtls_base64_encode(out, sizeof(out), &olen, row, W * 2);
        out[olen] = 0;
        Serial.printf("R%03d %s\n", y, out);
    }
    Serial.println("SHOTEND");
}

void hhConsoleCommand(String c) {
    c.trim(); if (!c.length()) return;
    struct Patient { Patient() { HH_SERIAL_TIMEOUT(300); } ~Patient() { Serial.flush(); HH_SERIAL_TIMEOUT(20); } } patient;   // someone is listening: don't drop output
    String lc = c; lc.toLowerCase();
    if (lc == "status" || lc == "view") { hhPrintStatus(); return; }
    if (lc == "buddies" || lc == "radar") { hhPrintBuddies(); return; }
    if (lc.startsWith("log")) {
        int n = lc.length() > 4 ? lc.substring(4).toInt() : 15;
        for (int i = n - 1; i >= 0; i--) { const HHLogLine* l = hhLogAt(i); if (l) { char u[120]; kcEmojiToUtf8(l->text, u, sizeof(u)); Serial.printf(" [%6lus] %s\n", l->t / 1000, u); } }
        return;
    }
    if (lc.startsWith("tab ")) {
        String t = lc.substring(4); t.trim();
        for (int i = 0; i < SCR_COUNT; i++) { String n = HH_TAB_NAMES[i]; n.toLowerCase(); if (t == n) { hhScreen = i; hhBattleDismissed = hhBattle.active; } }
        if (t == "battle") { hhScreen = SCR_BATTLE; hhBattleDismissed = false; }
        if (t == "music") hhScreen = SCR_MUSIC;
        if (t == "info") hhScreen = SCR_INFO;
        Serial.printf("[UI] screen %u\n", hhScreen); return;
    }
    if (lc.startsWith("tap ")) { int x = 0, y = 0; sscanf(lc.c_str() + 4, "%d %d", &x, &y); hhUiTap(x, y); Serial.printf("[UI] tap %d,%d\n", x, y); return; }
    if (lc.startsWith("cmd ")) {
        String a = lc.substring(4); a.trim();
        if (a == "ping") hhSendCommand(KC_CMD_PING, 0, "Ping");
        else if (a == "pet") hhSendCommand(KC_CMD_PET, 0, "Pet");
        else if (a == "repair" || a == "heal") hhSendCommand(KC_CMD_ITEM, 1, "Repair Patch");
        else if (a == "boost" || a == "overclock") hhSendCommand(KC_CMD_ITEM, 2, "Overclock");
        else if (a.startsWith("stance ")) { int s = a.substring(7).toInt(); if (a.substring(7).startsWith("w")) s = 6; hhSendCommand(KC_CMD_STANCE, (uint8_t)((s >= 0 && s <= 3) || s == 6 ? s : 0), "Stance"); }
        else { Serial.println("cmd ping|pet|repair|boost|stance 0-3|wild"); return; }
        Serial.printf("[CMD] sent '%s' seq %u\n", a.c_str(), hhCmd.seq); return;
    }
    if (hhBoardCommand(lc)) return;
    if (lc == "steps" || lc == "steps reset") { hhStepsConsole(lc); return; }
    if (lc == "explore" || lc == "wild") { hhWildRequest(true); return; }
    if (lc.startsWith("vol ")) { hhSetSfxVol(lc.substring(4).toInt()); hhSfx(SFX_ACK); Serial.printf("[AUDIO] volume %u/10\n", hhSfxVol); return; }
    if (lc.startsWith("sfx ")) { String n = lc.substring(4); n.trim();
        for (int i = 0; i < SFX_COUNT; i++) if (n == HH_SFX_NAMES[i]) { hhSfx(i); Serial.printf("[AUDIO] %s\n", HH_SFX_NAMES[i]); return; }
        Serial.print("[AUDIO] sounds:"); for (int i = 0; i < SFX_COUNT; i++) Serial.printf(" %s", HH_SFX_NAMES[i]); Serial.println(); return; }
    if (lc.startsWith("bright ")) { hhBrightness = constrain(lc.substring(7).toInt(), 0, 255); hhDisplayBrightness(hhBrightness); return; }
    if (lc == "shot") { hhScreenshot(); return; }
    if (lc == "sprites") {
        Serial.printf("[SPRITE] downloaded %lu | from flash %lu | downloading %s\n", hhSprDownloaded, hhSprFromFlash, hhDl.active ? hhDl.name : "-");
        for (auto& d : hhDyn) if (d.used) Serial.printf("   %-11s pack %08lX\n", d.name, (unsigned long)d.id);
        return;
    }
#ifndef KC_SIM
    if (lc == "sprites clear") { LittleFS.rmdir("/spr"); File r = LittleFS.open("/spr"); if (r) { File f; while ((f = r.openNextFile())) { String n = String("/spr/") + f.name(); f.close(); LittleFS.remove(n); } } LittleFS.mkdir("/spr"); for (auto& d : hhDyn) d.used = false; Serial.println("[SPRITE] cache cleared"); return; }
#endif
    if (lc == "calibrate" || lc == "cal") { hhCalStart(); return; }
    if (lc == "calreset") { hhCalReset(); Serial.println("[TOUCH] calibration cleared"); return; }
    if (lc == "touchdbg") { hhTouchDebug = !hhTouchDebug; Serial.printf("[TOUCH] debug crosshair %s\n", hhTouchDebug ? "ON" : "OFF"); return; }
    if (lc == "touch") { Serial.printf("[TOUCH] chip %s | reads %lu | presses %lu | last %d,%d\n", hhTouchFound ? "found" : "not found", hhTouchReads, hhTouchHits, hhTouchLastX, hhTouchLastY); hhI2cScan(); return; }
    if (lc.startsWith("music")) {
        String a = lc.length() > 6 ? lc.substring(6) : String(""); a.trim();
        uint8_t arg = a == "play" || a == "pause" ? 1 : a == "next" ? 2 : a == "prev" ? 3 : a == "stop" ? 4 : 0;
        hhSendCommand(KC_CMD_MUSIC, arg, "Music");
        if (hhPartner >= 0) { const HHBuddy& b = hhBuddies[hhPartner];
            Serial.printf("[MUSIC] %s | state %u | track %u/%u '%s' | %lus/%lus | speaker %u buzzer %u\n", b.hasMusic ? "known" : "unknown",
                          b.musState, b.musIdx, b.musTotal, b.musTrack, (unsigned long)hhMusicPos(b), (unsigned long)b.musDur, b.spkVol, b.buzVol); }
        return;
    }
    if (lc == "help" || lc == "?") {
        Serial.println("status | buddies | log [n] | tab buddy|radar|log|cmd|music|info|battle | tap X Y | cmd ping|pet|repair|boost|stance 0-3|wild | music [play|next|prev|stop] | touch | touchdbg | calibrate | calreset | bright N | shot");
        return;
    }
    Serial.printf("Unknown command '%s' (try help)\n", c.c_str());
}

void hhConsolePoll() {
    static String in;
    while (Serial.available()) {
        char ch = Serial.read();
        if (ch == '\n' || ch == '\r') { if (in.length()) hhConsoleCommand(in); in = ""; }
        else if (in.length() < 80) in += ch;
    }
}
