#include "eye_engine.h"
#include "pin_config.h"
#include <math.h>

static constexpr int16_t kCenterX = LCD_WIDTH / 2;
static constexpr int16_t kCenterY = LCD_HEIGHT / 2;

static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint16_t)(r & 0xF8) << 8) | ((uint16_t)(g & 0xFC) << 3) | (b >> 3);
}

void eyeEngineInit(EyeEngineState &st, uint32_t nowMs) {
    st.activeEmotion  = EMO_IDLE;
    st.emotionUntilMs = 0;
    st.gazeX = st.gazeY = st.targetGazeX = st.targetGazeY = 0.0f;
    st.blinkAmount = 0.0f;
    st.blinking = false;
    st.groovePulse = 0.0f;
    st.nextBlinkMs = nowMs + 2400;
    st.nextSaccadeMs = nowMs + 1600;
    st.lastInteractMs = nowMs;
    st.autoSleepDim = false;
    st.fireflyActive = false;
    st.fireflyT = 0.0f;
    st.fireflyUntilMs = 0;
    st.nextFireflyMs = nowMs + 16000;
    for (int i = 0; i < kMaxParticles; ++i) st.particles[i].life = 0.0f;
}

void eyeEngineSpawnFirefly(EyeEngineState &st, uint32_t nowMs) {
    st.fireflyActive  = true;
    st.fireflyT       = static_cast<float>(random(0, 628)) * 0.01f;
    st.fireflyUntilMs = nowMs + static_cast<uint32_t>(random(7000, 12000));
    st.nextFireflyMs  = st.fireflyUntilMs + static_cast<uint32_t>(random(22000, 45000));
}

bool eyeEngineBoopFirefly(EyeEngineState &st, uint32_t nowMs) {
    if (!st.fireflyActive) return false;
    st.fireflyActive = false;
    st.nextFireflyMs = nowMs + static_cast<uint32_t>(random(24000, 48000));
    eyeEngineSpawnBurst(st);
    eyeEngineTriggerEmotion(st, EMO_HAPPY, 2600, nowMs);
    return true;
}

void eyeEngineSpawnBurst(EyeEngineState &st) {
    for (int i = 0; i < kMaxParticles; ++i) {
        float ang = (static_cast<float>(i) / kMaxParticles) * 2.0f * M_PI + (random(-25, 25) * 0.01f);
        float spd = static_cast<float>(random(55, 165));
        st.particles[i].x = static_cast<float>(kCenterX + random(-60, 61));
        st.particles[i].y = static_cast<float>(kCenterY + random(-60, 61));
        st.particles[i].vx = cosf(ang) * spd;
        st.particles[i].vy = sinf(ang) * spd - 35.0f;
        st.particles[i].life = static_cast<float>(random(70, 101)) * 0.01f;
        st.particles[i].size = static_cast<uint8_t>(random(3, 8));
    }
}

void eyeEngineTriggerEmotion(EyeEngineState &st, EmotionId emo, uint32_t durationMs, uint32_t nowMs) {
    st.activeEmotion  = emo;
    st.emotionUntilMs = (durationMs > 0) ? (nowMs + durationMs) : 0;
    if (emo != EMO_PEEK && emo != EMO_SLEEPY) {
        st.lastInteractMs = nowMs;
    }
    st.autoSleepDim = (emo == EMO_SLEEPY);
    if (emo == EMO_DIZZY) {
        eyeEngineSpawnBurst(st);
    }
}

