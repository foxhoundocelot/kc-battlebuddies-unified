// ========================================================================================
// HANDHELD :: hh_model.h
// What the handheld knows: every buddy in range, your partner, the current fight, the event
// log and owner commands in flight. Fed by hhOnPacket() (the radio, or the desktop sim).
// ========================================================================================
#pragma once

void hhSprOnPacket(const uint8_t* data, int len);   // hh_spriteshare.h
bool hhPartnerOnline();
bool hhBattleDismissed = false;        // user left the battle screen (it comes back on your turn)
#define HH_MAX_BUDDIES 8
#define HH_LOG_SIZE    40
#define HH_ATTACK_MS   720     // attack animation length (6 frames)
#define HH_HURT_MS     700
#define HH_FX_LAUNCH   300     // projectile leaves the attacker this long after the attack starts
#define HH_FX_TRAVEL   320     // ...and takes this long to land

struct HHBuddy {
    bool used; bool wild;
    char id[8], name[12], owner[12];
    uint8_t mac[6];
    uint8_t element, stance, mode, status, trust, heal, oc;
    uint16_t level, atk, def, spd;
    uint32_t xp;
    int hp, maxHp;
    bool inCombat, hasExtras, lost;   // hasExtras: firmware that sends the handheld extras in heartbeats
    bool manualCtl;                   // MANUAL battle control (owner picks each move)
    char rival[12];
    int8_t rssi;
    unsigned long firstSeen, lastSeen;
    unsigned long hurtUntil, happyUntil, attackUntil, koSince, dmgAt, hitAt;
    int lastDmg;
    // music (buddies with a speaker send "NP ..." telemetry, see core/types.h)
    bool hasMusic; uint8_t musState, spkVol, buzVol; uint16_t musIdx, musTotal;
    uint32_t musCur, musDur; unsigned long musAt; char musTrack[48];
};

struct HHLogLine { unsigned long t; uint16_t color; char text[80]; };

struct HHBattle {
    bool active;
    int me, rival;                 // buddy slots (-1 = unknown)
    unsigned long lastHit, startedAt;
    char move[16], moveBy[12];
    uint16_t movePower;
    bool resultShown; bool won; unsigned long resultAt;
    int turns;
    // projectile effect for the latest move
    unsigned long fxStart; int fxFrom, fxTo; uint8_t fxElem; uint16_t fxPower; bool fxCrit;
};

struct HHCommand {
    bool active, quiet; uint8_t cmd, arg; uint16_t seq;
    uint8_t tries; unsigned long nextSend, sentAt;
    char label[20];
};

// A buddy choosing its move by hand (core/manual_battle.h, packet type 13)
struct HHTurn {
    bool active; int who; unsigned long recvAt; uint8_t secs, secs0, aiPick, turnNo; int8_t picked;
    char name[12], rival[12]; TurnMove moves[KC_TURN_MOVES];
};
HHTurn hhMyTurn = {};       // YOUR buddy is waiting for you to pick
HHTurn hhRivalTurn = {};    // someone else is choosing
int    hhTurnSecsLeft(const HHTurn& t) { long l = (long)t.secs - (long)((millis() - t.recvAt) / 1000); return l < 0 ? 0 : (int)l; }

HHBuddy   hhBuddies[HH_MAX_BUDDIES];
HHLogLine hhLog[HH_LOG_SIZE];
int       hhLogHead = 0, hhLogCount = 0;
HHBattle  hhBattle = {};
HHCommand hhCmd = {};
uint16_t  hhCmdSeq = 1;
int       hhPartner = -1;          // slot of YOUR buddy
char      hhToast[48] = ""; uint16_t hhToastColor = 0xFFFF; unsigned long hhToastUntil = 0;
unsigned long hhPacketsSeen = 0;

// Platform hook: send raw bytes to everyone (ESP-NOW broadcast). Set by hh_radio.h / the sim.
void (*hhSendRaw)(const uint8_t* data, int len) = nullptr;

