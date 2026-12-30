#pragma once
#include <Arduino.h>
#include <stdint.h>
#include "settings.h"

enum SfxId : uint8_t {
    SFX_NONE       = 0,
    SFX_BOOT       = 1,
    SFX_PET        = 2,
    SFX_DIZZY      = 3,
    SFX_SMUG       = 4,
    SFX_BARK       = 5,
    SFX_CLICK      = 6,
    SFX_KNOCK_PEEK = 7,  // Phase 2: suspicious low groan on desk knock
    SFX_CLAP_GASP  = 8,  // Phase 2: startled chirp on loud clap
    SFX_ROLL       = 9,  // Phase 2: Magic 8-Ball / Dice tumble chime
    SFX_POMO_DONE  = 10, // Phase 2: Pomodoro interval bell
    SFX_BUDDY_HI   = 11, // Phase 2: ESP-NOW desk buddy chirp
};

bool  audioInit(bool enabled, uint8_t volumePercent, bool micEnabled, MicSensitivity micSens, bool sdAvailable);
void  audioSetConfig(bool enabled, uint8_t volumePercent);
void  audioSetMicConfig(bool micEnabled, MicSensitivity micSens);
void  audioPlay(SfxId sfx);
bool  audioIsReady();

// Offline ES7210 dual-mic RMS reactivity getters
bool  audioMicOnline();
float audioGetMicRms();        // 0.0 .. 1.0 smoothed live RMS
float audioGetGrooveLevel();   // 0.0 .. 1.0 sustained music/voice groove pulse
bool  audioConsumeClap();      // True once per detected sharp clap