void eyeEngineUpdate(EyeEngineState &st, const AppSettings &cfg, const HardwareState &hw,
                     float micGroove, uint32_t nowMs, float dtSec) {
    st.animPhase   += dtSec * 2.6f;
    st.dizzyAngle  += dtSec * 8.8f;
    st.groovePulse += (micGroove - st.groovePulse) * min(1.0f, dtSec * 14.0f);

    // 1. Update active emotion (locked vs timed vs auto-sleepy)
    if (cfg.emotionLocked) {
        st.activeEmotion = cfg.lockedEmotion;
        st.autoSleepDim  = (cfg.lockedEmotion == EMO_SLEEPY);
    } else {
        if (st.emotionUntilMs > 0 && nowMs >= st.emotionUntilMs) {
            // If we were peeking suspiciously from sleep, go right back to sleep!
            if (st.activeEmotion == EMO_PEEK) {
                st.activeEmotion = EMO_SLEEPY;
                st.autoSleepDim  = true;
            } else {
                st.activeEmotion = EMO_IDLE;
                st.autoSleepDim  = false;
            }
            st.emotionUntilMs = 0;
        }
        if (st.activeEmotion == EMO_IDLE && (nowMs - st.lastInteractMs) > 90000) {
            st.activeEmotion = EMO_SLEEPY;
            st.autoSleepDim  = true;
        }
    }

    // 2. Update Snowglobe / Sparkle / Matrix particles
    for (int i = 0; i < kMaxParticles; ++i) {
        EyeParticle &p = st.particles[i];
        if (p.life <= 0.0f) continue;
        p.x += p.vx * dtSec;
        p.y += p.vy * dtSec;
        // Gentle gravity / snowglobe swirl influenced by IMU tilt!
        p.vx += hw.tiltX * 95.0f * dtSec;
        p.vy += (62.0f + hw.tiltY * 80.0f) * dtSec;
        p.vx *= 0.985f;
        p.life -= dtSec * 0.28f;
        if (p.life < 0.0f) p.life = 0.0f;
    }

    // 2.5. Autonomous Glass Firefly Chaser (Hex-inspired playful bug on glass!)
    if (!st.fireflyActive && st.activeEmotion == EMO_IDLE && !cfg.emotionLocked && nowMs >= st.nextFireflyMs) {
        eyeEngineSpawnFirefly(st, nowMs);
    }
    if (st.fireflyActive) {
        st.fireflyT += dtSec * 1.85f;
        st.fireflyX = kCenterX + sinf(st.fireflyT * 1.3f) * 142.0f + cosf(st.fireflyT * 2.9f) * 28.0f;
        st.fireflyY = kCenterY + sinf(st.fireflyT * 2.1f) * 112.0f - 14.0f;
        if (nowMs >= st.fireflyUntilMs || st.activeEmotion == EMO_SLEEPY || st.activeEmotion == EMO_DIZZY) {
            st.fireflyActive = false;
        }
    }

    // 3. Gaze Target: Touch drag > Glass Firefly lock-on > IMU gravity tilt + micro-saccades
    if (hw.touchDown) {
        st.targetGazeX = constrain((hw.touchX - kCenterX) / 145.0f, -1.0f, 1.0f);
        st.targetGazeY = constrain((hw.touchY - kCenterY) / 145.0f, -1.0f, 1.0f);
        st.lastInteractMs = nowMs;
        float smooth = min(1.0f, dtSec * 16.0f);
        st.gazeX += (st.targetGazeX - st.gazeX) * smooth;
        st.gazeY += (st.targetGazeY - st.gazeY) * smooth;
    } else if (st.fireflyActive && st.activeEmotion == EMO_IDLE) {
        st.targetGazeX = constrain((st.fireflyX - kCenterX) / 135.0f, -1.0f, 1.0f);
        st.targetGazeY = constrain((st.fireflyY - kCenterY) / 135.0f, -1.0f, 1.0f);
        float smooth = min(1.0f, dtSec * 14.0f);
        st.gazeX += (st.targetGazeX - st.gazeX) * smooth;
        st.gazeY += (st.targetGazeY - st.gazeY) * smooth;
    } else {
        if (nowMs >= st.nextSaccadeMs) {
            st.nextSaccadeMs = nowMs + static_cast<uint32_t>(random(1400, 3600));
            if (st.activeEmotion == EMO_SLEEPY) {
                st.targetGazeX = 0.0f;
                st.targetGazeY = 0.25f;
            } else if (st.activeEmotion == EMO_PEEK) {
                // Suspicious side-to-side glance!
                st.targetGazeX = (st.targetGazeX >= 0.0f) ? -0.75f : 0.75f;
                st.targetGazeY = -0.15f;
            } else {
                st.targetGazeX = (random(-100, 101) / 100.0f) * 0.75f;
                st.targetGazeY = (random(-100, 101) / 100.0f) * 0.45f;
            }
        }
        float imuInfluence = hw.imuOnline ? 0.72f : 0.0f;
        float gx = constrain(st.targetGazeX * (1.0f - imuInfluence * 0.45f) + hw.tiltX * imuInfluence, -1.0f, 1.0f);
        float gy = constrain(st.targetGazeY * (1.0f - imuInfluence * 0.45f) + hw.tiltY * imuInfluence, -1.0f, 1.0f);
        float smooth = min(1.0f, dtSec * 11.0f);
        st.gazeX += (gx - st.gazeX) * smooth;
        st.gazeY += (gy - st.gazeY) * smooth;
    }

    // 4. Natural Blinking
    if (st.activeEmotion == EMO_DIZZY || st.activeEmotion == EMO_HAPPY || st.activeEmotion == EMO_PEEK) {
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
            st.blinkAmount = sinf((elapsed / kBlinkMs) * M_PI);
        }
    }
}

static void drawParticles(Arduino_GFX *g, const EyeEngineState &st, CharacterId ch, const EyeColorDef &col) {
    for (int i = 0; i < kMaxParticles; ++i) {
        const EyeParticle &p = st.particles[i];
        if (p.life <= 0.02f) continue;
        int16_t px = static_cast<int16_t>(p.x);
        int16_t py = static_cast<int16_t>(p.y);
        int16_t r  = max(static_cast<int16_t>(2), static_cast<int16_t>(p.size * p.life));

        if (ch == CHAR_GRINCHY) {
            // Crisp snowglobe snowflakes (+) & (x)
            uint16_t snow = (p.life > 0.45f) ? RGB565_WHITE : col.highlight565;
            g->drawFastHLine(px - r, py, r * 2 + 1, snow);
            g->drawFastVLine(px, py - r, r * 2 + 1, snow);
            if (r >= 4) {
                int16_t d = r - 2;
                g->drawLine(px - d, py - d, px + d, py + d, snow);
                g->drawLine(px - d, py + d, px + d, py - d, snow);
            }
        } else if (ch == CHAR_PUP) {
            // Warm golden puppy sparkles (4-point diamonds)
            uint16_t spk = (i % 2 == 0) ? col.highlight565 : RGB565_WHITE;
            g->fillTriangle(px, py - r - 2, px - r / 2, py, px + r / 2, py, spk);
            g->fillTriangle(px, py + r + 2, px - r / 2, py, px + r / 2, py, spk);
            g->drawFastHLine(px - r, py, r * 2 + 1, spk);
        } else {
            // Orbit cyan matrix squares
            uint16_t dot = (p.life > 0.5f) ? col.primary565 : col.dim565;
            g->fillRect(px - r / 2, py - r / 2, r + 1, r + 1, dot);
        }
    }
}

