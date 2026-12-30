#pragma once
#include <Arduino.h>
#include <stdint.h>

enum CharacterId : uint8_t {
    CHAR_GRINCHY = 0,
    CHAR_PUP     = 1,
    CHAR_ORBIT   = 2,
    CHAR_AVOCADO = 3,  // Standing Articulated Avocado Pit!
    CHAR_NEKO    = 4,  // Phase 4: Kawaii Cat ("Neko Buddy")!
    CHAR_BLOUB   = 5,  // Phase 4: Organic Morphing Blob (Bloub-inspired)!
    CHAR_COUNT   = 6
};

enum EmotionId : uint8_t {
    EMO_IDLE      = 0,
    EMO_HAPPY     = 1,
    EMO_SMUG      = 2,
    EMO_ANGRY     = 3,
    EMO_DIZZY     = 4,
    EMO_SLEEPY    = 5,
    EMO_SURPRISED = 6,
    EMO_PEEK      = 7,  // Phase 2: "Don't Wake Me" suspicious one-eye crack open
    EMO_COUNT     = 8
};

enum EyeColorId : uint8_t {
    COLOR_YELLOW_GREEN = 0,
    COLOR_WARM_AMBER   = 1,
    COLOR_ICE_CYAN     = 2,
    COLOR_CRIMSON      = 3,
    COLOR_LAVENDER     = 4,
    COLOR_PURE_WHITE   = 5,
    COLOR_COUNT        = 6
};

enum BrightnessMode : uint8_t {
    BRIGHT_LOW   = 0,
    BRIGHT_MED   = 1,
    BRIGHT_HIGH  = 2,
    BRIGHT_AUTO  = 3,
    BRIGHT_COUNT = 4
};

enum MicSensitivity : uint8_t {
    MIC_LOW   = 0,
    MIC_MED   = 1,
    MIC_HIGH  = 2,
    MIC_COUNT = 3
};

enum UtilityTab : uint8_t {
    UTIL_CLOCK    = 0,
    UTIL_POMODORO = 1,
    UTIL_CARE     = 2,  // Phase 4: Tamagotchi Mini-Care (Feed / Play / Nap)
    UTIL_COUNT    = 3
};

struct EyeColorDef {
    const char *name;
    uint16_t primary565;
    uint16_t highlight565;
    uint16_t dim565;
};

struct AppSettings {
    CharacterId    character      = CHAR_GRINCHY;
    EyeColorId     colorId        = COLOR_YELLOW_GREEN;
    bool           soundEnabled   = true;
    uint8_t        volume         = 75;
    BrightnessMode brightnessMode = BRIGHT_HIGH;
    bool           emotionLocked  = false;
    EmotionId      lockedEmotion  = EMO_IDLE;

    // Phase 2 persistent preferences
    bool           micEnabled     = true;
    MicSensitivity micSensitivity = MIC_MED;
    UtilityTab     utilityTab     = UTIL_CLOCK;
    bool           espNowEnabled  = false; // Strictly OFF by default (100% offline!)

    // Phase 4 Tamagotchi Mini-Care persisted stats (0..100)
    uint8_t        petFood        = 85;
    uint8_t        petJoy         = 90;
    uint8_t        petEnergy      = 88;
};

extern const EyeColorDef kEyeColors[COLOR_COUNT];
extern const char *kCharacterNames[CHAR_COUNT];
extern const char *kEmotionNames[EMO_COUNT];
extern const char *kBrightnessNames[BRIGHT_COUNT];
extern const char *kMicSensNames[MIC_COUNT];

void settingsLoad(AppSettings &s);
void settingsSave(const AppSettings &s);
uint8_t brightnessModeToHwLevel(BrightnessMode mode, bool isNightOrIdleDim);
EyeColorId defaultColorForCharacter(CharacterId c);
