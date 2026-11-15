// ========================================================================================
// ARCADE MODULE (FEATURE_ARCADE) :: games/cart5_monster_battle.h
// Cartridge 5: MONSTER BATTLE — scrolling town overworld + turn-based battles.
//   * 28x14-tile town (6 px tiles) with a camera that follows the hero: houses, trees,
//     fences, a pond with moving water, flower beds and tall grass that sways.
//   * Walk into tall grass -> random encounter -> flash/bars transition -> battle.
//   * Walk into a house door -> the house heals Gamma (a Poke-center, basically).
//   * Battles: creatures slide in, animated HP bars, lunge/hit-flash/shake, damage
//     pop-ups, crits, faint animation, victory panel. Moves are Gamma's real 4 moves.
//   * No lives (the owner asked for that): losing a battle ends the run.
// ========================================================================================
#pragma once

#define MB_TILE   6
#define MB_MAP_W  28
#define MB_MAP_H  14
#define MB_VIEW_W 17      // tiles visible across (102 px; the face HUD sits to the right)
#define MB_VIEW_H 9       // tiles visible down   (54 px)

// T tree  ^ roof  H wall  D door  # fence  ~ water  , tall grass  . path  * flowers  ' ' ground
const char MB_MAP[MB_MAP_H][MB_MAP_W + 1] = {
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTT",
    "T ^^^^   ,,,,,,,,,   ^^^^ TT",
    "T HHDH * ,,,,,,,,,*  HDHH  T",
    "T  ..    ,,,,,,,,,     .. ,T",
    "T  ......................,,T",
    "T #####.##### ~~~~~ .  ,,,,T",
    "T ,,,,,.,,,,  ~~~~~ .  ,,,,T",
    "T ,,,,,.,,,, * ~~~  .   * TT",
    "T ,,,,,.......... ....... TT",
    "T  *   .   ^^^^   .  ,,,,  T",
    "T TT   .   HDHH   .  ,,,,,,T",
    "T TT   ......... ..  ,,,,,,T",
    "T    *     ,,,,,,,   ,,,,  T",
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTT"
};

static bool mbSolid(char t) { return t == 'T' || t == '^' || t == 'H' || t == '#' || t == '~'; }

enum PokeMode { MODE_OVERWORLD, MODE_TRANSITION, MODE_BATTLE };
enum MBPhase  { MB_INTRO, MB_CHOOSE, MB_PLAYER_ATTACK, MB_RIVAL_ATTACK, MB_RIVAL_FAINT, MB_VICTORY, MB_DEFEAT };

struct PokeState {
    PokeMode mode;
    MBPhase  phase;
    unsigned long phaseStart;
    int8_t playerX, playerY, facingDir;     // facing: 0 down 1 up 2 left 3 right
    unsigned long lastMoveTime;
    unsigned long transitionStart;
    // battle
    char rivalName[12];
    int16_t rivalHP, rivalMaxHP, rivalShownHP;
    uint8_t rivalLvl, rivalSprite;
    int8_t selectedMove;
    int16_t gammaHP, gammaMaxHP, gammaShownHP;
    int16_t lastDamage; bool lastCrit;
    char combatLog[26];
    uint8_t wins, battles;
    bool animFrame;
    unsigned long lastFrame;
    unsigned long healCooldown;
} poke;

const char* const WILD_NAMES[3]            = { "RAPTOR-X", "WERE-BYTE", "GLITCH-BUG" };
const unsigned char* const WILD_SPRITES[3] = { SPR_RAPTOR, SPR_WEREWOLF, SPR_GLITCHBUG };
const char* const WILD_MOVES[3]            = { "Claw Rend", "Byte Howl", "Bit Swarm" };