// ---- colours (RGB565) used by the model for log lines; the UI has the full palette ----
#define HHC_INFO   0xAD7F
#define HHC_MINE   0x07FF
#define HHC_RIVAL  0xFB2C
#define HHC_GOOD   0x47E8
#define HHC_WARN   0xFE60
#define HHC_DIM    0x8C71

static const char* hhStanceStr(uint8_t s) {
    static const char* const N[] = { "AGGRESSIVE", "PASSIVE", "FRIENDLY", "PLAYFUL", "DARK", "OFFLINE", "WILD" };
    return s < 7 ? N[s] : "?";
}
static const char* hhElementStr(uint8_t e) {
    static const char* const N[] = { "NEUTRAL", "FIRE", "WATER", "PLANT", "MACHINE", "BUG", "ICE", "MYSTIC", "MYST/MACH", "BUG/MACH", "CYBORG" };
    return e < 11 ? N[e] : "?";
}
static const char* hhModeStr(const HHBuddy& b) {
    if (b.inCombat) return "BATTLE";
    static const char* const N[] = { "READY", "REGEN", "REST", "TIRED" };
    return b.mode < 4 ? N[b.mode] : "?";
}
static const char* hhElementEmoji(uint8_t e) {
    static const char* const E[] = { "💥", "🔥", "💧", "🌿", "⚙", "🐛", "❄", "✨", "✨", "🐛", "🤖" };
    return e < 11 ? E[e] : "💥";
}
static const char* hhStatusEmoji(const char* what) {     // FROZEN / PARALYZED / ASLEEP
    return strstr(what, "FROZ") ? "❄" : strstr(what, "PARA") ? "⚡" : strstr(what, "SLEEP") ? "💤" : "⚠";
}
static uint32_t hhXpForNext(uint16_t lvl) { return (uint32_t)lvl * lvl * 50; }

void hhAddLog(uint16_t color, const char* fmt, ...) {
    HHLogLine& l = hhLog[hhLogHead];
    va_list ap; va_start(ap, fmt); vsnprintf(l.text, sizeof(l.text), fmt, ap); va_end(ap);
    l.t = millis(); l.color = color;
    hhLogHead = (hhLogHead + 1) % HH_LOG_SIZE;
    if (hhLogCount < HH_LOG_SIZE) hhLogCount++;
}
// i = 0 is the newest line
const HHLogLine* hhLogAt(int i) {
    if (i >= hhLogCount) return nullptr;
    return &hhLog[(hhLogHead - 1 - i + HH_LOG_SIZE) % HH_LOG_SIZE];
}
void hhSetToast(const char* text, uint16_t color, unsigned long ms = 2500) {
    strlcpy(hhToast, text, sizeof(hhToast)); hhToastColor = color; hhToastUntil = millis() + ms;
}

bool hhIsMine(const HHBuddy& b) { return strcmp(b.owner, HH_OWNER) == 0; }

static int hhFindById(const char* id) {
    for (int i = 0; i < HH_MAX_BUDDIES; i++) if (hhBuddies[i].used && strncmp(hhBuddies[i].id, id, 8) == 0) return i;
    return -1;
}
int hhFindByName(const char* name) {
    if (!name || !name[0]) return -1;
    for (int i = 0; i < HH_MAX_BUDDIES; i++) if (hhBuddies[i].used && strcmp(hhBuddies[i].name, name) == 0) return i;
    return -1;
}
static int hhSlotFor(const char* id) {
    int i = hhFindById(id); if (i >= 0) return i;
    for (i = 0; i < HH_MAX_BUDDIES; i++) if (!hhBuddies[i].used) break;
    if (i == HH_MAX_BUDDIES) {                       // full: recycle the stalest
        unsigned long oldest = ~0UL; int o = 0;
        for (int k = 0; k < HH_MAX_BUDDIES; k++) if (k != hhPartner && hhBuddies[k].lastSeen < oldest) { oldest = hhBuddies[k].lastSeen; o = k; }
        i = o;
    }
    memset(&hhBuddies[i], 0, sizeof(HHBuddy));
    hhBuddies[i].used = true; strlcpy(hhBuddies[i].id, id, sizeof(hhBuddies[i].id));
    hhBuddies[i].firstSeen = millis();
    return i;
}

