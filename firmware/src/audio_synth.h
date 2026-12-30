#pragma once
#include <Arduino.h>
#include <stdint.h>

enum SfxId : uint8_t {
    SFX_NONE  = 0,
    SFX_BOOT  = 1,
    SFX_PET   = 2,
    SFX_DIZZY = 3,
    SFX_SMUG  = 4,
    SFX_BARK  = 5,
    SFX_CLICK = 6,
};

bool audioInit(bool enabled, uint8_t volumePercent, bool sdAvailable);
void audioSetConfig(bool enabled, uint8_t volumePercent);
void audioPlay(SfxId sfx);
bool audioIsReady();
