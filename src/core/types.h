// ========================================================================================
// KC BATTLE BUDDIES CORE :: core/types.h   (shared by every creature — creature-specific stuff goes in profiles/)
// Shared enums, packet formats and the creature save struct. Changing a packet or the
// LocalPetState struct means updating EVERY buddy and handheld (and old /save.dat files).
// ========================================================================================
#pragma once

#define KC_CORE_VERSION "2.0-unified"

enum ElementType { NEUTRAL=0, FIRE=1, WATER=2, PLANT=3, MACHINE=4, BUG=5, ICE=6, MYSTICAL=7, MYST_MACH=8, BUG_MACH=9, CYBORG=10 };
enum StatusEffect { STATUS_NONE=0, STATUS_BURN=1, STATUS_FREEZE=2, STATUS_PARALYZE=3, STATUS_DRAIN=4, STATUS_SLEEP=5 };
enum ItemType { ITEM_NONE=0, ITEM_HEAL_POTION=1, ITEM_OVERCLOCK=2, ITEM_SHIELD_CORE=3 };
enum StanceType { AGGRESSIVE=0, PASSIVE=1, FRIENDLY=2, PLAYFUL=3, STANCE_DARK=4, STANCE_OFFLINE=5,
                  STANCE_WILD=6 };   // WILD: out hunting wild creatures (core/wild.h), ignores other buddies
enum RecoveryState { ACTIVE_NORMAL=0, RECOVERING_REGEN=1, POST_BATTLE_REST=2, PLAY_COOLDOWN=3 };

struct Move { char name[16]; ElementType element; uint16_t basePower; bool isHealingSkill; StatusEffect effect; uint8_t effectChance; };

// ---- Radio packets (ESP-NOW broadcast, channel 1) ----
// packetType: 0 heartbeat | 1 attack | 2 defeated | 3 play | 4 presence | 5 telemetry | 6 sensor | 7 settings | 8 drive (planned)
//             9 owner command (handheld -> its own buddy)
//             10 sprite info | 11 sprite request | 12 sprite chunk   (sprite sharing, see core/sprite_share.h)
// DO NOT change these layouts - every handheld and old firmware depends on them.
// Heartbeats (type 0) also carry extras for handhelds in fields a heartbeat doesn't otherwise use:
//   interactionRound = recovery mode (0 active 1 regen 2 rest 3 play cooldown) | 0x80 while in combat
//   attackType       = repair patches << 4 | overclock chips      statusInflicted = active status
//   basePower        = trust 0..100                                moveName        = rival's name (in combat)
//   interactionRound bit 0x40 = MANUAL battle control (owner picks the moves on a handheld)
// ruleFormat bit 0x80 (KC_RULE_WILD) = part of a WILD encounter (core/wild.h): handhelds show it,
//   buddies ignore it. The wild creature's own packets have ownerID "WILD".
#define KC_RULE_WILD 0x80
struct __attribute__((packed)) BattlePacket {               // 170 bytes
    uint8_t packetType; char petName[12]; uint8_t speciesType; uint16_t currentLevel;
    uint32_t currentXP; char moveName[16]; uint8_t attackType; uint16_t basePower;
    uint16_t statAttack; uint16_t statDefense; uint16_t statSpeed;
    uint8_t specialAbility; uint8_t outboundStance; uint8_t ruleFormat;
    uint8_t interactionRound; uint16_t remainingHP; uint16_t maxHP; uint8_t statusInflicted;
    char uniqueID[8]; char ownerID[12]; char telemetryMessage[32]; char flavorMessage[64];
};

struct __attribute__((packed)) SensorPacket {
    uint8_t packetType; char petName[12]; char uniqueID[8]; float temperature; float humidity;
};

struct __attribute__((packed)) SettingsPacket {
    uint8_t packetType; char targetID[8]; uint8_t speakerVolume; uint8_t buzzerVolume;
};

