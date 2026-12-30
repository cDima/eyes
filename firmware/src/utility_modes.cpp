#include "utility_modes.h"
#include "eye_engine.h"
#include "audio_synth.h"
#include "pin_config.h"
#include <math.h>
#include <stdio.h>

static constexpr int16_t kCx = LCD_WIDTH / 2;
static constexpr int16_t kCy = LCD_HEIGHT / 2;
static constexpr uint32_t kFocusSec = 25 * 60;
static constexpr uint32_t kBreakSec = 5 * 60;

static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint16_t)(r & 0xF8) << 8) | ((uint16_t)(g & 0xFC) << 3) | (b >> 3);
}

static const uint16_t kCard   = rgb565(24, 30, 42);
static const uint16_t kBorder = rgb565(60, 76, 104);
static const uint16_t kText   = rgb565(240, 245, 255);
static const uint16_t kMuted  = rgb565(135, 150, 175);

static const char *kGrinchyAnswers[8] = {
    "NOT A CHANCE",
    "FINE... YES",
    "ASK THE PUP",
    "SOUNDS EVIL!",
    "HARD PASS.",
    "DO IT. NOW.",
    "MAYBE LATER",
    "NOPE. NAP.",
};

static bool hit(int16_t tx, int16_t ty, int16_t x, int16_t y, int16_t w, int16_t h) {
    return (tx >= x && tx <= x + w && ty >= y && ty <= y + h);
}

static void drawBtn(Arduino_GFX *g, int16_t x, int16_t y, int16_t w, int16_t h,
                    const char *txt, bool active, uint16_t accent) {
    g->fillRoundRect(x, y, w, h, 14, active ? accent : kCard);
    g->drawRoundRect(x, y, w, h, 14, active ? RGB565_WHITE : kBorder);
    g->setTextSize(2);
    g->setTextColor(active ? RGB565_BLACK : kText);
    int16_t tw = static_cast<int16_t>(strlen(txt)) * 12;
    g->setCursor(x + (w - tw) / 2, y + (h - 16) / 2);
    g->print(txt);
}

void utilityInit(UtilityState &u, uint32_t nowMs) {
    u.pomoRunning = false;
    u.pomoIsBreak = false;
    u.pomoRemainSec = kFocusSec;
    u.pomoLastTickMs = nowMs;
    u.clockDimmed = false;
    u.careLastDrainMs = nowMs;
    u.careHeartUntilMs = 0;
    u.careFeedback = "";
    u.oracleMode = ORACLE_8BALL;
    u.rolling = false;
    u.hasResult = false;
    u.rollValue = 0;
}

void utilityUpdate(UtilityState &u, AppSettings &cfg, uint32_t nowMs) {
    if (u.pomoRunning && (nowMs - u.pomoLastTickMs) >= 1000) {
        u.pomoLastTickMs += 1000;
        if (u.pomoRemainSec > 0) {
            u.pomoRemainSec--;
        }
        if (u.pomoRemainSec == 0) {
            u.pomoIsBreak = !u.pomoIsBreak;
            u.pomoRemainSec = u.pomoIsBreak ? kBreakSec : kFocusSec;
            audioPlay(SFX_POMO_DONE);
        }
    }

    // Gentle Tamagotchi care drain every 90 seconds (non-nagging, floors at 20)
    if ((nowMs - u.careLastDrainMs) >= 90000) {
        u.careLastDrainMs = nowMs;
        if (cfg.petFood > 20)   cfg.petFood--;
        if (cfg.petJoy > 25)    cfg.petJoy--;
        if (cfg.petEnergy > 25) cfg.petEnergy--;
    }

    if (u.rolling && nowMs >= u.rollEndMs) {
        u.rolling = false;
        u.hasResult = true;
        if (u.oracleMode == ORACLE_8BALL)     u.rollValue = static_cast<uint8_t>(random(0, 8));
        else if (u.oracleMode == ORACLE_D6)   u.rollValue = static_cast<uint8_t>(random(1, 7));
        else                                  u.rollValue = static_cast<uint8_t>(random(1, 21));
        audioPlay(SFX_PET);
    }
}

