// ========================================================================================
// HANDHELD :: hh_radio.h
// ESP-NOW on channel 1 (same settings as the buddies). Packets arrive on the WiFi task, so
// the callback only copies them into a small queue; hhRadioPoll() hands them to the model
// from the main loop. Signal strength comes from a promiscuous-mode sniffer.
// ========================================================================================
#pragma once

#ifdef KC_HYBRID
#define HH_RXQ 40          // the built-in buddy sends sprite chunks back-to-back
#else
#define HH_RXQ 16
#endif
struct HHRx { uint8_t mac[6]; uint8_t len; int8_t rssi; uint8_t data[250]; };   // 250 = biggest ESP-NOW packet
static HHRx hhRxQ[HH_RXQ];
static volatile uint8_t hhRxHead = 0, hhRxTail = 0;
static portMUX_TYPE hhRxMux = portMUX_INITIALIZER_UNLOCKED;
static volatile uint32_t hhRxDropped = 0;

// last RSSI per sender MAC (filled by the sniffer)
struct HHRssi { uint8_t mac[6]; int8_t rssi; };
static HHRssi hhRssiTab[HH_MAX_BUDDIES];
static int8_t hhRssiFor(const uint8_t* mac) {
    for (auto& r : hhRssiTab) if (memcmp(r.mac, mac, 6) == 0) return r.rssi;
    return 0;
}
static void IRAM_ATTR hhSniffer(void* buf, wifi_promiscuous_pkt_type_t type) {
    if (type != WIFI_PKT_MGMT) return;
    const wifi_promiscuous_pkt_t* p = (const wifi_promiscuous_pkt_t*)buf;
    const uint8_t* hdr = p->payload;
    if ((hdr[0] & 0xFC) != 0xD0) return;          // action frames only (ESP-NOW)
    const uint8_t* src = hdr + 10;
    int free = -1;
    for (int i = 0; i < HH_MAX_BUDDIES; i++) {
        if (memcmp(hhRssiTab[i].mac, src, 6) == 0) { hhRssiTab[i].rssi = p->rx_ctrl.rssi; return; }
        if (free < 0 && hhRssiTab[i].rssi == 0) free = i;
    }
    if (free < 0) free = (src[5]) % HH_MAX_BUDDIES;
    memcpy(hhRssiTab[free].mac, src, 6); hhRssiTab[free].rssi = p->rx_ctrl.rssi;
}

