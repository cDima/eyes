#include "eye_engine.h"
#include "pin_config.h"
#include <math.h>

static constexpr int16_t kCenterX = LCD_WIDTH / 2;   // 233
static constexpr int16_t kCenterY = LCD_HEIGHT / 2;  // 233

static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint16_t)(r & 0xF8) << 8) | ((uint16_t)(g & 0xFC) << 3) | (b >> 3);
}

void eyeEngineInit(EyeEngineState &st, uint32_t nowMs) {
    st.activeEmotion  = EMO_IDLE;
    st.emotionUntilMs = 0;
    st.gazeX = 0.0f;
    st.gazeY = 0.0f;
    st.targetGazeX = 0.0f;
    st.targetGazeY = 0.0f;
    st.blinkAmount = 0.0f;
    st.blinking = false;
    st.nextBlinkMs = nowMs + 2400;
    st.nextSaccadeMs = nowMs + 1600;
    st.lastInteractMs = nowMs;
    st.autoSleepDim = false;
}

void eyeEngineTriggerEmotion(EyeEngineState &st, EmotionId emo, uint32_t durationMs, uint32_t nowMs) {
    st.activeEmotion  = emo;
    st.emotionUntilMs = (durationMs > 0) ? (nowMs + durationMs) : 0;
    st.lastInteractMs = nowMs;
    st.autoSleepDim   = false;
}

void eyeEngineUpdate(EyeEngineState &st, const AppSettings &cfg, const HardwareState &hw, uint32_t nowMs, float dtSec) {
    st.animPhase  += dtSec * 2.6f;
    st.dizzyAngle += dtSec * 8.5f;

    // 1. Determine active emotion (locked override vs timed reaction vs auto-sleepy)
    if (cfg.emotionLocked) {
        st.activeEmotion = cfg.lockedEmotion;
        st.autoSleepDim  = (cfg.lockedEmotion == EMO_SLEEPY);
    } else {
        if (st.emotionUntilMs > 0 && nowMs >= st.emotionUntilMs) {
            st.activeEmotion  = EMO_IDLE;
            st.emotionUntilMs = 0;
        }
        // Enter cozy sleepy mode after 90s of zero interaction
        if (st.activeEmotion == EMO_IDLE && (nowMs - st.lastInteractMs) > 90000) {
            st.activeEmotion = EMO_SLEEPY;
            st.autoSleepDim  = true;
        } else if (st.activeEmotion != EMO_SLEEPY) {
            st.autoSleepDim  = false;
        }
    }

    // 2. Gaze Target: live touch drag > IMU gravity tilt + micro-saccades
    if (hw.touchDown) {
        st.targetGazeX = constrain((hw.touchX - kCenterX) / 145.0f, -1.0f, 1.0f);
        st.targetGazeY = constrain((hw.touchY - kCenterY) / 145.0f, -1.0f, 1.0f);
        st.lastInteractMs = nowMs;
    } else {
        if (nowMs >= st.nextSaccadeMs) {
            st.nextSaccadeMs = nowMs + static_cast<uint32_t>(random(1500, 3800));
            if (st.activeEmotion == EMO_SLEEPY) {
                st.targetGazeX = 0.0f;
                st.targetGazeY = 0.25f;
            } else {
                st.targetGazeX = (random(-100, 101) / 100.0f) * 0.75f;
                st.targetGazeY = (random(-100, 101) / 100.0f) * 0.45f;
            }
        }
        // Blend QMI8658 IMU gravity tilt into target gaze so pupils roll when tilted!
        float imuInfluence = hw.imuOnline ? 0.65f : 0.0f;
        float gx = constrain(st.targetGazeX * (1.0f - imuInfluence * 0.5f) + hw.tiltX * imuInfluence, -1.0f, 1.0f);
        float gy = constrain(st.targetGazeY * (1.0f - imuInfluence * 0.5f) + hw.tiltY * imuInfluence, -1.0f, 1.0f);
        float smooth = min(1.0f, dtSec * 10.5f);
        st.gazeX += (gx - st.gazeX) * smooth;
        st.gazeY += (gy - st.gazeY) * smooth;
    }

    if (hw.touchDown) {
        float smooth = min(1.0f, dtSec * 16.0f);
        st.gazeX += (st.targetGazeX - st.gazeX) * smooth;
        st.gazeY += (st.targetGazeY - st.gazeY) * smooth;
    }

    // 3. Natural Blinking (disabled during dizzy/happy arcs)
    if (st.activeEmotion == EMO_DIZZY || st.activeEmotion == EMO_HAPPY) {
        st.blinking = false;
        st.blinkAmount = 0.0f;
    } else if (!st.blinking && nowMs >= st.nextBlinkMs) {
        st.blinking = true;
        st.blinkStartMs = nowMs;
        st.nextBlinkMs = nowMs + static_cast<uint32_t>(random(2400, 5600));
    }

    if (st.blinking) {
        float elapsed = static_cast<float>(nowMs - st.blinkStartMs);
        constexpr float kBlinkMs = 175.0f;
        if (elapsed >= kBlinkMs) {
            st.blinking = false;
            st.blinkAmount = 0.0f;
        } else {
            float t = elapsed / kBlinkMs;
            st.blinkAmount = sinf(t * M_PI);
        }
    }
}

