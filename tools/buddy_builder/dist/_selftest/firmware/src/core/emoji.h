// ========================================================================================
// KC BATTLE BUDDIES CORE :: core/emoji.h      (shared by every buddy AND the handhelds)
// The KC emoji set (assets/emoji, 64 pixel emojis). Write real emojis in any string:
//   broadcastTelemetryPacket("🏆 Victory! XP Gained!");
// Over the radio an emoji travels as 2 ASCII-safe bytes: ESC (0x1B) + (0x20 + index).
// Handhelds draw them in colour; small mono screens drop them (kcEmojiStrip).
// Emojis that aren't in the set are dropped.
// ========================================================================================
#pragma once
#include "emoji_table.h"

// If s starts with a known emoji (UTF-8 or the radio code), return its index and its byte length.
static int kcEmojiAt(const char* s, int* len) {
    if ((uint8_t)s[0] == KC_EMOJI_ESC && (uint8_t)s[1] >= 0x20 && (uint8_t)s[1] < 0x20 + KC_EMOJI_COUNT) { *len = 2; return (uint8_t)s[1] - 0x20; }
    if ((uint8_t)s[0] < 0x80) return -1;
    for (int i = 0; i < KC_EMOJI_COUNT; i++) {
        size_t n = strlen(KC_EMOJI[i].utf8);
        if (strncmp(s, KC_EMOJI[i].utf8, n) == 0) {
            if ((uint8_t)s[n] == 0xEF && (uint8_t)s[n + 1] == 0xB8 && (uint8_t)s[n + 2] == 0x8F) n += 3;   // skip emoji style selector
            *len = (int)n; return i;
        }
    }
    return -1;
}
// Length of one UTF-8 character starting at s (to skip unknown ones cleanly)
static int kcUtf8Len(const char* s) {
    uint8_t c = (uint8_t)s[0];
    int n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1;
    for (int i = 1; i < n; i++) if (!s[i]) return i;
    return n;
}

// For the radio: ASCII stays, known emojis -> 2-byte code, anything else dropped.
static void kcEmojiEncode(const char* in, char* out, size_t maxLen) {
    size_t j = 0;
    for (const char* p = in; *p && j + 1 < maxLen; ) {
        int len, e = kcEmojiAt(p, &len);
        if (e >= 0) { if (j + 3 > maxLen) break; out[j++] = KC_EMOJI_ESC; out[j++] = (char)(0x20 + e); p += len; continue; }
        if ((uint8_t)*p < 0x80 && (uint8_t)*p >= 0x20) out[j++] = *p;
        p += kcUtf8Len(p);
    }
    out[j] = 0;
}
// For small mono screens: plain ASCII only (emojis and their codes removed, spaces tidied).
static void kcEmojiStrip(const char* in, char* out, size_t maxLen) {
    size_t j = 0;
    for (const char* p = in; *p && j + 1 < maxLen; ) {
        int len;
        if (kcEmojiAt(p, &len) >= 0) { p += len; if (*p == ' ' && (j == 0 || out[j - 1] == ' ')) p++; continue; }
        if ((uint8_t)*p < 0x80 && (uint8_t)*p >= 0x20) out[j++] = *p;
        p += kcUtf8Len(p);
    }
    while (j && out[j - 1] == ' ') j--;
    out[j] = 0;
}
// For a Serial Monitor: radio codes back to real emojis.
static void kcEmojiToUtf8(const char* in, char* out, size_t maxLen) {
    size_t j = 0;
    for (const char* p = in; *p && j + 1 < maxLen; ) {
        int len, e = kcEmojiAt(p, &len);
        if (e >= 0) { const char* u = KC_EMOJI[e].utf8; size_t n = strlen(u); if (j + n + 1 > maxLen) break; memcpy(out + j, u, n); j += n; p += len; continue; }
        out[j++] = *p++;
    }
    out[j] = 0;
}
