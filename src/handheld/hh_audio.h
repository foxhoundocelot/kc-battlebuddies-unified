// ========================================================================================
// HANDHELD :: hh_audio.h
// Chiptune sound effects, synthesised live (no sound files): square / triangle / noise voices
// like an 8-bit console. Two voices so a hit can land on top of an attack.
//   hhSfx(SFX_HIT)           play now
//   hhSfx(SFX_HIT, 620)      play in 620 ms (lines up with the battle animation)
//   hhSetSfxVol(0..10)       volume, saved in flash (watch: INFO page, or "vol N" in Serial)
// Only devices with a speaker (HH_HAS_SPEAKER) make sound; everywhere else these are no-ops.
// The watch: ES8311 codec + NS4150 amp, fed over I2S.
// To add a sound: add an id to HHSfx and a note list to HH_SFX_DATA (freq start, freq end,
// ms, wave, volume). Waves: SQ50 / SQ25 / SQ12 (pulse widths), TRI, NOISE, REST.
// ========================================================================================
#pragma once

enum HHSfx : uint8_t { SFX_TAP, SFX_TAB, SFX_SEND, SFX_ACK, SFX_ERR, SFX_APPEAR, SFX_SPRITE, SFX_BATTLE,
                       SFX_ATTACK, SFX_HIT, SFX_BIGHIT, SFX_VICTORY, SFX_DEFEAT, SFX_HEAL, SFX_PET, SFX_LEVEL, SFX_COUNT };
static const char* const HH_SFX_NAMES[SFX_COUNT] = { "tap", "tab", "send", "ack", "err", "appear", "sprite", "battle",
                                                     "attack", "hit", "bighit", "victory", "defeat", "heal", "pet", "level" };

#ifndef HH_HAS_SPEAKER
#define HH_HAS_SPEAKER 0
#endif

#if HH_HAS_SPEAKER && !defined(KC_SIM)
#include <driver/i2s.h>
#include <Preferences.h>

enum : uint8_t { W_SQ50, W_SQ25, W_SQ12, W_TRI, W_NOISE, W_REST };
struct HHNote { uint16_t f0, f1, ms; uint8_t wave, vol; };
#define N(f0, f1, ms, w, v) { f0, f1, ms, w, v }
#define END { 0, 0, 0, 0, 0 }
static const HHNote SFX_TAP_D[]     = { N(1800, 1800, 14, W_SQ25, 35), END };
static const HHNote SFX_TAB_D[]     = { N(880, 880, 28, W_SQ25, 45), N(1320, 1320, 40, W_SQ25, 45), END };
static const HHNote SFX_SEND_D[]    = { N(660, 1320, 70, W_SQ50, 50), END };
static const HHNote SFX_ACK_D[]     = { N(1046, 1046, 55, W_SQ25, 55), N(1568, 1568, 90, W_SQ25, 55), END };
static const HHNote SFX_ERR_D[]     = { N(220, 170, 140, W_SQ50, 60), N(0, 0, 40, W_REST, 0), N(170, 130, 200, W_SQ50, 60), END };
static const HHNote SFX_APPEAR_D[]  = { N(523, 523, 60, W_TRI, 80), N(659, 659, 60, W_TRI, 80), N(784, 784, 110, W_TRI, 80), END };
static const HHNote SFX_SPRITE_D[]  = { N(1568, 1568, 40, W_SQ12, 45), N(2093, 2093, 40, W_SQ12, 45), N(2637, 2637, 40, W_SQ12, 45), N(3136, 3136, 110, W_SQ12, 40), END };
static const HHNote SFX_BATTLE_D[]  = { N(196, 196, 90, W_SQ50, 70), N(0, 0, 30, W_REST, 0), N(196, 196, 90, W_SQ50, 70), N(0, 0, 30, W_REST, 0),
                                        N(262, 262, 90, W_SQ50, 70), N(392, 392, 260, W_SQ25, 70), END };
static const HHNote SFX_ATTACK_D[]  = { N(900, 2400, 120, W_SQ25, 40), N(5000, 1500, 180, W_NOISE, 45), END };
static const HHNote SFX_HIT_D[]     = { N(3500, 400, 150, W_NOISE, 90), END };
static const HHNote SFX_BIGHIT_D[]  = { N(4000, 300, 120, W_NOISE, 100), N(160, 40, 260, W_SQ50, 85), END };
static const HHNote SFX_VICTORY_D[] = { N(523, 523, 100, W_SQ25, 60), N(659, 659, 100, W_SQ25, 60), N(784, 784, 100, W_SQ25, 60), N(1046, 1046, 140, W_SQ25, 60),
                                        N(0, 0, 50, W_REST, 0), N(784, 784, 90, W_SQ25, 60), N(1046, 1046, 360, W_SQ25, 65), END };
