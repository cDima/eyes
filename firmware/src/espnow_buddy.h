#pragma once
#include <Arduino.h>
#include <stdint.h>
#include "settings.h"

struct BuddyStatus {
    bool        enabled          = false;
    bool        active           = false;
    bool        peerDetected     = false;
    bool        newChirpEvent    = false;
    CharacterId peerCharacter    = CHAR_GRINCHY;
    uint32_t    lastPeerSeenMs   = 0;
    uint32_t    rxPackets        = 0;
    uint32_t    txPackets        = 0;
};

void espNowBuddySetEnabled(BuddyStatus &st, bool enable);
void espNowBuddyUpdate(BuddyStatus &st, const AppSettings &cfg, EmotionId currentEmo, uint32_t nowMs);
