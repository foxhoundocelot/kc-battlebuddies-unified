// ========================================================================================
// HANDHELD :: hh_spriteshare.h
// Downloads buddy sprites over ESP-NOW (core/types.h packet types 10-12) so a handheld
// doesn't need every creature's art built in.
//   buddy  -> type 10 "my sprite is pack #ID, N chunks"   (every presence ping)
//   us     -> type 11 "send me chunks a..b of pack #ID"  (only if we don't have it)
//   buddy  -> type 12 chunks (200 bytes each, ~25 for a 32-frame sheet)
// Missing chunks are re-requested; the finished pack is checked (CRC32), unpacked into PSRAM
// and saved to flash (/spr/<id>.kcs) so it's only ever downloaded once.
// ========================================================================================
#pragma once
#ifndef KC_SIM
#include <LittleFS.h>
#endif
#include <lgfx/utility/lgfx_miniz.h>

#define HH_SPR_MAX_CHUNKS 256          // packs up to 51 KB

static uint32_t hhCrc32(const uint8_t* d, size_t n) {
    uint32_t c = 0xFFFFFFFF;
    for (size_t i = 0; i < n; i++) { c ^= d[i]; for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320 & (0 - (c & 1))); }
    return ~c;
}

struct HHSprDownload {
    bool active; char uid[8]; char name[12];
    uint32_t id, size; uint16_t total, have;
    uint8_t* buf; uint8_t got[HH_SPR_MAX_CHUNKS / 8];
    unsigned long startedAt, lastRx, lastReq; uint8_t tries;
};
static HHSprDownload hhDl = {};
static bool hhFsOk = false;
unsigned long hhSprDownloaded = 0, hhSprFromFlash = 0;