static void hhPickPartner(int slot) {
    if (hhPartner >= 0 && hhBuddies[hhPartner].used) return;
    const HHBuddy& b = hhBuddies[slot];
    if (!hhIsMine(b)) return;
    if (strlen(HH_PARTNER_NAME) && strcmp(b.name, HH_PARTNER_NAME) != 0) return;
    hhPartner = slot;
    hhAddLog(HHC_MINE, "🤝 Linked to %s", b.name);
    char t[48]; snprintf(t, sizeof(t), "🤝 Linked: %s", b.name); hhSetToast(t, HHC_MINE, 3000);
}

static void hhApplyHp(HHBuddy& b, int hp, int maxHp) {
    if (maxHp <= 0) return;
    if (b.maxHp > 0 && hp < b.hp) {
        b.lastDmg = b.hp - hp; b.dmgAt = millis();
        if (!(b.hitAt && millis() - b.hitAt < 4000)) b.hurtUntil = millis() + HH_HURT_MS;   // no predicted hit: flinch now
    }
    if (hp <= 0 && b.hp > 0) b.koSince = millis();
    if (hp > 0) b.koSince = 0;
    b.hp = hp; b.maxHp = maxHp;
}

static void hhBattleStart(int me, int rival) {
    if (!hhBattle.active || hhBattle.resultShown) {
        memset(&hhBattle, 0, sizeof(hhBattle));
        hhBattle.active = true; hhBattle.startedAt = millis(); hhBattle.me = me; hhBattle.rival = -1; hhBattle.fxFrom = hhBattle.fxTo = -1;
        hhSfx(SFX_BATTLE);
        hhAddLog(HHC_WARN, "⚔ BATTLE! %s vs %s", hhBuddies[me].name, rival >= 0 ? hhBuddies[rival].name : "???");
    }
    if (rival >= 0) hhBattle.rival = rival;
    hhBattle.lastHit = millis();
}

