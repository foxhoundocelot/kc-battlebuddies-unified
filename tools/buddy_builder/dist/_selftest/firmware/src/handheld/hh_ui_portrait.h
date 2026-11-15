// ========================================================================================
// HANDHELD :: hh_ui_portrait.h
// Portrait layouts of every screen (the watch: 274x335 canvas shown at 1.5x).
// Same widgets, effects and touch buttons as the landscape screens in hh_ui.h - only the
// arrangement changes. Included by hh_ui.h when HH_PORTRAIT is 1.
// ========================================================================================
#pragma once

static void hhSearchingP(unsigned long now, const char* line1, const char* line2) {
    int cx = HH_CX, cy = 100;
    for (int r = 20; r <= 70; r += 25) canvas.drawCircle(cx, cy, r, C_LINE);
    float a = now * 0.003f;
    for (int i = 0; i < 14; i++) {
        float aa = a - i * 0.06f;
        canvas.drawLine(cx, cy, cx + (int)(cosf(aa) * 70), cy + (int)(sinf(aa) * 70), hhBlend(C_BG, C_CYAN, 1.0f - i / 14.0f));
    }
    canvas.fillCircle(cx, cy, 3, C_CYAN);
    hhTextE(line1, cx, 186, &fonts::FreeSansBold9pt7b, C_TEXT, top_center);
    hhText(line2, cx, 210, &fonts::Font2, C_DIM, top_center);
    char t[32] = "Scanning channel 1"; int n = strlen(t);
    for (int i = 0; i < (int)((now / 400) % 4); i++) t[n + i] = '.', t[n + i + 1] = 0;
    hhText(t, cx - canvas.textWidth("Scanning channel 1") / 2, 232, &fonts::Font2, C_CYAN);
    hhText("Make sure your buddy's", cx, 262, &fonts::Font0, C_DIM, top_center);
    hhText("owner is " HH_OWNER " and it", cx, 274, &fonts::Font0, C_DIM, top_center);
    hhText("isn't DARK / OFFLINE.", cx, 286, &fonts::Font0, C_DIM, top_center);
}

