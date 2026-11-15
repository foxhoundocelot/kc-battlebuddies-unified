// ========================================================================================
// FACE MODULE (dual OLED) :: ui/face_dual_oled/oled_gfx.h
// Drawing kit for the two SSD1306 screens: ellipses (Adafruit GFX has none), dithering,
// tiny fonts, centred text, icons and easing. Every helper takes the screen to draw on.
// ========================================================================================
#pragma once
#include <Fonts/TomThumb.h>      // 3x5  - scale labels
#include <Fonts/Picopixel.h>     // 3x5ish - small captions
#include <Fonts/Org_01.h>        // 5x5  - readouts
#include <Fonts/FreeSansBold9pt7b.h>   // boot logo

#define OW SSD1306_WHITE
#define OB SSD1306_BLACK
#define OI SSD1306_INVERSE

static inline float oClamp01(float t) { return t < 0 ? 0 : (t > 1 ? 1 : t); }
static inline float oEaseOut(float t) { t = oClamp01(t); return 1 - (1 - t) * (1 - t) * (1 - t); }
static inline float oEaseOutBack(float t) { t = oClamp01(t); const float c1 = 1.70158f, c3 = c1 + 1; return 1 + c3 * powf(t - 1, 3) + c1 * powf(t - 1, 2); }
static inline float oApproach(float cur, float target, float rate) { return cur + (target - cur) * rate; }

// ---- ellipses (half: 0 = full, 1 = lower half only, 2 = upper half only) ----
void oFillEllipse(Adafruit_GFX& d, int cx, int cy, int rx, int ry, uint16_t c, uint8_t half = 0) {
    if (rx <= 0 || ry <= 0) return;
    for (int dy = -ry; dy <= ry; dy++) {
        if (half == 1 && dy < 0) continue;
        if (half == 2 && dy > 0) continue;
        float f = 1.0f - (float)(dy * dy) / (float)(ry * ry);
        int hw = (int)(rx * sqrtf(f > 0 ? f : 0) + 0.5f);
        d.drawFastHLine(cx - hw, cy + dy, hw * 2 + 1, c);
    }
}
// Outline arc of an ellipse, `thick` pixels thick (drawn inward)
void oEllipseArc(Adafruit_GFX& d, int cx, int cy, int rx, int ry, uint16_t c, uint8_t half = 0, int thick = 1) {
    for (int k = 0; k < thick; k++) {
        int a = rx - k, b = ry - k;
        if (a <= 0 || b <= 0) break;
        int steps = (a + b) * 4;
        for (int i = 0; i <= steps; i++) {
            float ang = (float)i / steps * 6.28318f;
            float s = sinf(ang);
            if (half == 1 && s < -0.01f) continue;
            if (half == 2 && s > 0.01f) continue;
            d.drawPixel(cx + (int)roundf(cosf(ang) * a), cy + (int)roundf(s * b), c);
        }
    }
}

// ---- ordered dither: level 0 (none) .. 4 (solid) ----
void oDither(Adafruit_GFX& d, int x, int y, int w, int h, uint8_t level, uint16_t c = OW) {
    if (level == 0) return;
    if (level >= 4) { d.fillRect(x, y, w, h, c); return; }
    for (int yy = y; yy < y + h; yy++)
        for (int xx = x; xx < x + w; xx++) {
            bool on = level == 1 ? (((xx & 3) == 0) && ((yy & 1) == 0) && (((xx >> 2) + (yy >> 1)) & 1) == 0) || (((xx & 3) == 2) && ((yy & 1) == 1))
                    : level == 2 ? ((xx + yy) & 1) == 0
                    : !(((xx & 1) == 0) && ((yy & 1) == 0));
            if (on) d.drawPixel(xx, yy, c);
        }
}

// ---- text ----
int16_t oTextW(Adafruit_GFX& d, const char* s) {
    int16_t x1, y1; uint16_t w, h;
    d.getTextBounds(s, 0, 20, &x1, &y1, &w, &h);
    return (int16_t)w;
}
// With a custom font `y` is the baseline; with the built-in font it is the top.
void oText(Adafruit_GFX& d, int x, int y, const char* s, const GFXfont* f = nullptr, uint16_t c = OW) {
    d.setFont(f); d.setTextSize(1); d.setTextColor(c); d.setTextWrap(false);
    d.setCursor(x, y); d.print(s);
}
void oTextC(Adafruit_GFX& d, int cx, int y, const char* s, const GFXfont* f = nullptr, uint16_t c = OW) {
    d.setFont(f); d.setTextSize(1); d.setTextWrap(false);
    oText(d, cx - oTextW(d, s) / 2, y, s, f, c);
}

// ---- icons ----
void oTwinkle(Adafruit_GFX& d, int x, int y, int s) {
    d.drawPixel(x, y, OW);
    for (int i = 1; i <= s; i++) { d.drawPixel(x - i, y, OW); d.drawPixel(x + i, y, OW); d.drawPixel(x, y - i, OW); d.drawPixel(x, y + i, OW); }
}
void oHeart(Adafruit_GFX& d, int cx, int cy, int r, uint16_t c = OW) {   // r >= 2
    d.fillCircle(cx - r + 1, cy - 1, r, c); d.fillCircle(cx + r - 1, cy - 1, r, c);
    d.fillTriangle(cx - 2 * r + 1, cy, cx + 2 * r - 1, cy, cx, cy + 2 * r - 1, c);
}
void oNote(Adafruit_GFX& d, int x, int y, bool dbl = false) {          // 8x9
    d.fillCircle(x + 1, y + 7, 2, OW); d.drawFastVLine(x + 3, y, 8, OW);
    if (dbl) { d.fillCircle(x + 7, y + 6, 2, OW); d.drawFastVLine(x + 9, y - 1, 8, OW); d.drawLine(x + 3, y, x + 9, y - 1, OW); d.drawLine(x + 3, y + 1, x + 9, y, OW); }
    else { d.drawLine(x + 3, y, x + 6, y + 2, OW); d.drawLine(x + 3, y + 1, x + 6, y + 3, OW); }
}
void oPlayIcon(Adafruit_GFX& d, int x, int y, uint8_t state) {      // 0 stop 1 play 2 pause (5x5)
    if (state == 1) d.fillTriangle(x, y, x, y + 4, x + 4, y + 2, OW);
    else if (state == 2) { d.fillRect(x, y, 2, 5, OW); d.fillRect(x + 3, y, 2, 5, OW); }
    else d.fillRect(x, y, 5, 5, OW);
}
