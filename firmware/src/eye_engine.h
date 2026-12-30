#pragma once
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include "settings.h"
#include "hardware_hal.h"

static constexpr int kMaxParticles = 24;

struct EyeParticle {
    float x, y;
    float vx, vy;
    float life;     // 0.0 = dead, 1.0 = fresh
    uint8_t size;
};

struct EyeEngineState {
    EmotionId activeEmotion  = EMO_IDLE;
    uint32_t  emotionUntilMs = 0;

    // Smoothly interpolated gaze (-1.0 .. +1.0)
    float gazeX       = 0.0f;
    float gazeY       = 0.0f;
    float targetGazeX = 0.0f;
    float targetGazeY = 0.0f;

    // Natural blink & micro-saccade timers
    float    blinkAmount    = 0.0f;
    uint32_t nextBlinkMs    = 2500;
    uint32_t blinkStartMs   = 0;
    bool     blinking       = false;
    uint32_t nextSaccadeMs  = 1800;

    // Animation, groove & snowglobe particle state
    float       animPhase      = 0.0f;
    float       dizzyAngle     = 0.0f;
    float       groovePulse    = 0.0f;  // Driven by ES7210 mic RMS
    uint32_t    lastInteractMs = 0;
    bool        autoSleepDim   = false;
    EyeParticle particles[kMaxParticles];

    // Phase 4: Autonomous Glass Firefly / Bug Chaser (Hex-inspired!)
    bool        fireflyActive  = false;
    float       fireflyX       = 233.0f;
    float       fireflyY       = 120.0f;
    float       fireflyT       = 0.0f;
    uint32_t    fireflyUntilMs = 0;
    uint32_t    nextFireflyMs  = 18000;
};

void eyeEngineInit(EyeEngineState &st, uint32_t nowMs);
void eyeEngineTriggerEmotion(EyeEngineState &st, EmotionId emo, uint32_t durationMs, uint32_t nowMs);
void eyeEngineSpawnBurst(EyeEngineState &st);
void eyeEngineSpawnFirefly(EyeEngineState &st, uint32_t nowMs);
bool eyeEngineBoopFirefly(EyeEngineState &st, uint32_t nowMs);
void eyeEngineUpdate(EyeEngineState &st, const AppSettings &cfg, const HardwareState &hw,
                     float micGroove, uint32_t nowMs, float dtSec);
void eyeEngineRender(Arduino_GFX *canvas, const EyeEngineState &st, const AppSettings &cfg,
                     const HardwareState &hw, bool buddyNearby);

// Mini character eyes for Clock & Pomodoro Focus/Break header
void eyeEngineDrawMiniEyes(Arduino_GFX *canvas, int16_t cx, int16_t cy, CharacterId ch,
                           EyeColorId colorId, bool focusDetermined, bool happyBreak, float phase);
