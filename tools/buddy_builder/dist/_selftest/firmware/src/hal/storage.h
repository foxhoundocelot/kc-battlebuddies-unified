// ========================================================================================
// HARDWARE MODULE :: hal/storage.h
// SD card (SDMMC 1-bit OR SPI — set SD_INTERFACE in the board file), USB drive mode,
// save/load of /save.dat, unique ID from the MAC.
//
// /save.dat layout is unchanged from the old per-buddy firmware, so existing saves load:
//   [LocalPetState][buzzerVolumeLevel 1 byte][sysVolumeSpeaker 1 byte]
// ========================================================================================
#pragma once

USBMSC USBMSC_Device;
#if SD_INTERFACE == SD_IF_SPI
SPIClass spiSD(HSPI);
#endif

static int32_t onMSCRead(uint32_t lba, uint32_t offset, void* buffer, uint32_t bufsize) {
    DRESULT res = disk_read(0, (BYTE*)buffer, lba, bufsize / 512);
    return (res == RES_OK) ? bufsize : -1;
}
static int32_t onMSCWrite(uint32_t lba, uint32_t offset, uint8_t* buffer, uint32_t bufsize) {
    DRESULT res = disk_write(0, (const BYTE*)buffer, lba, bufsize / 512);
    return (res == RES_OK) ? bufsize : -1;
}
static bool onMSCCallback(uint8_t power, bool start, bool load_eject) { return true; }

void initSDCard() {
    sdAvailable = false;
#if SD_INTERFACE == SD_IF_MMC
    SD_MMC.setPins(SD_MMC_CLK_PIN, SD_MMC_CMD_PIN, SD_MMC_D0_PIN);
    if (!SD_MMC.begin("/sdcard", true /* 1-bit mode */)) { Serial.println("[SD CARD] None detected (SDMMC)."); return; }
#elif SD_INTERFACE == SD_IF_SPI
    spiSD.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
    // Try fast first, then slower clocks (long wires / breakout boards / a card that
    // was mid-transfer when the board reset). A card stuck from a reset needs a power cycle.
    {
        static const uint32_t SD_SPEEDS[] = { 80000000, 20000000, 4000000 };
        bool ok = false;
        for (uint32_t hz : SD_SPEEDS) {
            pinMode(SD_CS, OUTPUT); digitalWrite(SD_CS, HIGH); delay(20);
            if (SD.begin(SD_CS, spiSD, hz)) { Serial.printf("[SD CARD] SPI at %lu MHz\n", (unsigned long)(hz / 1000000)); ok = true; break; }
            SD.end();
            Serial.printf("[SD CARD] No answer at %lu MHz...\n", (unsigned long)(hz / 1000000));
        }
        if (!ok) { Serial.println("[SD CARD] None detected (SPI). If a card IS inserted, unplug power for 5 s (cards lock up after a reset mid-transfer)."); return; }
    }
#else
    Serial.println("[SD CARD] This board has no SD slot - progress will not be saved.");
    return;
#endif
    sdAvailable = true;
    Serial.println("[SD CARD] Mounted!");
    if (!KC_SD.exists("/default"))      KC_SD.mkdir("/default");
    if (!KC_SD.exists("/music"))        KC_SD.mkdir("/music");
    if (!KC_SD.exists("/music/battle")) KC_SD.mkdir("/music/battle");

#if HAS_I2S_AMP
    audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
    audio.setTone(6, 0, 0);
    audio.setVolume(sysVolumeSpeaker);
    Serial.println("[AUDIO] I2S amp online.");
#endif
}

void initUSBMSCDrive() {
    if (!sdAvailable) return;
    uint32_t secCount = (uint32_t)(KC_SD.cardSize() / 512);
    USBMSC_Device.vendorID("KC_BUDDY");
    USBMSC_Device.productID(PROFILE_USB_NAME);
    USBMSC_Device.productRevision("2.0");
    USBMSC_Device.onRead(onMSCRead);
    USBMSC_Device.onWrite(onMSCWrite);
    USBMSC_Device.onStartStop(onMSCCallback);
    USBMSC_Device.mediaPresent(true);
    USBMSC_Device.begin(secCount, 512);
    USB.begin();
    Serial.println("[USB] Drive mode - the SD card is on your PC. Press RST to exit.");
}

void saveGameData() {
    if (!sdAvailable) return;
    File file = KC_SD.open("/save.dat", FILE_WRITE);
    if (file) {
        file.write((uint8_t*)&myPet, sizeof(LocalPetState));
        file.write((uint8_t*)&buzzerVolumeLevel, sizeof(uint8_t));
        file.write((uint8_t*)&sysVolumeSpeaker, sizeof(uint8_t));
        file.close();
    }
}