// ---- BUDDY: info column left, buddy on its stage right, bars + stats full width below ----
static void hhScreenBuddyP(unsigned long now) {
    if (hhPartner < 0) { hhSearchingP(now, "📡 SEARCHING...", strlen(HH_PARTNER_NAME) ? HH_PARTNER_NAME : "for your buddy"); return; }
    const HHBuddy& b = hhBuddies[hhPartner];
    bool online = hhPartnerOnline();
    const HHSpriteSet* set = hhSpriteFor(b.name);
    uint16_t accent = set ? set->accent : C_MAG;
    char t[40];

    // stage + sprite (right)
    const int sx = 128, sw = HH_W - 132;
    hhStage(sx, 20, sw, 176, accent, now);
    int bob = online && b.hp > 0 ? (int)(sinf(now * 0.004f) * 2) : 0;
    hhDrawBuddy(canvas, b, sx + (sw - 128) / 2, 36 + bob, 128, now, !online, 0, b.inCombat ? 1 : 0);
    if (online && now < b.happyUntil)
        for (int i = 0; i < 3; i++) { float k = fmodf(now * 0.0012f + i * 0.33f, 1.0f); hhHeart(sx + 24 + i * 45, 50 - (int)(k * 34), 4, hhBlend(C_MAG, C_BG, k)); }
    hhDamagePop(b, sx + sw / 2, 34, now);
    if (!online) { hhPanel(sx + sw / 2 - 54, 92, 108, 24, C_AMBER, C_BG, 5); hhText("SIGNAL LOST", sx + sw / 2, 104, &fonts::Font2, C_AMBER, middle_center); }

    // info column (left)
    const int x = 12, w = 114;
    canvas.setFont(&fonts::FreeSansBold12pt7b);
    hhText(b.name, x, 22, canvas.textWidth(b.name) <= w ? (const lgfx::IFont*)&fonts::FreeSansBold12pt7b : (const lgfx::IFont*)&fonts::FreeSansBold9pt7b, C_WHITE);
    snprintf(t, sizeof(t), "LV %u", b.level);
    hhChip(t, x, 50, C_CYAN, true);
    hhChip(hhElementStr(b.element), x + hhChipW(t) + 4, 50, accent == C_MAG ? C_MAG : C_CYAN);
    hhChip(hhModeStr(b), x, 66, b.inCombat ? C_RED : b.mode == 0 ? C_GREEN : C_AMBER, b.inCombat);
    hhText("STANCE", x, 88, &fonts::Font0, C_DIM);
    uint16_t sc = b.stance == 0 ? C_RED : b.stance == 1 ? C_DIM : b.stance == 2 ? C_GREEN : C_AMBER;
    hhChip(hhStanceStr(b.stance), x, 98, sc, true);
    if (b.hasExtras) {
        hhText("TRUST", x, 120, &fonts::Font0, C_DIM);
        for (int i = 0; i < 5; i++) hhHeart(x + 6 + i * 13, 136, 3, b.trust >= (i + 1) * 20 ? C_MAG : (b.trust > i * 20 ? hhBlend(C_LINE, C_MAG, 0.5f) : C_LINE));
        hhText("ITEMS", x, 150, &fonts::Font0, C_DIM);
        hhPlus(x + 6, 166, 4, C_GREEN);
        snprintf(t, sizeof(t), "x%u", b.heal); hhText(t, x + 14, 162, &fonts::Font0, C_TEXT);
        hhBolt(x + 44, 160, C_AMBER);
        snprintf(t, sizeof(t), "x%u", b.oc); hhText(t, x + 55, 162, &fonts::Font0, C_TEXT);
    }
    hhSignal(x, 180, b.rssi, C_CYAN);
    snprintf(t, sizeof(t), "%ddB", b.rssi); hhText(t, x + 16, 182, &fonts::Font0, C_DIM);

    // HP / XP (full width)
    const int fx = 8, fw = HH_W - 16;
    float hpf = b.maxHp ? (float)b.hp / b.maxHp : 0;
    hhText("HP", fx, 202, &fonts::Font0, C_DIM);
    snprintf(t, sizeof(t), "%d/%d", b.hp, b.maxHp); hhText(t, fx + fw, 202, &fonts::Font0, C_TEXT, top_right);
    hhBar(fx, 211, fw, 12, hpf, hhHpColor(hpf));
    uint32_t need = hhXpForNext(b.level);
    hhText("XP", fx, 228, &fonts::Font0, C_DIM);
    snprintf(t, sizeof(t), "%lu/%lu", (unsigned long)b.xp, (unsigned long)need); hhText(t, fx + fw, 228, &fonts::Font0, C_TEXT, top_right);
    hhBar(fx, 237, fw, 8, need ? (float)b.xp / need : 0, C_CYAN, 3);
    // stats
    const char* SL[3] = { "ATK", "DEF", "SPD" }; uint16_t SV[3] = { b.atk, b.def, b.spd };
    int bw = (fw - 8) / 3;
    for (int i = 0; i < 3; i++) {
        int bx = fx + i * (bw + 4);
        hhPanel(bx, 250, bw, 30, C_LINE, C_PANEL, 4);
        hhText(SL[i], bx + bw / 2, 254, &fonts::Font0, C_DIM, top_center);
        snprintf(t, sizeof(t), "%u", SV[i]); hhText(t, bx + bw / 2, 264, &fonts::Font2, C_WHITE, top_center);
    }
    // last event ticker
    const HHLogLine* l = hhLogAt(0);
    if (l) {
        canvas.fillRect(0, 290, HH_W, 14, C_BG2);
        canvas.fillRect(0, 290, 3, 14, l->color);
        hhTextE(l->text, 7, 293, &fonts::Font0, l->color, top_left, HH_W - 12);
    }
}