static void drawDizzySpiral(Arduino_GFX *g, int16_t cx, int16_t cy, int16_t maxR, float angleOffset, uint16_t col, uint16_t hi) {
    constexpr int kSteps = 52;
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
    const float grooveBounce = sinf(st.animPhase * 4.5f) * st.groovePulse * 11.0f;
    const float breath = sinf(st.animPhase) * 3.0f - fabsf(grooveBounce);
    const int16_t baseY = kCenterY + static_cast<int16_t>(breath) + (st.activeEmotion == EMO_HAPPY ? -6 : 0);
    const int16_t eyeSep = 88;
    const int16_t eyeRx  = 66 + static_cast<int16_t>(st.groovePulse * 6.0f);
    const int16_t eyeRy  = ((st.activeEmotion == EMO_SURPRISED) ? 62 : 44) + static_cast<int16_t>(st.groovePulse * 5.0f);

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

        // "Don't Wake Me" Peek: left eye stays tightly shut while right eye cracks open suspiciously!
        if (st.activeEmotion == EMO_PEEK && side == -1) {
            g->fillRoundRect(cx - 52, cy + 4, 104, 8, 4, col.dim565);
            continue;
        }

        if (st.activeEmotion == EMO_HAPPY) {
            g->fillEllipse(cx, cy + 4, eyeRx, 34, col.primary565);
            g->fillEllipse(cx, cy + 20, eyeRx + 4, 34, RGB565_BLACK);
            g->fillTriangle(cx + side * 48, cy - 8, cx + side * 74, cy - 22, cx + side * 56, cy + 8, col.highlight565);
            continue;
        }

        g->fillEllipse(cx, cy, eyeRx, eyeRy, col.dim565);
        g->fillEllipse(cx, cy, eyeRx - 5, eyeRy - 5, col.primary565);

        int16_t px = cx + pupilDx;
        int16_t py = cy + pupilDy;
        int16_t pRx = (st.activeEmotion == EMO_SURPRISED) ? 10 : (st.activeEmotion == EMO_ANGRY ? 12 : 16);
        int16_t pRy = (st.activeEmotion == EMO_SURPRISED) ? 18 : 29;
        g->fillEllipse(px, py, pRx, pRy, RGB565_BLACK);
        g->fillCircle(px - 6, py - 9, 5, col.highlight565);

        int16_t browDrop = 16;
        if (st.activeEmotion == EMO_ANGRY)     browDrop = 34;
        if (st.activeEmotion == EMO_SMUG)      browDrop = 26;
        if (st.activeEmotion == EMO_SLEEPY)    browDrop = 38;
        if (st.activeEmotion == EMO_PEEK)      browDrop = 30;
        if (st.activeEmotion == EMO_SURPRISED) browDrop = -14;

        int16_t blinkDrop = static_cast<int16_t>(st.blinkAmount * (eyeRy * 2 + 12));
        int16_t innerY = cy - eyeRy + browDrop + blinkDrop;
        int16_t outerY = cy - eyeRy + (st.activeEmotion == EMO_SLEEPY ? browDrop : (browDrop - 24)) + blinkDrop;

        int16_t xInner = cx - side * (eyeRx + 14);
        int16_t xOuter = cx + side * (eyeRx + 14);
        int16_t yTop   = cy - eyeRy - 40;
        g->fillTriangle(xInner, yTop, xOuter, yTop, xInner, innerY, RGB565_BLACK);
        g->fillTriangle(xOuter, yTop, xOuter, outerY, xInner, innerY, RGB565_BLACK);

        // No redundant neon brow-bar stroke above the lid — lets the pure OLED black lid
        // merge seamlessly into the sculpted 3D-printed Grinchy brow bezel (no double eyebrows!)

        if (st.activeEmotion == EMO_SMUG || st.activeEmotion == EMO_ANGRY || st.activeEmotion == EMO_PEEK) {
            g->fillEllipse(cx, cy + eyeRy + 16, eyeRx + 8, 28, RGB565_BLACK);
        }
    }

    if (st.activeEmotion == EMO_SMUG || st.activeEmotion == EMO_HAPPY) {
        int16_t my = kCenterY + 102;
        for (int i = -42; i <= 42; i += 2) {
            float t = i / 42.0f;
            int16_t y = my - static_cast<int16_t>((t * t) * 18.0f);
            g->fillCircle(kCenterX + i, y, 2, col.dim565);
        }
    }
    if (st.activeEmotion == EMO_SLEEPY) drawSleepyZzz(g, st.animPhase, col.dim565);
}