#define MAX_SOCIAL_ENTRIES 10
struct SocialEntry { char uniqueID[8]; char ownerID[12]; bool isBlocked; bool isFriend; };

// ---- Saved creature state (written raw to /save.dat) ----
struct LocalPetState {
    char name[12]; char nickname[16]; char uniqueID[8]; char ownerID[12];
    ElementType element; uint16_t level; uint8_t evoTier;
    int currentHP; int maxHP; uint16_t attack; uint16_t defense; uint16_t speed;
    uint8_t specialAbility; uint32_t currentXP; uint16_t availableSkillPoints;
    uint8_t combatMode; uint8_t allowedSensors; bool isSynthetic; bool isCyborgOrInhabited;
    uint8_t specialCallIndex; char customSound1[24]; char customSound2[24];
    int moveCharges[5]; int itemHealCharges; int itemOverclockCharges;
    uint8_t currentStance; uint8_t trustLevel; bool hasLearnedHeal; bool usedBattleHealSkill;
    uint32_t playXP; uint8_t trustMoveTier; bool hasLearnedTrustMove; bool usedTrustSkill;
    StatusEffect activeStatus; uint8_t statusTurnsRemaining;
    uint8_t corruptedWaferStacks; uint8_t lucidDreamSpeedDrains;
    bool microCodeMadnessShieldActive; bool nightTerrorActive; uint8_t nightTerrorTurnsRemaining;
    uint16_t totalBattlesFought; uint16_t totalBattlesWon; uint16_t totalBattlesLost;
    uint16_t totalPlayInteractions; uint16_t totalFriendlyEncounters;
    bool milestoneFought5; bool milestoneWon10; bool milestoneTier2Unlocked;
    bool milestoneTier3Unlocked; bool milestonePlayBoostUnlocked; bool milestoneFriendshipUnlocked;
    char heldItemName[16]; int activeOverclockBonus; bool isOverclocked;
    bool sensorShortCircuited; bool systemRebootRequired; uint8_t hackedSensorBitmask;
    SocialEntry socialRegistry[MAX_SOCIAL_ENTRIES]; bool awaitingManualHandshake; unsigned long manualChallengeDeadline;
};

// ---- Timing: see Configuration_adv.h ----

// ---- Core events: every creature reacts to these (see master/reactions.h) ----
enum KCEvent : uint8_t {
    KC_EVT_HANDSHAKE,      // first contact with another buddy
    KC_EVT_CHALLENGER,     // combat started
    KC_EVT_ATTACK,         // we fired a move
    KC_EVT_HIT_SMALL, KC_EVT_HIT_BIG, KC_EVT_CRIT,
    KC_EVT_FIREWALL,       // blocked a cheated packet
    KC_EVT_VICTORY, KC_EVT_DEFEAT,
    KC_EVT_LEVEL_UP, KC_EVT_ACHIEVEMENT, KC_EVT_TRUST_HEAL,
    KC_EVT_PLAY, KC_EVT_STANCE, KC_EVT_ITEM,
    KC_EVT_SETTINGS,       // a handheld changed our volume
    KC_EVT_RECOVERED,      // back to full HP / ready
    KC_EVT_COUNT
};

// ---- Reserved packet types (not sent by creatures yet) ----
#define KC_PKT_DRIVE 8     // RC drive from a handheld (wheeled buddies like DAZI) - planned