// ---------------------------------------------------------------------------------------
// Tile art (6x6, drawn with primitives so it scrolls freely)
// ---------------------------------------------------------------------------------------
static void mbDrawTile(char t, int px, int py, unsigned long now) {
    switch (t) {
        case 'T':   // round tree: canopy + trunk
            u8g2.drawDisc(px + 3, py + 2, 2);
            u8g2.drawPixel(px + 1, py + 3); u8g2.drawPixel(px + 5, py + 3);
            u8g2.drawVLine(px + 3, py + 4, 2);
            break;
        case '^':   // roof shingles
            u8g2.drawHLine(px, py + 1, 6); u8g2.drawHLine(px, py + 4, 6);
            u8g2.drawPixel(px + ((py / 6) % 2 ? 1 : 4), py + 2); u8g2.drawPixel(px + ((py / 6) % 2 ? 4 : 1), py + 5);
            break;
        case 'H':   // wall with window
            u8g2.drawFrame(px, py, 6, 6); u8g2.drawBox(px + 2, py + 2, 2, 2);
            break;
        case 'D':   // door
            u8g2.drawFrame(px, py, 6, 6); u8g2.drawBox(px + 1, py + 1, 4, 5);
            u8g2.setDrawColor(0); u8g2.drawPixel(px + 3, py + 3); u8g2.setDrawColor(1);
            break;
        case '#':   // fence
            u8g2.drawHLine(px, py + 2, 6); u8g2.drawHLine(px, py + 4, 6);
            u8g2.drawVLine(px + 1, py + 1, 5); u8g2.drawVLine(px + 4, py + 1, 5);
            break;
        case '~': { // water: ripples drift
            int o = (now / 300) % 3;
            u8g2.drawPixel(px + o, py + 1);     u8g2.drawPixel(px + o + 1, py + 1);
            u8g2.drawPixel(px + 3 - o + 1, py + 4); u8g2.drawPixel(px + 3 - o + 2, py + 4);
            break; }
        case ',': { // tall grass: tufts that sway
            int s = ((now / 400) + px / 6 + py / 6) % 2;
            u8g2.drawPixel(px + 1 + s, py + 1); u8g2.drawPixel(px + 0 + s, py + 2); u8g2.drawPixel(px + 2 + s, py + 2);
            u8g2.drawPixel(px + 4 - s, py + 3); u8g2.drawPixel(px + 3 - s, py + 4); u8g2.drawPixel(px + 5 - s, py + 4);
            break; }
        case '*':   // flowers
            u8g2.drawPixel(px + 1, py + 1); u8g2.drawPixel(px + 0, py + 2); u8g2.drawPixel(px + 2, py + 2); u8g2.drawPixel(px + 1, py + 3);
            u8g2.drawPixel(px + 4, py + 3); u8g2.drawPixel(px + 4, py + 5);
            break;
        case '.':   // path pebbles
            if (((px + py) / 6) % 2) u8g2.drawPixel(px + 2, py + 3); else u8g2.drawPixel(px + 4, py + 1);
            break;
        default: break;
    }
}

// ---------------------------------------------------------------------------------------
// Battle setup / helpers
// ---------------------------------------------------------------------------------------
static void mbSetPhase(MBPhase p) { poke.phase = p; poke.phaseStart = millis(); }

void startWildBattle() {
    poke.mode = MODE_TRANSITION;
    poke.transitionStart = millis();
    int r = random(0, 3);
    poke.rivalSprite = r;
    strlcpy(poke.rivalName, WILD_NAMES[r], sizeof(poke.rivalName));
    poke.rivalLvl = random(3, 7) + poke.wins / 2;          // wilds toughen as you win
    poke.rivalMaxHP = 35 + (poke.rivalLvl * 8);
    poke.rivalHP = poke.rivalMaxHP; poke.rivalShownHP = poke.rivalMaxHP;
    poke.selectedMove = 0;
    poke.battles++;
    snprintf(poke.combatLog, sizeof(poke.combatLog), "A wild %s!", poke.rivalName);
    setMiniFaceReaction(EYE_DEVIOUS_GRIN, 1500);
    triggerBuzzerChirp(880, 60);
    executeCoinVibration(80);
}

static int mbPlayerDamage(int moveIdx, bool& crit) {
    int pow = movePool[moveIdx].basePower;
    if (pow <= 0) pow = 20;                                  // heal-type slots still bonk a little
    int dmg = (int)((myPet.attack + pow / 2) * 0.5f) + random(-3, 4);   // 2-4 hits per wild
    crit = random(0, 100) < 12;
    if (crit) dmg = dmg * 3 / 2;
    return max(1, dmg);
}