static void drawDizzySpiral(Arduino_GFX *g, int16_t cx, int16_t cy, int16_t maxR, float angleOffset, uint16_t col, uint16_t hi) {
    constexpr int kSteps = 54;
    int16_t prevX = cx;
    int16_t prevY = cy;
    for (int i = 1; i <= kSteps; ++i) {
        float frac = static_cast<float>(i) / static_cast<float>(kSteps);
        float a = angleOffset + frac * 5.2f * M_PI;
        float r = frac * static_cast<float>(maxR);
        int16_t px = cx + static_cast<int16_t>(cosf(a) * r);
        int16_t py = cy + static_cast<int16_t>(sinf(a) * r);
        uint16_t c = (i > kSteps - 14) ? hi : col;
        g->drawLine(prevX, prevY, px, py, c);
        g->drawLine(prevX + 1, prevY, px + 1, py, c);
        g->drawLine(prevX, prevY + 1, px, py + 1, c);
        prevX = px;
        prevY = py;
    }
}

static void drawSleepyZzz(Arduino_GFX *g, float phase, uint16_t col) {
    int16_t floatY = static_cast<int16_t>(sinf(phase * 1.1f) * 8.0f);
    g->setTextColor(col);
    g->setTextSize(3);
    g->setCursor(305, 88 + floatY);
    g->print("Z");
    g->setTextSize(2);
    g->setCursor(336, 68 - floatY / 2);
    g->print("z");
    g->setTextSize(1);
    g->setCursor(356, 56 + floatY / 2);
    g->print("z");
}

