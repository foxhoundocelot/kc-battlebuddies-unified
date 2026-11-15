// ========================================================================================
// ARCADE MODULE (FEATURE_ARCADE) :: games/arcade_common.h
// Shared cartridge helpers: 3-life system, score/lives status strip, frame-rate cap,
// and Gamma's randomized passive-aggressive commentary pools.
// ========================================================================================
#pragma once
#include "sprites.h"

// ---- Frame cap (ST7920 passive LCD ghosts badly above ~18 fps) ----
#define ARCADE_FRAME_MS 55
bool arcadeFrameReady(unsigned long &lastFrame) {
    unsigned long now = millis();
    if (now - lastFrame < ARCADE_FRAME_MS) return false;
    lastFrame = now;
    return true;
}

// ---- Lives ----
#define ARCADE_START_LIVES 3
uint8_t arcadeLives = ARCADE_START_LIVES;
unsigned long arcadeInvulnUntil = 0;   // brief grace period after respawn

void arcadeFxReset();
void resetArcadeRun() {
    arcadeFxReset();
    arcadeLives = ARCADE_START_LIVES;
    arcadeInvulnUntil = 0;
}

bool arcadeInvulnerable() { return millis() < arcadeInvulnUntil; }

// Call when the player gets hit. Returns true if that was the last life (game over).
// In attract/demo mode lives never run out.
bool arcadeLoseLife(bool isAttract) {
    if (arcadeInvulnerable()) return false;
    executeCoinPulse(90);
    triggerBuzzerChirp(180, 120);
    if (isAttract) { setMiniFaceReaction(EYE_DEVIOUS_GRIN, 800); arcadeInvulnUntil = millis() + 1200; return false; }

    if (arcadeLives > 0) arcadeLives--;
    if (arcadeLives == 0) {
        setMiniFaceReaction(EYE_DISAPPOINTED, 2500);
        uiSay(QUIP(QUIPS_GAME_OVER), 4500);
        sfx_death_cry();
        return true;
    }
    recordBadPlay();
    setMiniFaceReaction(EYE_SHOCK, 900);
    uiSay(QUIP(QUIPS_LIFE_LOST), 3600);
    arcadeInvulnUntil = millis() + 1500;
    return false;
}

// Score + hearts strip. Draws on a black backing so it stays readable over any game.
void drawArcadeStatus(int x, int y, bool showLives = true) {
    char buf[12];
    snprintf(buf, sizeof(buf), "%05u", (unsigned)activeSessionScore);
    u8g2.setFont(u8g2_font_4x6_tr);
    int w = u8g2.getStrWidth(buf) + (showLives ? 3 + ARCADE_START_LIVES * 6 : 0) + 2;
    u8g2.setDrawColor(0); u8g2.drawBox(x, y, w, 7); u8g2.setDrawColor(1);
    u8g2.drawStr(x + 1, y + 6, buf);
    if (!showLives) return;
    int hx = x + 1 + u8g2.getStrWidth(buf) + 3;
    for (uint8_t i = 0; i < ARCADE_START_LIVES; i++) {
        if (i < arcadeLives) u8g2.drawXBMP(hx + i * 6, y + 1, SPR_HEART_W, SPR_HEART_H, SPR_HEART);
        else u8g2.drawFrame(hx + i * 6 + 1, y + 2, 3, 3);
    }
}

// Blink the player sprite during the post-hit grace period.
bool arcadeShowPlayer() { return !arcadeInvulnerable() || ((millis() / 120) % 2 == 0); }

// ========================================================================================
// POLISH KIT — shared effects every cartridge can use
//   Particles ........ arcadeBurst(x, y, count, speed)      (explosions, sparks, pickups)
//   Score pop-ups .... arcadePopup(x, y, "+50")             (floating text that rises/fades)
//   Screen shake ..... arcadeShake(ms) + arcadeShakeX()/Y()  (add to your draw offsets)
//   Title card ....... arcadeStartIntro("TITLE", "subtitle") then
//                      `if (arcadeIntroActive()) { arcadeDrawIntro(); return; }`
//   Banner ........... arcadeBanner("WAVE 2", 1200)  + arcadeDrawBanner() each frame
//   Dither ........... arcadeDither(x, y, w, h, level 0..4)  (0 = empty, 4 = solid)
//   Call arcadeFxUpdateDraw() once per frame AFTER drawing the playfield.
// ========================================================================================
struct ArcadeParticle { float x, y, vx, vy; uint8_t life; };
#define ARCADE_MAX_PARTICLES 28
ArcadeParticle arcadeParts[ARCADE_MAX_PARTICLES];

struct ArcadePopup { int16_t x, y; uint8_t life; char text[8]; };
#define ARCADE_MAX_POPUPS 4
ArcadePopup arcadePops[ARCADE_MAX_POPUPS];

unsigned long arcadeShakeUntil = 0;
unsigned long arcadeIntroUntil = 0;
const char* arcadeIntroTitle = "";
const char* arcadeIntroSub = "";
char arcadeBannerText[20] = "";
unsigned long arcadeBannerUntil = 0;

void arcadeFxReset() {
    for (auto& p : arcadeParts) p.life = 0;
    for (auto& p : arcadePops) p.life = 0;
    arcadeShakeUntil = 0; arcadeBannerUntil = 0;
}

