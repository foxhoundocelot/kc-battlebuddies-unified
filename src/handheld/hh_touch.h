// ========================================================================================
// HANDHELD :: hh_touch.h
// CST816 capacitive touch read directly over Arduino Wire (simple + easy to debug).
// The chip sleeps when nobody is touching it and then doesn't answer on I2C — that's
// normal, a failed read just means "not touched".
// Raw coordinates are in the panel's portrait space (0..239 x 0..319); hhTouchMap() turns
// them into screen coordinates for HH_ROTATION using the HH_TOUCH_* settings in hh_config.h.
// Every press is logged as "[TOUCH] raw x,y -> screen x,y" so a mis-mapping is easy to fix.
// ========================================================================================
#pragma once
#ifdef KC_SIM
bool hhTouchDebug = false; int hhTouchLastX = -1, hhTouchLastY = -1; unsigned long hhTouchHits = 0;
int8_t hhCalStep = -1; static const int HH_CAL_PTS[4][2] = { { 24, 24 }, { HH_W - 24, 24 }, { HH_W - 24, HH_H - 24 }, { 24, HH_H - 24 } };
#else
#include <Wire.h>
#include <Preferences.h>

// ---- calibration: affine fit (handles offset, scale AND skew), saved in flash ----
//   screen x = xa*mx + xb*my + xc      screen y = ya*mx + yb*my + yc
struct HHTouchCal { float xa, xb, xc, ya, yb, yc; };
static HHTouchCal hhCal = HH_TOUCH_CAL_DEFAULT;
int8_t hhCalStep = -1;                      // -1 = not calibrating, 0..3 = waiting for target n
static const int HH_CAL_PTS[4][2] = { { 24, 24 }, { HH_W - 24, 24 }, { HH_W - 24, HH_H - 24 }, { 24, HH_H - 24 } };
static int hhCalGot[4][2];
static void hhCalLoad() {
    Preferences p; p.begin("hhtouch2", false);
    if (p.isKey("xa")) { hhCal.xa = p.getFloat("xa", 1); hhCal.xb = p.getFloat("xb", 0); hhCal.xc = p.getFloat("xc", 0);
                         hhCal.ya = p.getFloat("ya", 0); hhCal.yb = p.getFloat("yb", 1); hhCal.yc = p.getFloat("yc", 0); }
    p.end();
    Serial.printf("[TOUCH] calibration x = %.3fx %+.3fy %+.1f | y = %.3fx %+.3fy %+.1f\n", hhCal.xa, hhCal.xb, hhCal.xc, hhCal.ya, hhCal.yb, hhCal.yc);
}
bool hhCalSaved() { Preferences p; p.begin("hhtouch2", false); bool k = p.isKey("xa"); p.end(); return k; }
void hhCalStart() { hhCalStep = 0; Serial.println("[TOUCH] calibration: tap the 4 targets"); }
// least squares: target = a*mx + b*my + c over the 4 points (3x3 normal equations, Cramer's rule)
static bool hhFit(int axis, float& a, float& b, float& c) {
    double S[3][3] = { { 0 } }, R[3] = { 0 };
    for (int i = 0; i < 4; i++) {
        double v[3] = { (double)hhCalGot[i][0], (double)hhCalGot[i][1], 1.0 }, t = HH_CAL_PTS[i][axis];
        for (int r = 0; r < 3; r++) { R[r] += v[r] * t; for (int k = 0; k < 3; k++) S[r][k] += v[r] * v[k]; }
    }
    auto det = [](double m[3][3]) { return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]); };
    double D = det(S); if (fabs(D) < 1e-6) return false;
    double out[3];
    for (int col = 0; col < 3; col++) { double M[3][3]; for (int r = 0; r < 3; r++) for (int k = 0; k < 3; k++) M[r][k] = k == col ? R[r] : S[r][k]; out[col] = det(M) / D; }
    a = out[0]; b = out[1]; c = out[2]; return true;
}
static void hhCalFeed(int mx, int my) {
    hhCalGot[hhCalStep][0] = mx; hhCalGot[hhCalStep][1] = my;
    Serial.printf("[TOUCH] target %d at %d,%d read as %d,%d\n", hhCalStep + 1, HH_CAL_PTS[hhCalStep][0], HH_CAL_PTS[hhCalStep][1], mx, my);
    if (++hhCalStep < 4) return;
    HHTouchCal c;
    bool ok = hhFit(0, c.xa, c.xb, c.xc) && hhFit(1, c.ya, c.yb, c.yc);
    if (!ok || c.xa < 0.6f || c.xa > 1.6f || c.yb < 0.6f || c.yb > 1.6f || fabsf(c.xb) > 0.4f || fabsf(c.ya) > 0.4f) {
        Serial.println("[TOUCH] calibration didn't make sense (missed a target?) - starting over"); hhCalStep = 0; return;
    }
    hhCal = c; hhCalStep = -1;
    Preferences p; p.begin("hhtouch2", false);
    p.putFloat("xa", c.xa); p.putFloat("xb", c.xb); p.putFloat("xc", c.xc); p.putFloat("ya", c.ya); p.putFloat("yb", c.yb); p.putFloat("yc", c.yc);
    p.end();
    Serial.printf("[TOUCH] calibrated: x = %.3fx %+.3fy %+.1f | y = %.3fx %+.3fy %+.1f (saved)\n", c.xa, c.xb, c.xc, c.ya, c.yb, c.yc);
    for (int i = 0; i < 4; i++) {
        int sx = (int)(c.xa * hhCalGot[i][0] + c.xb * hhCalGot[i][1] + c.xc), sy = (int)(c.ya * hhCalGot[i][0] + c.yb * hhCalGot[i][1] + c.yc);
        Serial.printf("[TOUCH]   target %d error %d,%d px\n", i + 1, sx - HH_CAL_PTS[i][0], sy - HH_CAL_PTS[i][1]);
    }
}
void hhCalReset() { Preferences p; p.begin("hhtouch2", false); p.clear(); p.end(); hhCal = HH_TOUCH_CAL_DEFAULT; }