static void drawPupEyes(Arduino_GFX *g, const EyeEngineState &st, const EyeColorDef &col) {
    const float grooveBounce = fabsf(sinf(st.animPhase * 4.5f)) * -14.0f * st.groovePulse;
    const float bounce = (st.activeEmotion == EMO_HAPPY)
                             ? fabsf(sinf(st.animPhase * 2.4f)) * -14.0f
                             : (sinf(st.animPhase) * 3.5f + grooveBounce);
    const int16_t baseY = kCenterY + static_cast<int16_t>(bounce);
    const int16_t eyeSep = 88;
    const int16_t eyeR   = ((st.activeEmotion == EMO_SURPRISED) ? 68 : 62) + static_cast<int16_t>(st.groovePulse * 5.0f);

    if (st.activeEmotion == EMO_DIZZY) {
        drawDizzySpiral(g, kCenterX - eyeSep, baseY, 56,  st.dizzyAngle, col.primary565, col.highlight565);
        drawDizzySpiral(g, kCenterX + eyeSep, baseY, 56, -st.dizzyAngle, col.primary565, col.highlight565);
        return;
    }

    const int16_t tiltOffset = static_cast<int16_t>(st.gazeX * 7.0f);
    const int16_t pupilDx = static_cast<int16_t>(st.gazeX * 22.0f);
    const int16_t pupilDy = static_cast<int16_t>(st.gazeY * 18.0f);

    for (int side = -1; side <= 1; side += 2) {
        const int16_t cx = kCenterX + side * eyeSep;
        const int16_t cy = baseY + side * tiltOffset;

        if (st.activeEmotion == EMO_PEEK && side == -1) {
            g->fillRoundRect(cx - 48, cy + 6, 96, 10, 5, col.dim565);
            continue;
        }

        if (st.activeEmotion == EMO_HAPPY) {
            g->fillCircle(cx, cy + 8, eyeR - 4, col.primary565);
            g->fillCircle(cx, cy + 24, eyeR - 4, RGB565_BLACK);
            g->fillRect(cx - eyeR, cy + 20, eyeR * 2, eyeR, RGB565_BLACK);
            continue;
        }

        g->fillCircle(cx, cy, eyeR, col.dim565);
        g->fillCircle(cx, cy, eyeR - 6, col.primary565);

        int16_t px = cx + pupilDx;
        int16_t py = cy + pupilDy;
        int16_t pr = (st.activeEmotion == EMO_SURPRISED) ? 24 : 36;
        g->fillCircle(px, py, pr, RGB565_BLACK);

        g->fillCircle(px - 13, py - 14, 11, RGB565_WHITE);
        g->fillCircle(px + 11, py + 12,  5, col.highlight565);

        int16_t blinkH = static_cast<int16_t>(st.blinkAmount * (eyeR * 2 + 8));
        if (blinkH > 0) {
            g->fillRect(cx - eyeR - 4, cy - eyeR - 4, eyeR * 2 + 8, blinkH, RGB565_BLACK);
        }
        if (st.activeEmotion == EMO_SLEEPY) {
            g->fillRect(cx - eyeR - 4, cy - eyeR - 4, eyeR * 2 + 8, eyeR + 12, RGB565_BLACK);
        } else if (st.activeEmotion == EMO_PEEK) {
            g->fillRect(cx - eyeR - 4, cy - eyeR - 4, eyeR * 2 + 8, 52, RGB565_BLACK);
        } else if (st.activeEmotion == EMO_ANGRY) {
            g->fillTriangle(cx - side * (eyeR + 6), cy - eyeR - 4,
                            cx + side * (eyeR + 6), cy - eyeR - 4,
                            cx - side * (eyeR + 6), cy - 4, RGB565_BLACK);
        } else if (st.activeEmotion == EMO_SMUG) {
            g->fillRect(cx - eyeR - 4, cy - eyeR - 4, eyeR * 2 + 8, 42, RGB565_BLACK);
        }
    }

    if (st.activeEmotion == EMO_HAPPY) {
        uint16_t pink = rgb565(255, 110, 145);
        g->fillRoundRect(kCenterX - 18, kCenterY + 86, 36, 34, 16, pink);
        g->drawFastVLine(kCenterX, kCenterY + 90, 22, rgb565(210, 70, 105));
    }
    if (st.activeEmotion == EMO_SLEEPY) drawSleepyZzz(g, st.animPhase, col.dim565);
}

static void drawOrbitEyes(Arduino_GFX *g, const EyeEngineState &st, const EyeColorDef &col) {
    const float grooveBounce = fabsf(sinf(st.animPhase * 4.5f)) * -12.0f * st.groovePulse;
    const float hover = sinf(st.animPhase * 1.2f) * 4.0f + grooveBounce;
    const int16_t baseY = kCenterY + static_cast<int16_t>(hover);
    const int16_t eyeSep = 86;

    if (st.activeEmotion == EMO_DIZZY) {
        drawDizzySpiral(g, kCenterX - eyeSep, baseY, 54,  st.dizzyAngle, col.primary565, col.highlight565);
        drawDizzySpiral(g, kCenterX + eyeSep, baseY, 54, -st.dizzyAngle, col.primary565, col.highlight565);
        return;
    }

    const int16_t dx = static_cast<int16_t>(st.gazeX * 32.0f);
    const int16_t dy = static_cast<int16_t>(st.gazeY * 22.0f);

    int16_t eyeW = 104 + static_cast<int16_t>(st.groovePulse * 10.0f);
    int16_t eyeH = 122 + static_cast<int16_t>(st.groovePulse * 10.0f);
    if (st.activeEmotion == EMO_SURPRISED) { eyeW = 114; eyeH = 136; }
    if (st.activeEmotion == EMO_SLEEPY)    { eyeH = 38; }
    if (st.activeEmotion == EMO_SMUG)      { eyeH = 74; }

    int16_t effH = max(static_cast<int16_t>(8), static_cast<int16_t>(eyeH * (1.0f - st.blinkAmount)));

    for (int side = -1; side <= 1; side += 2) {
        const int16_t cx = kCenterX + side * eyeSep + dx;
        const int16_t cy = baseY + dy;

        if (st.activeEmotion == EMO_PEEK && side == -1) {
            g->fillRoundRect(cx - eyeW / 2, cy - 5, eyeW, 10, 5, col.dim565);
            continue;
        }
        int16_t localH = (st.activeEmotion == EMO_PEEK) ? 54 : effH;
        int16_t localR = min(static_cast<int16_t>(26), static_cast<int16_t>(localH / 2));

        if (st.activeEmotion == EMO_HAPPY) {
            g->fillRoundRect(cx - eyeW / 2, cy - 36, eyeW, 74, 34, col.primary565);
            g->fillCircle(cx, cy + 48, 56, RGB565_BLACK);
            continue;
        }

        g->fillRoundRect(cx - eyeW / 2, cy - localH / 2, eyeW, localH, localR, col.primary565);
        if (localH > 32) {
            g->fillRoundRect(cx - eyeW / 2 + 14, cy - localH / 2 + 12, eyeW - 28, 12, 6, col.highlight565);
        }
        if (st.activeEmotion == EMO_ANGRY) {
            g->fillTriangle(cx - side * (eyeW / 2 + 6), cy - localH / 2 - 4,
                            cx + side * (eyeW / 2 + 6), cy - localH / 2 - 4,
                            cx - side * (eyeW / 2 + 6), cy + 10, RGB565_BLACK);
        }
    }
    if (st.activeEmotion == EMO_SLEEPY) drawSleepyZzz(g, st.animPhase, col.dim565);
}

