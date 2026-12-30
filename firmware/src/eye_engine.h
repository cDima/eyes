#pragma once
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include "settings.h"
#include "hardware_hal.h"

struct EyeEngineState {
    EmotionId activeEmotion = EMO_IDLE;
    uint32_t  emotionUntilMs = 0;

    // Smoothly interpolated gaze (-1.0 .. +1.0)
    float gazeX = 0.0f;
    float gazeY = 0.0f;
    float targetGazeX = 0.0f;
    float targetGazeY = 0.0f;

    // Natural blink & micro-saccade timers
    float    blinkAmount    = 0.0f;  // 0.0 = open, 1.0 = fully closed
    uint32_t nextBlinkMs    = 2500;
    uint32_t blinkStartMs   = 0;
    bool     blinking       = false;
    uint32_t nextSaccadeMs  = 1800;

    // Idle breathing / bounce phase
    float    animPhase      = 0.0f;
    float    dizzyAngle     = 0.0f;
    uint32_t lastInteractMs = 0;
    bool     autoSleepDim   = false;
};

void eyeEngineInit(EyeEngineState &st, uint32_t nowMs);
void eyeEngineTriggerEmotion(EyeEngineState &st, EmotionId emo, uint32_t durationMs, uint32_t nowMs);
void eyeEngineUpdate(EyeEngineState &st, const AppSettings &cfg, const HardwareState &hw, uint32_t nowMs, float dtSec);
void eyeEngineRender(Arduino_GFX *canvas, const EyeEngineState &st, const AppSettings &cfg, const HardwareState &hw);