void loadGameData() {
    if (!sdAvailable) return;
    if (!KC_SD.exists("/save.dat")) { saveGameData(); return; }
    File file = KC_SD.open("/save.dat", FILE_READ);
    if (!file) return;
    static LocalPetState saved;              // static: keeps this big struct off the stack
    bool gotPet = false;
    if (file.size() >= sizeof(LocalPetState)) gotPet = (file.read((uint8_t*)&saved, sizeof(LocalPetState)) == sizeof(LocalPetState));
    if (file.available()) { uint8_t b; file.read(&b, 1); applyBuzzerVolume(b); }
    if (file.available()) { file.read((uint8_t*)&sysVolumeSpeaker, 1); if (sysVolumeSpeaker > 21) sysVolumeSpeaker = 18; audio.setVolume(sysVolumeSpeaker); }
    file.close();
    if (!gotPet) return;

    // A save from a DIFFERENT creature (SD card moved, or board re-flashed with another
    // profile) is kept as /save_<name>.dat and this creature starts fresh.
    char want[sizeof(saved.name)]; strlcpy(want, PROFILE_NAME, sizeof(want));
    saved.name[sizeof(saved.name) - 1] = '\0';
    if (strcmp(saved.name, want) != 0) {
        char bak[40]; snprintf(bak, sizeof(bak), "/save_%s.dat", saved.name);
        for (char* p = bak + 1; *p; p++) if (*p == ' ') *p = '_';
        if (KC_SD.exists(bak)) KC_SD.remove(bak);
        KC_SD.rename("/save.dat", bak);
        Serial.printf("[SAVE] Card held '%s' - kept as %s, starting '%s' fresh.\n", saved.name, bak, PROFILE_NAME);
        saveGameData();
        return;
    }
    myPet = saved;
}

void generateUniqueID() {
    uint8_t mac[6];
    WiFi.macAddress(mac);
    snprintf(myPet.uniqueID, sizeof(myPet.uniqueID), "#%02X%02X", mac[4], mac[5]);
}

// Hold the board's USB-drive button at power-on to expose the SD card to a PC.
void checkUSBDriveModeAtBoot() {
#ifdef PIN_USB_DRIVE_BTN
    pinMode(PIN_USB_DRIVE_BTN, INPUT_PULLUP);
    delay(5);
    if (digitalRead(PIN_USB_DRIVE_BTN) == LOW && sdAvailable) {
        uiShowMessage("USB DRIVE MODE", "SD card is on your PC.", "Press RST to exit.");
        initUSBMSCDrive();
        while (true) delay(100);
    }
#endif
}

// Serial "sdprobe": tries the SD card on every wiring we've used, to find where it really is.
// Only on SPI-SD boards: on other boards those pins drive other hardware.
#if SD_INTERFACE == SD_IF_SPI
void sdProbe() {
    Serial.println("\n[SDPROBE] Looking for the SD card...");
    struct SpiTry { const char* label; int cs, mosi, sck, miso; };
    const SpiTry tries[] = {
        { "SPI CS10 MOSI11 SCK12 MISO13 (pinouts.docx)", 10, 11, 12, 13 },
        { "SPI CS10 MOSI13 SCK12 MISO11 (MOSI/MISO swapped)", 10, 13, 12, 11 },
    };
    bool found = false;
    for (const SpiTry& t : tries) {
        SD.end(); spiSD.end(); delay(50);
        pinMode(t.miso, INPUT_PULLUP); delay(5);
        int misoIdle = digitalRead(t.miso);
        spiSD.begin(t.sck, t.miso, t.mosi, t.cs);
        pinMode(t.cs, OUTPUT); digitalWrite(t.cs, HIGH); delay(20);
        bool ok = SD.begin(t.cs, spiSD, 4000000);
        Serial.printf("[SDPROBE] %s : %s (MISO idle=%d)\n", t.label, ok ? "CARD FOUND" : "no answer", misoIdle);
        if (ok) { Serial.printf("[SDPROBE]   size %llu MB, type %d\n", SD.cardSize() / (1024ULL * 1024ULL), SD.cardType()); found = true; }
        SD.end();
    }
    spiSD.end(); delay(50);
    SD_MMC.end();
    SD_MMC.setPins(39, 38, 40);
    bool mmc = SD_MMC.begin("/sdcard", true);
    Serial.printf("[SDPROBE] SDMMC 1-bit CLK39 CMD38 D0-40 (on-board slot style) : %s\n", mmc ? "CARD FOUND" : "no answer");
    if (mmc) { Serial.printf("[SDPROBE]   size %llu MB\n", SD_MMC.cardSize() / (1024ULL * 1024ULL)); found = true; }
    SD_MMC.end();
    Serial.println(found ? "[SDPROBE] Done - tell Claude which line said CARD FOUND." : "[SDPROBE] No wiring answered: check the card is in, the module has power (VCC/GND), and power-cycle fully.");
    // put the configured interface back
    initSDCard();
}
#else
void sdProbe() { Serial.println("[SDPROBE] Only available on boards with an SPI SD reader."); }
#endif