static void drawAvocadoEyes(Arduino_GFX *g, const EyeEngineState &st, const EyeColorDef &col) {
    // Glossy chestnut-brown avocado pit rim hugging the 466x466 round AMOLED!
    const uint16_t pitRim  = rgb565(98, 56, 26);
    const uint16_t pitFill = rgb565(64, 34, 15);
    const uint16_t pitHi   = rgb565(138, 86, 46);
    const uint16_t blush   = rgb565(255, 118, 148);

    g->fillCircle(kCenterX, kCenterY, 224, pitRim);
    g->fillCircle(kCenterX, kCenterY, 212, pitFill);
    // Glossy curved highlight sheen on upper-left of pit
    g->fillEllipse(kCenterX - 96, kCenterY - 110, 38, 18, pitHi);

    const float gb = fabsf(sinf(st.animPhase * 4.4f)) * -12.0f * st.groovePulse;
    const float bounce = (st.activeEmotion == EMO_HAPPY)
                             ? fabsf(sinf(st.animPhase * 2.5f)) * -12.0f
                             : (sinf(st.animPhase) * 3.5f + gb);
    const int16_t baseY = kCenterY - 6 + static_cast<int16_t>(bounce);
    const int16_t eyeSep = 78;
    const int16_t eyeR   = (st.activeEmotion == EMO_SURPRISED) ? 52 : 46;

    if (st.activeEmotion == EMO_DIZZY) {
        drawDizzySpiral(g, kCenterX - eyeSep, baseY, 48,  st.dizzyAngle, col.primary565, col.highlight565);
        drawDizzySpiral(g, kCenterX + eyeSep, baseY, 48, -st.dizzyAngle, col.primary565, col.highlight565);
        return;
    }

    const int16_t pdx = static_cast<int16_t>(st.gazeX * 18.0f);
    const int16_t pdy = static_cast<int16_t>(st.gazeY * 14.0f);

    // Rosy kawaii avocado blush cheeks!
    int16_t blushR = (st.activeEmotion == EMO_HAPPY) ? 26 : 20;
    g->fillEllipse(kCenterX - 122, baseY + 58, blushR, 13, blush);
    g->fillEllipse(kCenterX + 122, baseY + 58, blushR, 13, blush);

    for (int side = -1; side <= 1; side += 2) {
        const int16_t cx = kCenterX + side * eyeSep;
        const int16_t cy = baseY;

        if (st.activeEmotion == EMO_PEEK && side == -1) {
            g->fillRoundRect(cx - 38, cy + 4, 76, 8, 4, RGB565_BLACK);
            continue;
        }
        if (st.activeEmotion == EMO_HAPPY) {
            g->fillCircle(cx, cy + 8, eyeR - 4, RGB565_BLACK);
            g->fillCircle(cx, cy + 20, eyeR - 4, pitFill);
            g->fillRect(cx - eyeR, cy + 16, eyeR * 2, eyeR, pitFill);
            continue;
        }

        // Big glossy kawaii dark eye with bright starry catchlights
        g->fillCircle(cx + pdx / 2, cy + pdy / 2, eyeR, RGB565_BLACK);
        g->fillCircle(cx + pdx - 14, cy + pdy - 14, 13, col.primary565);
        g->fillCircle(cx + pdx + 12, cy + pdy + 12,  6, col.highlight565);

        int16_t blinkH = static_cast<int16_t>(st.blinkAmount * (eyeR * 2 + 8));
        if (blinkH > 0) {
            g->fillRect(cx - eyeR - 8, cy - eyeR - 8, eyeR * 2 + 16, blinkH, pitFill);
        }
        if (st.activeEmotion == EMO_SLEEPY) {
            g->fillRect(cx - eyeR - 8, cy - eyeR - 8, eyeR * 2 + 16, eyeR + 12, pitFill);
        } else if (st.activeEmotion == EMO_PEEK) {
            g->fillRect(cx - eyeR - 8, cy - eyeR - 8, eyeR * 2 + 16, 40, pitFill);
        } else if (st.activeEmotion == EMO_ANGRY) {
            g->fillTriangle(cx - side * (eyeR + 8), cy - eyeR - 6,
                            cx + side * (eyeR + 8), cy - eyeR - 6,
                            cx - side * (eyeR + 8), cy - 2, pitFill);
        } else if (st.activeEmotion == EMO_SMUG) {
            g->fillRect(cx - eyeR - 8, cy - eyeR - 8, eyeR * 2 + 16, 36, pitFill);
        }
    }

    // Cute tiny kawaii mouth between blush cheeks
    int16_t my = baseY + 62;
    if (st.activeEmotion == EMO_SURPRISED) {
        g->fillCircle(kCenterX, my + 4, 12, RGB565_BLACK);
    } else if (st.activeEmotion == EMO_ANGRY) {
        g->drawLine(kCenterX - 18, my + 10, kCenterX + 18, my + 10, RGB565_BLACK);
        g->drawLine(kCenterX - 18, my + 11, kCenterX + 18, my + 11, RGB565_BLACK);
    } else {
        // Sweet curved U-smile
        g->fillCircle(kCenterX, my, 18, RGB565_BLACK);
        g->fillCircle(kCenterX, my - 6, 17, pitFill);
        g->fillRect(kCenterX - 22, my - 22, 44, 22, pitFill);
    }

    if (st.activeEmotion == EMO_SLEEPY) drawSleepyZzz(g, st.animPhase, col.highlight565);
}

