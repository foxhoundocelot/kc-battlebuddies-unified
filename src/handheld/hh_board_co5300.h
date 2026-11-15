// ========================================================================================
// HANDHELD :: hh_board_co5300.h
// Waveshare ESP32-S3-Touch-AMOLED-2.06 (the watch): CO5300 410x502 AMOLED over QSPI,
// AXP2101 power chip. Touch (FT3168) is read by hh_touch.h.
//
// The UI draws into `canvas` (HH_W x HH_H = 274x335). hhDisplayPush() scales it (4/3 by
// default, see hh_config_watch.h) into a safe area clear of the bezel, on the fly, straight
// into DMA buffers - no full-size framebuffer needed. LovyanGFX has no QSPI bus, so this is a small
// ESP-IDF spi_master driver.
// ========================================================================================
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <Wire.h>
#include <driver/spi_master.h>
#include <driver/gpio.h>
#define XPOWERS_CHIP_AXP2101
#include <XPowersLib.h>

extern LGFX_Sprite canvas;
XPowersAXP2101 hhPmu;
bool hhPmuOk = false;

static spi_device_handle_t hhQspi = nullptr;
#define HH_QSPI_ROWS   16                                   // output rows per DMA chunk
static uint16_t* hhQspiBuf[2] = { nullptr, nullptr };
#ifndef HH_LCD_SCALE_NUM
#define HH_LCD_SCALE_NUM 3
#define HH_LCD_SCALE_DEN 2
#define HH_LCD_OFF_X 0
#define HH_LCD_OFF_Y 0
#endif
// the drawn area (even sizes: the CO5300 wants even window edges)
#define HH_OUT_W (((HH_W * HH_LCD_SCALE_NUM / HH_LCD_SCALE_DEN) + 1) & ~1)
#define HH_OUT_H (((HH_H * HH_LCD_SCALE_NUM / HH_LCD_SCALE_DEN) + 1) & ~1)
static uint16_t hhXMap[HH_LCD_PHYS_W];

static void hhCs(bool on) { gpio_set_level((gpio_num_t)HH_PIN_QSPI_CS, on ? 0 : 1); }

// Single-line command (+ up to a few data bytes): opcode 0x02, 24-bit address = cmd << 8
static void hhLcdCmd(uint8_t cmd, const uint8_t* d = nullptr, int n = 0) {
    spi_transaction_t t = {};
    t.cmd = 0x02; t.addr = (uint32_t)cmd << 8;
    if (n > 0 && n <= 4) { t.flags = SPI_TRANS_USE_TXDATA; memcpy(t.tx_data, d, n); }
    else if (n > 0) t.tx_buffer = d;
    t.length = n * 8;
    hhCs(true); spi_device_polling_transmit(hhQspi, &t); hhCs(false);
}
static void hhLcdCmd1(uint8_t cmd, uint8_t v) { hhLcdCmd(cmd, &v, 1); }

