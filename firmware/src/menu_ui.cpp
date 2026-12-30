#include "menu_ui.h"
#include "audio_synth.h"
#include "pin_config.h"
#include <stdio.h>

static constexpr int16_t kCx = LCD_WIDTH / 2;
static constexpr int16_t kCy = LCD_HEIGHT / 2;

static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint16_t)(r & 0xF8) << 8) | ((uint16_t)(g & 0xFC) << 3) | (b >> 3);
}

static const uint16_t kColBg     = rgb565(12, 15, 22);
static const uint16_t kColCard   = rgb565(26, 33, 46);
static const uint16_t kColCardHi = rgb565(42, 56, 78);
static const uint16_t kColBorder = rgb565(64, 80, 108);
static const uint16_t kColText   = rgb565(240, 245, 255);
static const uint16_t kColMuted  = rgb565(145, 160, 185);
static const uint16_t kColOk     = rgb565(72, 220, 115);
static const uint16_t kColWarn   = rgb565(250, 185, 55);
static const uint16_t kColErr    = rgb565(245, 78, 86);

static bool hitRect(int16_t tx, int16_t ty, int16_t x, int16_t y, int16_t w, int16_t h) {
    return (tx >= x && tx <= x + w && ty >= y && ty <= y + h);
}

static void drawPillBtn(Arduino_GFX *g, int16_t x, int16_t y, int16_t w, int16_t h,
                        const char *label, bool active, uint16_t accent) {
    g->fillRoundRect(x, y, w, h, 14, active ? accent : kColCard);
    g->drawRoundRect(x, y, w, h, 14, active ? RGB565_WHITE : kColBorder);
    g->setTextSize(2);
    g->setTextColor(active ? RGB565_BLACK : kColText);
    int16_t tw = static_cast<int16_t>(strlen(label)) * 12;
    g->setCursor(x + (w - tw) / 2, y + (h - 16) / 2);
    g->print(label);
}

bool menuIsOpen(const MenuState &m) { return m.page != MENU_CLOSED; }

void menuOpen(MenuState &m, uint32_t nowMs) {
    m.page = MENU_MAIN;
    m.lastActivityMs = nowMs;
    audioPlay(SFX_CLICK);
}

void menuClose(MenuState &m) {
    m.page = MENU_CLOSED;
    audioPlay(SFX_CLICK);
}

