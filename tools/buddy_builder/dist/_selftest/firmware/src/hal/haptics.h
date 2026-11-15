// ========================================================================================
// HARDWARE MODULE :: hal/haptics.h
// Coin vibration motor (H-bridge IN3/IN4, active braking) and/or iPhone taptic engine
// (H-bridge IN1/IN2). A board can have either, both, or neither (HAS_COIN_MOTOR /
// HAS_TAPTIC in the board file). Everything falls back gracefully:
//   executeTapticClick() -> taptic if present, else a coin pulse, else just waits.
// ========================================================================================
#pragma once

uint16_t activeTapticDelayUs = 2850;     // taptic drive half-period (serial: "t <us>")

void hapticsInit() {
#if HAS_COIN_MOTOR
    pinMode(PIN_COIN_IN3, OUTPUT); pinMode(PIN_COIN_IN4, OUTPUT);
    digitalWrite(PIN_COIN_IN3, LOW); digitalWrite(PIN_COIN_IN4, LOW);
#endif
#if HAS_TAPTIC
    pinMode(PIN_TAPTIC_IN1, OUTPUT); pinMode(PIN_TAPTIC_IN2, OUTPUT);
    digitalWrite(PIN_TAPTIC_IN1, LOW); digitalWrite(PIN_TAPTIC_IN2, LOW);
#endif
}

// ---- Coin motor ----
void coinOn()  {
#if HAS_COIN_MOTOR
    digitalWrite(PIN_COIN_IN4, LOW); digitalWrite(PIN_COIN_IN3, HIGH);
#endif
}
void coinBrakeOff(uint16_t brakeMs) {
#if HAS_COIN_MOTOR
    digitalWrite(PIN_COIN_IN3, HIGH); digitalWrite(PIN_COIN_IN4, HIGH); delay(brakeMs);
    digitalWrite(PIN_COIN_IN3, LOW);  digitalWrite(PIN_COIN_IN4, LOW);
#endif
}

// Short, snappy pulse (menus, hits). Blocking for durationMs + 30 ms brake.
void executeCoinPulse(uint16_t durationMs) {
#if HAS_COIN_MOTOR
    coinOn(); delay(durationMs); coinBrakeOff(30);
#else
    asyncWait(durationMs);
#endif
}

// Longer rumble with a reverse kick-start; keeps the face animating while it runs.
void executeCoinVibration(uint16_t durationMs) {
#if HAS_COIN_MOTOR
    digitalWrite(PIN_COIN_IN3, LOW); digitalWrite(PIN_COIN_IN4, HIGH); delay(5);
    coinOn(); asyncWait(durationMs); coinBrakeOff(50);
#else
    asyncWait(durationMs);
#endif
}

// ---- Taptic engine (falls back to coin) ----
void executeTapticClick(uint16_t pulseDurationMs) {
#if HAS_TAPTIC
    unsigned long start = millis();
    while (millis() - start < pulseDurationMs) {
        digitalWrite(PIN_TAPTIC_IN1, HIGH); digitalWrite(PIN_TAPTIC_IN2, LOW);
        delayMicroseconds(activeTapticDelayUs);
        digitalWrite(PIN_TAPTIC_IN1, LOW);  digitalWrite(PIN_TAPTIC_IN2, HIGH);
        delayMicroseconds(activeTapticDelayUs);
        uiTick();
    }
    digitalWrite(PIN_TAPTIC_IN1, LOW); digitalWrite(PIN_TAPTIC_IN2, LOW);
#else
    executeCoinPulse(pulseDurationMs < 20 ? 20 : pulseDurationMs);
#endif
}

// Tone + the board's best haptic at the same time.
void playToneWithTaptic(uint16_t freq, uint16_t dur) {
    startHardwareTone(freq);
    executeTapticClick(dur);
    stopHardwareTone();
}

// Serial hardware tests: "t [us]", "coin", "combo". Returns true if handled.
bool hapticsCommand(const String& command) {
    if (command == "t" || command.startsWith("t ")) {
        int spaceIdx = command.indexOf(' ');
        if (spaceIdx > 0) activeTapticDelayUs = command.substring(spaceIdx + 1).toInt();
        Serial.printf("[HAPTIC TEST] Taptic %s (%u us)\n", HAS_TAPTIC ? "engine" : "fallback -> coin", activeTapticDelayUs);
        executeTapticClick(500);
        return true;
    }
    if (command == "coin" || command == "c") {
        Serial.println(HAS_COIN_MOTOR ? "[HAPTIC TEST] Coin motor 1 s..." : "[HAPTIC TEST] No coin motor on this board.");
        executeCoinVibration(1000);
        return true;
    }
    if (command == "combo") {
        Serial.println("[HAPTIC TEST] Taptic + coin combo");
        coinOn(); executeTapticClick(500); coinBrakeOff(50);
        return true;
    }
    return false;
}
