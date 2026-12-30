#include "espnow_buddy.h"
#include <WiFi.h>
#include <esp_now.h>
#include <string.h>

struct __attribute__((packed)) EyesBuddyPacket {
    char    magic[4];   // "EYES"
    uint8_t version;    // 1
    uint8_t character;
    uint8_t emotion;
    uint8_t colorId;
    uint32_t seq;
};

static const uint8_t kBroadcastMac[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
static volatile bool    s_rxPending   = false;
static volatile uint8_t s_rxChar      = 0;
static volatile uint32_t s_rxCount    = 0;
static uint32_t         s_lastTxMs    = 0;
static uint32_t         s_lastGreetMs = 0;
static uint32_t         s_txSeq       = 0;

static void onEspNowRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
    (void)info;
    if (!data || len < static_cast<int>(sizeof(EyesBuddyPacket))) return;
    EyesBuddyPacket pkt;
    memcpy(&pkt, data, sizeof(pkt));
    if (pkt.magic[0] == 'E' && pkt.magic[1] == 'Y' && pkt.magic[2] == 'E' && pkt.magic[3] == 'S') {
        s_rxChar = pkt.character;
        s_rxCount++;
        s_rxPending = true;
    }
}

void espNowBuddySetEnabled(BuddyStatus &st, bool enable) {
    if (enable == st.enabled) return;
    st.enabled = enable;

    if (enable) {
        WiFi.mode(WIFI_STA);
        WiFi.disconnect();
        if (esp_now_init() == ESP_OK) {
            esp_now_register_recv_cb(onEspNowRecv);
            esp_now_peer_info_t peer = {};
            memcpy(peer.peer_addr, kBroadcastMac, 6);
            peer.channel = 0;
            peer.encrypt = false;
            esp_now_add_peer(&peer);
            st.active = true;
            Serial.println("[ESP-NOW] Desk Buddy beacon ENABLED");
        } else {
            st.active = false;
            Serial.println("[ESP-NOW] Init failed");
        }
    } else {
        if (st.active) {
            esp_now_deinit();
            st.active = false;
        }
        WiFi.mode(WIFI_OFF);
        st.peerDetected = false;
        st.newChirpEvent = false;
        Serial.println("[ESP-NOW] Desk Buddy beacon DISABLED (Radio OFF)");
    }
}

void espNowBuddyUpdate(BuddyStatus &st, const AppSettings &cfg, EmotionId currentEmo, uint32_t nowMs) {
    st.newChirpEvent = false;
    if (!st.active) return;

    // Broadcast lightweight 12-byte EYES heartbeat every 3.5 seconds
    if (nowMs - s_lastTxMs >= 3500) {
        s_lastTxMs = nowMs;
        EyesBuddyPacket pkt = {};
        pkt.magic[0]  = 'E'; pkt.magic[1] = 'Y'; pkt.magic[2] = 'E'; pkt.magic[3] = 'S';
        pkt.version   = 1;
        pkt.character = static_cast<uint8_t>(cfg.character);
        pkt.emotion   = static_cast<uint8_t>(currentEmo);
        pkt.colorId   = static_cast<uint8_t>(cfg.colorId);
        pkt.seq       = ++s_txSeq;
        if (esp_now_send(kBroadcastMac, reinterpret_cast<const uint8_t *>(&pkt), sizeof(pkt)) == ESP_OK) {
            st.txPackets++;
        }
    }

    if (s_rxPending) {
        s_rxPending = false;
        st.rxPackets = s_rxCount;
        st.peerCharacter = (s_rxChar < CHAR_COUNT) ? static_cast<CharacterId>(s_rxChar) : CHAR_GRINCHY;
        st.lastPeerSeenMs = nowMs;
        st.peerDetected = true;
        if (nowMs - s_lastGreetMs > 12000) {
            s_lastGreetMs = nowMs;
            st.newChirpEvent = true;
        }
    }

    if (st.peerDetected && (nowMs - st.lastPeerSeenMs) > 15000) {
        st.peerDetected = false;
    }
}
