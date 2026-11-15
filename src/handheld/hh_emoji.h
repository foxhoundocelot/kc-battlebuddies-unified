// ========================================================================================
// HANDHELD :: hh_emoji.h
// Draws the KC emoji set (core/emoji.h) in colour, inline with text.
//   hhTextE("🏆 Victory!", x, y, &fonts::Font2, C_WHITE, top_left [, maxWidth])
// Works with real UTF-8 emojis in our own strings and with the 2-byte radio codes buddies
// send. A 12x12 emoji sits centred on the text line (2x size for big fonts).
// ========================================================================================
#pragma once
#include "../core/emoji.h"
#include "hh_emoji_data.h"

#define HH_EMOJI_PX 12
extern LGFX_Sprite canvas;      // the screen buffer (hh_ui.h)

void hhDrawEmoji(LGFX_Sprite& c, int idx, int x, int y, int scale = 1) {
    if (idx < 0 || idx >= KC_EMOJI_COUNT) return;
    uint16_t* buf = (uint16_t*)c.getBuffer(); if (!buf) return;
    const int W = c.width(), H = c.height();
    int32_t cx, cy, cw, ch; c.getClipRect(&cx, &cy, &cw, &ch);
    const uint8_t* src = KC_EMOJI_PIX[idx];
    for (int sy = 0; sy < HH_EMOJI_PX; sy++)
        for (int sx = 0; sx < HH_EMOJI_PX; sx++) {
            uint8_t v = pgm_read_byte(src + sy * HH_EMOJI_PX + sx);
            if (!v) continue;
            for (int dy = 0; dy < scale; dy++) {
                int py = y + sy * scale + dy; if (py < 0 || py >= H || py < cy || py >= cy + ch) continue;
                for (int dx = 0; dx < scale; dx++) {
                    int px = x + sx * scale + dx; if (px < 0 || px >= W || px < cx || px >= cx + cw) continue;
                    buf[py * W + px] = KC_EMOJI_PAL[v];
                }
            }
        }
}

static int hhEmojiScale(int fontH) { return fontH >= 22 ? 2 : 1; }

// Width in pixels of a string with emojis, in font f
int hhTextWE(const char* s, const lgfx::IFont* f) {
    canvas.setFont(f);
    int es = hhEmojiScale(canvas.fontHeight()) * HH_EMOJI_PX + 1;
    int w = 0; char run[72]; int rn = 0;
    for (const char* p = s; *p; ) {
        int len, e = kcEmojiAt(p, &len);
        if (e >= 0 || (uint8_t)*p >= 0x80) {
            if (rn) { run[rn] = 0; w += canvas.textWidth(run); rn = 0; }
            if (e >= 0) { w += es; p += len; } else p += kcUtf8Len(p);
            continue;
        }
        if (rn < 70) run[rn++] = *p;
        p++;
    }
    if (rn) { run[rn] = 0; w += canvas.textWidth(run); }
    return w;
}

// Text with inline emojis. Datum: top_left / top_center / top_right / middle_left / middle_center.
// maxW > 0 clips the line to that width (from the line's left edge).
void hhTextE(const char* s, int x, int y, const lgfx::IFont* f, uint16_t col, textdatum_t d = top_left, int maxW = 0) {
    canvas.setFont(f); canvas.setTextColor(col); canvas.setTextDatum(top_left);
    int fh = canvas.fontHeight();
    int scale = hhEmojiScale(fh), es = scale * HH_EMOJI_PX;
    int w = hhTextWE(s, f);
    canvas.setFont(f);
    int left = x, top = y;
    if (d == top_center || d == middle_center || d == bottom_center) left = x - w / 2;
    else if (d == top_right || d == middle_right || d == bottom_right) left = x - w;
    if (d == middle_left || d == middle_center || d == middle_right) top = y - fh / 2;
    bool clip = maxW > 0;
    if (clip) canvas.setClipRect(left, top - 4, maxW, fh + 8);
    int cx = left; char run[72]; int rn = 0;
    auto flush = [&]() { if (!rn) return; run[rn] = 0; canvas.drawString(run, cx, top); cx += canvas.textWidth(run); rn = 0; };
    for (const char* p = s; *p; ) {
        int len, e = kcEmojiAt(p, &len);
        if (e >= 0) { flush(); hhDrawEmoji(canvas, e, cx, top + (fh - es) / 2, scale); cx += es + 1; p += len; continue; }
        if ((uint8_t)*p >= 0x80) { flush(); p += kcUtf8Len(p); continue; }      // unknown symbol: skip
        if (rn < 70) run[rn++] = *p;
        p++;
        if (clip && cx > left + maxW) break;
    }
    flush();
    if (clip) canvas.clearClipRect();
}