// Unpack a pack (header + zlib pixels) into a sprite slot for `name`
static bool hhSprInstall(const char* name, uint32_t id, const uint8_t* pack, size_t len) {
    if (len < 12 || memcmp(pack, "KCSP", 4) != 0 || pack[4] != 1) { Serial.println("[SPRITE] bad pack header"); return false; }
    uint8_t frames = pack[5], w = pack[6], h = pack[7], npal = pack[8]; int8_t facing = (int8_t)pack[9];
    uint16_t accent = pack[10] | (pack[11] << 8);
    if (w != SPR_W || h != SPR_H || frames > SPR_FRAMES || npal > 64) { Serial.println("[SPRITE] unsupported pack size"); return false; }
    size_t hdr = 12 + npal * 2;
    if (len <= hdr) return false;
    HHDynSprite* d = hhDynSlot(name);
    if (!d) return false;
    size_t need = (size_t)SPR_FRAMES * SPR_W * SPR_H;
    if (!d->pix) {
#ifdef KC_SIM
        d->pix = (uint8_t*)malloc(need);
#else
        d->pix = (uint8_t*)ps_malloc(need);
#endif
    }
    if (!d->pix) { Serial.println("[SPRITE] out of memory"); return false; }
    memset(d->pix, 0, need);
    // The decompressor's work area is ~11 KB - too big for the loop task's stack, so it lives on the heap.
    lgfx_tinfl_decompressor* dec = (lgfx_tinfl_decompressor*)malloc(sizeof(lgfx_tinfl_decompressor));
    if (!dec) { Serial.println("[SPRITE] out of memory"); return false; }
    lgfx_tinfl_init(dec);
    size_t inLen = len - hdr, outLen = need;
    lgfx_tinfl_status st = lgfx_tinfl_decompress(dec, pack + hdr, &inLen, d->pix, d->pix, &outLen,
                                                 TINFL_FLAG_PARSE_ZLIB_HEADER | TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
    free(dec);
    if (st != TINFL_STATUS_DONE || outLen < (size_t)frames * SPR_W * SPR_H) { Serial.printf("[SPRITE] unpack failed (%d)\n", (int)st); return false; }
    memset(d->pal, 0, sizeof(d->pal));
    for (int i = 0; i < npal; i++) d->pal[i] = pack[12 + i * 2] | (pack[13 + i * 2] << 8);
    strlcpy(d->name, name, sizeof(d->name)); d->id = id;
    d->set.name = d->name; d->set.pal = d->pal; d->set.pix = d->pix; d->set.accent = accent; d->set.facing = facing;
    d->used = true;
    return true;
}

#ifndef KC_SIM
static void hhSprPath(char* out, size_t n, uint32_t id) { snprintf(out, n, "/spr/%08lX.kcs", (unsigned long)id); }
#include <sys/stat.h>
static bool hhFileExists(const char* path) {          // quiet: no error line for a missing file
    char full[48]; snprintf(full, sizeof(full), "/littlefs%s", path);
    struct stat st; return stat(full, &st) == 0;
}
static bool hhSprLoadFlash(const char* name, uint32_t id) {
    if (!hhFsOk) return false;
    char path[32]; hhSprPath(path, sizeof(path), id);
    if (!hhFileExists(path)) return false;               // (LittleFS.exists() itself prints an error for missing files)
    File f = LittleFS.open(path, "r"); if (!f) return false;
    size_t n = f.size(); uint8_t* b = (uint8_t*)malloc(n);
    bool ok = b && f.read(b, n) == n && hhCrc32(b, n) == id && hhSprInstall(name, id, b, n);
    f.close(); free(b);
    if (ok) { hhSprFromFlash++; Serial.printf("[SPRITE] %s: loaded from flash (%u bytes)\n", name, (unsigned)n); }
    return ok;
}
static void hhSprSaveFlash(uint32_t id, const uint8_t* b, size_t n) {
    if (!hhFsOk) return;
    char path[32]; hhSprPath(path, sizeof(path), id);
    File f = LittleFS.open(path, "w"); if (!f) return;
    f.write(b, n); f.close();
}
#else
static bool hhSprLoadFlash(const char*, uint32_t) { return false; }
static void hhSprSaveFlash(uint32_t, const uint8_t*, size_t) {}
#endif

void hhSprBegin() {
#ifndef KC_SIM
    hhFsOk = LittleFS.begin(true);
    if (hhFsOk && !LittleFS.exists("/spr")) LittleFS.mkdir("/spr");
    Serial.printf("[SPRITE] cache in flash: %s\n", hhFsOk ? "ready" : "unavailable (downloads kept in RAM only)");
#endif
}

static void hhSprRequest(uint16_t first, uint16_t count) {
    if (!hhSendRaw) return;
    SpriteReqPacket r; memset(&r, 0, sizeof(r));
    r.packetType = KC_PKT_SPRITE_REQ; memcpy(r.targetID, hhDl.uid, sizeof(r.targetID)); r.spriteId = hhDl.id; r.first = first; r.count = count;
    hhSendRaw((const uint8_t*)&r, sizeof(r));
    hhDl.lastReq = millis();
}

static void hhSprOnInfo(const SpriteInfoPacket& p) {
    char name[12]; memcpy(name, p.petName, 11); name[11] = 0;
    uint32_t dyn = hhDynId(name);
    if (dyn == p.spriteId) return;                                  // already have this exact pack
    if (dyn == 0 && hhSpriteFor(name)) return;                      // built-in art (HH_BUILTIN_SPRITES)
    if (hhSprLoadFlash(name, p.spriteId)) return;
    if (hhDl.active) return;                                                               // one download at a time
    if (p.chunks == 0 || p.chunks > HH_SPR_MAX_CHUNKS || p.size > (uint32_t)p.chunks * KC_SPRITE_CHUNK_BYTES) return;
    memset(&hhDl, 0, sizeof(hhDl));
#ifdef KC_SIM
    hhDl.buf = (uint8_t*)malloc(p.size);
#else
    hhDl.buf = (uint8_t*)ps_malloc(p.size);
#endif
    if (!hhDl.buf) return;
    hhDl.active = true; memcpy(hhDl.uid, p.uniqueID, 8); hhDl.uid[7] = 0; strlcpy(hhDl.name, name, sizeof(hhDl.name));
    hhDl.id = p.spriteId; hhDl.size = p.size; hhDl.total = p.chunks; hhDl.startedAt = hhDl.lastRx = millis();
    Serial.printf("[SPRITE] %s: downloading sprite pack (%u bytes, %u chunks)\n", name, (unsigned)p.size, p.chunks);
    hhAddLog(HHC_INFO, "📥 Getting %s's sprite...", name);
    hhSprRequest(0, p.chunks);
}

static void hhSprFinish() {
    bool ok = hhCrc32(hhDl.buf, hhDl.size) == hhDl.id && hhSprInstall(hhDl.name, hhDl.id, hhDl.buf, hhDl.size);
    if (ok) {
        hhSprSaveFlash(hhDl.id, hhDl.buf, hhDl.size);
        hhSprDownloaded++;
        Serial.printf("[SPRITE] %s: sprite ready (%lu ms, %u requests)\n", hhDl.name, millis() - hhDl.startedAt, hhDl.tries + 1);
        hhAddLog(HHC_GOOD, "✨ Got %s's sprite", hhDl.name);
        hhSfx(SFX_SPRITE);
    } else {
        Serial.printf("[SPRITE] %s: pack failed its check - will retry\n", hhDl.name);
    }
    free(hhDl.buf); hhDl.buf = nullptr; hhDl.active = false;
}

static void hhSprOnChunk(const uint8_t* data, int len) {
    if (!hhDl.active || len < 18) return;
    SpriteChunkPacket c; memset(&c, 0, sizeof(c)); memcpy(&c, data, min((size_t)len, sizeof(c)));
    if (c.spriteId != hhDl.id || c.index >= hhDl.total || c.len > KC_SPRITE_CHUNK_BYTES) return;
    if (hhDl.got[c.index >> 3] & (1 << (c.index & 7))) return;
    size_t off = (size_t)c.index * KC_SPRITE_CHUNK_BYTES;
    if (off + c.len > hhDl.size) return;
    memcpy(hhDl.buf + off, c.data, c.len);
    hhDl.got[c.index >> 3] |= 1 << (c.index & 7); hhDl.have++; hhDl.lastRx = millis();
    if (hhDl.have == hhDl.total) hhSprFinish();
}

// Called from hhOnPacket for types 10-12
void hhSprOnPacket(const uint8_t* data, int len) {
    if (data[0] == KC_PKT_SPRITE_INFO && len >= (int)sizeof(SpriteInfoPacket)) {
        SpriteInfoPacket p; memcpy(&p, data, sizeof(p)); hhSprOnInfo(p);
    } else if (data[0] == KC_PKT_SPRITE_CHUNK) hhSprOnChunk(data, len);
}

// Loop: re-request missing chunks, give up after a few tries (the next info packet restarts it)
void hhSprTick() {
    if (!hhDl.active) return;
    unsigned long now = millis();
    if (now - hhDl.lastRx < 500 || now - hhDl.lastReq < 500) return;
    if (++hhDl.tries > 6) {
        Serial.printf("[SPRITE] %s: download stalled (%u/%u) - will retry later\n", hhDl.name, hhDl.have, hhDl.total);
        free(hhDl.buf); hhDl.buf = nullptr; hhDl.active = false; return;
    }
    int first = -1, last = -1;                    // first missing run
    for (int i = 0; i < hhDl.total; i++) {
        bool g = hhDl.got[i >> 3] & (1 << (i & 7));
        if (!g && first < 0) first = i;
        if (first >= 0 && g) { last = i; break; }
    }
    if (first < 0) return;
    if (last < 0) last = hhDl.total;
    hhSprRequest(first, last - first);
}
