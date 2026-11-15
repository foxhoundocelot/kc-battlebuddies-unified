// ========================================================================================
// HANDHELD :: hh_steps.h       STEP COUNTER -> WILD ENCOUNTERS
// Boards with a QMI8658 motion sensor (Waveshare 2" handheld, AMOLED watch: I2C 0x6B) count
// your steps. Every HH_WILD_STEPS_MIN..MAX steps (random) the handheld asks its buddy for a
// wild encounter (KC_CMD_WILD, core/wild.h). No sensor: the EXPLORE button still works, and
// the buddy also rolls its own random timer when no handheld is around.
// Console: "steps" shows the counter, "steps reset" clears it.
// ========================================================================================
#pragma once
#ifdef KC_SIM          // simulator: same variables, no hardware
uint32_t hhStepsTotal = 0; uint16_t hhStepsSinceWild = 120, hhStepsTarget = 500; bool hhImuOk = true;
void hhWildRequest(bool explore) { hhSendCommand(KC_CMD_WILD, explore ? 1 : 0, explore ? "Explore" : "Wild encounter"); }
void hhStepsBegin() {} void hhStepsTick() {}
#else
#include <Preferences.h>
#include <Wire.h>

#ifndef HH_HAS_IMU
#define HH_HAS_IMU 0
#endif
#ifndef HH_WILD_STEPS_MIN
#define HH_WILD_STEPS_MIN 350
#define HH_WILD_STEPS_MAX 900
#endif
#define HH_IMU_ADDR 0x6B

uint32_t hhStepsTotal = 0, hhStepsToday = 0;
uint16_t hhStepsSinceWild = 0, hhStepsTarget = 0;
bool hhImuOk = false;
static unsigned long hhStepLastAt = 0, hhStepsSavedAt = 0, hhWildRetryAt = 0;
static uint32_t hhStepsSavedTotal = 0;

static bool hhImuWrite(uint8_t reg, uint8_t v) {
    Wire.beginTransmission(HH_IMU_ADDR); Wire.write(reg); Wire.write(v); return Wire.endTransmission() == 0;
}
static bool hhImuRead(uint8_t reg, uint8_t* buf, uint8_t n) {
    Wire.beginTransmission(HH_IMU_ADDR); Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((uint8_t)HH_IMU_ADDR, n) != n) return false;
    for (uint8_t i = 0; i < n; i++) buf[i] = Wire.read();
    return true;
}

static void hhStepsNewTarget() { hhStepsTarget = random(HH_WILD_STEPS_MIN, HH_WILD_STEPS_MAX + 1); }

void hhStepsBegin() {
    Preferences p; p.begin("hhsteps", false);     // read-write: a read-only open logs an error on first boot
    hhStepsTotal = hhStepsSavedTotal = p.getULong("total", 0);
    hhStepsSinceWild = p.getUShort("since", 0); hhStepsTarget = p.getUShort("target", 0);
    p.end();
    if (!hhStepsTarget) hhStepsNewTarget();
#if HH_HAS_IMU
    uint8_t who = 0;
    if (hhImuRead(0x00, &who, 1) && who == 0x05) {         // QMI8658 WHO_AM_I
        hhImuWrite(0x02, 0x40);                            // CTRL1: auto-increment addresses
        hhImuWrite(0x03, 0x16);                            // CTRL2: accel +-4 g, ~120 Hz
        hhImuWrite(0x08, 0x01);                            // CTRL7: accel on (gyro off: saves power)
        hhImuOk = true;
    }
    Serial.printf("[STEPS] motion sensor %s | %lu steps | wild in %d\n", hhImuOk ? "QMI8658 ok" : "not found",
                  (unsigned long)hhStepsTotal, (int)hhStepsTarget - (int)hhStepsSinceWild);
#else
    Serial.println("[STEPS] no motion sensor on this board - use EXPLORE for wild encounters");
#endif
}

static void hhStepsSave(bool force) {
    if (!force && hhStepsTotal - hhStepsSavedTotal < 25) return;    // spare the flash
    Preferences p; p.begin("hhsteps", false);
    p.putULong("total", hhStepsTotal); p.putUShort("since", hhStepsSinceWild); p.putUShort("target", hhStepsTarget);
    p.end(); hhStepsSavedTotal = hhStepsTotal; hhStepsSavedAt = millis();
}

// Ask the buddy for a wild encounter (steps reached, or the EXPLORE button)
void hhWildRequest(bool explore) {
    hhSendCommand(KC_CMD_WILD, explore ? 1 : 0, explore ? "Explore" : "Wild encounter");
}

void hhStepsTick() {
    // a due encounter waits for the buddy to be free (online, not fighting, not resting)
    // (steps keep counting in every stance; a due one waits until the buddy is set to WILD)
    if (hhStepsSinceWild >= hhStepsTarget && millis() >= hhWildRetryAt) {
        hhWildRetryAt = millis() + 60000;
        if (hhPartnerOnline()) {
            const HHBuddy& b = hhBuddies[hhPartner];
            if (!b.inCombat && b.mode == 0 && b.stance == 6) {      // steps only find creatures in the WILD stance
                hhSetToast("👣 Something rustles nearby...", HHC_GOOD, 2500);
                hhWildRequest(false);
                hhStepsSinceWild = 0; hhStepsNewTarget(); hhStepsSave(true);
            }
        }
    }
#if HH_HAS_IMU
    static unsigned long next = 0;
    if (!hhImuOk || millis() < next) return;
    next = millis() + 40;                                  // 25 Hz is plenty for walking
    uint8_t d[6];
    if (!hhImuRead(0x35, d, 6)) return;
    int16_t ax = (int16_t)(d[0] | d[1] << 8), ay = (int16_t)(d[2] | d[3] << 8), az = (int16_t)(d[4] | d[5] << 8);
    float g = sqrtf((float)ax * ax + (float)ay * ay + (float)az * az) / 8192.0f;
    // smoothed signal vs. its slow average: a step is a rise above the average, then a fall back
    static float f = 1.0f, avg = 1.0f; static bool armed = true;
    f = f * 0.75f + g * 0.25f; avg = avg * 0.97f + f * 0.03f;
    if (armed && f > avg + 0.11f && millis() - hhStepLastAt > 280) {
        armed = false;
        if (millis() - hhStepLastAt < 2000) {              // only count steps that come in a rhythm
            hhStepsTotal++; if (hhStepsSinceWild < 60000) hhStepsSinceWild++;
        }
        hhStepLastAt = millis();
        hhStepsSave(false);
    } else if (!armed && f < avg - 0.04f) armed = true;
#endif
}

void hhStepsConsole(const String& lc) {
    if (lc == "steps reset") { hhStepsTotal = 0; hhStepsSinceWild = 0; hhStepsNewTarget(); hhStepsSave(true); }
    Serial.printf("[STEPS] %lu total | %u since the last wild one | next at %u | sensor %s\n",
                  (unsigned long)hhStepsTotal, hhStepsSinceWild, hhStepsTarget, hhImuOk ? "ok" : "none");
}
#endif
