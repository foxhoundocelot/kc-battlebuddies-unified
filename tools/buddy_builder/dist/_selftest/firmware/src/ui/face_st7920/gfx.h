// ========================================================================================
// FACE MODULE (ST7920 handheld) :: ui/face_st7920/gfx.h
// Small drawing kit shared by the face, splash, menus and settings screens:
// dithering, scaled sprites, panels, segmented bars, icons and easing.
// ========================================================================================
#pragma once

// ---- easing / timing ----
static inline float uiClamp01(float t) { return t < 0 ? 0 : (t > 1 ? 1 : t); }
static inline float uiEaseOut(float t) { t = uiClamp01(t); return 1 - (1 - t) * (1 - t) * (1 - t); }
static inline float uiEaseInOut(float t) { t = uiClamp01(t); return t < 0.5f ? 4 * t * t * t : 1 - powf(-2 * t + 2, 3) / 2; }
static inline float uiApproach(float cur, float target, float rate) { return cur + (target - cur) * rate; }

// ---- ordered dither fill: level 0 (empty) .. 4 (solid) ----
void uiDither(int x, int y, int w, int h, uint8_t level) {
    if (level == 0) return;
    if (level >= 4) { u8g2.drawBox(x, y, w, h); return; }
    for (int yy = y; yy < y + h; yy++)
        for (int xx = x; xx < x + w; xx++) {
            bool on;
            switch (level) {
                case 1:  on = ((xx & 1) == 0) && ((yy & 1) == 0) && (((xx >> 1) + (yy >> 1)) & 1); break;   // 1/8
                case 2:  on = ((xx + yy) & 1) == 0; break;                                               // 1/2 checker
                default: on = !(((xx & 1) == 0) && ((yy & 1) == 0)); break;                              // 3/4
            }
            if (on) u8g2.drawPixel(xx, yy);
        }
}

// ---- draw an XBM sprite scaled up by an integer factor ----
void uiDrawXBMScaled(int x, int y, int w, int h, const unsigned char* bits, uint8_t scale) {
    int bytesPerRow = (w + 7) / 8;
    for (int yy = 0; yy < h; yy++)
        for (int xx = 0; xx < w; xx++) {
            uint8_t b = pgm_read_byte(bits + yy * bytesPerRow + xx / 8);
            if (b & (1 << (xx & 7))) u8g2.drawBox(x + xx * scale, y + yy * scale, scale, scale);
        }
}

// ---- inverted title bar with optional right-side text ----
void uiTitleBar(const char* title, const char* right = nullptr) {
    u8g2.setDrawColor(1);
    u8g2.drawBox(0, 0, 128, 9);
    u8g2.setDrawColor(0);
    u8g2.setFont(u8g2_font_5x7_tr);
    u8g2.drawStr(3, 7, title);
    if (right) u8g2.drawStr(125 - u8g2.getStrWidth(right), 7, right);
    // little notches so it reads as a "tab", not a slab
    u8g2.drawPixel(0, 8); u8g2.drawPixel(127, 8);
    u8g2.setDrawColor(1);
}

// ---- framed panel with a 1px drop shadow ----
void uiPanel(int x, int y, int w, int h) {
    u8g2.setDrawColor(0); u8g2.drawRBox(x, y, w, h, 2); u8g2.setDrawColor(1);
    u8g2.drawRFrame(x, y, w, h, 2);
    u8g2.drawHLine(x + 2, y + h, w - 2);
    u8g2.drawVLine(x + w, y + 2, h - 2);
}

// ---- segmented level bar (volume, HP, XP...) ----
void uiSegBar(int x, int y, int segs, int filled, int segW = 4, int h = 5) {
    for (int i = 0; i < segs; i++) {
        int sx = x + i * (segW + 1);
        if (i < filled) u8g2.drawBox(sx, y, segW, h);
        else { u8g2.drawPixel(sx + segW / 2, y + h - 1); }
    }
}