static void hhLcdWindow(int x0, int y0, int x1, int y1) {
    x0 += HH_LCD_COL_OFFSET; x1 += HH_LCD_COL_OFFSET;
    uint8_t c[4] = { (uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1 };
    uint8_t r[4] = { (uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1 };
    hhLcdCmd(0x2A, c, 4); hhLcdCmd(0x2B, r, 4);
}

static void hhPmuBegin() {
    hhPmuOk = hhPmu.begin(Wire, AXP2101_SLAVE_ADDRESS, HH_PIN_TOUCH_SDA, HH_PIN_TOUCH_SCL);
    if (!hhPmuOk) { Serial.println("[POWER] AXP2101 not found"); return; }
    // same rails as the stock watch firmware
    hhPmu.setDC1Voltage(3300); hhPmu.enableDC1();
    hhPmu.setALDO1Voltage(3300); hhPmu.enableALDO1();
    hhPmu.setALDO2Voltage(3300); hhPmu.enableALDO2();
    hhPmu.setALDO3Voltage(3300); hhPmu.enableALDO3();
    hhPmu.setALDO4Voltage(3300); hhPmu.enableALDO4();
    hhPmu.setBLDO1Voltage(3300); hhPmu.enableBLDO1();
    hhPmu.setBLDO2Voltage(3300); hhPmu.enableBLDO2();
    hhPmu.disableTSPinMeasure();
    hhPmu.enableBattDetection(); hhPmu.enableVbusVoltageMeasure(); hhPmu.enableBattVoltageMeasure(); hhPmu.enableSystemVoltageMeasure();
    hhPmu.setPrechargeCurr(XPOWERS_AXP2101_PRECHARGE_50MA);
    hhPmu.setChargerConstantCurr(XPOWERS_AXP2101_CHG_CUR_200MA);
    hhPmu.setChargerTerminationCurr(XPOWERS_AXP2101_CHG_ITERM_25MA);
    hhPmu.setChargeTargetVoltage(XPOWERS_AXP2101_CHG_VOL_4V2);
    hhPmu.setPowerKeyPressOnTime(XPOWERS_POWERON_1S);
    hhPmu.setPowerKeyPressOffTime(XPOWERS_POWEROFF_6S);
    hhPmu.disableIRQ(XPOWERS_AXP2101_ALL_IRQ); hhPmu.clearIrqStatus();
    hhPmu.enableIRQ(XPOWERS_AXP2101_PKEY_SHORT_IRQ);
    Serial.printf("[POWER] AXP2101 ok | battery %d%% %.2f V | %s\n", hhPmu.getBatteryPercent(), hhPmu.getBattVoltage() / 1000.0f,
                  hhPmu.isCharging() ? "charging" : hhPmu.isVbusIn() ? "USB" : "on battery");
}

inline void hhDisplayBegin() {
    Wire.begin(HH_PIN_TOUCH_SDA, HH_PIN_TOUCH_SCL, 400000);
    Wire.setTimeOut(20);
    hhPmuBegin();
    delay(50);

    gpio_set_direction((gpio_num_t)HH_PIN_QSPI_CS, GPIO_MODE_OUTPUT); hhCs(false);
    pinMode(HH_PIN_LCD_RST, OUTPUT);
    digitalWrite(HH_PIN_LCD_RST, HIGH); delay(10); digitalWrite(HH_PIN_LCD_RST, LOW); delay(20); digitalWrite(HH_PIN_LCD_RST, HIGH); delay(150);

    spi_bus_config_t bus = {};
    bus.mosi_io_num = HH_PIN_QSPI_D0; bus.miso_io_num = HH_PIN_QSPI_D1;
    bus.quadwp_io_num = HH_PIN_QSPI_D2; bus.quadhd_io_num = HH_PIN_QSPI_D3;
    bus.sclk_io_num = HH_PIN_QSPI_SCLK;
    bus.max_transfer_sz = HH_LCD_PHYS_W * HH_QSPI_ROWS * 2 + 16;
    bus.flags = SPICOMMON_BUSFLAG_MASTER | SPICOMMON_BUSFLAG_QUAD;
    esp_err_t e = spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO);
    spi_device_interface_config_t dev = {};
    dev.command_bits = 8; dev.address_bits = 24; dev.mode = 0;
    dev.clock_speed_hz = HH_QSPI_HZ; dev.spics_io_num = -1;      // CS by hand: one frame = many transactions
    dev.flags = SPI_DEVICE_HALFDUPLEX; dev.queue_size = 2;
    if (e == ESP_OK) e = spi_bus_add_device(SPI2_HOST, &dev, &hhQspi);
    if (e != ESP_OK) { Serial.printf("[UI] QSPI init failed (%d)\n", (int)e); return; }
    for (int i = 0; i < 2; i++) hhQspiBuf[i] = (uint16_t*)heap_caps_malloc(HH_LCD_PHYS_W * HH_QSPI_ROWS * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    for (int x = 0; x < HH_LCD_PHYS_W; x++) hhXMap[x] = min(x * HH_LCD_SCALE_DEN / HH_LCD_SCALE_NUM, HH_W - 1);

    // CO5300 init (same as Arduino_GFX's)
    hhLcdCmd(0x11); delay(120);                 // sleep out
    hhLcdCmd1(0xFE, 0x00);
    hhLcdCmd1(0xC4, 0x80);                      // SPI mode
    hhLcdCmd1(0x3A, 0x55);                      // 16-bit colour
    hhLcdCmd1(0x53, 0x20);
    hhLcdCmd1(0x63, 0xFF);                      // HBM brightness
    hhLcdCmd1(0x36, 0x00);
    hhLcdCmd(0x29);                             // display on
    hhLcdCmd1(0x51, 0x00);                      // dark until the first frame is up
    hhLcdCmd1(0x58, 0x00);
    delay(10);
    // whole panel black once (the margins are never drawn again)
    memset(hhQspiBuf[0], 0, HH_LCD_PHYS_W * HH_QSPI_ROWS * 2);
    hhLcdWindow(0, 0, HH_LCD_PHYS_W - 1, HH_LCD_PHYS_H - 1);
    hhCs(true);
    for (int y0 = 0; y0 < HH_LCD_PHYS_H; y0 += HH_QSPI_ROWS) {
        spi_transaction_ext_t t = {};
        t.base.flags = SPI_TRANS_MODE_QIO;
        if (y0 == 0) { t.base.cmd = 0x32; t.base.addr = 0x002C00; }
        else { t.base.flags |= SPI_TRANS_VARIABLE_CMD | SPI_TRANS_VARIABLE_ADDR | SPI_TRANS_VARIABLE_DUMMY; }
        t.base.tx_buffer = hhQspiBuf[0]; t.base.length = min(HH_QSPI_ROWS, HH_LCD_PHYS_H - y0) * HH_LCD_PHYS_W * 16;
        spi_device_polling_transmit(hhQspi, (spi_transaction_t*)&t);
    }
    hhCs(false);
    Serial.printf("[UI] CO5300 %dx%d over QSPI @ %d MHz | UI %dx%d drawn %dx%d at %d,%d\n", HH_LCD_PHYS_W, HH_LCD_PHYS_H, HH_QSPI_HZ / 1000000,
                  HH_W, HH_H, HH_OUT_W, HH_OUT_H, HH_LCD_OFF_X, HH_LCD_OFF_Y);
}

inline void hhDisplayBrightness(uint8_t v) { if (hhQspi) hhLcdCmd1(0x51, v); }

// Push the canvas, scaled 1.5x. Two DMA buffers: fill one while the other is on the wire.
inline void hhDisplayPush() {
    if (!hhQspi || !hhQspiBuf[0] || !hhQspiBuf[1]) return;
    const uint16_t* src = (const uint16_t*)canvas.getBuffer();
    if (!src) return;
    hhLcdWindow(HH_LCD_OFF_X, HH_LCD_OFF_Y, HH_LCD_OFF_X + HH_OUT_W - 1, HH_LCD_OFF_Y + HH_OUT_H - 1);
    hhCs(true);
    spi_transaction_ext_t tr[2] = {};
    int inFlight = 0, bi = 0;
    for (int y0 = 0; y0 < HH_OUT_H; y0 += HH_QSPI_ROWS) {
        int rows = min(HH_QSPI_ROWS, HH_OUT_H - y0);
        uint16_t* out = hhQspiBuf[bi];
        if (inFlight == 2) { spi_transaction_t* done; spi_device_get_trans_result(hhQspi, &done, portMAX_DELAY); inFlight--; }
        for (int r = 0; r < rows; r++) {
            int sy = min((y0 + r) * HH_LCD_SCALE_DEN / HH_LCD_SCALE_NUM, HH_H - 1);
            const uint16_t* s = src + sy * HH_W;
            uint16_t* o = out + r * HH_OUT_W;
            if (r > 0 && min((y0 + r - 1) * HH_LCD_SCALE_DEN / HH_LCD_SCALE_NUM, HH_H - 1) == sy) { memcpy(o, o - HH_OUT_W, HH_OUT_W * 2); continue; }
            for (int x = 0; x < HH_OUT_W; x++) o[x] = s[hhXMap[x]];
        }
        spi_transaction_ext_t& t = tr[bi];
        memset(&t, 0, sizeof(t));
        t.base.flags = SPI_TRANS_MODE_QIO;
        if (y0 == 0) { t.base.cmd = 0x32; t.base.addr = 0x002C00; }        // RAMWR, then the pixels in quad mode
        else { t.base.flags |= SPI_TRANS_VARIABLE_CMD | SPI_TRANS_VARIABLE_ADDR | SPI_TRANS_VARIABLE_DUMMY; t.command_bits = 0; t.address_bits = 0; t.dummy_bits = 0; }
        t.base.tx_buffer = out; t.base.length = rows * HH_OUT_W * 16;
        spi_device_queue_trans(hhQspi, (spi_transaction_t*)&t, portMAX_DELAY);
        inFlight++; bi ^= 1;
    }
    while (inFlight--) { spi_transaction_t* done; spi_device_get_trans_result(hhQspi, &done, portMAX_DELAY); }
    hhCs(false);
}

inline float hhBoardBatteryV() { return hhPmuOk ? hhPmu.getBattVoltage() / 1000.0f : 0; }
inline int hhBoardBatteryPct() { return hhPmuOk ? hhPmu.getBatteryPercent() : -1; }
inline bool hhBoardCharging() { return hhPmuOk && hhPmu.isCharging(); }

// Short press on the side (power) key = next screen, like the BOOT button
bool hhPwrKeyPressed = false;
inline void hhBoardTick() {
    static unsigned long next = 0;
    if (!hhPmuOk || millis() < next) return;
    next = millis() + 60;
    hhPmu.getIrqStatus();
    if (hhPmu.isPekeyShortPressIrq()) hhPwrKeyPressed = true;
    hhPmu.clearIrqStatus();
}
