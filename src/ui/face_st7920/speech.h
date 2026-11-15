// ========================================================================================
// FACE MODULE (ST7920 handheld) :: ui/face_st7920/speech.h
// Speech bubbles, bottom HUD ticker, good/bad play judging.
// ========================================================================================
#pragma once

unsigned long speechStartTime = 0;

void uiSay(const char* text, uint16_t durationMs) {
    kcEmojiStrip(text, currentSpeech, sizeof(currentSpeech));   // the 4x6 font has no emojis
    speechStartTime = millis();
    speechBubbleEndTime = millis() + durationMs;
    triggerBuzzerChirp(1400, 15);
}

void triggerLossSequence() {
    setMiniFaceReaction(EYE_DISAPPOINTED, 2500);
    uiSay(QUIP(QUIPS_GAME_OVER), 4500);
    sfx_death_cry();
}

void checkPeriodicChatter(unsigned long now) {
    if (now >= nextPeriodicChatterTime) {
        nextPeriodicChatterTime = now + random(7000, 11000);
        if (now > speechBubbleEndTime) {
            uiSay(PROFILE_IDLE_QUOTES[random(0, PROFILE_IDLE_QUOTE_COUNT)], 3600);
        }
    }
}

// How much of the current line has been "typed" so far (28 ms per character).
static int speechTypedChars(unsigned long now) {
    int n = (int)((now - speechStartTime) / 28UL) + 1;
    int len = (int)strlen(currentSpeech);
    return n < len ? n : len;
}

// Draws text clipped to [x, x+w): typewriter reveal, then a slow scroll if it is too wide.
static void speechDrawLine(int x, int baseline, int w, const char* text, unsigned long now) {
    char buf[40];
    int n = speechTypedChars(now);
    strlcpy(buf, text, sizeof(buf));
    if (n < (int)sizeof(buf)) buf[n] = 0;
    int full = u8g2.getStrWidth(text);
    int scroll = 0;
    if (full > w && n >= (int)strlen(text)) {               // finished typing: scroll the overflow into view
        unsigned long t = now - speechStartTime - strlen(text) * 28UL;
        int over = full - w + 4;
        scroll = (int)constrain((long)(t / 45) - 10, 0L, (long)over);
    } else if (u8g2.getStrWidth(buf) > w) {                 // still typing: keep the cursor in view
        scroll = u8g2.getStrWidth(buf) - w + 4;
    }
    u8g2.setClipWindow(x, baseline - 7, x + w, baseline + 2);
    u8g2.drawStr(x - scroll, baseline, buf);
    if (n < (int)strlen(text) && (now / 120) % 2) {        // blinking block cursor while typing
        int cx = x - scroll + u8g2.getStrWidth(buf) + 1;
        u8g2.drawBox(cx, baseline - 5, 3, 5);
    }
    u8g2.setMaxClipWindow();
}

// Bottom HUD ticker shared by all 5 games (and the menus)
void drawGameBottomHUD(const char* defaultText) {
    unsigned long now = millis();
    u8g2.setDrawColor(0);
    u8g2.drawBox(0, 56, 128, 8);
    u8g2.setDrawColor(1);
    u8g2.drawHLine(0, 56, 128);
    u8g2.setFont(u8g2_font_4x6_tr);

    if (now <= speechBubbleEndTime && strlen(currentSpeech) > 0) {
        // little speaker tag: inverted chevron so it reads as Gamma talking
        u8g2.drawBox(0, 57, 7, 7);
        u8g2.setDrawColor(0);
        u8g2.drawPixel(2, 59); u8g2.drawPixel(3, 60); u8g2.drawPixel(4, 61); u8g2.drawPixel(3, 62); u8g2.drawPixel(2, 63);
        u8g2.setDrawColor(1);
        speechDrawLine(9, 63, 117, currentSpeech, now);
    } else if (defaultText != nullptr && strlen(defaultText) > 0) {
        u8g2.drawStr(2, 63, defaultText);
    }
}

// Speech bubble for the full-screen face: rounded, with a tail pointing at the mouth.
void renderFaceSpeechBubble(int anchorX, int anchorY, const char* text) {
    unsigned long now = millis();
    if (now > speechBubbleEndTime || strlen(text) == 0) return;

    u8g2.setFont(u8g2_font_4x6_tr);
    int textW = u8g2.getStrWidth(text);
    int boxW = min(textW + 8, 124);
    int boxH = 10;
    // pop-in: grows from the tail over the first 120 ms
    float pop = uiEaseOut((now - speechStartTime) / 120.0f);
    int w = max(8, (int)(boxW * pop));
    int bx = constrain(anchorX - w / 2, 2, 126 - w);
    int by = constrain(anchorY, 1, 63 - boxH);

    u8g2.setDrawColor(0);
    u8g2.drawRBox(bx - 1, by - 1, w + 2, boxH + 2, 3);
    u8g2.drawTriangle(anchorX - 4, by + 1, anchorX + 4, by + 1, anchorX, by - 4);
    u8g2.setDrawColor(1);
    u8g2.drawRFrame(bx, by, w, boxH, 3);
    // tail
    u8g2.drawLine(anchorX - 3, by, anchorX, by - 3);
    u8g2.drawLine(anchorX + 3, by, anchorX, by - 3);
    u8g2.setDrawColor(0); u8g2.drawHLine(anchorX - 2, by, 5); u8g2.setDrawColor(1);

    if (pop >= 1.0f) speechDrawLine(bx + 4, by + 7, w - 8, text, now);
}

void recordGoodPlay(int streakAdd) {
    if (currentStreak < 0) currentStreak = 0;
    currentStreak += streakAdd;
    consecutiveDamage = 0;
    lastGoodPlayTime = millis();

    if (currentStreak >= 8) {
        setMiniFaceReaction(EYE_VERY_HAPPY, 1200);
        uiSay(QUIP(QUIPS_STREAK), 4200);
    } else if (currentStreak >= 4) {
        setMiniFaceReaction(EYE_SMUG, 900);
        uiSay(QUIP(QUIPS_STREAK), 3600);
    } else if (currentStreak == 2) {
        setMiniFaceReaction(EYE_HAPPY, 500);
        uiSay(QUIP(QUIPS_GOOD), 3200);
    } else {
        setMiniFaceReaction(EYE_HAPPY, 500);
    }
}

void recordBadPlay() {
    if (currentStreak > 0) currentStreak = 0;
    currentStreak--;
    consecutiveDamage++;
    lastBadPlayTime = millis();

    if (consecutiveDamage >= 5) {
        setMiniFaceReaction(EYE_DISAPPOINTED, 1600);
        uiSay(QUIP(QUIPS_WORST), 4000);
    } else if (consecutiveDamage >= 2) {
        setMiniFaceReaction(EYE_JUDGMENTAL, 1200);
        uiSay(QUIP(QUIPS_BAD), 3500);
    } else {
        setMiniFaceReaction(EYE_ANNOYED, 800);
        uiSay(QUIP(QUIPS_BAD), 3000);
    }
}