bool menuHandleInput(MenuState &m, AppSettings &cfg, EyeEngineState &eye,
                     AppScreenMode &screenMode, const HardwareState &hw, uint32_t nowMs) {
    if (m.page == MENU_CLOSED) return false;

    if (m.page != MENU_DEBUG && (nowMs - m.lastActivityMs) > 30000) {
        m.page = MENU_CLOSED;
        return false;
    }

    if (hw.gesture == GESTURE_SWIPE_UP || hw.pwrShortPressEvent) {
        m.lastActivityMs = nowMs;
        if (m.page == MENU_MAIN) menuClose(m);
        else { m.page = MENU_MAIN; audioPlay(SFX_CLICK); }
        return false;
    }

    if (m.page == MENU_AUDIO_DISP && hw.touchDown) {
        if (hitRect(hw.touchX, hw.touchY, 88, 195, 290, 50)) {
            m.lastActivityMs = nowMs;
            int vol = map(constrain(hw.touchX, 100, 366), 100, 366, 0, 100);
            if (abs(vol - static_cast<int>(cfg.volume)) >= 3) {
                cfg.volume = static_cast<uint8_t>(vol);
                return true;
            }
        }
    }

    if (hw.gesture != GESTURE_TAP && hw.gesture != GESTURE_DOUBLE_TAP) return false;

    m.lastActivityMs = nowMs;
    const int16_t tx = hw.tapX;
    const int16_t ty = hw.tapY;
    bool changed = false;

    if (hitRect(tx, ty, 158, 388, 150, 42)) {
        if (m.page == MENU_MAIN) menuClose(m);
        else { m.page = MENU_MAIN; audioPlay(SFX_CLICK); }
        return false;
    }

    if (m.page == MENU_MAIN) {
        // Row 1: 4 Character presets (Grinch | Pup | Orbit | Avo)
        if (hitRect(tx, ty, 54, 114, 84, 46)) {
            cfg.character = CHAR_GRINCHY;
            cfg.colorId = defaultColorForCharacter(CHAR_GRINCHY);
            audioPlay(SFX_SMUG);
            changed = true;
        } else if (hitRect(tx, ty, 144, 114, 84, 46)) {
            cfg.character = CHAR_PUP;
            cfg.colorId = defaultColorForCharacter(CHAR_PUP);
            audioPlay(SFX_BARK);
            changed = true;
        } else if (hitRect(tx, ty, 234, 114, 84, 46)) {
            cfg.character = CHAR_ORBIT;
            cfg.colorId = defaultColorForCharacter(CHAR_ORBIT);
            audioPlay(SFX_CLICK);
            changed = true;
        } else if (hitRect(tx, ty, 324, 114, 84, 46)) {
            cfg.character = CHAR_AVOCADO;
            cfg.colorId = defaultColorForCharacter(CHAR_AVOCADO);
            audioPlay(SFX_PET);
            changed = true;
        }
        // Row 2: Emotions | Colors
        else if (hitRect(tx, ty, 78, 172, 148, 48)) {
            m.page = MENU_EMOTIONS; audioPlay(SFX_CLICK);
        } else if (hitRect(tx, ty, 240, 172, 148, 48)) {
            m.page = MENU_COLORS; audioPlay(SFX_CLICK);
        }
        // Row 3: Sfx/Dim | Mic/Buddy
        else if (hitRect(tx, ty, 78, 232, 148, 48)) {
            m.page = MENU_AUDIO_DISP; audioPlay(SFX_CLICK);
        } else if (hitRect(tx, ty, 240, 232, 148, 48)) {
            m.page = MENU_MIC_SOCIAL; audioPlay(SFX_CLICK);
        }
        // Row 4: 8-Ball/Dice | Clock/Pomo
        else if (hitRect(tx, ty, 78, 292, 148, 48)) {
            m.page = MENU_CLOSED;
            screenMode = SCREEN_MAGIC8;
            audioPlay(SFX_ROLL);
        } else if (hitRect(tx, ty, 240, 292, 148, 48)) {
            m.page = MENU_CLOSED;
            screenMode = SCREEN_UTILITY;
            audioPlay(SFX_CLICK);
        }
        // Row 5: Debug I2C Scanner
        else if (hitRect(tx, ty, 138, 346, 190, 36)) {
            m.page = MENU_DEBUG; audioPlay(SFX_CLICK);
        }
    }
    else if (m.page == MENU_EMOTIONS) {
        if (hitRect(tx, ty, 143, 102, 180, 40)) {
            cfg.emotionLocked = false;
            eyeEngineTriggerEmotion(eye, EMO_IDLE, 0, nowMs);
            audioPlay(SFX_CLICK);
            changed = true;
        } else {
            const EmotionId list[6] = { EMO_HAPPY, EMO_SMUG, EMO_ANGRY, EMO_DIZZY, EMO_SLEEPY, EMO_PEEK };
            for (int i = 0; i < 6; ++i) {
                int16_t bx = 86 + (i % 2) * 154;
                int16_t by = 156 + (i / 2) * 62;
                if (hitRect(tx, ty, bx, by, 140, 48)) {
                    cfg.emotionLocked = true;
                    cfg.lockedEmotion = list[i];
                    eyeEngineTriggerEmotion(eye, list[i], 0, nowMs);
                    audioPlay(list[i] == EMO_DIZZY ? SFX_DIZZY : SFX_CLICK);
                    changed = true;
                }
            }
        }
    }
    else if (m.page == MENU_COLORS) {
        for (int i = 0; i < COLOR_COUNT; ++i) {
            int16_t cx = 133 + (i % 3) * 100;
            int16_t cy = 180 + (i / 3) * 108;
            int32_t dx = tx - cx;
            int32_t dy = ty - cy;
            if (dx * dx + dy * dy <= 44 * 44) {
                cfg.colorId = static_cast<EyeColorId>(i);
                audioPlay(SFX_CLICK);
                changed = true;
            }
        }
    }
    else if (m.page == MENU_AUDIO_DISP) {
        if (hitRect(tx, ty, 88, 120, 138, 48)) {
            cfg.soundEnabled = !cfg.soundEnabled;
            audioSetConfig(cfg.soundEnabled, cfg.volume);
            if (cfg.soundEnabled) audioPlay(SFX_CLICK);
            changed = true;
        } else if (hitRect(tx, ty, 240, 120, 138, 48)) {
            audioPlay(SFX_BOOT);
        }
        for (int i = 0; i < BRIGHT_COUNT; ++i) {
            int16_t bx = 72 + i * 82;
            if (hitRect(tx, ty, bx, 286, 76, 48)) {
                cfg.brightnessMode = static_cast<BrightnessMode>(i);
                audioPlay(SFX_CLICK);
                changed = true;
            }
        }
    }
    else if (m.page == MENU_MIC_SOCIAL) {
        // ES7210 Mic Reactivity Enable
        if (hitRect(tx, ty, 98, 120, 270, 48)) {
            cfg.micEnabled = !cfg.micEnabled;
            audioPlay(SFX_CLICK);
            changed = true;
        }
        // Mic Sensitivity Low / Med / High
        for (int i = 0; i < MIC_COUNT; ++i) {
            int16_t bx = 88 + i * 98;
            if (hitRect(tx, ty, bx, 184, 88, 46)) {
                cfg.micSensitivity = static_cast<MicSensitivity>(i);
                audioPlay(SFX_CLICK);
                changed = true;
            }
        }
        // ESP-NOW Desk Buddy Social Toggle
        if (hitRect(tx, ty, 98, 286, 270, 50)) {
            cfg.espNowEnabled = !cfg.espNowEnabled;
            audioPlay(cfg.espNowEnabled ? SFX_BUDDY_HI : SFX_CLICK);
            changed = true;
        }
    }

    return changed;
}

