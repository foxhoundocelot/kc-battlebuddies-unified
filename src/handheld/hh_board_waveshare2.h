// ========================================================================================
// HANDHELD :: hh_board_waveshare2.h
// LovyanGFX setup for the Waveshare ESP32-S3-Touch-LCD-2 (ST7789 240x320). Touch: hh_touch.h.
// Pins come from hh_config.h. A different handheld = a different board file.
// ========================================================================================
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>

class HH_Display : public lgfx::LGFX_Device {
    lgfx::Panel_ST7789  _panel;
    lgfx::Bus_SPI       _bus;
    lgfx::Light_PWM     _light;
public:
    HH_Display() {
        { auto c = _bus.config();
          c.spi_host = SPI2_HOST; c.spi_mode = 0;
          c.freq_write = HH_SPI_HZ; c.freq_read = 8000000;
          c.spi_3wire = false; c.use_lock = true; c.dma_channel = SPI_DMA_CH_AUTO;
          c.pin_sclk = HH_PIN_SCLK; c.pin_mosi = HH_PIN_MOSI; c.pin_miso = -1; c.pin_dc = HH_PIN_DC;
          _bus.config(c); _panel.setBus(&_bus); }
        { auto c = _panel.config();
          c.pin_cs = HH_PIN_CS; c.pin_rst = -1; c.pin_busy = -1;
          c.panel_width = 240; c.panel_height = 320;
          c.offset_x = 0; c.offset_y = 0; c.offset_rotation = 0;
          c.readable = false; c.invert = true; c.rgb_order = false;
          c.dlen_16bit = false; c.bus_shared = true;
          _panel.config(c); }
        { auto c = _light.config();
          c.pin_bl = HH_PIN_BL; c.invert = false; c.freq = 44100; c.pwm_channel = 7;
          _light.config(c); _panel.setLight(&_light); }
        // touch is read by hh_touch.h (Arduino Wire), not by LovyanGFX
        setPanel(&_panel);
    }
};

// ---- the three calls the rest of the firmware uses (every board file provides them) ----
extern HH_Display lcd;
extern LGFX_Sprite canvas;
inline void hhDisplayBegin() { lcd.init(); lcd.setRotation(HH_ROTATION); lcd.fillScreen(TFT_BLACK); }
inline void hhDisplayBrightness(uint8_t v) { lcd.setBrightness(v); }
inline void hhDisplayPush() { canvas.pushSprite(&lcd, 0, 0); }
inline float hhBoardBatteryV() {
#if HH_BAT_ADC_PIN >= 0
    return analogReadMilliVolts(HH_BAT_ADC_PIN) * HH_BAT_DIVIDER / 1000.0f;
#else
    return 0;
#endif
}
inline void hhBoardTick() {}
