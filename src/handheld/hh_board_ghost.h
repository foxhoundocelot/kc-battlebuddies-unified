// ========================================================================================
// HANDHELD :: hh_board_ghost.h
// SC Ghost "Auto Stop System": ESP32-S3-CAM + 3.5" 320x480 SPI panel, 5 front buttons.
// These panels ship with either an ST7796 or an ILI9486 chip (same pins, different start-up
// commands), so both drivers are built in and the console picks one (saved in flash):
//   panel st7796 | panel ili9486      invert 0|1      bgr 0|1      (then it restarts)
// The UI canvas (320x240) is scaled 1.5x into a 480x320 frame and pushed with DMA.
// ========================================================================================
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <Preferences.h>

class HH_Display : public lgfx::LGFX_Device {
public:
    lgfx::Panel_ST7796  st;
    lgfx::Panel_ILI9486 ili;
    lgfx::Bus_SPI       bus;
    uint8_t kind = 0; bool inv = false, bgr = false;
    void setup(uint8_t k, bool invert, bool bgrOrder) {
        kind = k; inv = invert; bgr = bgrOrder;
        auto b = bus.config();
        b.spi_host = SPI2_HOST; b.spi_mode = 0; b.freq_write = HH_SPI_HZ; b.freq_read = 8000000;
        b.spi_3wire = false; b.use_lock = true; b.dma_channel = SPI_DMA_CH_AUTO;
        b.pin_sclk = HH_PIN_SCLK; b.pin_mosi = HH_PIN_MOSI; b.pin_miso = -1; b.pin_dc = HH_PIN_DC;
        bus.config(b);
        lgfx::Panel_LCD* p = k == 1 ? (lgfx::Panel_LCD*)&ili : (lgfx::Panel_LCD*)&st;
        p->setBus(&bus);
        auto c = p->config();
        c.pin_cs = HH_PIN_CS; c.pin_rst = HH_PIN_RST; c.pin_busy = -1;
        c.panel_width = 320; c.panel_height = 480; c.memory_width = 320; c.memory_height = 480;
        c.offset_x = 0; c.offset_y = 0; c.offset_rotation = 0;
        c.readable = false; c.invert = invert; c.rgb_order = bgrOrder; c.dlen_16bit = false; c.bus_shared = false;
        p->config(c);
        setPanel(p);
    }
};
extern HH_Display lcd;
extern LGFX_Sprite canvas;
static LGFX_Sprite hhOut;                       // 480x320 scaled frame
static uint16_t hhXMap[480];

inline void hhDisplayBegin() {
    Preferences pr; pr.begin("hhpanel", false);   // read-write: a read-only open logs an error on first boot
    uint8_t k = pr.getUChar("kind", 0); bool inv = pr.getBool("inv", false), bgr = pr.getBool("bgr", false);
    pr.end();
    lcd.setup(k, inv, bgr);
    lcd.init();
    lcd.setRotation(HH_ROTATION);
    lcd.fillScreen(TFT_BLACK);
    hhOut.setColorDepth(16); hhOut.setPsram(true);
    if (!hhOut.createSprite(lcd.width(), lcd.height())) Serial.println("[UI] output buffer alloc FAILED");
    for (int x = 0; x < 480; x++) hhXMap[x] = min(x * 2 / 3, HH_W - 1);
    Serial.printf("[UI] panel %s%s%s | %dx%d (type 'panel st7796|ili9486', 'invert 0|1', 'bgr 0|1' if the picture is wrong)\n",
                  k == 1 ? "ILI9486" : "ST7796", inv ? " inverted" : "", bgr ? " BGR" : "", lcd.width(), lcd.height());
}
inline void hhDisplayBrightness(uint8_t) {}     // backlight wired to 3.3V
inline void hhDisplayPush() {
    const uint16_t* s = (const uint16_t*)canvas.getBuffer();
    uint16_t* o = (uint16_t*)hhOut.getBuffer();
    if (!s || !o) return;
    const int OW = hhOut.width(), OH = hhOut.height();
    for (int y = 0; y < OH; y++) {
        int sy = min(y * 2 / 3, HH_H - 1);
        uint16_t* row = o + y * OW;
        if (y > 0 && (y - 1) * 2 / 3 == sy) { memcpy(row, row - OW, OW * 2); continue; }
        const uint16_t* srow = s + sy * HH_W;
        for (int x = 0; x < OW; x++) row[x] = srow[hhXMap[x]];
    }
    hhOut.pushSprite(&lcd, 0, 0);
}
inline float hhBoardBatteryV() { return 0; }

// Panel settings from the console (saved, then restart)
inline bool hhBoardCommand(const String& lc) {
    if (lc.startsWith("panel ") || lc.startsWith("invert ") || lc.startsWith("bgr ")) {
        Preferences pr; pr.begin("hhpanel", false);
        if (lc.startsWith("panel ")) pr.putUChar("kind", lc.indexOf("9486") > 0 || lc.indexOf("ili") > 0 ? 1 : 0);
        else if (lc.startsWith("invert ")) pr.putBool("inv", lc.substring(7).toInt() != 0);
        else pr.putBool("bgr", lc.substring(4).toInt() != 0);
        pr.end();
        Serial.println("[UI] saved - restarting"); Serial.flush(); delay(200); ESP.restart();
        return true;
    }
    return false;
}

// ---- front buttons ----
enum : uint8_t { HHB_NONE, HHB_SELECT, HHB_PREV, HHB_NEXT, HHB_DOWN, HHB_UP };
static const uint8_t HH_BTN_PINS[5] = { HH_PIN_BTN_SELECT, HH_PIN_BTN_PREV, HH_PIN_BTN_NEXT, HH_PIN_BTN_DOWN, HH_PIN_BTN_UP };
static const char* const HH_BTN_NAMES[5] = { "SELECT", "PREV", "NEXT", "DOWN", "UP" };
uint8_t hhBtnEvent = HHB_NONE;                  // set here, handled in hh_main loop()
inline void hhBoardTick() {
    static bool init = false, was[5] = {}; static unsigned long at[5] = {};
    if (!init) { init = true; for (int i = 0; i < 5; i++) pinMode(HH_BTN_PINS[i], INPUT_PULLUP); }
    for (int i = 0; i < 5; i++) {
        bool down = digitalRead(HH_BTN_PINS[i]) == LOW;
        if (down && !was[i] && millis() - at[i] > 120) {
            at[i] = millis(); hhBtnEvent = HHB_SELECT + i;
            Serial.printf("[BTN] gpio %d (%s)\n", HH_BTN_PINS[i], HH_BTN_NAMES[i]);
        }
        was[i] = down;
    }
}