// ---- Type 9: owner command from a handheld ----
// Only obeyed when targetID is this buddy's uniqueID AND ownerID matches its owner.
// The buddy answers with a telemetry packet (telemetryMessage "ACK <seq>") and a fresh heartbeat.
#define KC_PKT_COMMAND 9
enum KCCommand : uint8_t {
    KC_CMD_PING   = 1,     // just answer (handheld checks the link)
    KC_CMD_STANCE = 2,     // arg = StanceType 0..3 or 6 (WILD)
    KC_CMD_PET    = 3,     // play / pet interaction
    KC_CMD_ITEM   = 4,     // arg = 1 repair patch, 2 overclock chip
    KC_CMD_MUSIC  = 5,     // arg = 0 status, 1 play/pause, 2 next, 3 previous, 4 stop
    KC_CMD_VOLUME = 6,     // arg = speaker volume 0..21
    KC_CMD_BUZZER = 7,     // arg = buzzer volume 0..10
    KC_CMD_MOVE   = 8,     // arg = move slot 0-3, 4 = trust skill   (manual battle: "this one!")
    KC_CMD_BATTLE = 9,     // arg = 0 AUTO (the buddy fights by itself) | 1 MANUAL (you pick each move)
    KC_CMD_HELLO  = 10,    // "I'm here" every few s - no answer. Manual turns only wait for a handheld that's near.
    KC_CMD_WILD   = 11,    // start a wild encounter: arg 0 = owner walked enough steps, 1 = EXPLORE button
};
// Music status (any buddy with a speaker) goes out as telemetry (type 5):
//   telemetryMessage = "NP <state 0 off|1 playing|2 paused> <track#> <tracks> <speaker 0-21> <buzzer 0-10> <sec> <length sec>"
//   flavorMessage    = track file name
struct __attribute__((packed)) CommandPacket {
    uint8_t packetType; char targetID[8]; char ownerID[12]; uint8_t cmd; uint8_t arg; uint16_t seq;
};

// ---- Type 13: manual battle turn ----
// A buddy in MANUAL control whose owner's handheld is near doesn't pick its own move: it sends
// this (state 1, every ~1.5 s with the time left) and waits for KC_CMD_MOVE. When the time runs
// out it uses the AI's pick. state 0 = the turn is over. The rival buddy treats these as
// "still here, still thinking" so it doesn't time the fight out; handhelds show the move menu
// (owner) or "<name> is choosing..." (everyone else).
#define KC_PKT_TURN   13
#define KC_TURN_MOVES 5
struct __attribute__((packed)) TurnMove {
    char name[16]; uint8_t element; uint16_t power; int8_t charges;  // charges -1 = unlimited
    uint8_t flags;                                                   // 1 usable | 2 heal / trust skill
    int8_t edge;                                                     // vs the rival: +1 super effective, -1 resisted
};
struct __attribute__((packed)) TurnPacket {                         // 154 bytes
    uint8_t packetType; char petName[12]; char uniqueID[8]; char ownerID[12];
    uint8_t state; uint8_t secondsLeft; uint8_t aiPick; uint8_t turnNo; char rivalName[12];
    TurnMove moves[KC_TURN_MOVES];
};

// ---- Types 10-12: sprite sharing ----
// Each buddy carries only ITS OWN sprite pack (profiles/sprites/*_pack.h, ~5 KB compressed).
// It announces it (type 10, every presence ping); a handheld that doesn't have that pack yet
// asks for chunks (type 11) and the buddy sends them (type 12). Handhelds cache packs in flash.
#define KC_PKT_SPRITE_INFO   10
#define KC_PKT_SPRITE_REQ    11
#define KC_PKT_SPRITE_CHUNK  12
#define KC_SPRITE_CHUNK_BYTES 200
struct __attribute__((packed)) SpriteInfoPacket {
    uint8_t packetType; char uniqueID[8]; char petName[12]; uint32_t spriteId; uint32_t size; uint16_t chunks;
};
struct __attribute__((packed)) SpriteReqPacket {
    uint8_t packetType; char targetID[8]; uint32_t spriteId; uint16_t first; uint16_t count;
};
struct __attribute__((packed)) SpriteChunkPacket {      // 218 bytes
    uint8_t packetType; char uniqueID[8]; uint32_t spriteId; uint16_t index; uint16_t total; uint8_t len;
    uint8_t data[KC_SPRITE_CHUNK_BYTES];
};