static const HHNote SFX_DEFEAT_D[]  = { N(392, 392, 160, W_TRI, 90), N(330, 330, 160, W_TRI, 90), N(262, 262, 160, W_TRI, 90), N(196, 150, 480, W_TRI, 90), END };
static const HHNote SFX_HEAL_D[]    = { N(523, 1046, 200, W_TRI, 80), N(1046, 1046, 60, W_SQ12, 40), N(1318, 1318, 120, W_SQ12, 40), END };
static const HHNote SFX_PET_D[]     = { N(784, 784, 60, W_SQ25, 50), N(988, 988, 60, W_SQ25, 50), N(1175, 1175, 140, W_SQ25, 50), END };
static const HHNote SFX_LEVEL_D[]   = { N(392, 392, 70, W_SQ25, 55), N(523, 523, 70, W_SQ25, 55), N(659, 659, 70, W_SQ25, 55), N(784, 784, 70, W_SQ25, 55),
                                        N(1046, 1046, 70, W_SQ25, 55), N(1318, 1318, 300, W_SQ25, 60), END };
#undef N
#undef END
static const HHNote* const HH_SFX_DATA[SFX_COUNT] = { SFX_TAP_D, SFX_TAB_D, SFX_SEND_D, SFX_ACK_D, SFX_ERR_D, SFX_APPEAR_D, SFX_SPRITE_D, SFX_BATTLE_D,
                                                      SFX_ATTACK_D, SFX_HIT_D, SFX_BIGHIT_D, SFX_VICTORY_D, SFX_DEFEAT_D, SFX_HEAL_D, SFX_PET_D, SFX_LEVEL_D };

#define HH_SR 22050
uint8_t hhSfxVol = 6;                    // 0..10
static bool hhAudioOk = false;
static portMUX_TYPE hhAudMux = portMUX_INITIALIZER_UNLOCKED;
struct HHVoice { const HHNote* n; uint32_t pos, len, phase; uint32_t lfsr; int16_t noiseOut; uint32_t noiseAcc; unsigned long startedAt; };
static HHVoice hhVoice[2] = {};
static volatile int8_t hhStart[2] = { -1, -1 };      // loop -> audio task: sfx id to start on each voice
struct HHDelayed { uint8_t id; unsigned long due; };
static HHDelayed hhDelayed[6]; static uint8_t hhDelayedN = 0;

static bool es8311W(uint8_t r, uint8_t v) { Wire.beginTransmission(0x18); Wire.write(r); Wire.write(v); return Wire.endTransmission() == 0; }
static bool hhEs8311Init() {                      // same sequence as the stock watch firmware (MCLK = 128 x Fs, x2 inside)
    if (!es8311W(0x00, 0x1F)) return false;
    delay(20);
    es8311W(0x00, 0x00); es8311W(0x00, 0x80);
    es8311W(0x01, 0x3F); es8311W(0x02, 0x08); es8311W(0x03, 0x10); es8311W(0x04, 0x10); es8311W(0x05, 0x00);
    es8311W(0x06, 0x03); es8311W(0x07, 0x00); es8311W(0x08, 0xFF);
    es8311W(0x09, 0x0C); es8311W(0x0A, 0x0C);
    es8311W(0x0B, 0x00); es8311W(0x0C, 0x00); es8311W(0x10, 0x1F); es8311W(0x11, 0x7F);
    es8311W(0x0D, 0x01); es8311W(0x0E, 0x02); es8311W(0x12, 0x00); es8311W(0x13, 0x10);
    es8311W(0x1C, 0x6A); es8311W(0x37, 0x08);
    es8311W(0x31, 0x00); es8311W(0x32, 0xBF); es8311W(0x45, 0x00);
    return true;
}

static void hhVoiceNote(HHVoice& v) { v.pos = 0; v.len = v.n->ms ? (uint32_t)v.n->ms * HH_SR / 1000 : 0; }

static int16_t hhVoiceSample(HHVoice& v) {
    if (!v.n) return 0;
    while (v.n->ms && v.pos >= v.len) { v.n++; hhVoiceNote(v); }
    if (!v.n->ms) { v.n = nullptr; return 0; }
    const HHNote& n = *v.n;
    float k = (float)v.pos / v.len;
    v.pos++;
    if (n.wave == W_REST) return 0;
    float f = n.f0 + (n.f1 - n.f0) * k;
    // envelope: 3 ms attack, gentle decay, 4 ms release (no clicks)
    uint32_t a = HH_SR * 3 / 1000, r = HH_SR * 4 / 1000;
    float env = v.pos < a ? (float)v.pos / a : 1.0f;
    if (v.len - v.pos < r) env *= (float)(v.len - v.pos) / r;
    env *= 1.0f - 0.35f * k;
    float amp = n.vol / 100.0f * env;
    int32_t s;
    if (n.wave == W_NOISE) {                       // NES-style: new random level f times a second
        v.noiseAcc += (uint32_t)f;
        if (v.noiseAcc >= HH_SR) { v.noiseAcc -= HH_SR; uint32_t b = ((v.lfsr >> 0) ^ (v.lfsr >> 1)) & 1; v.lfsr = (v.lfsr >> 1) | (b << 14); v.noiseOut = (v.lfsr & 1) ? 1 : -1; }
        s = v.noiseOut * 9000;
    } else {
        v.phase += (uint32_t)(f * 4294967296.0f / HH_SR);
        uint32_t ph = v.phase;
        if (n.wave == W_TRI) { int32_t t = (int32_t)(ph >> 16) - 32768; s = (abs(t) * 2 - 32768) * 9000 / 32768; }
        else { uint32_t duty = n.wave == W_SQ50 ? 0x80000000u : n.wave == W_SQ25 ? 0x40000000u : 0x20000000u; s = ph < duty ? 7000 : -7000; }
    }
    return (int16_t)(s * amp);
}

