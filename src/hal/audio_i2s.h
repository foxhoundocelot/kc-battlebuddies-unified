// ========================================================================================
// HARDWARE MODULE :: hal/audio_i2s.h + mic
// MAX98357A I2S amp (ESP32-audioI2S on core 0) and the optional INMP441 microphone
// (I2S_NUM_1, 16 kHz, read as a loudness level).
// ========================================================================================
#pragma once

void audioTask(void *pvParameters) {
    while (true) {
        if (sdAvailable) audio.loop();
        vTaskDelay(2);
    }
}

void audioStartTask() {
#if HAS_I2S_AMP
    xTaskCreatePinnedToCore(audioTask, "AudioTask", 10000, NULL, 5, NULL, 0);
#endif
}

#if HAS_MIC
void initMic() {
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
        .sample_rate = 16000,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 4,
        .dma_buf_len = 128,
        .use_apll = false,
        .tx_desc_auto_clear = false,
        .fixed_mclk = 0
    };
    i2s_pin_config_t pin_config = {
        .bck_io_num = I2S_BCLK,
        .ws_io_num = I2S_LRC,
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = I2S_DIN
    };
    i2s_driver_install(I2S_NUM_1, &i2s_config, 0, NULL);
    i2s_set_pin(I2S_NUM_1, &pin_config);
    Serial.println("[MIC] INMP441 ready.");
}

// 0 .. 18000 loudness of the latest samples (non-blocking).
uint32_t getMicAmplitude() {
    int32_t samples[32];
    size_t bytesRead = 0;
    if (i2s_read(I2S_NUM_1, &samples, sizeof(samples), &bytesRead, 0) == ESP_OK && bytesRead > 0) {
        int32_t maxAmp = 0;
        for (size_t i = 0; i < bytesRead / sizeof(int32_t); i++) {
            int32_t v = abs(samples[i] >> 8);
            if (v > maxAmp) maxAmp = v;
        }
        int32_t scaled = maxAmp >> 3;
        return (uint32_t)min(scaled, (int32_t)18000);
    }
    return 0;
}
#else
void initMic() {}
uint32_t getMicAmplitude() { return 0; }
#endif