void arcadeBurst(int x, int y, uint8_t count, float speed = 1.6f) {
    for (uint8_t n = 0; n < count; n++) {
        for (auto& p : arcadeParts) {
            if (p.life) continue;
            float a = (float)random(0, 628) / 100.0f;
            float s = speed * (0.4f + (float)random(0, 60) / 100.0f);
            p.x = x; p.y = y; p.vx = cosf(a) * s; p.vy = sinf(a) * s; p.life = random(5, 11);
            break;
        }
    }
}

void arcadePopup(int x, int y, const char* text) {
    for (auto& p : arcadePops) {
        if (p.life) continue;
        p.x = x; p.y = y; p.life = 14; strlcpy(p.text, text, sizeof(p.text));
        return;
    }
}

void arcadeShake(uint16_t ms) { arcadeShakeUntil = millis() + ms; }
int arcadeShakeX() { return millis() < arcadeShakeUntil ? (int)random(-1, 2) : 0; }
int arcadeShakeY() { return millis() < arcadeShakeUntil ? (int)random(-1, 2) : 0; }

// 4x4 ordered-dither fill: level 0 (empty) .. 4 (solid)
void arcadeDither(int x, int y, int w, int h, uint8_t level) {
    if (level == 0) return;
    if (level >= 4) { u8g2.drawBox(x, y, w, h); return; }
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
        int px = x + i, py = y + j;
        bool on = (level == 1) ? ((px % 4 == 0) && (py % 4 == 0)) :
                  (level == 2) ? (((px + py) & 1) == 0 && (py & 1) == 0) :
                                 (((px + py) & 1) == 0);
        if (on) u8g2.drawPixel(px, py);
    }
}

void arcadeStartIntro(const char* title, const char* sub, uint16_t ms = 1400) {
    arcadeIntroTitle = title; arcadeIntroSub = sub; arcadeIntroUntil = millis() + ms;
    triggerBuzzerChirp(1568, 40);
}
bool arcadeIntroActive() { return millis() < arcadeIntroUntil; }

// Title card: scanline wipe-in, framed title, blinking "GET READY"
void arcadeDrawIntro() {
    unsigned long left = arcadeIntroUntil - millis();
    u8g2.clearBuffer();
    for (int y = 0; y < 64; y += 4) u8g2.drawHLine(0, y + (int)((millis() / 60) % 4), 128);   // moving scanlines
    u8g2.setDrawColor(0); u8g2.drawRBox(10, 12, 108, 34, 3); u8g2.setDrawColor(1);
    u8g2.drawRFrame(10, 12, 108, 34, 3); u8g2.drawRFrame(12, 14, 104, 30, 2);
    u8g2.setFont(u8g2_font_6x10_tr);
    int tw = u8g2.getStrWidth(arcadeIntroTitle);
    u8g2.drawStr(64 - tw / 2, 28, arcadeIntroTitle);
    u8g2.setFont(u8g2_font_4x6_tr);
    int sw = u8g2.getStrWidth(arcadeIntroSub);
    u8g2.drawStr(64 - sw / 2, 38, arcadeIntroSub);
    if ((left / 200) % 2 == 0) {
        u8g2.setDrawColor(0); u8g2.drawBox(40, 50, 48, 9); u8g2.setDrawColor(1);
        u8g2.drawStr(46, 57, "GET READY");
    }
    u8g2.sendBuffer();
}

void arcadeBanner(const char* text, uint16_t ms = 1200) {
    strlcpy(arcadeBannerText, text, sizeof(arcadeBannerText)); arcadeBannerUntil = millis() + ms;
}
void arcadeDrawBanner() {
    if (millis() >= arcadeBannerUntil) return;
    u8g2.setFont(u8g2_font_6x10_tr);
    int w = u8g2.getStrWidth(arcadeBannerText) + 12;
    int x = 54 - w / 2, y = 24;
    u8g2.setDrawColor(0); u8g2.drawBox(x, y, w, 14); u8g2.setDrawColor(1);
    u8g2.drawFrame(x, y, w, 14); u8g2.drawHLine(x + 2, y + 2, w - 4); u8g2.drawHLine(x + 2, y + 11, w - 4);
    u8g2.drawStr(x + 6, y + 10, arcadeBannerText);
}

// Draw + advance particles and pop-ups (call once per frame, after the playfield)
void arcadeFxUpdateDraw() {
    for (auto& p : arcadeParts) {
        if (!p.life) continue;
        u8g2.drawPixel((int)p.x, (int)p.y);
        if (p.life > 6) u8g2.drawPixel((int)p.x + 1, (int)p.y);
        p.x += p.vx; p.y += p.vy; p.vy += 0.08f; p.life--;
    }
    u8g2.setFont(u8g2_font_4x6_tr);
    for (auto& p : arcadePops) {
        if (!p.life) continue;
        int w = u8g2.getStrWidth(p.text);
        u8g2.setDrawColor(0); u8g2.drawBox(p.x - w / 2 - 1, p.y - 6, w + 2, 7); u8g2.setDrawColor(1);
        if (p.life > 3 || (p.life & 1)) u8g2.drawStr(p.x - w / 2, p.y, p.text);
        if (p.life % 2 == 0) p.y--;
        p.life--;
    }
    arcadeDrawBanner();
}