static void renderHeader(Arduino_GFX *g, const char *title, const HardwareState &hw, uint16_t accent) {
    g->fillScreen(kColBg);
    g->drawCircle(kCx, kCy, 229, kColCardHi);
    g->drawCircle(kCx, kCy, 228, accent);

    char batBuf[32];
    if (hw.pmuOnline && hw.batteryPresent && hw.batteryPercent >= 0) {
        snprintf(batBuf, sizeof(batBuf), "%s%d%% %.2fV", hw.charging ? "CHG " : "", hw.batteryPercent, hw.batteryMv / 1000.0f);
    } else if (hw.vbusPresent) {
        snprintf(batBuf, sizeof(batBuf), "USB %.2fV", hw.vbusMv / 1000.0f);
    } else {
        snprintf(batBuf, sizeof(batBuf), "PMU: --");
    }
    g->setTextSize(2);
    g->setTextColor(hw.charging ? kColOk : kColMuted);
    g->setCursor(kCx - static_cast<int16_t>(strlen(batBuf)) * 6, 30);
    g->print(batBuf);

    g->setTextColor(kColText);
    g->setCursor(kCx - static_cast<int16_t>(strlen(title)) * 6, 62);
    g->print(title);
}

static void renderFooter(Arduino_GFX *g, const char *btnLabel) {
    drawPillBtn(g, 158, 388, 150, 42, btnLabel, false, kColCardHi);
}