static bool hhTouchFound = false;
static unsigned long hhTouchReads = 0, hhTouchHits = 0;
bool hhTouchDebug = false;           // console "touchdbg" draws a crosshair where you touch
int hhTouchLastX = -1, hhTouchLastY = -1;

static void hhI2cScan() {
#ifdef HH_NO_TOUCH
    Serial.println("[TOUCH] no touch panel"); return;
#endif
    Serial.print("[TOUCH] I2C devices on SDA " + String(HH_PIN_TOUCH_SDA) + " / SCL " + String(HH_PIN_TOUCH_SCL) + ":");
    int n = 0;
    for (uint8_t a = 0x08; a <= 0x77; a++) {
        Wire.beginTransmission(a);
        if (Wire.endTransmission() == 0) { Serial.printf(" 0x%02X", a); n++; if (a == HH_TOUCH_ADDR) hhTouchFound = true; }
    }
    Serial.printf("%s\n", n ? "" : " none");
}

#if HH_PIN_TOUCH_INT >= 0 && HH_TOUCH_INT_GATED
static volatile unsigned long hhTouchIntAt = 0;          // last INT edge (catches short pulses too)
static void IRAM_ATTR hhTouchIsr() { hhTouchIntAt = millis(); }
#endif

void hhTouchBegin() {
#ifdef HH_NO_TOUCH
    Serial.println("[TOUCH] this screen has no touch panel - buttons only"); return;
#endif
#if HH_PIN_TOUCH_RST >= 0
    pinMode(HH_PIN_TOUCH_RST, OUTPUT); digitalWrite(HH_PIN_TOUCH_RST, LOW); delay(10); digitalWrite(HH_PIN_TOUCH_RST, HIGH); delay(60);
#endif
#if HH_PIN_TOUCH_INT >= 0
    pinMode(HH_PIN_TOUCH_INT, INPUT_PULLUP);
#if HH_TOUCH_INT_GATED
    attachInterrupt(digitalPinToInterrupt(HH_PIN_TOUCH_INT), hhTouchIsr, FALLING);
#endif
#endif
    Wire.begin(HH_PIN_TOUCH_SDA, HH_PIN_TOUCH_SCL, 400000);
    Wire.setTimeOut(10);
    hhI2cScan();
    hhCalLoad();
#if HH_TOUCH_KEEP_AWAKE
    // Keep the chip awake (register 0xFE = 1 disables auto-sleep) so the first tap isn't lost
    Wire.beginTransmission(HH_TOUCH_ADDR); Wire.write(0xFE); Wire.write(0x01);
    bool ok = Wire.endTransmission() == 0;
    if (ok) hhTouchFound = true;
#endif
#if HH_TOUCH_FT_ACTIVE
    // FocalTech (FT3168/FT6x36): register 0x86 = 0 stops the auto switch to "monitor" mode,
    // where the chip stops answering until it is touched.
    Wire.beginTransmission(HH_TOUCH_ADDR); Wire.write(0x86); Wire.write(0x00);
    if (Wire.endTransmission() == 0) hhTouchFound = true;
    Wire.beginTransmission(HH_TOUCH_ADDR); Wire.write(0xA4); Wire.write(0x00);   // INT held low while touched
    Wire.endTransmission();
#endif
    Serial.printf("[TOUCH] controller at 0x%02X: %s\n", HH_TOUCH_ADDR, hhTouchFound ? "answering" : "silent (may be asleep - touch the screen)");
}