static void drawNekoEyes(Arduino_GFX *g, const EyeEngineState &st, const EyeColorDef &col) {
    // Kawaii Cat ("Neko Buddy"): expressive almond cat eyes with dynamic vertical slit pupils,
    // cute pink triangle nose, ":3" cat mouth, and subtle glowing cheek whisker ticks!
    const float gb = fabsf(sinf(st.animPhase * 4.5f)) * -12.0f * st.groovePulse;
    const float breath = sinf(st.animPhase * 1.1f) * 3.5f + gb;
    const int16_t baseY = kCenterY - 12 + static_cast<int16_t>(breath);
    const int16_t eyeSep = 86;
    const int16_t eyeRx  = 60 + static_cast<int16_t>(st.groovePulse * 5.0f);
    const int16_t eyeRy  = (st.activeEmotion == EMO_SURPRISED) ? 62 : 52;

    if (st.activeEmotion == EMO_DIZZY) {
        drawDizzySpiral(g, kCenterX - eyeSep, baseY, 52,  st.dizzyAngle, col.primary565, col.highlight565);
        drawDizzySpiral(g, kCenterX + eyeSep, baseY, 52, -st.dizzyAngle, col.primary565, col.highlight565);
        return;
    }

    const int16_t pdx = static_cast<int16_t>(st.gazeX * 22.0f);
    const int16_t pdy = static_cast<int16_t>(st.gazeY * 14.0f);

    for (int side = -1; side <= 1; side += 2) {
        const int16_t cx = kCenterX + side * eyeSep;
        const int16_t cy = baseY;

        if (st.activeEmotion == EMO_PEEK && side == -1) {
            g->fillRoundRect(cx - 46, cy + 4, 92, 8, 4, col.dim565);
            continue;
        }
        if (st.activeEmotion == EMO_HAPPY) {
            // Purring happy curved "^ ^" cat arches!
            g->fillCircle(cx, cy + 12, 48, col.primary565);
            g->fillCircle(cx, cy + 26, 48, RGB565_BLACK);
            g->fillRect(cx - 52, cy + 22, 104, 54, RGB565_BLACK);
            continue;
        }

        // Luminous cat iris
        g->fillEllipse(cx, cy, eyeRx, eyeRy, col.dim565);
        g->fillEllipse(cx, cy, eyeRx - 5, eyeRy - 5, col.primary565);

        // Dynamic cat pupil: wide curious round when chasing firefly/surprised, sharp feline slit when smug/angry!
        int16_t pRx = st.fireflyActive ? 28 : 16;
        int16_t pRy = st.fireflyActive ? 34 : 38;
        if (st.activeEmotion == EMO_SURPRISED) { pRx = 32; pRy = 38; }
        else if (st.activeEmotion == EMO_ANGRY || st.activeEmotion == EMO_SMUG) { pRx = 9; pRy = 40; }

        int16_t px = cx + pdx;
        int16_t py = cy + pdy;
        g->fillEllipse(px, py, pRx, pRy, RGB565_BLACK);
        g->fillCircle(px - 10, py - 14, 9, RGB565_WHITE);
        g->fillCircle(px + 9,  py + 12, 4, col.highlight565);

        // Eyelids & blink
        int16_t blinkH = static_cast<int16_t>(st.blinkAmount * (eyeRy * 2 + 12));
        if (blinkH > 0) g->fillRect(cx - eyeRx - 6, cy - eyeRy - 6, eyeRx * 2 + 12, blinkH, RGB565_BLACK);
        if (st.activeEmotion == EMO_SLEEPY) {
            g->fillRect(cx - eyeRx - 6, cy - eyeRy - 6, eyeRx * 2 + 12, eyeRy + 16, RGB565_BLACK);
        } else if (st.activeEmotion == EMO_PEEK || st.activeEmotion == EMO_SMUG) {
            g->fillRect(cx - eyeRx - 6, cy - eyeRy - 6, eyeRx * 2 + 12, 36, RGB565_BLACK);
        } else if (st.activeEmotion == EMO_ANGRY) {
            g->fillTriangle(cx - side * (eyeRx + 6), cy - eyeRy - 4,
                            cx + side * (eyeRx + 6), cy - eyeRy - 4,
                            cx - side * (eyeRx + 6), cy + 2, RGB565_BLACK);
        }
    }

    // Cute sakura-pink cat nose & ":3" cat smile
    const uint16_t pink = rgb565(255, 130, 170);
    int16_t ny = baseY + 66;
    g->fillTriangle(kCenterX - 11, ny - 4, kCenterX + 11, ny - 4, kCenterX, ny + 8, pink);
    g->drawCircle(kCenterX - 14, ny + 14, 14, col.dim565);
    g->drawCircle(kCenterX + 14, ny + 14, 14, col.dim565);
    g->fillRect(kCenterX - 30, ny - 2, 60, 16, RGB565_BLACK);
    g->fillTriangle(kCenterX - 11, ny - 4, kCenterX + 11, ny - 4, kCenterX, ny + 8, pink);

    // Subtle glowing cheek whisker accents
    for (int side = -1; side <= 1; side += 2) {
        int16_t wx = kCenterX + side * 124;
        g->drawLine(wx, ny - 4, wx + side * 36, ny - 12, col.dim565);
        g->drawLine(wx, ny + 8, wx + side * 38, ny + 10, col.dim565);
    }
    if (st.activeEmotion == EMO_SLEEPY) drawSleepyZzz(g, st.animPhase, col.dim565);
}