void hhOnPacket(const uint8_t* mac, const uint8_t* data, int len, int rssi) {
    if (len < 1) return;
    hhPacketsSeen++;
    uint8_t type = data[0];
    if (type == KC_PKT_SPRITE_INFO || type == KC_PKT_SPRITE_CHUNK) { hhSprOnPacket(data, len); return; }
    if (type == 6 || type == 7 || type == KC_PKT_COMMAND || type == KC_PKT_DRIVE || type == KC_PKT_SPRITE_REQ) return;
    if (type == KC_PKT_TURN) {                // manual battle: a buddy is choosing its move
        if (len < (int)offsetof(TurnPacket, moves)) return;
        TurnPacket t; memset(&t, 0, sizeof(t)); memcpy(&t, data, min((size_t)len, sizeof(t)));
        t.petName[11] = 0; t.uniqueID[7] = 0; t.rivalName[11] = 0;
        int s = hhFindById(t.uniqueID); if (s < 0) return;
        bool mine = (s == hhPartner);
        HHTurn& T = mine ? hhMyTurn : hhRivalTurn;
        if (!t.state) { if (T.who == s) T.active = false; return; }
        bool fresh = !T.active || T.who != s || T.turnNo != t.turnNo;
        T.active = true; T.who = s; T.recvAt = millis(); T.secs = t.secondsLeft; T.aiPick = t.aiPick; T.turnNo = t.turnNo;
        strlcpy(T.name, t.petName, sizeof(T.name)); strlcpy(T.rival, t.rivalName, sizeof(T.rival));
        memcpy(T.moves, t.moves, sizeof(T.moves));
        for (auto& m : T.moves) m.name[15] = 0;
        hhBuddies[s].lastSeen = millis();
        if (fresh) {
            T.picked = -1; T.secs0 = t.secondsLeft ? t.secondsLeft : 1;
            if (mine) {
                hhBattleStart(s, hhFindByName(t.rivalName));
                hhBattleDismissed = false;
                hhSfx(SFX_ACK);
                hhSetToast("🎯 Your move!", HHC_MINE, 1500);
            } else {
                hhAddLog(HHC_RIVAL, "⏳ %s is choosing a move...", t.petName);
                // It's fighting OUR buddy: open the battle screen now (it would otherwise only
                // appear when the first hit lands, up to 20 s later).
                if (hhPartner >= 0 && strncmp(hhBuddies[hhPartner].name, t.rivalName, 11) == 0) {
                    if (!hhBattle.active || hhBattle.resultShown) hhBattleDismissed = false;   // a NEW fight only: don't undo "back"
                    hhBattleStart(hhPartner, s);
                }
            }
        }
        if (hhBattle.active) hhBattle.lastHit = millis();
        return;
    }
    if (len < (int)offsetof(BattlePacket, telemetryMessage)) return;

    BattlePacket p; memset(&p, 0, sizeof(p));
    memcpy(&p, data, min((size_t)len, sizeof(p)));
    p.petName[11] = 0; p.uniqueID[7] = 0; p.ownerID[11] = 0; p.moveName[15] = 0;
    p.telemetryMessage[31] = 0; p.flavorMessage[63] = 0;
    if (!p.uniqueID[0] || strcmp(p.ownerID, "DIAG_TOOL") == 0) return;

    int s = hhSlotFor(p.uniqueID);
    HHBuddy& b = hhBuddies[s];
    bool isNew = b.lastSeen == 0;
    strlcpy(b.name, p.petName, sizeof(b.name));
    strlcpy(b.owner, p.ownerID, sizeof(b.owner));
    b.wild = strcmp(p.ownerID, "WILD") == 0;              // a wild creature (core/wild.h)
    if (mac) memcpy(b.mac, mac, 6);
    if (rssi != 0) b.rssi = (int8_t)rssi;
    b.lastSeen = millis();
    if (b.lost) { b.lost = false; if (s == hhPartner) { hhAddLog(HHC_MINE, "📡 %s is back", b.name); hhSetToast("✅ Buddy signal back", HHC_GOOD, 2000); } }
    if (p.currentLevel && b.level && p.currentLevel > b.level && s == hhPartner) hhSfx(SFX_LEVEL, 400);
    if (p.currentLevel) { b.level = p.currentLevel; b.xp = p.currentXP; b.element = p.speciesType; }
    if (p.statAttack) { b.atk = p.statAttack; b.def = p.statDefense; b.spd = p.statSpeed; }
    if (type != 2) b.stance = p.outboundStance;
    if (isNew) hhSfx(SFX_APPEAR);
    if (isNew && b.wild) { hhAddLog(HHC_WARN, "🌿 A wild %s appeared!", b.name); hhSetToast("🌿 A wild creature appeared!", HHC_GOOD, 2500); }
    else if (isNew) hhAddLog(hhIsMine(b) ? HHC_MINE : HHC_INFO, "📡 %s appeared (%s)", b.name, b.owner);
    hhPickPartner(s);
    bool isPartner = (s == hhPartner);

    switch (type) {
    case 0:                                   // heartbeat
    case 4:                                   // presence
        hhApplyHp(b, p.remainingHP, p.maxHP);
        if (type == 0) {
            bool wasCombat = b.inCombat;
            b.inCombat = (p.interactionRound & 0x80) != 0;
            b.mode = p.interactionRound & 0x0F;
            b.manualCtl = (p.interactionRound & 0x40) != 0;
            b.heal = p.attackType >> 4; b.oc = p.attackType & 0x0F;
            b.status = p.statusInflicted; b.trust = (uint8_t)min((int)p.basePower, 100);
            b.hasExtras = true;
            strlcpy(b.rival, b.inCombat ? p.moveName : "", sizeof(b.rival));
            if (isPartner && b.inCombat) hhBattleStart(s, hhFindByName(b.rival));
            if (isPartner && wasCombat && !b.inCombat && hhBattle.active && !hhBattle.resultShown) hhBattle.lastHit = millis() - HH_BATTLE_LINGER_MS + 1500;
        }
        break;

    case 1: {                                 // attack (or a lost turn: moveName starts with '~')
        hhApplyHp(b, p.remainingHP, p.maxHP);
        b.inCombat = true;
        bool skipped = p.moveName[0] == '~';
        if (skipped) hhAddLog(isPartner ? HHC_MINE : HHC_RIVAL, "%s %s is %s!", hhStatusEmoji(p.moveName + 1), b.name, p.moveName + 1);
        else {
            b.attackUntil = millis() + HH_ATTACK_MS;
            hhAddLog(isPartner ? HHC_MINE : HHC_RIVAL, "%s %s: %s (%u)", hhElementEmoji(p.attackType), b.name, p.moveName, p.basePower);
        }
        int me = isPartner ? s : -1, rival = isPartner ? -1 : s;
        if (!isPartner && hhPartner >= 0) {
            const HHBuddy& m = hhBuddies[hhPartner];
            if (m.inCombat || (hhBattle.active && hhBattle.rival == s) || strcmp(m.rival, b.name) == 0) me = hhPartner;
        }
        if (me >= 0) {
            hhBattleStart(me, rival >= 0 ? rival : hhFindByName(hhBuddies[me].rival));
            strlcpy(hhBattle.move, skipped ? p.moveName + 1 : p.moveName, sizeof(hhBattle.move));
            strlcpy(hhBattle.moveBy, b.name, sizeof(hhBattle.moveBy));
            hhBattle.movePower = skipped ? 0 : p.basePower;
            hhBattle.turns++;
            int target = isPartner ? hhBattle.rival : me;
            if (!skipped && target >= 0) {
                hhBattle.fxStart = millis(); hhBattle.fxFrom = s; hhBattle.fxTo = target;
                hhBattle.fxElem = p.attackType ? p.attackType : b.element; hhBattle.fxPower = p.basePower;
                hhBuddies[target].hitAt = millis() + HH_FX_LAUNCH + HH_FX_TRAVEL;    // the defender flinches when it lands
                hhSfx(SFX_ATTACK, 60);
                hhSfx(p.basePower >= 70 ? SFX_BIGHIT : SFX_HIT, HH_FX_LAUNCH + HH_FX_TRAVEL);
            }
        }
        break; }

    case 2: {                                 // knocked out (sent 3x)
        if (b.hp == 0 && b.koSince && millis() - b.koSince < 3000) break;   // repeat copy
        hhApplyHp(b, 0, p.maxHP ? p.maxHP : b.maxHp);
        b.inCombat = false;
        hhAddLog(isPartner ? HHC_RIVAL : HHC_GOOD, "💀 %s was knocked out!", b.name);
        if (hhBattle.active && !hhBattle.resultShown && (s == hhBattle.me || s == hhBattle.rival || isPartner)) {
            hhBattle.resultShown = true; hhBattle.won = !isPartner; hhBattle.resultAt = millis(); hhBattle.lastHit = millis();
            hhSfx(isPartner ? SFX_DEFEAT : SFX_VICTORY, 250);
            if (hhBattle.rival < 0 && !isPartner) hhBattle.rival = s;
        }
        break; }

    case 3:                                   // play
        b.happyUntil = millis() + 2500;
        hhAddLog(HHC_GOOD, "🎉 %s wants to play!", b.name);
        break;

    case 5: {                                 // telemetry / event text / command ACK / music status
        if (strncmp(p.telemetryMessage, "NP ", 3) == 0) {
            unsigned st = 0, idx = 0, tot = 0, spk = 0, buz = 0; unsigned long cur = 0, dur = 0;
            sscanf(p.telemetryMessage + 3, "%u %u %u %u %u %lu %lu", &st, &idx, &tot, &spk, &buz, &cur, &dur);
            bool newTrack = strncmp(b.musTrack, p.flavorMessage, sizeof(b.musTrack) - 1) != 0 && st;
            b.hasMusic = true; b.musState = st; b.musIdx = idx; b.musTotal = tot; b.spkVol = spk; b.buzVol = buz;
            b.musCur = cur; b.musDur = dur; b.musAt = millis();
            strlcpy(b.musTrack, p.flavorMessage, sizeof(b.musTrack));
            if (newTrack) hhAddLog(isPartner ? HHC_MINE : HHC_DIM, "🎵 %s plays %s", b.name, b.musTrack);
            break;
        }
        if (strncmp(p.telemetryMessage, "ACK ", 4) == 0) {
            unsigned seq = atoi(p.telemetryMessage + 4);
            bool quietAck = hhCmd.quiet && seq == hhCmd.seq;
            if (hhCmd.active && seq == hhCmd.seq) {
                hhCmd.active = false;
                if (!quietAck) { hhSetToast(p.flavorMessage, HHC_GOOD, 3000);
                    hhSfx(strstr(p.flavorMessage, "Loved") ? SFX_PET : (hhCmd.cmd == KC_CMD_ITEM && hhCmd.arg == 1) ? SFX_HEAL : SFX_ACK); }
            }
            if (!quietAck) {
                int el; const char* body = p.flavorMessage;
                if (kcEmojiAt(body, &el) >= 0) { const char* rest = body + el; while (*rest == ' ') rest++; hhAddLog(HHC_GOOD, "%.*s %s: %s", el, body, b.name, rest); }
                else hhAddLog(HHC_GOOD, "%s: %s", b.name, body);
            }
            if (strstr(p.flavorMessage, "Loved")) b.happyUntil = millis() + 3000;
            if (strstr(p.flavorMessage, "No speaker")) b.hasMusic = false;
        } else if (p.flavorMessage[0]) {
            int el; const char* body = p.flavorMessage;
            if (kcEmojiAt(body, &el) >= 0) {             // "🎮 text" -> "🎮 Name: text"
                const char* rest = body + el; while (*rest == ' ') rest++;
                hhAddLog(isPartner ? HHC_MINE : HHC_DIM, "%.*s %s: %s", el, body, b.name, rest);
            } else hhAddLog(isPartner ? HHC_MINE : HHC_DIM, "%s: %s", b.name, body);
            if (isPartner && strstr(p.flavorMessage, "Victory")) b.happyUntil = millis() + 3000;
        }
        hhApplyHp(b, p.remainingHP, p.maxHP);
        break; }
    }
}