// Raw read: true while a finger is down
static bool hhTouchRaw(int& rx, int& ry) {
#ifdef HH_NO_TOUCH
    return false;
#endif
    // A sleeping chip doesn't answer: after a failed read, wait 50 ms before asking again (short enough not to miss a tap)
    // (every failed read also prints an I2C error line).
    static unsigned long nakUntil = 0; static bool wasNak = false;
#if HH_PIN_TOUCH_INT >= 0 && HH_TOUCH_INT_GATED
    // Interrupt-gated: the chip pulls INT low while a finger is down, so only talk to it then
    // (+60 ms to catch the release). An idle chip sleeps and refuses I2C, which used to flood
    // the log with errors. Safety net: while INT says "no finger", still look every 4 s;
    // if that ever finds a finger with INT high, the pin is wrong -> go back to plain polling.
    static bool intBroken = false, intVerified = false; static unsigned long intLowAt = 0, slowPollAt = 0;
    bool intLow = false;
    if (!intBroken) {
        intLow = digitalRead(HH_PIN_TOUCH_INT) == LOW || millis() - hhTouchIntAt < 40;
        if (intLow) intLowAt = millis();
        else if (millis() - intLowAt > 60) {
            if (intVerified) return false;               // pin proven by a real touch: no polling at all
            if (millis() - slowPollAt < 4000) return false;    // (taps are caught by INT; this only guards a wrong pin)
            slowPollAt = millis();
        }
    }
#endif
    if (wasNak && (long)(millis() - nakUntil) < 0) return false;
    hhTouchReads++;
    Wire.beginTransmission(HH_TOUCH_ADDR);
    Wire.write(0x02);                                   // finger count, then XH XL YH YL
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom((uint8_t)HH_TOUCH_ADDR, (uint8_t)5) != 5) {
        wasNak = true; nakUntil = millis() + 50; return false;
    }
    uint8_t n = Wire.read(), xh = Wire.read(), xl = Wire.read(), yh = Wire.read(), yl = Wire.read();
    if (!hhTouchFound) { hhTouchFound = true; Serial.println("[TOUCH] touch chip woke up"); }
#if HH_TOUCH_FT_ACTIVE
    if (wasNak) { Wire.beginTransmission(HH_TOUCH_ADDR); Wire.write(0x86); Wire.write(0x00); Wire.endTransmission(); }  // it was asleep: keep it awake now
#endif
    wasNak = false;
    if ((n & 0x0F) == 0) return false;
#if HH_PIN_TOUCH_INT >= 0 && HH_TOUCH_INT_GATED
    if (!intBroken && !intLow && millis() - intLowAt > 60) {
        intBroken = true; Serial.println("[TOUCH] INT pin never goes low on touch - polling instead");
    } else if (!intBroken && intLow && !intVerified) {
        intVerified = true; Serial.println("[TOUCH] interrupt pin confirmed - reading only on touch");
    }
#endif
    rx = ((xh & 0x0F) << 8) | xl;
    ry = ((yh & 0x0F) << 8) | yl;
    return true;
}

// Panel (portrait) -> screen coordinates
static void hhTouchMap(int rx, int ry, int& sx, int& sy, int w, int h) {
    int x = rx, y = ry;
#if HH_TOUCH_SWAP_XY
    int t = x; x = y; y = t;
#endif
#ifdef HH_TOUCH_OFF_X
    x -= HH_TOUCH_OFF_X; y -= HH_TOUCH_OFF_Y;
#endif
    x = x * w / HH_TOUCH_RAW_W; y = y * h / HH_TOUCH_RAW_H;      // panel range -> UI canvas
#if HH_TOUCH_FLIP_X
    x = w - 1 - x;
#endif
#if HH_TOUCH_FLIP_Y
    y = h - 1 - y;
#endif
    sx = constrain(x, 0, w - 1); sy = constrain(y, 0, h - 1);
}

// Polled from loop(): true while touched, screen coords in x/y
bool hhTouchRead(int& x, int& y, int w, int h) {
    static unsigned long last = 0; static bool lastDown = false; static int lx = 0, ly = 0;
    if (millis() - last < 12) { x = lx; y = ly; return lastDown; }   // ~80 Hz is plenty
    last = millis();
    int rx, ry;
    bool down = hhTouchRaw(rx, ry);
    if (down) {
        int mx, my;
        hhTouchMap(rx, ry, mx, my, w, h);
        if (hhCalStep >= 0) {                       // calibrating: raw-mapped points, no buttons
            if (!lastDown) hhCalFeed(mx, my);
            lastDown = true; x = mx; y = my; hhTouchLastX = mx; hhTouchLastY = my;
            return false;
        }
        lx = constrain((int)(hhCal.xa * mx + hhCal.xb * my + hhCal.xc + 0.5f) + HH_TOUCH_NUDGE_X, 0, w - 1);
        ly = constrain((int)(hhCal.ya * mx + hhCal.yb * my + hhCal.yc + 0.5f) + HH_TOUCH_NUDGE_Y, 0, h - 1);
        if (!lastDown) { hhTouchHits++; Serial.printf("[TOUCH] raw %d,%d -> screen %d,%d\n", rx, ry, lx, ly); }
        hhTouchLastX = lx; hhTouchLastY = ly;
    }
    lastDown = down; x = lx; y = ly;
    return down && hhCalStep < 0;
}
#endif
