#pragma once
#include <Arduino.h>
#include <stdint.h>

enum CharacterId : uint8_t {
    CHAR_GRINCHY = 0,
    CHAR_PUP     = 1,
    CHAR_ORBIT   = 2,
    CHAR_COUNT   = 3
};

enum EmotionId : uint8_t {
    EMO_IDLE      = 0,
    EMO_HAPPY     = 1,
    EMO_SMUG      = 2,
    EMO_ANGRY     = 3,
    EMO_DIZZY     = 4,
    EMO_SLEEPY    = 5,
    EMO_SURPRISED = 6,
    EMO_COUNT     = 7
};

enum EyeColorId : uint8_t {
    COLOR_YELLOW_GREEN = 0,  // Classic Grinchy neon charteuse
    COLOR_WARM_AMBER   = 1,  // Max-type Pup warm golden amber
    COLOR_ICE_CYAN     = 2,  // Orbit minimal cyber cyan
    COLOR_CRIMSON      = 3,  // Fiery crimson red
    COLOR_LAVENDER     = 4,  // Soft plasma lavender
    COLOR_PURE_WHITE   = 5,  // Crisp high-contrast OLED white
    COLOR_COUNT        = 6
};

enum BrightnessMode : uint8_t {
    BRIGHT_LOW  = 0,
    BRIGHT_MED  = 1,
    BRIGHT_HIGH = 2,
    BRIGHT_AUTO = 3,
    BRIGHT_COUNT = 4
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
    uint8_t        volume         = 75;          // 0..100
    BrightnessMode brightnessMode = BRIGHT_HIGH;
    bool           emotionLocked  = false;
    EmotionId      lockedEmotion  = EMO_IDLE;
};

extern const EyeColorDef kEyeColors[COLOR_COUNT];
extern const char *kCharacterNames[CHAR_COUNT];
extern const char *kEmotionNames[EMO_COUNT];
extern const char *kBrightnessNames[BRIGHT_COUNT];

void settingsLoad(AppSettings &s);
void settingsSave(const AppSettings &s);
uint8_t brightnessModeToHwLevel(BrightnessMode mode, bool isNightOrIdleDim);
EyeColorId defaultColorForCharacter(CharacterId c);