static void drawBloubEyes(Arduino_GFX *g, const EyeEngineState &st, const EyeColorDef &col) {
    // Organic Morphing Vector Blob ("Bloub"-inspired): smooth luminous organic body
    // with squash-and-stretch breathing, sphere-tangent leaning eyes, and floating orbit halo!
    const float gb = sinf(st.animPhase * 4.6f) * st.groovePulse * 14.0f;
    const float squash = sinf(st.animPhase * 1.4f) * 8.0f + gb;
    const int16_t bodyRx = 148 + static_cast<int16_t>(squash);
    const int16_t bodyRy = 136 - static_cast<int16_t>(squash * 0.7f);
    const int16_t bx = kCenterX + static_cast<int16_t>(st.gazeX * 14.0f);
    const int16_t by = kCenterY + 6 + static_cast<int16_t>(st.gazeY * 10.0f);

    // Subtle orbit swoosh ring + glowing satellite dot (Bloub signature!)
    float orbA = st.animPhase * 0.9f;
    int16_t ox = kCenterX + static_cast<int16_t>(cosf(orbA) * 196.0f);
    int16_t oy = kCenterY + static_cast<int16_t>(sinf(orbA) * 172.0f);
    g->drawCircle(kCenterX, kCenterY, 196, col.dim565);
    g->fillCircle(ox, oy, 8, col.highlight565);

    // Luminous white-on-black organic blob body (egg/rounded silhouette)
    g->fillEllipse(bx, by + 12, bodyRx, bodyRy - 10, col.primary565);
    g->fillEllipse(bx, by - 22, bodyRx - 18, bodyRy - 18, col.primary565);
    // Soft inner specular crescent
    g->fillEllipse(bx - 48, by - 78, 36, 16, col.highlight565);

    const int16_t eyeSep = 54;
    const int16_t fx = bx + static_cast<int16_t>(st.gazeX * 34.0f);
    const int16_t fy = by - 12 + static_cast<int16_t>(st.gazeY * 22.0f);

    if (st.activeEmotion == EMO_DIZZY) {
        drawDizzySpiral(g, fx - eyeSep, fy, 36,  st.dizzyAngle, RGB565_BLACK, col.dim565);
        drawDizzySpiral(g, fx + eyeSep, fy, 36, -st.dizzyAngle, RGB565_BLACK, col.dim565);
        return;
    }

    int16_t eyeW = 30;
    int16_t eyeH = (st.activeEmotion == EMO_SURPRISED) ? 58 : (st.activeEmotion == EMO_SLEEPY ? 12 : 46);
    int16_t effH = max(static_cast<int16_t>(6), static_cast<int16_t>(eyeH * (1.0f - st.blinkAmount)));

    // Punched pure-black eyes on the glowing blob body (signature sphere-tangent look!)
    for (int side = -1; side <= 1; side += 2) {
        int16_t ex = fx + side * eyeSep;
        int16_t ey = fy;
        if (st.activeEmotion == EMO_PEEK && side == -1) {
            g->fillRoundRect(ex - 18, ey - 3, 36, 6, 3, RGB565_BLACK);
            continue;
        }
        if (st.activeEmotion == EMO_HAPPY) {
            g->fillCircle(ex, ey + 6, 22, RGB565_BLACK);
            g->fillCircle(ex, ey + 16, 22, col.primary565);
            continue;
        }
        g->fillRoundRect(ex - eyeW / 2, ey - effH / 2, eyeW, effH, min(eyeW / 2, effH / 2), RGB565_BLACK);
        if (effH > 20) {
            g->fillCircle(ex - 5, ey - effH / 4, 5, RGB565_WHITE);
        }
        if (st.activeEmotion == EMO_ANGRY) {
            g->fillTriangle(ex - side * 20, ey - effH / 2 - 4,
                            ex + side * 20, ey - effH / 2 - 4,
                            ex - side * 20, ey + 2, col.primary565);
        }
    }
    if (st.activeEmotion == EMO_SLEEPY) drawSleepyZzz(g, st.animPhase, col.dim565);
}