static void mbShortName(const char* in, char* out, size_t n) {   // "Invader_Drop" -> "INVADER"
    size_t j = 0;
    for (size_t i = 0; in[i] && j < n - 1 && j < 7; i++) {
        char c = in[i]; if (c == '_') break;
        out[j++] = (c >= 'a' && c <= 'z') ? c - 32 : c;
    }
    out[j] = 0;
    if (j == 0) strlcpy(out, "BONK", n);
}

void initPokemonGame() {
    resetArcadeRun();
    poke.mode = MODE_OVERWORLD;
    poke.gammaMaxHP = max((int16_t)60, (int16_t)myPet.maxHP);
    poke.gammaHP = poke.gammaMaxHP; poke.gammaShownHP = poke.gammaHP;
    poke.wins = 0; poke.battles = 0;
    poke.playerX = 4; poke.playerY = 4; poke.facingDir = 0;
    poke.lastMoveTime = millis(); poke.healCooldown = 0;
    currentStreak = 0; consecutiveDamage = 0;
    miniFaceExpr = faceResolve(PROFILE_HOME_EXPR);
    arcadeStartIntro("MONSTER BATTLE", "Find foes in the tall grass");
}

// ---------------------------------------------------------------------------------------
// Overworld
// ---------------------------------------------------------------------------------------
static void mbOverworld(bool isAttract, unsigned long now) {
    int8_t dx = 0, dy = 0;
    if (isAttract) {
        if (now - poke.lastMoveTime > 280) {
            // wander, preferring to keep going the same way and drifting toward grass
            int r = random(0, 10);
            int dir = (r < 6) ? poke.facingDir : random(0, 4);
            dx = (dir == 2) ? -1 : (dir == 3) ? 1 : 0;
            dy = (dir == 0) ? 1 : (dir == 1) ? -1 : 0;
            char t = MB_MAP[poke.playerY + dy][poke.playerX + dx];
            if (mbSolid(t)) { dir = random(0, 4); dx = (dir == 2) ? -1 : (dir == 3) ? 1 : 0; dy = (dir == 0) ? 1 : (dir == 1) ? -1 : 0; }
            poke.facingDir = dir;
            poke.lastMoveTime = now;
        }
    } else if (now - poke.lastMoveTime > 150) {
        if      (digitalRead(PIN_PAD_DOWN)  == LOW) { dy = 1;  poke.facingDir = 0; }
        else if (digitalRead(PIN_PAD_UP)    == LOW) { dy = -1; poke.facingDir = 1; }
        else if (digitalRead(PIN_PAD_LEFT)  == LOW) { dx = -1; poke.facingDir = 2; }
        else if (digitalRead(PIN_PAD_RIGHT) == LOW) { dx = 1;  poke.facingDir = 3; }
        if (dx || dy) poke.lastMoveTime = now;
    }

    if (dx || dy) {
        int nx = poke.playerX + dx, ny = poke.playerY + dy;
        char t = MB_MAP[ny][nx];
        if (!mbSolid(t)) {
            poke.playerX = nx; poke.playerY = ny;
            triggerBuzzerChirp((t == ',') ? 420 : 210 + random(0, 40), 6);
            if (t == 'D' && now > poke.healCooldown) {                     // house = heal
                poke.healCooldown = now + 8000;
                poke.gammaHP = poke.gammaMaxHP;
                arcadeBanner("HEALED UP!", 1300);
                triggerBuzzerChirp(1568, 80);
                if (!isAttract) uiSay("Patched. Don't waste it.", 3000);
                poke.playerY += 1;                                       // step back out
            } else if (t == ',') {
                if (random(0, 100) < 18) { startWildBattle(); return; }
                if (!isAttract && now > speechBubbleEndTime && random(0, 10) == 0) uiSay("Watch the grass...", 2600);
            }
        } else {
            triggerBuzzerChirp(120, 8);
        }
    }

    // Camera follows the hero, clamped to the map
    int camX = constrain(poke.playerX - MB_VIEW_W / 2, 0, MB_MAP_W - MB_VIEW_W);
    int camY = constrain(poke.playerY - MB_VIEW_H / 2, 0, MB_MAP_H - MB_VIEW_H);

    u8g2.clearBuffer();
    for (int ty = 0; ty < MB_VIEW_H; ty++)
        for (int tx = 0; tx < MB_VIEW_W; tx++)
            mbDrawTile(MB_MAP[camY + ty][camX + tx], tx * MB_TILE, ty * MB_TILE, now);

    // Hero (blank backing so he reads over grass)
    int hx = (poke.playerX - camX) * MB_TILE, hy = (poke.playerY - camY) * MB_TILE;
    bool walking = (now - poke.lastMoveTime < 200);
    u8g2.setDrawColor(0); u8g2.drawBox(hx, hy - 1, 6, 7); u8g2.setDrawColor(1);
    u8g2.drawXBMP(hx, hy - 1, SPR_COMMANDO_1_W, SPR_COMMANDO_1_H, (walking && poke.animFrame) ? SPR_COMMANDO_2 : SPR_COMMANDO_1);
    if (MB_MAP[poke.playerY][poke.playerX] == ',') {               // grass covers his feet
        u8g2.drawPixel(hx + 0, hy + 5); u8g2.drawPixel(hx + 2, hy + 4); u8g2.drawPixel(hx + 4, hy + 5);
    }

    // Right-hand panel under the face: wins + HP
    u8g2.setDrawColor(0); u8g2.drawBox(103, 14, 25, 41); u8g2.setDrawColor(1);
    u8g2.drawVLine(103, 14, 41);
    u8g2.setFont(u8g2_font_4x6_tr);
    char buf[8];
    u8g2.drawStr(106, 21, "WIN");
    snprintf(buf, sizeof(buf), "%u", poke.wins); u8g2.drawStr(106, 28, buf);
    u8g2.drawStr(106, 37, "HP");
    u8g2.drawFrame(106, 39, 20, 4);
    int bar = (poke.gammaHP * 18) / max((int16_t)1, poke.gammaMaxHP);
    if (bar > 0) u8g2.drawBox(107, 40, bar, 2);
    snprintf(buf, sizeof(buf), "%d", poke.gammaHP); u8g2.drawStr(106, 50, buf);

    drawMiniFaceHUD((poke.playerX - camX > MB_VIEW_W / 2) ? 1 : -1, (poke.playerY - camY > MB_VIEW_H / 2) ? 1 : -1);
    arcadeDrawBanner();
    drawGameBottomHUD(isAttract ? "* DEMO OVERWORLD *" : "EXPLORE - TALL GRASS!");
    u8g2.sendBuffer();
}