bool utilityHandleInput(UtilityState &u, AppSettings &cfg, HardwareState &hw, AppScreenMode &mode, uint32_t nowMs) {
    // Quick-Flip back to Eyes via Swipe Down, Triple-Tap, or PWR short press
    if (hw.gesture == GESTURE_SWIPE_DOWN || hw.gesture == GESTURE_TRIPLE_TAP || hw.pwrShortPressEvent) {
        mode = SCREEN_EYES;
        audioPlay(SFX_CLICK);
        return false;
    }

    if (hw.gesture != GESTURE_TAP && hw.gesture != GESTURE_DOUBLE_TAP) return false;
    const int16_t tx = hw.tapX;
    const int16_t ty = hw.tapY;

    // Back to Eyes button at bottom
    if (hit(tx, ty, 158, 386, 150, 42)) {
        mode = SCREEN_EYES;
        audioPlay(SFX_CLICK);
        return false;
    }

    // 3-Tab switcher pills (Clock | Pomo | Care)
    if (hit(tx, ty, 66, 128, 106, 40)) {
        cfg.utilityTab = UTIL_CLOCK;
        audioPlay(SFX_CLICK);
        return true;
    }
    if (hit(tx, ty, 180, 128, 106, 40)) {
        cfg.utilityTab = UTIL_POMODORO;
        audioPlay(SFX_CLICK);
        return true;
    }
    if (hit(tx, ty, 294, 128, 106, 40)) {
        cfg.utilityTab = UTIL_CARE;
        audioPlay(SFX_CLICK);
        return true;
    }

    if (cfg.utilityTab == UTIL_CLOCK) {
        if (hit(tx, ty, 82, 316, 88, 44)) {
            halSetRtcTime(hw, (hw.rtcHour + 1) % 24, hw.rtcMinute);
            audioPlay(SFX_CLICK);
        } else if (hit(tx, ty, 188, 316, 88, 44)) {
            halSetRtcTime(hw, hw.rtcHour, (hw.rtcMinute + 1) % 60);
            audioPlay(SFX_CLICK);
        } else if (hit(tx, ty, 294, 316, 88, 44)) {
            u.clockDimmed = !u.clockDimmed;
            audioPlay(SFX_CLICK);
        }
    } else if (cfg.utilityTab == UTIL_POMODORO) {
        // Pomodoro Start/Pause | Reset | Skip
        if (hit(tx, ty, 78, 316, 114, 46)) {
            u.pomoRunning = !u.pomoRunning;
            u.pomoLastTickMs = nowMs;
            audioPlay(SFX_CLICK);
        } else if (hit(tx, ty, 200, 316, 92, 46)) {
            u.pomoRunning = false;
            u.pomoRemainSec = u.pomoIsBreak ? kBreakSec : kFocusSec;
            audioPlay(SFX_CLICK);
        } else if (hit(tx, ty, 300, 316, 88, 46)) {
            u.pomoIsBreak = !u.pomoIsBreak;
            u.pomoRemainSec = u.pomoIsBreak ? kBreakSec : kFocusSec;
            u.pomoLastTickMs = nowMs;
            audioPlay(SFX_CLICK);
        }
    } else {
        // Tamagotchi Care: Feed | Play | Nap
        if (hit(tx, ty, 74, 316, 98, 46)) {
            cfg.petFood = min<uint8_t>(100, cfg.petFood + 24);
            cfg.petJoy  = min<uint8_t>(100, cfg.petJoy + 8);
            u.careHeartUntilMs = nowMs + 1600;
            u.careFeedback = "YUM! +FOOD";
            audioPlay(SFX_PET);
            return true;
        } else if (hit(tx, ty, 184, 316, 98, 46)) {
            cfg.petJoy    = min<uint8_t>(100, cfg.petJoy + 22);
            cfg.petEnergy = (cfg.petEnergy > 8) ? (cfg.petEnergy - 8) : 0;
            u.careHeartUntilMs = nowMs + 1600;
            u.careFeedback = "WOO! +JOY";
            audioPlay(SFX_BUDDY_HI);
            return true;
        } else if (hit(tx, ty, 294, 316, 98, 46)) {
            cfg.petEnergy = min<uint8_t>(100, cfg.petEnergy + 28);
            u.careHeartUntilMs = nowMs + 1600;
            u.careFeedback = "COZY! +ENE";
            audioPlay(SFX_BOOT);
            return true;
        }
    }
    return false;
}