static void drawFirefly(Arduino_GFX *g, const EyeEngineState &st) {
    if (!st.fireflyActive) return;
    int16_t fx = static_cast<int16_t>(st.fireflyX);
    int16_t fy = static_cast<int16_t>(st.fireflyY);
    int16_t wingY = static_cast<int16_t>(sinf(st.animPhase * 16.0f) * 5.0f);
    uint16_t glowOuter = rgb565(90, 140, 24);
    uint16_t glowCore  = rgb565(235, 255, 110);
    g->fillCircle(fx, fy, 13, glowOuter);
    g->fillEllipse(fx - 7, fy - 5 + wingY, 6, 3, RGB565_WHITE);
    g->fillEllipse(fx + 7, fy - 5 - wingY, 6, 3, RGB565_WHITE);
    g->fillCircle(fx, fy, 6, glowCore);
    g->fillCircle(fx, fy, 3, RGB565_WHITE);
}

void eyeEngineRender(Arduino_GFX *canvas, const EyeEngineState &st, const AppSettings &cfg,
                     const HardwareState &hw, bool buddyNearby) {
    canvas->fillScreen(RGB565_BLACK);
    const EyeColorDef &col = kEyeColors[cfg.colorId];

    switch (cfg.character) {
        case CHAR_GRINCHY: drawGrinchyEyes(canvas, st, col); break;
        case CHAR_PUP:     drawPupEyes(canvas, st, col);     break;
        case CHAR_AVOCADO: drawAvocadoEyes(canvas, st, col); break;
        case CHAR_NEKO:    drawNekoEyes(canvas, st, col);    break;
        case CHAR_BLOUB:   drawBloubEyes(canvas, st, col);   break;
        case CHAR_ORBIT:
        default:           drawOrbitEyes(canvas, st, col);   break;
    }

    // Draw Glass Firefly & Snowglobe/Sparkle particles over the eyes
    drawFirefly(canvas, st);
    drawParticles(canvas, st, cfg.character, col);

    // Subtle music-groove EQ pulse dots at bottom bezel when music/voice is active
    if (st.groovePulse > 0.14f) {
        for (int i = -2; i <= 2; ++i) {
            int16_t bh = static_cast<int16_t>(6 + st.groovePulse * (22.0f - abs(i) * 4.0f));
            canvas->fillRoundRect(kCenterX + i * 14 - 3, 418 - bh, 6, bh, 3, col.dim565);
        }
    }

    // Subtle ESP-NOW Desk Buddy indicator pill at top
    if (buddyNearby) {
        canvas->fillCircle(kCenterX - 38, 36, 5, rgb565(60, 225, 130));
        canvas->setTextSize(1);
        canvas->setTextColor(rgb565(130, 240, 175));
        canvas->setCursor(kCenterX - 28, 32);
        canvas->print("BUDDY SYNC");
    }

    // Low-battery icon (<20% & unplugged)
    if (hw.pmuOnline && hw.batteryPresent && hw.batteryPercent >= 0 && hw.batteryPercent < 20 && !hw.vbusPresent) {
        uint16_t warnCol = rgb565(255, 70, 50);
        canvas->drawRoundRect(kCenterX - 18, 52, 36, 16, 4, warnCol);
        canvas->fillRect(kCenterX + 18, 56, 3, 8, warnCol);
        canvas->fillRect(kCenterX - 15, 55, 7, 10, warnCol);
    }
}

void eyeEngineDrawMiniEyes(Arduino_GFX *g, int16_t cx, int16_t cy, CharacterId ch,
                           EyeColorId colorId, bool focusDetermined, bool happyBreak, float phase) {
    const EyeColorDef &col = kEyeColors[colorId];
    const int16_t sep = 32;
    const int16_t dy  = static_cast<int16_t>(sinf(phase) * 2.0f);

    for (int side = -1; side <= 1; side += 2) {
        int16_t ex = cx + side * sep;
        int16_t ey = cy + dy;

        if (happyBreak) {
            g->fillCircle(ex, ey + 2, 16, col.primary565);
            g->fillCircle(ex, ey + 10, 16, RGB565_BLACK);
            continue;
        }

        if (ch == CHAR_PUP) {
            g->fillCircle(ex, ey, 18, col.primary565);
            g->fillCircle(ex, ey, 9, RGB565_BLACK);
            g->fillCircle(ex - 4, ey - 4, 3, RGB565_WHITE);
        } else if (ch == CHAR_ORBIT) {
            int16_t h = focusDetermined ? 22 : 30;
            g->fillRoundRect(ex - 16, ey - h / 2, 32, h, 10, col.primary565);
        } else {
            g->fillEllipse(ex, ey, 21, 14, col.primary565);
            g->fillEllipse(ex, ey, 5, 10, RGB565_BLACK);
        }

        if (focusDetermined) {
            // Determined focus brow slant!
            g->fillTriangle(ex - side * 24, ey - 22, ex + side * 24, ey - 22, ex - side * 24, ey - 2, RGB565_BLACK);
            g->drawLine(ex - side * 22, ey - 2, ex + side * 22, ey - 14, col.highlight565);
        }
    }
}