// ---- RADAR: scope on top, list of who's in range underneath ----
static void hhScreenRadarP(unsigned long now) {
    const int cx = HH_CX, cy = 100, R = 76;
    canvas.fillCircle(cx, cy, R, 0x0063);
    for (int r = R / 3; r <= R; r += R / 3) canvas.drawCircle(cx, cy, r, C_LINE);
    canvas.drawFastHLine(cx - R, cy, 2 * R, C_LINE); canvas.drawFastVLine(cx, cy - R, 2 * R, C_LINE);
    float sweep = fmodf(now * 0.0025f, 6.28318f);
    for (int i = 0; i < 18; i++) {
        float a = sweep - i * 0.045f;
        canvas.drawLine(cx, cy, cx + (int)(cosf(a) * R), cy + (int)(sinf(a) * R), hhBlend(0x0063, C_GREEN, (1.0f - i / 18.0f) * 0.8f));
    }
    hhText("-30", cx + 3, cy - R / 3 + 1, &fonts::TomThumb, C_DIM);
    hhText("-95dB", cx + 3, cy - R + 2, &fonts::TomThumb, C_DIM);
    for (int i = 0; i < HH_MAX_BUDDIES; i++) {
        const HHBuddy& b = hhBuddies[i];
        if (!b.used) continue;
        float d = b.rssi ? (-(float)b.rssi - 30) / 65.0f : 0.8f; d = d < 0.12f ? 0.12f : d > 0.95f ? 0.95f : d;
        float a = (hhHash(b.id) % 628) / 100.0f;
        int bx = cx + (int)(cosf(a) * d * R), by = cy + (int)(sinf(a) * d * R);
        float since = fmodf(sweep - a + 12.566f, 6.28318f);
        float glow = since < 1.5f ? 1.0f - since / 1.5f : 0;
        uint16_t col = (i == hhPartner) ? C_CYAN : hhIsMine(b) ? C_GREEN : C_MAG;
        if (glow > 0) canvas.drawCircle(bx, by, 5 + (int)(glow * 4), hhBlend(0x0063, col, glow));
        canvas.fillCircle(bx, by, 3, col);
        hhText(b.name, bx + 6, by - 3, &fonts::TomThumb, hhBlend(C_DIM, col, glow));
    }
    canvas.fillCircle(cx, cy, 3, C_WHITE);

    char t[32];
    hhText("IN RANGE", 14, 22, &fonts::Font0, C_DIM);
    snprintf(t, sizeof(t), "%d", hhBuddyCount()); hhText(t, HH_W - 14, 22, &fonts::Font0, C_TEXT, top_right);
    int y = 182, n = 0;
    for (int i = 0; i < HH_MAX_BUDDIES && n < 3; i++) {
        const HHBuddy& b = hhBuddies[i];
        if (!b.used) continue;
        bool mine = hhIsMine(b);
        uint16_t col = (i == hhPartner) ? C_CYAN : mine ? C_GREEN : C_MAG;
        hhPanel(6, y, HH_W - 12, 38, col, C_PANEL, 5);
        hhDrawBuddy(canvas, b, 10, y + 3, 32, now, now - b.lastSeen > 7000);
        hhText(b.name, 46, y + 4, &fonts::Font2, C_WHITE);
        snprintf(t, sizeof(t), "LV%u %s", b.level, mine ? "MINE" : b.owner);
        hhText(t, 46, y + 22, &fonts::Font0, col);
        float f = b.maxHp ? (float)b.hp / b.maxHp : 0;
        hhBar(150, y + 8, 90, 8, f, hhHpColor(f), 3);
        snprintf(t, sizeof(t), "%d/%d", b.hp, b.maxHp); hhText(t, 150, y + 22, &fonts::Font0, C_DIM);
        hhSignal(HH_W - 26, y + 7, b.rssi, col);
        y += 41; n++;
    }
    if (n == 0) hhText("nobody yet...", HH_CX, y + 10, &fonts::Font2, C_DIM, top_center);
}