static void drawProgressArc(Arduino_GFX *g, float frac, uint16_t col) {
    int totalDots = 90;
    int activeDots = static_cast<int>(constrain(frac, 0.0f, 1.0f) * totalDots);
    for (int i = 0; i < totalDots; ++i) {
        float ang = -M_PI / 2.0f + (static_cast<float>(i) / totalDots) * 2.0f * M_PI;
        int16_t px = kCx + static_cast<int16_t>(cosf(ang) * 222.0f);
        int16_t py = kCy + static_cast<int16_t>(sinf(ang) * 222.0f);
        g->fillCircle(px, py, (i < activeDots) ? 4 : 2, (i < activeDots) ? col : kCard);
    }
}

void utilityRender(Arduino_GFX *g, const UtilityState &u, const AppSettings &cfg, const HardwareState &hw, float phase) {
    g->fillScreen(RGB565_BLACK);
    const EyeColorDef &col = kEyeColors[cfg.colorId];

    // Mini character eyes at top reflecting Nightstand vs Focus vs Break vs Happy Care!
    bool focusFace = (cfg.utilityTab == UTIL_POMODORO && u.pomoRunning && !u.pomoIsBreak);
    bool breakFace = (cfg.utilityTab == UTIL_POMODORO && u.pomoIsBreak) ||
                     (cfg.utilityTab == UTIL_CARE && millis() < u.careHeartUntilMs);
    eyeEngineDrawMiniEyes(g, kCx, 78, cfg.character, cfg.colorId, focusFace, breakFace, phase);

    // 3-Tab pills: Clock | Pomo | Care
    drawBtn(g,  66, 128, 106, 40, "Clock", cfg.utilityTab == UTIL_CLOCK,    col.primary565);
    drawBtn(g, 180, 128, 106, 40, "Pomo",  cfg.utilityTab == UTIL_POMODORO, col.primary565);
    drawBtn(g, 294, 128, 106, 40, "Care",  cfg.utilityTab == UTIL_CARE,     col.primary565);

    if (cfg.utilityTab == UTIL_CLOCK) {
        g->drawCircle(kCx, kCy, 226, u.clockDimmed ? rgb565(28, 34, 44) : col.dim565);

        char timeStr[12];
        bool blinkColon = (hw.rtcSecond % 2 == 0);
        snprintf(timeStr, sizeof(timeStr), "%02u%c%02u", hw.rtcHour, blinkColon ? ':' : ' ', hw.rtcMinute);
        g->setTextSize(7);
        g->setTextColor(u.clockDimmed ? col.dim565 : col.primary565);
        g->setCursor(kCx - 105, 204);
        g->print(timeStr);

        char subStr[32];
        snprintf(subStr, sizeof(subStr), ":%02u   %s", hw.rtcSecond, hw.rtcOnline ? "PCF85063 RTC" : "SOFT CLOCK");
        g->setTextSize(2);
        g->setTextColor(kMuted);
        g->setCursor(kCx - static_cast<int16_t>(strlen(subStr)) * 6, 276);
        g->print(subStr);

        drawBtn(g,  82, 316, 88, 44, "+1 Hr", false, col.primary565);
        drawBtn(g, 188, 316, 88, 44, "+1 Mn", false, col.primary565);
        drawBtn(g, 294, 316, 88, 44, u.clockDimmed ? "Wake" : "Dim", u.clockDimmed, col.primary565);
    } else if (cfg.utilityTab == UTIL_POMODORO) {
        uint32_t total = u.pomoIsBreak ? kBreakSec : kFocusSec;
        float frac = static_cast<float>(u.pomoRemainSec) / static_cast<float>(total);
        uint16_t arcCol = u.pomoIsBreak ? rgb565(72, 220, 120) : col.primary565;
        drawProgressArc(g, frac, arcCol);

        g->setTextSize(2);
        g->setTextColor(arcCol);
        const char *phaseLbl = u.pomoIsBreak ? "BREAK TIME (5m)" : "FOCUS MODE (25m)";
        g->setCursor(kCx - static_cast<int16_t>(strlen(phaseLbl)) * 6, 184);
        g->print(phaseLbl);

        char tStr[12];
        snprintf(tStr, sizeof(tStr), "%02u:%02u",
                 static_cast<unsigned>(u.pomoRemainSec / 60),
                 static_cast<unsigned>(u.pomoRemainSec % 60));
        g->setTextSize(6);
        g->setTextColor(kText);
        g->setCursor(kCx - 90, 224);
        g->print(tStr);

        drawBtn(g,  78, 316, 114, 46, u.pomoRunning ? "Pause" : "Start", u.pomoRunning, arcCol);
        drawBtn(g, 200, 316,  92, 46, "Reset", false, arcCol);
        drawBtn(g, 300, 316,  88, 46, "Skip",  false, arcCol);
    } else {
        // Tamagotchi Mini-Care Tab (TamaPoke / Pip-KeyPet inspired!)
        g->drawCircle(kCx, kCy, 226, col.dim565);
        const struct { const char *lbl; uint8_t val; uint16_t barCol; } stats[3] = {
            { "FOOD", cfg.petFood,   rgb565(132, 232,  76) },
            { "JOY ", cfg.petJoy,    rgb565(255, 130, 175) },
            { "ENE ", cfg.petEnergy, rgb565( 64, 210, 255) },
        };
        for (int i = 0; i < 3; ++i) {
            int16_t ry = 186 + i * 38;
            g->setTextSize(2);
            g->setTextColor(kText);
            g->setCursor(74, ry + 3);
            g->print(stats[i].lbl);
            g->fillRoundRect(138, ry, 200, 22, 9, kCard);
            int16_t fw = static_cast<int16_t>((stats[i].val * 200) / 100);
            if (fw > 4) g->fillRoundRect(138, ry, fw, 22, 9, stats[i].barCol);
            char pct[8];
            snprintf(pct, sizeof(pct), "%u%%", stats[i].val);
            g->setTextColor(kMuted);
            g->setCursor(346, ry + 3);
            g->print(pct);
        }
        if (millis() < u.careHeartUntilMs && u.careFeedback[0] != '\0') {
            g->setTextSize(2);
            g->setTextColor(col.highlight565);
            g->setCursor(kCx - static_cast<int16_t>(strlen(u.careFeedback)) * 6, 294);
            g->print(u.careFeedback);
        }
        drawBtn(g,  74, 316, 98, 46, "Feed", false, rgb565(132, 232, 76));
        drawBtn(g, 184, 316, 98, 46, "Play", false, rgb565(255, 130, 175));
        drawBtn(g, 294, 316, 98, 46, "Nap",  false, rgb565( 64, 210, 255));
    }

    drawBtn(g, 158, 386, 150, 42, "Eyes", false, col.primary565);
}

