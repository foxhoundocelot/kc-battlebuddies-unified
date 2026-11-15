// ========================================================================================
// KC BATTLE BUDDIES CORE :: core/sprite_share.h      (shared by every creature)
// Sends this buddy's sprite pack to handhelds that ask for it (packet types 10-12).
// A profile opts in with  #define PROFILE_SPRITE_PACK "sprites/gamma_pack.h"
// ========================================================================================
#pragma once

#ifdef PROFILE_SPRITE_PACK
#include PROFILE_SPRITE_PACK
#define KC_SPRITE_CHUNKS ((KC_SPRITE_PACK_LEN + KC_SPRITE_CHUNK_BYTES - 1) / KC_SPRITE_CHUNK_BYTES)

static volatile int kcSprNext = -1, kcSprEnd = -1;     // chunk range still to send (-1 = idle)
static unsigned long kcSprLastSend = 0;
static unsigned long kcSprRequests = 0;

// Type 10 - "this is what I look like" (sent with every presence ping)
void kcSpriteInfoBroadcast() {
    if (myPet.currentStance == STANCE_OFFLINE || myPet.currentStance == STANCE_DARK) return;
    SpriteInfoPacket p; memset(&p, 0, sizeof(p));
    p.packetType = KC_PKT_SPRITE_INFO;
    strlcpy(p.uniqueID, myPet.uniqueID, sizeof(p.uniqueID)); strlcpy(p.petName, myPet.name, sizeof(p.petName));
    p.spriteId = KC_SPRITE_PACK_ID; p.size = KC_SPRITE_PACK_LEN; p.chunks = KC_SPRITE_CHUNKS;
    kcSend((uint8_t*)&p, sizeof(p));
}

// Type 11 arrives (radio task): remember which chunks to send; the main loop sends them
void kcSpriteOnRequest(const uint8_t* data, int len) {
    SpriteReqPacket r; memset(&r, 0, sizeof(r)); memcpy(&r, data, min((size_t)len, sizeof(r)));
    r.targetID[7] = 0;
    if (strcmp(r.targetID, myPet.uniqueID) != 0 || r.spriteId != KC_SPRITE_PACK_ID) return;
    int first = r.first, end = min((int)r.first + (int)r.count, (int)KC_SPRITE_CHUNKS);
    if (first >= end) return;
    if (kcSprNext < 0) { kcSprNext = first; kcSprEnd = end; }
    else { if (first < kcSprNext) kcSprNext = first; if (end > kcSprEnd) kcSprEnd = end; }   // merge with what's queued
    kcSprRequests++;
}

// Main loop: one chunk every few ms, never blocking
void kcSpriteShareLoop() {
    if (kcSprNext < 0 || millis() - kcSprLastSend < 6) return;
    kcSprLastSend = millis();
    int i = kcSprNext;
    SpriteChunkPacket c; memset(&c, 0, sizeof(c));
    c.packetType = KC_PKT_SPRITE_CHUNK; strlcpy(c.uniqueID, myPet.uniqueID, sizeof(c.uniqueID));
    c.spriteId = KC_SPRITE_PACK_ID; c.index = i; c.total = KC_SPRITE_CHUNKS;
    int off = i * KC_SPRITE_CHUNK_BYTES, n = min(KC_SPRITE_CHUNK_BYTES, KC_SPRITE_PACK_LEN - off);
    c.len = n; memcpy_P(c.data, KC_SPRITE_PACK + off, n);
    kcSend((uint8_t*)&c, sizeof(c) - KC_SPRITE_CHUNK_BYTES + n);
    if (++kcSprNext >= kcSprEnd) {
        Serial.printf("[SPRITE] sent my sprite pack (%d chunks, %d bytes)\n", (int)KC_SPRITE_CHUNKS, (int)KC_SPRITE_PACK_LEN);
        kcSprNext = kcSprEnd = -1;
    }
}
#else
void kcSpriteInfoBroadcast() {}
void kcSpriteOnRequest(const uint8_t*, int) {}
void kcSpriteShareLoop() {}
#endif