// ---- owner commands ----
bool hhSendCommand(uint8_t cmd, uint8_t arg, const char* label, bool quiet = false) {
    if (hhPartner < 0 || !hhBuddies[hhPartner].used) { if (!quiet) hhSetToast("❓ No buddy linked yet", HHC_WARN); return false; }
    hhCmd.active = true; hhCmd.cmd = cmd; hhCmd.arg = arg; hhCmd.seq = hhCmdSeq++;
    hhCmd.tries = 0; hhCmd.nextSend = 0;
    strlcpy(hhCmd.label, label, sizeof(hhCmd.label));
    hhCmd.quiet = quiet;
    if (quiet) return true;
    hhSfx(SFX_SEND);
    char t[48]; snprintf(t, sizeof(t), "🎮 %s > %s", label, hhBuddies[hhPartner].name);
    hhSetToast(t, HHC_INFO, 1500);
    hhAddLog(HHC_INFO, "🎮 You: %s", label);
    return true;
}

void hhModelTick() {
    unsigned long now = millis();
    // forget silent buddies
    for (int i = 0; i < HH_MAX_BUDDIES; i++) {
        HHBuddy& b = hhBuddies[i];
        if (b.used && !b.lost && now - b.lastSeen > HH_BUDDY_TIMEOUT_MS) {
            hhAddLog(HHC_DIM, "💤 %s out of range", b.name);
            if (i == hhPartner) { b.lost = true; b.inCombat = false; hhSetToast("⚠ Buddy signal lost", HHC_WARN, 3000); }
            else b.used = false;          // keep the partner slot (stats stay on screen, greyed)
        }
    }
    // battle ends a while after the last hit
    if (hhBattle.active && now - hhBattle.lastHit > (hhBattle.resultShown ? 5000UL : (unsigned long)HH_BATTLE_LINGER_MS)) {
        if (!(hhPartner >= 0 && hhBuddies[hhPartner].inCombat) || hhBattle.resultShown) hhBattle.active = false;
    }
    // manual-battle turns that stopped repeating are over
    if (hhMyTurn.active && now - hhMyTurn.recvAt > 4000) hhMyTurn.active = false;
    if (hhRivalTurn.active && now - hhRivalTurn.recvAt > 4000) hhRivalTurn.active = false;
    // "I'm here" to our buddy: in MANUAL control it only waits for a handheld that's near
    static unsigned long nextHello = 0;
    if (now >= nextHello && hhPartnerOnline() && hhSendRaw) {
        nextHello = now + 4000;
        CommandPacket c; memset(&c, 0, sizeof(c));
        c.packetType = KC_PKT_COMMAND; c.cmd = KC_CMD_HELLO;
        strlcpy(c.targetID, hhBuddies[hhPartner].id, sizeof(c.targetID)); strlcpy(c.ownerID, HH_OWNER, sizeof(c.ownerID));
        hhSendRaw((const uint8_t*)&c, sizeof(c));
    }
    // command retries
    if (hhCmd.active && now >= hhCmd.nextSend) {
        if (hhCmd.tries >= HH_CMD_RETRIES) {
            hhCmd.active = false;
            if (!hhCmd.quiet) { hhSfx(SFX_ERR); hhSetToast("❌ No answer - out of range?", HHC_WARN, 3000); hhAddLog(HHC_WARN, "❌ %s: no answer", hhCmd.label); }
        } else if (hhPartner >= 0 && hhSendRaw) {
            CommandPacket c; memset(&c, 0, sizeof(c));
            c.packetType = KC_PKT_COMMAND; c.cmd = hhCmd.cmd; c.arg = hhCmd.arg; c.seq = hhCmd.seq;
            strlcpy(c.targetID, hhBuddies[hhPartner].id, sizeof(c.targetID));
            strlcpy(c.ownerID, HH_OWNER, sizeof(c.ownerID));
            hhSendRaw((const uint8_t*)&c, sizeof(c));
            hhCmd.tries++; hhCmd.sentAt = now; hhCmd.nextSend = now + 1200;
        }
    }
}

int hhBuddyCount() { int n = 0; for (auto& b : hhBuddies) if (b.used && !b.wild) n++; return n; }
bool hhPartnerOnline() { return hhPartner >= 0 && hhBuddies[hhPartner].used && millis() - hhBuddies[hhPartner].lastSeen < HH_BUDDY_TIMEOUT_MS; }

// Seconds into the current song (counts up locally between status packets)
uint32_t hhMusicPos(const HHBuddy& b) {
    if (!b.hasMusic || b.musState == 0) return 0;
    uint32_t p = b.musCur + (b.musState == 1 ? (millis() - b.musAt) / 1000 : 0);
    return b.musDur && p > b.musDur ? b.musDur : p;
}