// ---- CMD: 2x2 stances, then the four actions as wide buttons ----
static void hhScreenCmdP(unsigned long now) {
    bool ok = hhPartnerOnline();
    const HHBuddy* b = hhPartner >= 0 ? &hhBuddies[hhPartner] : nullptr;
    char t[40];
    snprintf(t, sizeof(t), "ORDERS FOR %s", b ? b->name : "...");
    hhText(t, 12, 22, &fonts::Font0, ok ? C_CYAN : C_DIM);
    if (!ok) hhText(hhPartner < 0 ? "not linked" : "out of range", HH_W - 12, 22, &fonts::Font0, C_AMBER, top_right);
    static const char* const ST[4] = { "AGGRO", "PASSIVE", "FRIEND", "PLAY" };
    static const uint16_t SC[4] = { C_RED, C_DIM, C_GREEN, C_AMBER };
    const int bw = (HH_W - 16) / 2;
    for (int i = 0; i < 4; i++) {
        int x = 6 + (i % 2) * (bw + 4), y = 34 + (i / 2) * 32;
        bool cur = b && b->stance == i;
        bool pressed = hhPressedBtn == BTN_STANCE0 + i && now - hhPressedAt < 180;
        uint16_t c = ok ? SC[i] : C_LINE;
        hhPanel(x, y, bw, 28, c, cur ? c : pressed ? hhBlend(C_PANEL, c, 0.4f) : C_PANEL, 5);
        hhText(ST[i], x + bw / 2, y + 14, &fonts::Font2, cur ? C_BG : ok ? C_WHITE : C_DIM, middle_center);
        if (ok && !cur) hhAddBtn(x, y, bw, 28, BTN_STANCE0 + i);
    }
    bool canPet = ok && b && !b->inCombat && b->mode != 3;
    const int W = HH_W - 12, H = 40;
    hhBigButton(6, 100, W, H, BTN_PET, "PET", b && b->mode == 3 ? "tired - rest first" : b && b->inCombat ? "busy fighting" : "+trust, play", C_MAG, 0, canPet);
    snprintf(t, sizeof(t), b && b->hasExtras ? "+25 HP  (x%u left)" : "+25 HP", b ? b->heal : 0);
    hhBigButton(6, 144, W, H, BTN_REPAIR, "REPAIR", t, C_GREEN, 1, ok && (!b->hasExtras || b->heal > 0));
    snprintf(t, sizeof(t), b && b->hasExtras ? "+ATK  (x%u left)" : "+ATK boost", b ? b->oc : 0);
    hhBigButton(6, 188, W, H, BTN_OVERCLOCK, "BOOST", t, C_AMBER, 2, ok && (!b->hasExtras || b->oc > 0));
    hhBigButton(6, 232, W, H, BTN_PING, "EXPLORE", hhExploreSub(t, sizeof(t), b), C_GREEN, 3, ok && b && !b->inCombat && b->mode == 0);
    hhBattleToggle(6, 278, HH_W - 12, 24, ok, b, now);
}

