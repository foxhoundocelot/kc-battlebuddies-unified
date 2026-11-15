// ========================================================================================
// HARDWARE MODULE :: hal/buzzer.h            (any board with PIN_PIEZO_BUZZER)
// Piezo buzzer on LEDC channel 7. Volume 0-10 (buzzerVolumeLevel) -> PWM duty 0-127.
// triggerBuzzerChirp() is non-blocking; buzzerService() (called every loop) ends it.
// ========================================================================================
#pragma once

#define BUZZER_LEDC_CH 7

uint8_t buzzerVolumeLevel = 10;          // 0-10, saved to /save.dat
unsigned long toneCutoffTime = 0;        // non-blocking chirp end time

void applyBuzzerVolume(uint8_t lvl) {
    buzzerVolumeLevel = constrain(lvl, (uint8_t)0, (uint8_t)10);
    sysVolumeBuzzer = (buzzerVolumeLevel == 0) ? 0 : map(buzzerVolumeLevel, 1, 10, 15, 127);
}

void buzzerInit() {
#if HAS_BUZZER
    ledcSetup(BUZZER_LEDC_CH, 2000, 8);
    ledcAttachPin(PIN_PIEZO_BUZZER, BUZZER_LEDC_CH);
    ledcWrite(BUZZER_LEDC_CH, 0);
#endif
    applyBuzzerVolume(buzzerVolumeLevel);
}

void startHardwareTone(uint16_t freq) {
#if HAS_BUZZER
    if (ENABLE_PROCEDURAL_AUDIO && sysVolumeBuzzer > 0 && freq > 0) {
        ledcWriteTone(BUZZER_LEDC_CH, freq);
        ledcWrite(BUZZER_LEDC_CH, sysVolumeBuzzer);
    }
#endif
}

void stopHardwareTone() {
#if HAS_BUZZER
    ledcWriteTone(BUZZER_LEDC_CH, 0);
    ledcWrite(BUZZER_LEDC_CH, 0);
#endif
}

// Blocking tone that keeps the face animating (asyncWait -> uiTick).
void playTone(uint16_t freq, uint16_t dur) {
    toneCutoffTime = 0;
    startHardwareTone(freq);
    asyncWait(dur);
    stopHardwareTone();
}

// Non-blocking short chirp (menus, UI clicks).
void triggerBuzzerChirp(uint16_t freq, uint16_t durationMs) {
    if (ENABLE_PROCEDURAL_AUDIO && sysVolumeBuzzer > 0 && freq > 0) {
        startHardwareTone(freq);
        toneCutoffTime = millis() + durationMs;
    }
}

// Call every loop (and from uiTick) to end non-blocking chirps.
void buzzerService() {
    if (toneCutoffTime > 0 && millis() >= toneCutoffTime) { stopHardwareTone(); toneCutoffTime = 0; }
}
