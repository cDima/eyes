#pragma once
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include "settings.h"
#include "hardware_hal.h"

enum AppScreenMode : uint8_t {
    SCREEN_EYES       = 0,
    SCREEN_UTILITY    = 1, // Quick-Flip Nightstand Clock & Pomodoro Focus Timer
    SCREEN_MAGIC8     = 2, // Magic 8-Ball / D6 / D20 Shake Roller
};

enum OracleSubMode : uint8_t {
    ORACLE_8BALL = 0,
    ORACLE_D6    = 1,
    ORACLE_D20   = 2,
    ORACLE_COUNT = 3
};

struct UtilityState {
    // Pomodoro state (25m focus / 5m break)
    bool     pomoRunning   = false;
    bool     pomoIsBreak   = false;
    uint32_t pomoRemainSec = 25 * 60;
    uint32_t pomoLastTickMs = 0;
    bool     clockDimmed   = false;

    // Phase 4: Tamagotchi Mini-Care tick & transient heart pop
    uint32_t careLastDrainMs = 0;
    uint32_t careHeartUntilMs = 0;
    const char *careFeedback = "";

    // Magic 8-Ball / Dice state
    OracleSubMode oracleMode  = ORACLE_8BALL;
    bool          rolling     = false;
    uint32_t      rollEndMs   = 0;
    uint8_t       rollValue   = 0;    // 0..7 for 8-ball index, or 1..6 / 1..20
    bool          hasResult   = false;
};

void utilityInit(UtilityState &u, uint32_t nowMs);
void utilityUpdate(UtilityState &u, AppSettings &cfg, uint32_t nowMs);

// Handle touch/IMU inside Utility Mode (returns true if settings changed)
bool utilityHandleInput(UtilityState &u, AppSettings &cfg, HardwareState &hw, AppScreenMode &mode, uint32_t nowMs);
void utilityRender(Arduino_GFX *g, const UtilityState &u, const AppSettings &cfg, const HardwareState &hw, float phase);

// Magic 8-Ball / Dice Mode handlers
void oracleTriggerRoll(UtilityState &u, uint32_t nowMs);
void oracleHandleInput(UtilityState &u, const HardwareState &hw, AppScreenMode &mode, uint32_t nowMs);
void oracleRender(Arduino_GFX *g, const UtilityState &u, const AppSettings &cfg, float phase);