static void hhAudioTask(void*) {
    static int16_t buf[256 * 2];
    for (;;) {
        for (int c = 0; c < 2; c++) {
            int8_t id = hhStart[c];
            if (id >= 0) { hhStart[c] = -1; hhVoice[c].n = HH_SFX_DATA[id]; hhVoice[c].phase = 0; hhVoice[c].lfsr = 0x4A5F; hhVoice[c].noiseAcc = 0; hhVoiceNote(hhVoice[c]); }
        }
        float g = hhSfxVol * hhSfxVol / 100.0f;
        for (int i = 0; i < 256; i++) {
            int32_t m = ((int32_t)hhVoiceSample(hhVoice[0]) + hhVoiceSample(hhVoice[1])) * g;
            if (m > 32767) m = 32767; if (m < -32768) m = -32768;
            buf[i * 2] = buf[i * 2 + 1] = (int16_t)m;
        }
        size_t w; i2s_write(I2S_NUM_0, buf, sizeof(buf), &w, portMAX_DELAY);
    }
}

void hhSfxNow(uint8_t id) {
    if (!hhAudioOk || id >= SFX_COUNT || hhSfxVol == 0) return;
    // free voice first, else steal voice 1 (voice 0 keeps the longer sound)
    int c = !hhVoice[0].n && hhStart[0] < 0 ? 0 : !hhVoice[1].n && hhStart[1] < 0 ? 1 : (id == SFX_TAP || id == SFX_TAB) ? 1 : 0;
    hhStart[c] = id;
}
void hhSfx(uint8_t id, uint16_t delayMs = 0) {
    if (!delayMs) { hhSfxNow(id); return; }
    if (hhDelayedN < 6) hhDelayed[hhDelayedN++] = { id, millis() + delayMs };
}
void hhSetSfxVol(int v) {
    hhSfxVol = constrain(v, 0, 10);
    digitalWrite(HH_PIN_PA_EN, hhSfxVol ? HIGH : LOW);       // amp off when muted (no hiss)
    Preferences p; p.begin("hhaudio", false); p.putUChar("vol", hhSfxVol); p.end();
}
void hhAudioBegin() {
    Preferences p; p.begin("hhaudio", false); hhSfxVol = p.getUChar("vol", 6); p.end();
    pinMode(HH_PIN_PA_EN, OUTPUT); digitalWrite(HH_PIN_PA_EN, hhSfxVol ? HIGH : LOW);
    i2s_config_t c = {};
    c.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
    c.sample_rate = HH_SR; c.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    c.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT; c.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    c.dma_buf_count = 4; c.dma_buf_len = 256; c.use_apll = false; c.tx_desc_auto_clear = true;
    c.mclk_multiple = I2S_MCLK_MULTIPLE_128;
    i2s_pin_config_t pins = {};
    pins.mck_io_num = HH_PIN_I2S_MCLK; pins.bck_io_num = HH_PIN_I2S_BCLK; pins.ws_io_num = HH_PIN_I2S_LRCK;
    pins.data_out_num = HH_PIN_I2S_DOUT; pins.data_in_num = I2S_PIN_NO_CHANGE;
    if (i2s_driver_install(I2S_NUM_0, &c, 0, nullptr) != ESP_OK || i2s_set_pin(I2S_NUM_0, &pins) != ESP_OK) { Serial.println("[AUDIO] I2S setup failed"); return; }
    bool codec = hhEs8311Init();
    hhAudioOk = codec;
    Serial.printf("[AUDIO] %s | volume %u/10\n", codec ? "ES8311 speaker ready" : "ES8311 codec not answering - no sound", hhSfxVol);
    if (codec) { xTaskCreatePinnedToCore(hhAudioTask, "sfx", 4096, nullptr, 5, nullptr, 0); hhSfx(SFX_APPEAR, 300); }
}
void hhAudioTick() {
    unsigned long now = millis();
    for (int i = 0; i < hhDelayedN; ) {
        if ((long)(now - hhDelayed[i].due) >= 0) { hhSfxNow(hhDelayed[i].id); hhDelayed[i] = hhDelayed[--hhDelayedN]; }
        else i++;
    }
}
#else
uint8_t hhSfxVol = 0;
inline void hhSfx(uint8_t, uint16_t = 0) {}
inline void hhSetSfxVol(int) {}
inline void hhAudioBegin() {}
inline void hhAudioTick() {}
#endif
