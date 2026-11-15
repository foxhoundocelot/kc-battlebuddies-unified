// ========================================================================================
// KC BATTLE BUDDIES CORE :: core/api.h   (shared by every creature — creature-specific stuff goes in profiles/)
// 1) Core functions a buddy's own code may call (declared here, defined in the core files).
// 2) HOOKS — implemented once, generically, in core/hooks.h from the active profile.
// 3) Hardware functions every buddy must provide (sounds, storage).
// ========================================================================================
#pragma once

// ---------- 1. Core API ----------
const char* getElementStr(uint8_t elem);
const char* getStanceStr(uint8_t stance);
uint32_t getXPForNextLevel(uint16_t lvl);
void sanitizeFlavorText(const char* input, char* output, size_t maxLen);
void broadcastProximityHeartbeat();
void broadcastPresencePing();
void broadcastTelemetryPacket(const char* flavorText);
void broadcastCommandAck(uint16_t seq, const char* text);
void processStatChangeCommand(String command);
void broadcastSensorPacket();
void broadcastDefeatPacket();
void transmitPlaySession(const char* targetName);
void initializeCreatureProfile();
void processPlayExperience(uint16_t xpAmount);
void handlePlayInteraction();
void cycleNextStance();
void kcSetStance(uint8_t s);
bool kcValidStance(int s);
const char* kcStanceEmoji(uint8_t s);
void applyHandlerItem(String itemName);
void resetMoveCharges();
void enterRegenMode(const char* reasonStr, bool wasDefeated);
void executeMove(int moveIndex);
void runBattleDecisionAI(uint8_t rivalElement);
void awardExperience(uint16_t opponentLevel, bool triggeredCloseCall);
void awardDefeatXP(uint16_t opponentLevel, int rivalRemainingHP, int rivalMaxHP);
void asyncWait(uint16_t dur);
void kcCoreSetupRadio();
void kcCoreLoop();
void kcCoreSerialPoll();

// ---------- 2. Hooks (core/hooks.h) ----------
// (KCEvent enum lives in core/types.h)
void kcReact(KCEvent e);                         // faces, eyes, speech, lights...
void kcHaptic(uint16_t ms);                      // vibration pulse
void kcIdleTick();                               // keep animations alive inside short blocking waits
void kcIdleSound();                              // optional sound when idle chatter fires
void kcApplyVolumes(uint8_t speaker0to21, uint8_t buzzer0to10);
uint8_t kcBuzzerLevel();                         // 0-10, for status/console
void kcOnProfileLoaded();                        // e.g. rename trust move
bool kcDeviceCommand(String cmd);                // buddy-only serial commands; return true if handled
void kcDeviceHelp();                             // print those commands
void kcDeviceStatus();                           // extra lines for "status"
const char* kcDebugTag();                        // short buddy state for the 15 s debug line

// ---------- 3. Face module (ui/face_*) provides ----------
void uiSetup();                                   // init screen(s)
void uiBoot();                                    // boot splash / animation
void uiBootDone();                                // end of setup(): boot results / wake-up
void uiUpdate();                                  // called every loop
void uiTick();                                    // keep animations alive inside short waits
void uiShowExpression(EyeExpression e, uint16_t ms);
void uiSay(const char* text, uint16_t durationMs = 3800);
void uiShowMessage(const char* l1, const char* l2, const char* l3);
void uiDeviceHelp(); void uiDeviceStatus(); const char* uiDebugTag();
bool uiCommand(const String& cmd);
EyeExpression pickIdleExpression(uint16_t& outMs);   // from the profile idle list (core/hooks.h)

// ---------- 4. Hardware every buddy provides ----------
void playTone(uint16_t freq, uint16_t dur);
void playToneWithTaptic(uint16_t freq, uint16_t dur);
void triggerBuzzerChirp(uint16_t freq, uint16_t durationMs);
void executeTapticClick(uint16_t ms); void executeCoinPulse(uint16_t ms); void executeCoinVibration(uint16_t ms);
void startHardwareTone(uint16_t freq); void stopHardwareTone(); void applyBuzzerVolume(uint8_t lvl);
void sfx_ibm_boot(); void sfx_happy_chitter(); void sfx_angry_chitter(); void sfx_attack_laser();
void sfx_damage_hit(); void sfx_victory_smug(); void sfx_death_cry(); void sfx_heal();
void saveGameData(); void loadGameData(); void generateUniqueID();