#if defined(ESP_IDF_VERSION_MAJOR) && ESP_IDF_VERSION_MAJOR >= 5
static void hhOnRecv(const esp_now_recv_info_t* info, const uint8_t* data, int len) { const uint8_t* mac = info->src_addr;
#else
static void hhOnRecv(const uint8_t* mac, const uint8_t* data, int len) {
#endif
    if (len <= 0) return;
    portENTER_CRITICAL(&hhRxMux);
    uint8_t next = (hhRxHead + 1) % HH_RXQ;
    if (next == hhRxTail) { hhRxDropped++; portEXIT_CRITICAL(&hhRxMux); return; }
    HHRx& r = hhRxQ[hhRxHead];
    memcpy(r.mac, mac, 6);
    r.len = (uint8_t)min(len, (int)sizeof(r.data));
    memcpy(r.data, data, r.len);
    r.rssi = hhRssiFor(mac);
    hhRxHead = next;
    portEXIT_CRITICAL(&hhRxMux);
}

static const uint8_t HH_BROADCAST[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
static void hhRadioSend(const uint8_t* data, int len) { esp_now_send(HH_BROADCAST, data, len); }

bool hhRadioBegin() {
    WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.disconnect(); delay(100);
    esp_wifi_set_ps(WIFI_PS_NONE);
    esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
    esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_11B);   // match the buddies
    wifi_promiscuous_filter_t f = { .filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT };
    esp_wifi_set_promiscuous_filter(&f);
    esp_wifi_set_promiscuous_rx_cb(hhSniffer);
    esp_wifi_set_promiscuous(true);
    if (esp_now_init() != ESP_OK) { Serial.println("[RADIO] ESP-NOW init FAILED"); return false; }
    esp_now_register_recv_cb(hhOnRecv);
    esp_now_peer_info_t peer = {};
    memcpy(peer.peer_addr, HH_BROADCAST, 6); peer.channel = 1; peer.encrypt = false; peer.ifidx = WIFI_IF_STA;
    esp_now_add_peer(&peer);
    hhSendRaw = hhRadioSend;
    Serial.printf("[RADIO] Listening on channel 1 | MAC %s\n", WiFi.macAddress().c_str());
    return true;
}

#ifdef KC_HYBRID
// ---- HYBRID: this handheld shares the board with its own buddy (see hh_hybrid.h) ----
// The buddy already started WiFi + ESP-NOW. One receive callback feeds both halves, the
// buddy's outgoing packets are tapped straight into our queue, and what we send goes to
// the buddy directly as well as over the air.
#include "../core/hybrid_api.h"
static uint8_t hhOwnMac[6];
static void hhQueuePacket(const uint8_t* mac, const uint8_t* data, int len, int8_t rssi) {
    if (len <= 0) return;
    portENTER_CRITICAL(&hhRxMux);
    uint8_t next = (hhRxHead + 1) % HH_RXQ;
    if (next == hhRxTail) { hhRxDropped++; portEXIT_CRITICAL(&hhRxMux); return; }
    HHRx& r = hhRxQ[hhRxHead];
    memcpy(r.mac, mac, 6); r.len = (uint8_t)min(len, (int)sizeof(r.data)); memcpy(r.data, data, r.len); r.rssi = rssi;
    hhRxHead = next;
    portEXIT_CRITICAL(&hhRxMux);
}
static void hhTapFromBuddy(const uint8_t* data, int len) { hhQueuePacket(hhOwnMac, data, len, -20); }   // "right here"
#if defined(ESP_IDF_VERSION_MAJOR) && ESP_IDF_VERSION_MAJOR >= 5
static void hhHybridRecv(const esp_now_recv_info_t* info, const uint8_t* data, int len) { const uint8_t* mac = info->src_addr;
    hhOnRecv(info, data, len);
#else
static void hhHybridRecv(const uint8_t* mac, const uint8_t* data, int len) {
    hhOnRecv(mac, data, len);
#endif
    kcHybridCoreRecv(mac, data, len);          // the buddy hears the air too
}
static void hhHybridSend(const uint8_t* data, int len) {
    esp_now_send(HH_BROADCAST, data, len);     // other devices may care (e.g. a second handheld)
    kcHybridCoreRecv(hhOwnMac, data, len);     // our own buddy gets it directly
}
bool hhRadioBeginHybrid() {
    esp_read_mac(hhOwnMac, ESP_MAC_WIFI_STA);
    wifi_promiscuous_filter_t f = { .filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT };
    esp_wifi_set_promiscuous_filter(&f);
    esp_wifi_set_promiscuous_rx_cb(hhSniffer);
    esp_wifi_set_promiscuous(true);
    esp_now_register_recv_cb(hhHybridRecv);    // replaces the buddy's own callback - and calls it
    kcTxTap = hhTapFromBuddy;
    hhSendRaw = hhHybridSend;
    Serial.printf("[HYBRID] screen joined to %s on this board (internal ESP-NOW bridge up)\n", kcHybridBuddyName());
    return true;
}
#endif

// Hand queued packets to the model (main loop only)
void hhRadioPoll() {
    while (hhRxTail != hhRxHead) {
        HHRx r;
        portENTER_CRITICAL(&hhRxMux);
        r = hhRxQ[hhRxTail]; hhRxTail = (hhRxTail + 1) % HH_RXQ;
        portEXIT_CRITICAL(&hhRxMux);
        if (r.rssi == 0) r.rssi = hhRssiFor(r.mac);
        hhOnPacket(r.mac, r.data, r.len, r.rssi);
    }
}