// ---- smooth fill bar with frame ----
void uiBar(int x, int y, int w, int h, float frac) {
    u8g2.drawRFrame(x, y, w, h, 1);
    int fw = (int)((w - 4) * uiClamp01(frac) + 0.5f);
    if (fw > 0) u8g2.drawBox(x + 2, y + 2, fw, h - 4);
}

// ---- tiny icons (7x7 unless noted) ----
void uiIconHeart(int x, int y) {          // 7x6
    u8g2.drawBox(x + 1, y, 2, 1); u8g2.drawBox(x + 4, y, 2, 1);
    u8g2.drawBox(x, y + 1, 7, 2); u8g2.drawBox(x + 1, y + 3, 5, 1);
    u8g2.drawBox(x + 2, y + 4, 3, 1); u8g2.drawPixel(x + 3, y + 5);
}
void uiIconBolt(int x, int y) {           // 5x7
    u8g2.drawLine(x + 3, y, x + 1, y + 3); u8g2.drawHLine(x + 1, y + 3, 3); u8g2.drawLine(x + 3, y + 3, x + 1, y + 6);
}
void uiIconSpeaker(int x, int y, bool waves) {
    u8g2.drawBox(x, y + 2, 2, 3); u8g2.drawLine(x + 2, y + 2, x + 4, y); u8g2.drawLine(x + 2, y + 4, x + 4, y + 6); u8g2.drawVLine(x + 4, y, 7);
    if (waves) { u8g2.drawVLine(x + 6, y + 2, 3); u8g2.drawPixel(x + 7, y + 1); u8g2.drawPixel(x + 7, y + 5); u8g2.drawVLine(x + 8, y + 2, 3); }
}
void uiIconNote(int x, int y) {
    u8g2.drawVLine(x + 4, y, 6); u8g2.drawHLine(x + 4, y, 3); u8g2.drawPixel(x + 6, y + 1);
    u8g2.drawBox(x + 2, y + 5, 3, 2);
}
void uiIconChip(int x, int y) {
    u8g2.drawFrame(x + 1, y + 1, 5, 5); u8g2.drawPixel(x + 3, y + 3);
    for (int i = 0; i < 3; i++) { u8g2.drawPixel(x + 2 + i, y); u8g2.drawPixel(x + 2 + i, y + 6); u8g2.drawPixel(x, y + 2 + i); u8g2.drawPixel(x + 6, y + 2 + i); }
}
void uiIconStar(int x, int y) {
    u8g2.drawPixel(x + 3, y); u8g2.drawVLine(x + 3, y + 1, 5); u8g2.drawHLine(x, y + 3, 7);
    u8g2.drawPixel(x + 2, y + 2); u8g2.drawPixel(x + 4, y + 2); u8g2.drawPixel(x + 2, y + 4); u8g2.drawPixel(x + 4, y + 4);
}
void uiIconGear(int cx, int cy, int r, float rot) {
    u8g2.drawCircle(cx, cy, r); u8g2.drawCircle(cx, cy, r / 3 + 1);
    for (int i = 0; i < 8; i++) {
        float a = rot + i * 0.785398f;
        int x1 = cx + (int)roundf(cosf(a) * (r + 1)), y1 = cy + (int)roundf(sinf(a) * (r + 1));
        int x2 = cx + (int)roundf(cosf(a) * (r + 3)), y2 = cy + (int)roundf(sinf(a) * (r + 3));
        u8g2.drawLine(x1, y1, x2, y2);
        u8g2.drawLine(x1 + (y2 > y1 ? 0 : 0), y1, x2 + 1, y2);
    }
}

// 4-point twinkle (size 1..3)
void uiTwinkle(int x, int y, int s) {
    u8g2.drawPixel(x, y);
    for (int i = 1; i <= s; i++) { u8g2.drawPixel(x - i, y); u8g2.drawPixel(x + i, y); u8g2.drawPixel(x, y - i); u8g2.drawPixel(x, y + i); }
}

// Text centered on x
void uiCenterStr(int cx, int y, const char* s) { u8g2.drawStr(cx - u8g2.getStrWidth(s) / 2, y, s); }