static void drawGrinchyEyes(Arduino_GFX *g, const EyeEngineState &st, const EyeColorDef &col) {
    const float breath = sinf(st.animPhase) * 3.0f;
    const int16_t baseY = kCenterY + static_cast<int16_t>(breath) + (st.activeEmotion == EMO_HAPPY ? -6 : 0);
    const int16_t eyeSep = 88;
    const int16_t eyeRx  = 66;
    const int16_t eyeRy  = (st.activeEmotion == EMO_SURPRISED) ? 62 : 44;

    if (st.activeEmotion == EMO_DIZZY) {
        drawDizzySpiral(g, kCenterX - eyeSep, baseY, 54,  st.dizzyAngle, col.primary565, col.highlight565);
        drawDizzySpiral(g, kCenterX + eyeSep, baseY, 54, -st.dizzyAngle, col.primary565, col.highlight565);
        return;
    }

    const int16_t pupilDx = static_cast<int16_t>(st.gazeX * 26.0f);
    const int16_t pupilDy = static_cast<int16_t>(st.gazeY * 16.0f);

    for (int side = -1; side <= 1; side += 2) {
        const int16_t cx = kCenterX + side * eyeSep;
        const int16_t cy = baseY;

        // Happy Grinchy mischievous crescent squint
        if (st.activeEmotion == EMO_HAPPY) {
            g->fillEllipse(cx, cy + 4, eyeRx, 34, col.primary565);
            g->fillEllipse(cx, cy + 20, eyeRx + 4, 34, RGB565_BLACK);
            // Mischievous outer upward corner wink
            g->fillTriangle(cx + side * 48, cy - 8, cx + side * 74, cy - 22, cx + side * 56, cy + 8, col.highlight565);
            continue;
        }

        // 1. Glowing almond sclera/iris
        g->fillEllipse(cx, cy, eyeRx, eyeRy, col.dim565);
        g->fillEllipse(cx, cy, eyeRx - 5, eyeRy - 5, col.primary565);

        // 2. Vertical-slit mischievous Grinchy pupil
        int16_t px = cx + pupilDx;
        int16_t py = cy + pupilDy;
        int16_t pRx = (st.activeEmotion == EMO_SURPRISED) ? 10 : (st.activeEmotion == EMO_ANGRY ? 12 : 16);
        int16_t pRy = (st.activeEmotion == EMO_SURPRISED) ? 18 : 29;
        g->fillEllipse(px, py, pRx, pRy, RGB565_BLACK);

        // Sharp highlight catchlight
        g->fillCircle(px - 6, py - 9, 5, col.highlight565);

        // 3. Signature Grinchy slanted V-eyelid mask (cuts top of eye aggressively!)
        int16_t browDrop = 16;
        if (st.activeEmotion == EMO_ANGRY)  browDrop = 34;
        if (st.activeEmotion == EMO_SMUG)   browDrop = 26;
        if (st.activeEmotion == EMO_SLEEPY) browDrop = 38;
        if (st.activeEmotion == EMO_SURPRISED) browDrop = -14;

        // Blink closes eyelid completely
        int16_t blinkDrop = static_cast<int16_t>(st.blinkAmount * (eyeRy * 2 + 12));
        int16_t innerY = cy - eyeRy + browDrop + blinkDrop;
        int16_t outerY = cy - eyeRy + (st.activeEmotion == EMO_SLEEPY ? browDrop : (browDrop - 24)) + blinkDrop;

        // Black slanted upper eyelid mask (pure OLED black!)
        int16_t xInner = cx - side * (eyeRx + 14);
        int16_t xOuter = cx + side * (eyeRx + 14);
        int16_t yTop   = cy - eyeRy - 40;
        g->fillTriangle(xInner, yTop, xOuter, yTop, xInner, innerY, RGB565_BLACK);
        g->fillTriangle(xOuter, yTop, xOuter, outerY, xInner, innerY, RGB565_BLACK);

        // Bright glowing brow-rim accent line along slanted lid
        if (st.blinkAmount < 0.7f) {
            g->drawLine(xInner, innerY, xOuter, outerY, col.highlight565);
            g->drawLine(xInner, innerY + 1, xOuter, outerY + 1, col.highlight565);
        }

        // Smug / sleepy subtle lower-lid squint mask
        if (st.activeEmotion == EMO_SMUG || st.activeEmotion == EMO_ANGRY) {
            g->fillEllipse(cx, cy + eyeRy + 16, eyeRx + 8, 28, RGB565_BLACK);
        }
    }

    // Subtle mischievous lower smirk glyph on OLED when Grinchy is Smug or Happy
    if (st.activeEmotion == EMO_SMUG || st.activeEmotion == EMO_HAPPY) {
        int16_t my = kCenterY + 102;
        for (int i = -42; i <= 42; i += 2) {
            float t = i / 42.0f;
            int16_t y = my - static_cast<int16_t>((t * t) * 18.0f);
            g->fillCircle(kCenterX + i, y, 2, col.dim565);
        }
    }

    if (st.activeEmotion == EMO_SLEEPY) {
        drawSleepyZzz(g, st.animPhase, col.dim565);
    }
}