void oracleTriggerRoll(UtilityState &u, uint32_t nowMs) {
    u.rolling = true;
    u.rollEndMs = nowMs + 750;
    audioPlay(SFX_ROLL);
}

void oracleHandleInput(UtilityState &u, const HardwareState &hw, AppScreenMode &mode, uint32_t nowMs) {
    if (hw.shakeTriggered || hw.bigBumpTriggered) {
        oracleTriggerRoll(u, nowMs);
        return;
    }
    if (hw.gesture == GESTURE_SWIPE_DOWN || hw.pwrShortPressEvent) {
        mode = SCREEN_EYES;
        audioPlay(SFX_CLICK);
        return;
    }
    if (hw.gesture != GESTURE_TAP && hw.gesture != GESTURE_DOUBLE_TAP) return;
    const int16_t tx = hw.tapX;
    const int16_t ty = hw.tapY;

    if (hit(tx, ty, 158, 386, 150, 42)) {
        mode = SCREEN_EYES;
        audioPlay(SFX_CLICK);
        return;
    }

    // Mode selectors: 8-Ball | D6 | D20
    if (hit(tx, ty, 78, 92, 98, 42)) {
        u.oracleMode = ORACLE_8BALL;
        u.hasResult = false;
        audioPlay(SFX_CLICK);
    } else if (hit(tx, ty, 184, 92, 98, 42)) {
        u.oracleMode = ORACLE_D6;
        u.hasResult = false;
        audioPlay(SFX_CLICK);
    } else if (hit(tx, ty, 290, 92, 98, 42)) {
        u.oracleMode = ORACLE_D20;
        u.hasResult = false;
        audioPlay(SFX_CLICK);
    } else {
        // Tap anywhere in center circle to roll!
        oracleTriggerRoll(u, nowMs);
    }
}