void menuRender(Arduino_GFX *g, const MenuState &m, const AppSettings &cfg,
                const HardwareState &hw, const BuddyStatus &buddy, float fps) {
    const uint16_t accent = kEyeColors[cfg.colorId].primary565;

    if (m.page == MENU_MAIN) {
        renderHeader(g, "EYES SETTINGS", hw, accent);
        drawPillBtn(g,  54, 114, 84, 46, "Grin",  cfg.character == CHAR_GRINCHY, accent);
        drawPillBtn(g, 144, 114, 84, 46, "Pup",   cfg.character == CHAR_PUP,     accent);
        drawPillBtn(g, 234, 114, 84, 46, "Orbt",  cfg.character == CHAR_ORBIT,   accent);
        drawPillBtn(g, 324, 114, 84, 46, "Avo",   cfg.character == CHAR_AVOCADO, accent);

        drawPillBtn(g,  78, 172, 148, 48, "Emotions", cfg.emotionLocked, accent);
        drawPillBtn(g, 240, 172, 148, 48, "Colors",   false, accent);
        drawPillBtn(g,  78, 232, 148, 48, "Sfx/Dim",  false, accent);
        drawPillBtn(g, 240, 232, 148, 48, "Mic/Sync", cfg.espNowEnabled, accent);
        drawPillBtn(g,  78, 292, 148, 48, "8-Ball",   false, accent);
        drawPillBtn(g, 240, 292, 148, 48, "Clock",    false, accent);
        drawPillBtn(g, 138, 346, 190, 36, "HW Debug", false, accent);
        renderFooter(g, "Close");
    }
    else if (m.page == MENU_EMOTIONS) {
        renderHeader(g, "EMOTION PREVIEW", hw, accent);
        drawPillBtn(g, 143, 102, 180, 40, "Auto Live", !cfg.emotionLocked, accent);
        const EmotionId list[6] = { EMO_HAPPY, EMO_SMUG, EMO_ANGRY, EMO_DIZZY, EMO_SLEEPY, EMO_PEEK };
        for (int i = 0; i < 6; ++i) {
            int16_t bx = 86 + (i % 2) * 154;
            int16_t by = 156 + (i / 2) * 62;
            drawPillBtn(g, bx, by, 140, 48, kEmotionNames[list[i]], cfg.emotionLocked && cfg.lockedEmotion == list[i], accent);
        }
        renderFooter(g, "< Back");
    }
    else if (m.page == MENU_COLORS) {
        renderHeader(g, "EYE COLOR", hw, accent);
        for (int i = 0; i < COLOR_COUNT; ++i) {
            int16_t cx = 133 + (i % 3) * 100;
            int16_t cy = 180 + (i / 3) * 108;
            if (cfg.colorId == i) {
                g->drawCircle(cx, cy, 38, RGB565_WHITE);
                g->drawCircle(cx, cy, 37, RGB565_WHITE);
            }
            g->fillCircle(cx, cy, 31, kEyeColors[i].primary565);
            g->fillCircle(cx - 9, cy - 9, 7, kEyeColors[i].highlight565);
        }
        g->setTextSize(2);
        g->setTextColor(kEyeColors[cfg.colorId].primary565);
        const char *cname = kEyeColors[cfg.colorId].name;
        g->setCursor(kCx - static_cast<int16_t>(strlen(cname)) * 6, 342);
        g->print(cname);
        renderFooter(g, "< Back");
    }
    else if (m.page == MENU_AUDIO_DISP) {
        renderHeader(g, "AUDIO & DISPLAY", hw, accent);
        drawPillBtn(g,  88, 120, 138, 48, cfg.soundEnabled ? "SFX: ON" : "SFX: OFF", cfg.soundEnabled, accent);
        drawPillBtn(g, 240, 120, 138, 48, "Test Tone", false, accent);

        char volStr[24];
        snprintf(volStr, sizeof(volStr), "Volume: %u%%", cfg.volume);
        g->setTextSize(2);
        g->setTextColor(kColText);
        g->setCursor(164, 184);
        g->print(volStr);

        g->fillRoundRect(98, 212, 270, 22, 11, kColCard);
        int16_t fillW = map(cfg.volume, 0, 100, 18, 270);
        g->fillRoundRect(98, 212, fillW, 22, 11, accent);
        g->fillCircle(98 + fillW - 9, 223, 14, RGB565_WHITE);

        g->setTextColor(kColMuted);
        g->setCursor(150, 256);
        g->print("OLED Brightness");
        const char *bShort[4] = { "Low", "Med", "High", "Auto" };
        for (int i = 0; i < BRIGHT_COUNT; ++i) {
            drawPillBtn(g, 72 + i * 82, 286, 76, 48, bShort[i], cfg.brightnessMode == i, accent);
        }
        renderFooter(g, "< Back");
    }
    else if (m.page == MENU_MIC_SOCIAL) {
        renderHeader(g, "MIC & BUDDY SYNC", hw, accent);

        drawPillBtn(g, 98, 120, 270, 48, cfg.micEnabled ? "Mic React: ON" : "Mic React: OFF", cfg.micEnabled, accent);

        for (int i = 0; i < MIC_COUNT; ++i) {
            drawPillBtn(g, 88 + i * 98, 184, 88, 46, kMicSensNames[i], cfg.micSensitivity == i, accent);
        }

        // Live ES7210 RMS VU bar
        g->fillRoundRect(98, 244, 270, 18, 9, kColCard);
        int16_t rmsW = static_cast<int16_t>(constrain(audioGetMicRms(), 0.0f, 1.0f) * 270.0f);
        if (rmsW > 4) g->fillRoundRect(98, 244, rmsW, 18, 9, kColOk);

        drawPillBtn(g, 98, 286, 270, 50,
                    cfg.espNowEnabled ? "ESP-NOW Buddy: ON" : "ESP-NOW Buddy: OFF",
                    cfg.espNowEnabled, accent);

        char bInfo[40];
        if (!cfg.espNowEnabled) snprintf(bInfo, sizeof(bInfo), "Radio OFF (100%% Offline)");
        else if (buddy.peerDetected) snprintf(bInfo, sizeof(bInfo), "Buddy Found! RX:%lu", static_cast<unsigned long>(buddy.rxPackets));
        else snprintf(bInfo, sizeof(bInfo), "Scanning... TX:%lu", static_cast<unsigned long>(buddy.txPackets));
        g->setTextSize(1);
        g->setTextColor(buddy.peerDetected ? kColOk : kColMuted);
        g->setCursor(kCx - static_cast<int16_t>(strlen(bInfo)) * 3, 352);
        g->print(bInfo);

        renderFooter(g, "< Back");
    }
    else if (m.page == MENU_DEBUG) {
        renderHeader(g, "HW DEBUG & I2C", hw, accent);
        g->setTextSize(2);
        char line[48];

        snprintf(line, sizeof(line), "FPS:%4.1f TP:%3d,%3d", fps, hw.touchX, hw.touchY);
        g->setTextColor(kColText);
        g->setCursor(92, 98);
        g->print(line);

        snprintf(line, sizeof(line), "ACC:%+.1f %+.1f GYR:%3.0f", hw.accelX, hw.accelY, hw.gyroMag);
        g->setTextColor(hw.imuOnline ? kColOk : kColErr);
        g->setCursor(82, 124);
        g->print(line);

        snprintf(line, sizeof(line), "SD:%s MIC:%2d%% PWR:%d",
                 hw.sdMounted ? "OK" : "--",
                 static_cast<int>(audioGetMicRms() * 100.0f),
                 hw.pwrPressed ? 1 : 0);
        g->setTextColor(kColWarn);
        g->setCursor(88, 150);
        g->print(line);

        snprintf(line, sizeof(line), "I2C BUS (%u/7 FOUND)", hw.i2cFoundCount);
        g->setTextColor(hw.i2cFoundCount == 7 ? kColOk : kColWarn);
        g->setCursor(118, 182);
        g->print(line);

        for (int i = 0; i < 7; ++i) {
            int16_t rx = 74 + (i % 2) * 164;
            int16_t ry = 212 + (i / 2) * 38;
            bool ok = hw.i2cDevices[i].present;
            g->fillRoundRect(rx, ry, 154, 30, 8, ok ? rgb565(18, 62, 34) : rgb565(68, 20, 24));
            g->drawRoundRect(rx, ry, 154, 30, 8, ok ? kColOk : kColErr);
            g->setTextSize(1);
            g->setTextColor(kColText);
            char dev[28];
            snprintf(dev, sizeof(dev), "0x%02X %s", hw.i2cDevices[i].addr, hw.i2cDevices[i].name);
            g->setCursor(rx + 8, ry + 11);
            g->print(dev);
        }

        if (hw.touchDown) {
            g->drawCircle(hw.touchX, hw.touchY, 16, accent);
            g->fillCircle(hw.touchX, hw.touchY, 4, RGB565_WHITE);
        }
        renderFooter(g, "< Back");
    }
}