// ---- MUSIC: cassette on top, now-playing, transport, volumes ----
static void hhScreenMusicP(unsigned long now) {
    const HHBuddy* b = hhPartner >= 0 ? &hhBuddies[hhPartner] : nullptr;
    bool online = hhPartnerOnline();
    char t[64];
    static unsigned long lastAsk = 0;
    if (online && !hhCmd.active && (!b->hasMusic || now - b->musAt > 20000) && now - lastAsk > 8000) { lastAsk = now; hhSendCommand(KC_CMD_MUSIC, 0, "Music status", true); }
    bool canPlay = online && b->hasMusic;
    uint8_t st = b && b->hasMusic ? b->musState : 0;
    uint32_t pos = b ? hhMusicPos(*b) : 0, dur = b ? b->musDur : 0;
    float prog = dur ? (float)pos / dur : 0;
    const HHSpriteSet* set = b ? hhSpriteFor(b->name) : nullptr;
    uint16_t accent = set ? set->accent : C_CYAN;
    uint16_t ac2 = accent == C_MAG ? C_MAG : C_CYAN;

    hhCassette(HH_CX - 73, 22, st == 1, prog, now, accent);
    const int x = 8, w = HH_W - 16;
    snprintf(t, sizeof(t), HH_LOCAL_AUDIO ? "ON THIS DEVICE" : "PLAYING ON %s", b ? b->name : "...");
    for (char* c = t; *c; c++) *c = toupper(*c);
    hhText(t, x, 116, &fonts::Font0, C_DIM);
    const char* name = !b ? "Not linked" : !online ? "Signal lost" : !b->hasMusic ? "Asking..." : st == 0 ? "Stopped" : b->musTrack;
    canvas.setFont(&fonts::FreeSansBold9pt7b);
    int tw = canvas.textWidth(name);
    canvas.setClipRect(x, 126, w, 22);
    int off = tw > w ? (int)((now / 30) % (tw + 40)) : 0;
    hhText(name, x - off, 128, &fonts::FreeSansBold9pt7b, st ? C_WHITE : C_DIM);
    if (tw > w) hhText(name, x - off + tw + 40, 128, &fonts::FreeSansBold9pt7b, C_WHITE);
    canvas.clearClipRect();
    if (b && b->hasMusic) {
        snprintf(t, sizeof(t), "TRACK %u / %u", b->musIdx, b->musTotal);
        hhChip(t, x, 150, ac2);
        hhChip(st == 1 ? "PLAYING" : st == 2 ? "PAUSED" : "STOPPED", x + hhChipW(t) + 4, 150, st == 1 ? C_GREEN : st == 2 ? C_AMBER : C_DIM, st == 1);
    }
    // spectrum to the right of the chips
    for (int i = 0; i < 10; i++) {
        float lv = st == 1 ? (sinf(now * 0.011f + i * 0.9f) * 0.5f + 0.5f) * (sinf(now * 0.0047f + i * 0.37f) * 0.35f + 0.65f) : 0.08f;
        int h = 2 + (int)(lv * 12);
        canvas.fillRect(HH_W - 8 - 60 + i * 6, 163 - h, 4, h, i > 7 ? C_MAG : i > 4 ? C_AMBER : C_GREEN);
    }
    hhBar(x, 168, w, 8, prog, ac2, 2);
    char a1[10], a2[10]; hhTimeStr(a1, sizeof(a1), pos); if (dur) hhTimeStr(a2, sizeof(a2), dur); else strcpy(a2, "--:--");
    hhText(a1, x, 179, &fonts::Font0, C_TEXT); hhText(a2, x + w, 179, &fonts::Font0, C_DIM, top_right);

    int y = 194;
    hhMusBtn(6, y, 58, 42, BTN_MUS_PREV, 0, C_CYAN, canPlay);
    hhMusBtn(68, y, 78, 42, BTN_MUS_PLAY, st == 1 ? 2 : 1, C_GREEN, online, true);
    hhMusBtn(150, y, 58, 42, BTN_MUS_NEXT, 3, C_CYAN, canPlay);
    hhMusBtn(212, y, HH_W - 218, 42, BTN_MUS_STOP, 4, C_RED, canPlay && st != 0);

    y = 244;
    const int vw = (HH_W - 16) / 2;
    for (int k = 0; k < 2; k++) {
        int bx = 6 + k * (vw + 4);
        bool spk = k == 0;
        uint8_t v = b ? (spk ? b->spkVol : b->buzVol) : 0, mx = spk ? 21 : 10;
        hhText(spk ? "SPEAKER" : "BUZZER", bx, y, &fonts::Font0, C_DIM);
        snprintf(t, sizeof(t), "%u/%u", v, mx); hhText(t, bx + vw, y, &fonts::Font0, C_TEXT, top_right);
        hhMusBtn(bx, y + 10, 30, 34, spk ? BTN_SPK_DN : BTN_BUZ_DN, 5, C_CYAN, canPlay && v > 0);
        hhMusBtn(bx + vw - 30, y + 10, 30, 34, spk ? BTN_SPK_UP : BTN_BUZ_UP, 6, C_CYAN, canPlay && v < mx);
        hhBar(bx + 34, y + 19, vw - 68, 16, (float)v / mx, spk ? C_GREEN : C_AMBER, spk ? 3 : 6);
    }
    if (!online) { hhPanel(HH_CX - 90, 92, 180, 26, C_AMBER, C_BG, 5); hhText(hhPartner < 0 ? "No buddy linked" : "Buddy out of range", HH_CX, 105, &fonts::Font2, C_AMBER, middle_center); }
}