static void drawPupEyes(Arduino_GFX *g, const EyeEngineState &st, const EyeColorDef &col) {
    const float bounce = (st.activeEmotion == EMO_HAPPY)
                             ? fabsf(sinf(st.animPhase * 2.4f)) * -14.0f
                             : sinf(st.animPhase) * 3.5f;
    const int16_t baseY = kCenterY + static_cast<int16_t>(bounce);
    const int16_t eyeSep = 88;
    const int16_t eyeR   = (st.activeEmotion == EMO_SURPRISED) ? 68 : 62;

    if (st.activeEmotion == EMO_DIZZY) {
        drawDizzySpiral(g, kCenterX - eyeSep, baseY, 56,  st.dizzyAngle, col.primary565, col.highlight565);
        drawDizzySpiral(g, kCenterX + eyeSep, baseY, 56, -st.dizzyAngle, col.primary565, col.highlight565);
        return;
    }

    // Curious puppy head-tilt slight vertical asymmetry
    const int16_t tiltOffset = static_cast<int16_t>(st.gazeX * 7.0f);
    const int16_t pupilDx = static_cast<int16_t>(st.gazeX * 22.0f);
    const int16_t pupilDy = static_cast<int16_t>(st.gazeY * 18.0f);

    for (int side = -1; side <= 1; side += 2) {
        const int16_t cx = kCenterX + side * eyeSep;
        const int16_t cy = baseY + side * tiltOffset;

        if (st.activeEmotion == EMO_HAPPY) {
            // Joyful puppy ^ ^ arch squint
            g->fillCircle(cx, cy + 8, eyeR - 4, col.primary565);
            g->fillCircle(cx, cy + 24, eyeR - 4, RGB565_BLACK);
            g->fillRect(cx - eyeR, cy + 20, eyeR * 2, eyeR, RGB565_BLACK);
            continue;
        }

        // 1. Warm soulful amber iris
        g->fillCircle(cx, cy, eyeR, col.dim565);
        g->fillCircle(cx, cy, eyeR - 6, col.primary565);

        // 2. Oversized glossy puppy pupil
        int16_t px = cx + pupilDx;
        int16_t py = cy + pupilDy;
        int16_t pr = (st.activeEmotion == EMO_SURPRISED) ? 24 : 36;
        g->fillCircle(px, py, pr, RGB565_BLACK);

        // 3. Dual bright specular catchlights (classic expressive puppy sparkle!)
        g->fillCircle(px - 13, py - 14, 11, RGB565_WHITE);
        g->fillCircle(px + 11, py + 12,  5, col.highlight565);

        // 4. Eyelid expression masks
        int16_t blinkH = static_cast<int16_t>(st.blinkAmount * (eyeR * 2 + 8));
        if (blinkH > 0) {
            g->fillRect(cx - eyeR - 4, cy - eyeR - 4, eyeR * 2 + 8, blinkH, RGB565_BLACK);
        }

        if (st.activeEmotion == EMO_SLEEPY) {
            g->fillRect(cx - eyeR - 4, cy - eyeR - 4, eyeR * 2 + 8, eyeR + 12, RGB565_BLACK);
        } else if (st.activeEmotion == EMO_ANGRY) {
            g->fillTriangle(cx - side * (eyeR + 6), cy - eyeR - 4,
                            cx + side * (eyeR + 6), cy - eyeR - 4,
                            cx - side * (eyeR + 6), cy - 4, RGB565_BLACK);
        } else if (st.activeEmotion == EMO_SMUG) {
            g->fillRect(cx - eyeR - 4, cy - eyeR - 4, eyeR * 2 + 8, 42, RGB565_BLACK);
        }
    }

    // Little happy puppy tongue peek when Happy!
    if (st.activeEmotion == EMO_HAPPY) {
        uint16_t pink = rgb565(255, 110, 145);
        g->fillRoundRect(kCenterX - 18, kCenterY + 86, 36, 34, 16, pink);
        g->drawFastVLine(kCenterX, kCenterY + 90, 22, rgb565(210, 70, 105));
    }

    if (st.activeEmotion == EMO_SLEEPY) {
        drawSleepyZzz(g, st.animPhase, col.dim565);
    }
}

