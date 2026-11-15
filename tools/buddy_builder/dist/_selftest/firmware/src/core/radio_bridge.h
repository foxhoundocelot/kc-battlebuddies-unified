// ========================================================================================
// KC BATTLE BUDDIES CORE :: core/radio_bridge.h
// Every packet a buddy sends goes through kcSend(): out over ESP-NOW as always, and - on a
// HYBRID device (a buddy with a handheld screen built in, e.g. the SC Ghost Walkman) - a
// copy is handed straight to the built-in handheld, which can't hear its own radio.
// The other direction (handheld -> buddy) is kcHybridCoreRecv() below.
// See handheld/hh_hybrid.h for the full picture.
// ========================================================================================
#pragma once
#include "hybrid_api.h"

void (*kcTxTap)(const uint8_t* data, int len) = nullptr;     // set by the built-in handheld
bool kcWildActive();                                           // core/wild.h
void kcWildOnOwnPacket(const uint8_t* data, size_t len);

static inline esp_err_t kcSend(const uint8_t* data, size_t len) {
    esp_err_t r = esp_now_send(broadcastAddress, data, len);
    if (kcTxTap) kcTxTap(data, (int)len);
    if (kcWildActive()) kcWildOnOwnPacket(data, len);          // a wild fight runs locally (core/wild.h)
    return r;
}
