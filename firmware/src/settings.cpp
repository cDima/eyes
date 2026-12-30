#include "settings.h"
#include <Preferences.h>

static inline constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint16_t)(r & 0xF8) << 8) | ((uint16_t)(g & 0xFC) << 3) | (b >> 3);
}

const EyeColorDef kEyeColors[COLOR_COUNT] = {
    { "Yellow-Green", rgb565(184, 245,  32), rgb565(238, 255, 165), rgb565( 96, 138,  14) },
    { "Warm Amber",   rgb565(245, 158,  32), rgb565(255, 224, 150), rgb565(140,  76,  14) },
    { "Ice Cyan",     rgb565( 48, 226, 255), rgb565(190, 248, 255), rgb565( 16, 118, 155) },
    { "Crimson",      rgb565(255,  54,  68), rgb565(255, 175, 180), rgb565(138,  18,  26) },
    { "Lavender",     rgb565(186, 132, 255), rgb565(235, 212, 255), rgb565( 94,  58, 150) },
    { "Pure White",   rgb565(242, 246, 252), rgb565(255, 255, 255), rgb565(130, 140, 155) },
};

const char *kCharacterNames[CHAR_COUNT] = {
    "Grinchy",
    "Scruffy Pup",
    "Orbit Bot",
    "Avocado Pit",
    "Neko Cat",
    "Bloub",
};

const char *kEmotionNames[EMO_COUNT] = {
    "Idle",
    "Happy",
    "Smug",
    "Angry",
    "Dizzy",
    "Sleepy",
    "Surprised",
    "Peek",
};

const char *kBrightnessNames[BRIGHT_COUNT] = {
    "Low",
    "Medium",
    "High",
    "Auto-Dim",
};

const char *kMicSensNames[MIC_COUNT] = {
    "Low",
    "Med",
    "High",
};

static Preferences s_prefs;

void settingsLoad(AppSettings &s) {
    if (!s_prefs.begin("eyes_cfg", true)) {
        return;
    }
    uint8_t ch = s_prefs.getUChar("char", static_cast<uint8_t>(CHAR_GRINCHY));
    uint8_t co = s_prefs.getUChar("color", static_cast<uint8_t>(COLOR_YELLOW_GREEN));
    uint8_t br = s_prefs.getUChar("bright", static_cast<uint8_t>(BRIGHT_HIGH));
    uint8_t em = s_prefs.getUChar("emo", static_cast<uint8_t>(EMO_IDLE));
    uint8_t ms = s_prefs.getUChar("micsens", static_cast<uint8_t>(MIC_MED));
    uint8_t ut = s_prefs.getUChar("utiltab", static_cast<uint8_t>(UTIL_CLOCK));

    s.character      = (ch < CHAR_COUNT) ? static_cast<CharacterId>(ch) : CHAR_GRINCHY;
    s.colorId        = (co < COLOR_COUNT) ? static_cast<EyeColorId>(co) : COLOR_YELLOW_GREEN;
    s.soundEnabled   = s_prefs.getBool("sfx", true);
    s.volume         = constrain(s_prefs.getUChar("vol", 75), 0, 100);
    s.brightnessMode = (br < BRIGHT_COUNT) ? static_cast<BrightnessMode>(br) : BRIGHT_HIGH;
    s.emotionLocked  = s_prefs.getBool("emolock", false);
    s.lockedEmotion  = (em < EMO_COUNT) ? static_cast<EmotionId>(em) : EMO_IDLE;

    s.micEnabled     = s_prefs.getBool("micen", true);
    s.micSensitivity = (ms < MIC_COUNT) ? static_cast<MicSensitivity>(ms) : MIC_MED;
    s.utilityTab     = (ut < UTIL_COUNT) ? static_cast<UtilityTab>(ut) : UTIL_CLOCK;
    s.espNowEnabled  = s_prefs.getBool("espnow", false);
    s.petFood        = constrain(s_prefs.getUChar("pfood", 85), 0, 100);
    s.petJoy         = constrain(s_prefs.getUChar("pjoy",  90), 0, 100);
    s.petEnergy      = constrain(s_prefs.getUChar("pene",  88), 0, 100);
    s_prefs.end();
}

void settingsSave(const AppSettings &s) {
    if (!s_prefs.begin("eyes_cfg", false)) {
        return;
    }
    s_prefs.putUChar("char", static_cast<uint8_t>(s.character));
    s_prefs.putUChar("color", static_cast<uint8_t>(s.colorId));
    s_prefs.putBool("sfx", s.soundEnabled);
    s_prefs.putUChar("vol", s.volume);
    s_prefs.putUChar("bright", static_cast<uint8_t>(s.brightnessMode));
    s_prefs.putBool("emolock", s.emotionLocked);
    s_prefs.putUChar("emo", static_cast<uint8_t>(s.lockedEmotion));

    s_prefs.putBool("micen", s.micEnabled);
    s_prefs.putUChar("micsens", static_cast<uint8_t>(s.micSensitivity));
    s_prefs.putUChar("utiltab", static_cast<uint8_t>(s.utilityTab));
    s_prefs.putBool("espnow", s.espNowEnabled);
    s_prefs.putUChar("pfood", s.petFood);
    s_prefs.putUChar("pjoy",  s.petJoy);
    s_prefs.putUChar("pene",  s.petEnergy);
    s_prefs.end();
}

uint8_t brightnessModeToHwLevel(BrightnessMode mode, bool isNightOrIdleDim) {
    switch (mode) {
        case BRIGHT_LOW:  return 55;
        case BRIGHT_MED:  return 145;
        case BRIGHT_HIGH: return 235;
        case BRIGHT_AUTO: return isNightOrIdleDim ? 38 : 210;
        default:          return 200;
    }
}

EyeColorId defaultColorForCharacter(CharacterId c) {
    switch (c) {
        case CHAR_GRINCHY: return COLOR_YELLOW_GREEN;
        case CHAR_PUP:     return COLOR_WARM_AMBER;
        case CHAR_ORBIT:   return COLOR_ICE_CYAN;
        case CHAR_AVOCADO: return COLOR_PURE_WHITE;
        case CHAR_NEKO:    return COLOR_WARM_AMBER;
        case CHAR_BLOUB:   return COLOR_PURE_WHITE;
        default:           return COLOR_YELLOW_GREEN;
    }
}