static void drawOrbitEyes(Arduino_GFX *g, const EyeEngineState &st, const EyeColorDef &col) {
    const float hover = sinf(st.animPhase * 1.2f) * 4.0f;
    const int16_t baseY = kCenterY + static_cast<int16_t>(hover);
    const int16_t eyeSep = 86;

    if (st.activeEmotion == EMO_DIZZY) {
        drawDizzySpiral(g, kCenterX - eyeSep, baseY, 54,  st.dizzyAngle, col.primary565, col.highlight565);
        drawDizzySpiral(g, kCenterX + eyeSep, baseY, 54, -st.dizzyAngle, col.primary565, col.highlight565);
        return;
    }

    const int16_t dx = static_cast<int16_t>(st.gazeX * 32.0f);
    const int16_t dy = static_cast<int16_t>(st.gazeY * 22.0f);

    int16_t eyeW = 104;
    int16_t eyeH = 122;
    if (st.activeEmotion == EMO_SURPRISED) { eyeW = 114; eyeH = 136; }
    if (st.activeEmotion == EMO_SLEEPY)    { eyeH = 38; }
    if (st.activeEmotion == EMO_SMUG)      { eyeH = 74; }

    // Apply blink squash
    int16_t effH = max(static_cast<int16_t>(8), static_cast<int16_t>(eyeH * (1.0f - st.blinkAmount)));
    int16_t rad  = min(static_cast<int16_t>(36), static_cast<int16_t>(effH / 2));

    for (int side = -1; side <= 1; side += 2) {
        const int16_t cx = kCenterX + side * eyeSep + dx;
        const int16_t cy = baseY + dy;

        if (st.activeEmotion == EMO_HAPPY) {
            g->fillRoundRect(cx - eyeW / 2, cy - 36, eyeW, 74, 34, col.primary565);
            g->fillCircle(cx, cy + 48, 56, RGB565_BLACK);
            continue;
        }

        // Crisp rounded-pill glowing vector eye
        g->fillRoundRect(cx - eyeW / 2, cy - effH / 2, eyeW, effH, rad, col.primary565);

        // Subtle inner OLED specular highlight strip
        if (effH > 32) {
            g->fillRoundRect(cx - eyeW / 2 + 14, cy - effH / 2 + 12, eyeW - 28, 12, 6, col.highlight565);
        }

        if (st.activeEmotion == EMO_ANGRY) {
            g->fillTriangle(cx - side * (eyeW / 2 + 6), cy - effH / 2 - 4,
                            cx + side * (eyeW / 2 + 6), cy - effH / 2 - 4,
                            cx - side * (eyeW / 2 + 6), cy + 10, RGB565_BLACK);
        }
    }

    if (st.activeEmotion == EMO_SLEEPY) {
        drawSleepyZzz(g, st.animPhase, col.dim565);
    }
}

void eyeEngineRender(Arduino_GFX *canvas, const EyeEngineState &st, const AppSettings &cfg, const HardwareState &hw) {
    // True OLED black canvas clear (zero current on black pixels!)
    canvas->fillScreen(RGB565_BLACK);

    const EyeColorDef &col = kEyeColors[cfg.colorId];

    switch (cfg.character) {
        case CHAR_GRINCHY:
            drawGrinchyEyes(canvas, st, col);
            break;
        case CHAR_PUP:
            drawPupEyes(canvas, st, col);
            break;
        case CHAR_ORBIT:
        default:
            drawOrbitEyes(canvas, st, col);
            break;
    }

    // Subtle low-battery corner indicator (only when battery < 20% and not on USB)
    if (hw.pmuOnline && hw.batteryPresent && hw.batteryPercent >= 0 && hw.batteryPercent < 20 && !hw.vbusPresent) {
        uint16_t warnCol = rgb565(255, 70, 50);
        canvas->drawRoundRect(kCenterX - 18, 28, 36, 16, 4, warnCol);
        canvas->fillRect(kCenterX + 18, 32, 3, 8, warnCol);
        canvas->fillRect(kCenterX - 15, 31, 7, 10, warnCol);
    }
}