// ---- INFO: credits roll, the buddies dancing, device info ----
static void hhScreenInfoP(unsigned long now) {
    const int top = 20, bot = 184, cx = HH_CX;
    static unsigned long scrollMs = 0, lastNow = 0;
    if (!hhCreditsPaused && lastNow) scrollMs += now - lastNow;
    lastNow = now;
    int total = 0; for (int i = 0; i < HH_CREDIT_COUNT; i++) total += hhCreditH(HH_CREDITS[i].kind);
    int scroll = (int)(scrollMs / 40) % (total + (bot - top));
    canvas.setClipRect(4, top, HH_W - 8, bot - top);
    int y = bot - scroll;
    for (int i = 0; i < HH_CREDIT_COUNT; i++) {
        const HHCredit& c = HH_CREDITS[i];
        int h = hhCreditH(c.kind);
        if (y + h > top && y < bot) {
            if (c.kind == 4) { hhDiamond(cx, y + 20, 18, C_MAG); hhDiamond(cx, y + 20, 12, C_BG); hhDiamond(cx, y + 20, 6, C_CYAN); hhDiamond(cx, y + 20, 22, C_LINE, false); }
            else if (c.kind == 0) hhTextE(c.text, cx, y + 3, &fonts::Font0, C_MAG, top_center);
            else if (c.kind == 1) hhTextE(c.text, cx, y + 1, &fonts::Font2, C_WHITE, top_center);
            else if (c.kind == 2) hhTextE(c.text, cx, y + 1, &fonts::Font0, C_DIM, top_center);
        }
        y += h;
    }
    canvas.clearClipRect();
    canvas.drawFastHLine(4, top, HH_W - 8, C_LINE); canvas.drawFastHLine(4, bot, HH_W - 8, C_LINE);
    if (hhCreditsPaused) hhText("PAUSED", cx, bot - 12, &fonts::Font0, C_AMBER, top_center);
    hhAddBtn(0, 17, HH_W, bot - 17, BTN_INFO);

    // dancing buddies either side of the TOUCH CAL button
    static HHBuddy g = {}, l = {};
    strlcpy(g.name, "Gamma Game", sizeof(g.name)); strlcpy(l.name, "Lil Boom", sizeof(l.name));
    g.maxHp = l.maxHp = 1; g.hp = l.hp = 1;
    g.happyUntil = l.happyUntil = ((now / 3000) % 2) ? now + 1000 : 0;
    hhDrawBuddy(canvas, g, 6, 196, 64, now, false, +1, ((now / 3000) % 3 == 2) ? 2 : 0);
    hhDrawBuddy(canvas, l, HH_W - 70, 196, 64, now + 700, false, -1, ((now / 3000) % 3 == 1) ? 2 : 0);
    hhPanel(cx - 56, 190, 112, 20, C_LINE, C_PANEL, 4); hhText("TOUCH CAL", cx, 200, &fonts::Font0, C_DIM, middle_center);
    hhAddBtn(cx - 56, 188, 112, 24, BTN_CAL);
#if HH_HAS_SPEAKER
    // sound-effect volume
    char v[16]; snprintf(v, sizeof(v), "%u/10", hhSfxVol);
    hhText(hhSfxVol ? "SOUND" : "SOUND OFF", cx - 56, 218, &fonts::Font0, hhSfxVol ? C_DIM : C_AMBER);
    hhText(v, cx + 56, 218, &fonts::Font0, C_TEXT, top_right);
    hhMusBtn(cx - 56, 228, 26, 30, BTN_SFX_DN, 5, C_CYAN, hhSfxVol > 0);
    hhMusBtn(cx + 30, 228, 26, 30, BTN_SFX_UP, 6, C_CYAN, hhSfxVol < 10);
    hhBar(cx - 27, 235, 54, 16, hhSfxVol / 10.0f, C_GREEN, 5);
#endif

    char t[64];
    canvas.fillRect(0, 268, HH_W, HH_TAB_Y - 268, C_BG2); canvas.drawFastHLine(0, 268, HH_W, C_LINE);
    snprintf(t, sizeof(t), "%s | owner %s | core %s", HH_DEVICE_NAME, HH_OWNER, KC_CORE_VERSION);
    hhText(t, 10, 272, &fonts::Font0, C_CYAN);
    unsigned long up = now / 1000;
    snprintf(t, sizeof(t), "up %luh%02lum | pkts %lu | buddies %d | taps %lu", up / 3600, (up / 60) % 60, hhPacketsSeen, hhBuddyCount(), hhTouchHits);
    hhText(t, 10, 283, &fonts::Font0, C_DIM);
    snprintf(t, sizeof(t), "built " __DATE__ " | AMOLED 410x502");
    hhText(t, 14, 294, &fonts::Font0, C_DIM);
}