void oracleRender(Arduino_GFX *g, const UtilityState &u, const AppSettings &cfg, float phase) {
    g->fillScreen(RGB565_BLACK);
    const EyeColorDef &col = kEyeColors[cfg.colorId];

    g->drawCircle(kCx, kCy, 226, col.primary565);
    g->setTextSize(2);
    g->setTextColor(kText);
    g->setCursor(kCx - 96, 46);
    g->print("ORACLE & DICE");

    drawBtn(g,  78, 92, 98, 42, "8-Ball", u.oracleMode == ORACLE_8BALL, col.primary565);
    drawBtn(g, 184, 92, 98, 42, "D6",     u.oracleMode == ORACLE_D6,    col.primary565);
    drawBtn(g, 290, 92, 98, 42, "D20",    u.oracleMode == ORACLE_D20,   col.primary565);

    // Center glowing mystic orb / die triangle
    int16_t orbY = 258;
    int16_t wobble = u.rolling ? static_cast<int16_t>(sinf(phase * 18.0f) * 14.0f) : 0;
    g->fillCircle(kCx + wobble, orbY, 96, rgb565(18, 22, 34));
    g->drawCircle(kCx + wobble, orbY, 96, col.primary565);
    g->drawCircle(kCx + wobble, orbY, 94, col.dim565);

    if (u.oracleMode == ORACLE_8BALL) {
        g->fillTriangle(kCx + wobble, orbY - 72, kCx + wobble - 66, orbY + 46, kCx + wobble + 66, orbY + 46, rgb565(24, 42, 84));
        g->drawTriangle(kCx + wobble, orbY - 72, kCx + wobble - 66, orbY + 46, kCx + wobble + 66, orbY + 46, col.primary565);
    }

    if (u.rolling) {
        g->setTextSize(4);
        g->setTextColor(col.highlight565);
        g->setCursor(kCx + wobble - 36, orbY - 14);
        g->print("???");
    } else if (!u.hasResult) {
        g->setTextSize(2);
        g->setTextColor(kMuted);
        g->setCursor(kCx - 72, orbY - 8);
        g->print("SHAKE OR TAP");
    } else if (u.oracleMode == ORACLE_8BALL) {
        const char *ans = kGrinchyAnswers[u.rollValue % 8];
        g->setTextSize(2);
        g->setTextColor(col.highlight565);
        g->setCursor(kCx - static_cast<int16_t>(strlen(ans)) * 6, orbY + 4);
        g->print(ans);
    } else {
        char numStr[8];
        snprintf(numStr, sizeof(numStr), "%u", u.rollValue);
        g->setTextSize(7);
        g->setTextColor(col.primary565);
        int16_t tw = static_cast<int16_t>(strlen(numStr)) * 42;
        g->setCursor(kCx - tw / 2, orbY - 26);
        g->print(numStr);
    }

    drawBtn(g, 158, 386, 150, 42, "Close", false, col.primary565);
}
