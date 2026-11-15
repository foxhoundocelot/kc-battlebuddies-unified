// ========================================================================================
// KC BATTLE BUDDIES CORE :: core/state.h   (shared by every creature — creature-specific stuff goes in profiles/)
// Runtime state shared by the core. Identity/stats come from the active profile through the
// CONFIG_* bridge in core/derived.h; movePool[5] lives in master/moves.h.
// ========================================================================================
#pragma once

LocalPetState myPet = {
    CONFIG_CREATURE_NAME, "", "#0000", "" /* owner set at boot */, CONFIG_ELEMENT_TYPE, CONFIG_STARTING_LEVEL, 1,
    CONFIG_BASE_HP, CONFIG_BASE_HP, CONFIG_BASE_ATTACK, CONFIG_BASE_DEFENSE, CONFIG_BASE_SPEED,
    0, 0, 0, 0, 0, true, false, 0, "boot.wav", "glitch.wav", {999, 15, 10, 5, 1}, 2, 1,
    CONFIG_START_STANCE, 5, false, false, 0, 1, false, false, STATUS_NONE, 0, 0, 0, false, false, 0,
    0, 0, 0, 0, 0, false, false, false, false, false, false, "", 0, false, false, false, 0, {}, false, 0
};

float battleTemp = 25.0f;
float battleHumidity = 50.0f;

Audio audio;
bool sdAvailable = false;
uint8_t sysVolumeSpeaker = 18;   // 0-21 (MAX98357 via ESP32-audioI2S)
uint8_t sysVolumeBuzzer = 127;   // 0-127 PWM duty for the piezo (set from buzzerVolumeLevel)

bool has_handshaked = false;
unsigned long kcLastRadarAt = 0;          // last heartbeat from another buddy (handshake resets after 60s of silence)
uint8_t broadcastAddress[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
bool linkTrackingAllowed = false;
unsigned long setupStabilizationStartTime = 0;
const unsigned long stabilizationDelayWindow = 5000;

RecoveryState currentRecoveryMode = ACTIVE_NORMAL;
unsigned long recoveryCooldownStartTime = 0;
unsigned long activeRestDuration = TIMING_REST_VICTORY_MIN_MS;
unsigned long lastRegenTickTime = 0;
unsigned long currentRegenTickInterval = 2000;
bool lastBattleWasDefeat = false;

uint8_t playRoundsInCurrentSession = 0;
const uint8_t maxPlayRoundsPerSession = 10;

bool inCombat = false;
unsigned long lastCombatActivityTime = 0;
unsigned long combatStartTime = 0;
unsigned long pendingCounterAttackTime = 0;
bool counterAttackPending = false;
unsigned long lastAttackSentTime = 0;   // used to untangle attacks that cross in the air
int rivalHP = 0, rivalMaxHP = 0;        // last known rival HP (from its attack packets)
char rivalName[12] = "";                 // who we are fighting (screens show it)
bool kcManualMode = false;               // MANUAL battle control (core/manual_battle.h), saved in flash
unsigned long kcOwnerHandheldAt = 0;     // last hello / command from our owner's handheld
volatile bool remoteCmdPending = false;  // a handheld command waiting for the main loop
CommandPacket remoteCmd;
uint8_t pendingTargetElement = 0;

BattlePacket lastOutboundAttack;
bool lastPacketValid = false;
char currentFlavorText[64] = "System Online.";

unsigned long nextHeartbeatTime = 0;
unsigned long nextPresencePingTime = 0;
unsigned long nextSensorPingTime = 0;
unsigned long nextIdleActionTime = 0;
bool isCalibrating = false;   // serial "cal": pause idle chatter
bool debugHeartbeat = DEBUG_HEARTBEAT_DEFAULT;   // serial "dbg": 15 s status line