// ---- BATTLE: rival up top-right, yours bottom-left (classic portrait layout) ----
static void hhScreenBattleP(unsigned long now) {
    canvas.fillTriangle(0, 17, HH_W, 17, 0, 190, 0x1006);
    canvas.fillTriangle(HH_W, 17, HH_W, HH_TAB_Y, 0, HH_TAB_Y, 0x0846);
    canvas.drawLine(0, 190, HH_W, 17, C_LINE);
    for (int i = 0; i < 8; i++) canvas.drawLine(0, 200 + i * 12, HH_W, 27 + i * 12, hhBlend(0x0846, C_LINE, 0.4f));

    const HHBuddy* me = hhBattle.me >= 0 ? &hhBuddies[hhBattle.me] : nullptr;
    const HHBuddy* rv = hhBattle.rival >= 0 ? &hhBuddies[hhBattle.rival] : nullptr;
    unsigned long since = now - hhBattle.startedAt;

    canvas.fillEllipse(HH_BAT_RV_X + 64, HH_BAT_RV_Y + 124, 56, 10, 0x2149); canvas.drawEllipse(HH_BAT_RV_X + 64, HH_BAT_RV_Y + 124, 58, 11, C_MAG);
    canvas.fillEllipse(HH_BAT_ME_X + 64, HH_BAT_ME_Y + 124, 60, 10, 0x2149); canvas.drawEllipse(HH_BAT_ME_X + 64, HH_BAT_ME_Y + 124, 62, 11, C_CYAN);

    int slide = since < 400 ? (int)((400 - since) * 0.5f) : 0;
    uint8_t meCtx = (hhBattle.resultShown && hhBattle.won) ? 2 : 1, rvCtx = (hhBattle.resultShown && !hhBattle.won) ? 2 : 1;
    int sx = 0, sy = 0;
    unsigned long land = hhBattle.fxStart + HH_FX_LAUNCH + HH_FX_TRAVEL;
    if (hhBattle.fxStart && now >= land && now < land + 220) { sx = (int)((now / 25) % 3) * 2 - 2; sy = (int)((now / 35) % 3) - 1; }
    if (rv) {
        int sh = (rv->hitAt && now >= rv->hitAt && now < rv->hitAt + 300) ? 6 - (int)(now - rv->hitAt) / 50 : 0;
        int L = hhLungeOffset(false, now) * 7 / 10;
        hhDrawBuddy(canvas, *rv, HH_BAT_RV_X + slide + sh + sx - L, HH_BAT_RV_Y + sy - sh / 2 + L, 128, now, false, -1, rvCtx);
        hhDamagePop(*rv, HH_BAT_RV_X + 64, HH_BAT_RV_Y + 20, now);
    } else hhDrawMystery(canvas, "?", HH_BAT_RV_X, HH_BAT_RV_Y, 128, now);
    if (me) {
        int sh = (me->hitAt && now >= me->hitAt && now < me->hitAt + 300) ? 6 - (int)(now - me->hitAt) / 50 : 0;
        int L = hhLungeOffset(true, now) * 7 / 10;
        hhDrawBuddy(canvas, *me, HH_BAT_ME_X - slide - sh + sx + L, HH_BAT_ME_Y + sy + sh / 2 - L, 128, now, false, +1, meCtx);
        hhDamagePop(*me, HH_BAT_ME_X + 64, HH_BAT_ME_Y + 20, now);
    }
    hhBattleFx(now);
    if (rv) hhHpBox(*rv, 10, 22, false, now);
    if (me) hhHpBox(*me, HH_W - 154, HH_BAT_ME_Y + 90, true, now);

    // move banner
    const int by = HH_TAB_Y - 16;
    canvas.fillRect(0, by, HH_W, 16, C_BG);
    canvas.drawFastHLine(0, by, HH_W, C_LINE);
    if (hhBattle.move[0]) {
        char t[64];
        bool skipped = hhBattle.movePower == 0;
        if (skipped) snprintf(t, sizeof(t), "%s %s is %s!", hhStatusEmoji(hhBattle.move), hhBattle.moveBy, hhBattle.move);
        else snprintf(t, sizeof(t), "%s %s used %s!", hhElementEmoji(hhBattle.fxElem), hhBattle.moveBy, hhBattle.move);
        for (char* c = t; *c; c++) if (*c == '_') *c = ' ';
        bool mine = me && strcmp(hhBattle.moveBy, me->name) == 0;
        hhTextE(t, 10, by + 4, &fonts::Font0, mine ? C_CYAN : C_MAG, top_left, HH_W - 60);
        if (!skipped) { snprintf(t, sizeof(t), "PWR %u", hhBattle.movePower); hhText(t, HH_W - 10, by + 4, &fonts::Font0, C_AMBER, top_right); }
    } else hhTextE("⚔ Battle engaged...", 10, by + 4, &fonts::Font0, C_DIM);
    hhRivalThinking(10, 65);

    const int mid = 166;
    if (since < 1200 && !hhBattle.resultShown) {
        float k = since / 1200.0f;
        int w = (int)(HH_W * (k < 0.2f ? k / 0.2f : 1));
        canvas.fillRect(HH_CX - w / 2, mid - 17, w, 34, k > 0.8f ? hhBlend(C_RED, C_BG, (k - 0.8f) / 0.2f) : C_RED);
        if (k > 0.15f && k < 0.9f) hhText("VS", HH_CX, mid, &fonts::FreeSansBold18pt7b, C_WHITE, middle_center);
    }
    if (hhBattle.resultShown) {
        unsigned long r = now - hhBattle.resultAt;
        uint16_t col = hhBattle.won ? C_AMBER : C_RED;
        const char* txt = hhBattle.won ? "VICTORY!" : "DEFEATED";
        float k = r < 300 ? r / 300.0f : 1;
        float m = r < 1500 ? 0 : r < 1900 ? (r - 1500) / 400.0f : 1;
        int cy = (int)(mid + (32 - mid) * m), h = (int)((44 - 16 * m) * k);
        canvas.fillRect(0, cy - h / 2, HH_W, h, C_BG);
        canvas.drawFastHLine(0, cy - h / 2, HH_W, col); canvas.drawFastHLine(0, cy + h / 2, HH_W, col);
        if (k >= 1) {
            hhText(txt, HH_CX, cy, m < 0.5f ? &fonts::FreeSansBold18pt7b : &fonts::FreeSansBold12pt7b, col, middle_center);
            if (hhBattle.won) for (int i = 0; i < 6; i++) { float a = now * 0.004f + i; hhDiamond(HH_CX + (int)(cosf(a) * 110), cy + (int)(sinf(a * 1.3f) * (12 - 6 * m)), 3, C_AMBER); }
        }
    }
    if (hhMyTurn.active) hhMoveMenu(4, 166, HH_W - 8, 120, now);   // your move (manual battle)
}