// Classic encounter transition: screen flashes, then black bars close in from both sides
static void mbTransition(unsigned long now) {
    unsigned long t = now - poke.transitionStart;
    u8g2.clearBuffer();
    if (t < 450) {
        if ((t / 75) % 2 == 0) u8g2.drawBox(0, 0, 128, 64);
        u8g2.setDrawColor((t / 75) % 2 == 0 ? 0 : 1);
        u8g2.setFont(u8g2_font_6x10_tr); u8g2.drawStr(46, 36, "!!");
        u8g2.setDrawColor(1);
    } else {
        int w = min(64, (int)((t - 450) / 6));
        for (int y = 0; y < 64; y += 8) {
            int off = (y / 8) % 2 ? 8 : 0;
            u8g2.drawBox(0, y, w + off, 4);
            u8g2.drawBox(128 - w - off, y + 4, w + off, 4);
        }
    }
    u8g2.sendBuffer();
    if (t > 900) {
        poke.mode = MODE_BATTLE;
        mbSetPhase(MB_INTRO);
        triggerBuzzerChirp(660, 50);
    }
}

// ---------------------------------------------------------------------------------------
// Battle
// ---------------------------------------------------------------------------------------
static void mbBattle(bool isAttract, unsigned long now) {
    unsigned long pt = now - poke.phaseStart;
    static unsigned long lastNav = 0;

    switch (poke.phase) {
        case MB_INTRO:
            if (pt > 1300) { mbSetPhase(MB_CHOOSE); strlcpy(poke.combatLog, "What will you do?", sizeof(poke.combatLog)); }
            break;

        case MB_CHOOSE: {
            bool fire = false;
            if (isAttract) {
                if (pt > 900) { poke.selectedMove = random(0, 4); fire = true; }
                else if (pt > 300 && (pt / 150) % 2 == 0) poke.selectedMove = (pt / 300) % 4;   // "browsing"
            } else if (now - lastNav > 160) {
                if (digitalRead(PIN_PAD_UP) == LOW && poke.selectedMove >= 2)          { poke.selectedMove -= 2; lastNav = now; triggerBuzzerChirp(1000, 10); }
                if (digitalRead(PIN_PAD_DOWN) == LOW && poke.selectedMove < 2)         { poke.selectedMove += 2; lastNav = now; triggerBuzzerChirp(1000, 10); }
                if (digitalRead(PIN_PAD_LEFT) == LOW && (poke.selectedMove % 2 == 1))  { poke.selectedMove -= 1; lastNav = now; triggerBuzzerChirp(1000, 10); }
                if (digitalRead(PIN_PAD_RIGHT) == LOW && (poke.selectedMove % 2 == 0)) { poke.selectedMove += 1; lastNav = now; triggerBuzzerChirp(1000, 10); }
                if (digitalRead(PIN_BTN_A) == LOW) { lastNav = now; fire = true; }
                if (digitalRead(PIN_BTN_B) == LOW && pt > 500) {                     // run away
                    lastNav = now; poke.mode = MODE_OVERWORLD;
                    uiSay("Tactical retreat!", 2500); triggerBuzzerChirp(600, 40);
                    return;
                }
            }
            if (fire) {
                bool crit;
                poke.lastDamage = mbPlayerDamage(poke.selectedMove, crit); poke.lastCrit = crit;
                poke.rivalHP = max(0, poke.rivalHP - poke.lastDamage);
                snprintf(poke.combatLog, sizeof(poke.combatLog), PROFILE_SHORT_NAME " used %s!", movePool[poke.selectedMove].name);
                for (char* c = poke.combatLog; *c; c++) if (*c == '_') *c = ' ';
                triggerBuzzerChirp(1400, 30);
                mbSetPhase(MB_PLAYER_ATTACK);
            }
            break;
        }

        case MB_PLAYER_ATTACK:
            if (pt == 0 || (pt > 250 && pt < 310)) { }                               // timing marks below
            if (pt > 250 && pt < 320) {
                triggerBuzzerChirp(poke.lastCrit ? 2200 : 1600, 40); executeCoinPulse(25);
                arcadeBurst(88, 14, poke.lastCrit ? 12 : 7, 1.4f);
                char pop[8]; snprintf(pop, sizeof(pop), "-%d", poke.lastDamage); arcadePopup(88, 6, pop);
                if (poke.lastCrit) { arcadeShake(250); if (!isAttract) uiSay("CRIT. Obviously.", 2400); }
            }
            if (pt > 1300) {
                if (poke.rivalHP <= 0) { snprintf(poke.combatLog, sizeof(poke.combatLog), "%s fainted!", poke.rivalName); mbSetPhase(MB_RIVAL_FAINT); }
                else {
                    int rivalDmg = random(6, 14) + poke.rivalLvl / 2;
                    poke.lastDamage = rivalDmg; poke.lastCrit = false;
                    poke.gammaHP = max(0, poke.gammaHP - rivalDmg);
                    snprintf(poke.combatLog, sizeof(poke.combatLog), "%s: %s!", poke.rivalName, WILD_MOVES[poke.rivalSprite]);
                    mbSetPhase(MB_RIVAL_ATTACK);
                }
            }
            break;

        case MB_RIVAL_ATTACK:
            if (pt > 250 && pt < 320) {
                triggerBuzzerChirp(220, 60); executeCoinPulse(40); arcadeShake(220);
                arcadeBurst(20, 32, 6, 1.2f);
                char pop[8]; snprintf(pop, sizeof(pop), "-%d", poke.lastDamage); arcadePopup(30, 24, pop);
            }
            if (pt > 1300) {
                if (poke.gammaHP <= 0) {
                    snprintf(poke.combatLog, sizeof(poke.combatLog), PROFILE_SHORT_NAME " is down!");
                    mbSetPhase(MB_DEFEAT);
                } else {
                    if (!isAttract) recordBadPlay();
                    strlcpy(poke.combatLog, "What will you do?", sizeof(poke.combatLog));
                    mbSetPhase(MB_CHOOSE);
                }
            }
            break;

        case MB_RIVAL_FAINT:
            if (pt > 1100) {
                uint16_t pts = 60 + poke.rivalLvl * 10;
                activeSessionScore += pts; poke.wins++;
                poke.gammaHP = min(poke.gammaMaxHP, (int16_t)(poke.gammaHP + poke.gammaMaxHP / 5));   // small post-win heal
                if (!isAttract) { recordGoodPlay(3); uiSay("Target deleted!", 3200); }
                triggerBuzzerChirp(1318, 120);
                mbSetPhase(MB_VICTORY);
            }
            break;

        case MB_VICTORY:
            if (pt > 1800) { poke.mode = MODE_OVERWORLD; poke.lastMoveTime = now; }
            break;

        case MB_DEFEAT:
            if (pt > 1800) {
                if (isAttract) { initPokemonGame(); arcadeIntroUntil = 0; return; }   // demo just starts over
                triggerLossSequence();
                evaluatePlaySessionScore(activeSessionScore);
                return;
            }
            break;
    }

    // Animate HP bars toward their real values
    if (poke.rivalShownHP > poke.rivalHP) poke.rivalShownHP = max((int)poke.rivalHP, poke.rivalShownHP - 2);
    if (poke.gammaShownHP > poke.gammaHP) poke.gammaShownHP = max((int)poke.gammaHP, poke.gammaShownHP - 2);
    if (poke.gammaShownHP < poke.gammaHP) poke.gammaShownHP = poke.gammaHP;

    // ---------------- draw ----------------
    int sx = arcadeShakeX(), sy = arcadeShakeY();
    u8g2.clearBuffer();

    // Slide-in during the intro
    int slide = (poke.phase == MB_INTRO) ? max(0, 60 - (int)(pt / 18)) : 0;

    // Rival: platform + sprite (hit-flash when struck, sinks + blinks when fainting)
    int rx = 78 + slide + sx, ry = 2 + sy + (poke.animFrame ? 0 : 1);
    u8g2.drawEllipse(86 + slide, 20, 14, 2, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
    bool rivalVisible = true;
    if (poke.phase == MB_PLAYER_ATTACK && pt > 250 && pt < 700) rivalVisible = ((pt / 70) % 2) == 0;
    if (poke.phase == MB_RIVAL_FAINT) { ry += min(16, (int)(pt / 60)); rivalVisible = ((pt / 90) % 2) == 0; }
    if (poke.phase == MB_RIVAL_ATTACK && pt < 250) rx -= (int)(pt / 25);   // lunge
    if (poke.phase == MB_VICTORY) rivalVisible = false;
    if (rivalVisible) {
        u8g2.setClipWindow(60, 0, 105, 21);
        u8g2.drawXBMP(rx, ry, SPR_RAPTOR_W, SPR_RAPTOR_H, WILD_SPRITES[poke.rivalSprite]);
        u8g2.setMaxClipWindow();
    }

    // Rival plate (top-left)
    u8g2.setFont(u8g2_font_4x6_tr);
    u8g2.drawRFrame(0 + sx, 0, 58, 13, 2);
    u8g2.drawStr(3, 6, poke.rivalName);
    char lv[8]; snprintf(lv, sizeof(lv), "L%d", poke.rivalLvl); u8g2.drawStr(46, 6, lv);
    u8g2.drawFrame(3, 8, 52, 3);
    int rBar = (poke.rivalShownHP * 50) / max((int16_t)1, poke.rivalMaxHP);
    if (rBar > 0) u8g2.drawHLine(4, 9, rBar);

    // Gamma: platform + back sprite (lunges when attacking, flashes when hit)
    int gx = 12 - slide / 2, gy = 22 + (poke.animFrame ? 1 : 0);
    if (poke.phase == MB_PLAYER_ATTACK && pt < 250) gx += (int)(pt / 25);
    bool gammaVisible = !(poke.phase == MB_RIVAL_ATTACK && pt > 250 && pt < 700 && ((pt / 70) % 2));
    if (poke.phase == MB_DEFEAT) { gy += min(12, (int)(pt / 80)); gammaVisible = ((pt / 90) % 2) == 0; }
    u8g2.drawEllipse(20, 40, 15, 2, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
    if (gammaVisible) {
        u8g2.setClipWindow(0, 14, 50, 41);
        u8g2.drawXBMP(gx + sx, gy + sy, SPR_GAMMA_W, SPR_GAMMA_H, SPR_GAMMA);
        u8g2.setMaxClipWindow();
    }

    // Gamma plate (right, under the face HUD)
    u8g2.drawRFrame(52, 24, 54, 16, 2);
    u8g2.drawStr(55, 30, PROFILE_SHORT_NAME);
    char hp[12]; snprintf(hp, sizeof(hp), "%d/%d", poke.gammaShownHP, poke.gammaMaxHP);
    u8g2.drawStr(103 - u8g2.getStrWidth(hp), 30, hp);
    u8g2.drawFrame(55, 33, 48, 3);
    int gBar = (poke.gammaShownHP * 46) / max((int16_t)1, poke.gammaMaxHP);
    if (gBar > 0) u8g2.drawHLine(56, 34, gBar);
    if (poke.gammaShownHP * 4 < poke.gammaMaxHP && (now / 250) % 2) u8g2.drawStr(55, 22, "LOW HP!");

    // Command box
    u8g2.setDrawColor(0); u8g2.drawBox(0, 42, 106, 14); u8g2.setDrawColor(1);
    u8g2.drawRFrame(0, 42, 106, 14, 2);
    if (poke.phase == MB_CHOOSE) {
        for (int i = 0; i < 4; i++) {
            char nm[8]; mbShortName(movePool[i].name, nm, sizeof(nm));
            int mx = (i % 2 == 0) ? 8 : 58, my = (i < 2) ? 48 : 54;
            if (i == poke.selectedMove) {
                u8g2.drawBox(mx - 3, my - 5, 46, 6);
                u8g2.setDrawColor(0); u8g2.drawStr(mx, my, nm); u8g2.setDrawColor(1);
            } else u8g2.drawStr(mx, my, nm);
        }
    } else if (poke.phase == MB_VICTORY) {
        char v[26]; snprintf(v, sizeof(v), "WIN! +%u PTS", (unsigned)(60 + poke.rivalLvl * 10));
        u8g2.drawStr(4, 51, v);
    } else {
        // typewriter effect for the log line
        int n = min((int)strlen(poke.combatLog), (int)(pt / 25) + 1);
        char tmp[26]; strlcpy(tmp, poke.combatLog, min((size_t)n + 1, sizeof(tmp)));
        u8g2.drawStr(4, 51, tmp);
    }

    drawMiniFaceHUD(1, -1);
    arcadeFxUpdateDraw();
    char strip[24]; snprintf(strip, sizeof(strip), "WINS %u  SCORE %u", poke.wins, (unsigned)activeSessionScore);
    drawGameBottomHUD(isAttract ? "* DEMO BATTLE *" : strip);
    u8g2.sendBuffer();
}

void updatePokemonGame(bool isAttract) {
    if (!arcadeFrameReady(poke.lastFrame)) return;
    unsigned long now = millis();
    poke.animFrame = ((now / 300) % 2) != 0;
    if (!isAttract && arcadeIntroActive()) { arcadeDrawIntro(); return; }
    checkPeriodicChatter(now);
    if (poke.mode == MODE_OVERWORLD)        mbOverworld(isAttract, now);
    else if (poke.mode == MODE_TRANSITION)  mbTransition(now);
    else                                    mbBattle(isAttract, now);
}
