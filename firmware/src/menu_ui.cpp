#include "menu_ui.h"
#include "audio_synth.h"
#include "pin_config.h"
#include <stdio.h>

static constexpr int16_t kCx = LCD_WIDTH / 2;   // 233
static constexpr int16_t kCy = LCD_HEIGHT / 2;  // 233

static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint16_t)(r & 0xF8) << 8) | ((uint16_t)(g & 0xFC) << 3) | (b >> 3);
}

static const uint16_t kColBg       = rgb565(12, 15, 22);
static const uint16_t kColCard     = rgb565(26, 33, 46);
static const uint16_t kColCardHi   = rgb565(42, 56, 78);
static const uint16_t kColBorder   = rgb565(64, 80, 108);
static const uint16_t kColText     = rgb565(240, 245, 255);
static const uint16_t kColMuted    = rgb565(145, 160, 185);
static const uint16_t kColOk       = rgb565(72, 220, 115);
static const uint16_t kColWarn     = rgb565(250, 185, 55);
static const uint16_t kColErr      = rgb565(245, 78, 86);

static bool hitRect(int16_t tx, int16_t ty, int16_t x, int16_t y, int16_t w, int16_t h) {
    return (tx >= x && tx <= x + w && ty >= y && ty <= y + h);
}

static void drawPillBtn(Arduino_GFX *g, int16_t x, int16_t y, int16_t w, int16_t h,
                        const char *label, bool active, uint16_t accent) {
    uint16_t fill = active ? accent : kColCard;
    uint16_t text = active ? RGB565_BLACK : kColText;
    g->fillRoundRect(x, y, w, h, 14, fill);
    g->drawRoundRect(x, y, w, h, 14, active ? RGB565_WHITE : kColBorder);
    g->setTextSize(2);
    g->setTextColor(text);
    int16_t tw = static_cast<int16_t>(strlen(label)) * 12;
    g->setCursor(x + (w - tw) / 2, y + (h - 16) / 2);
    g->print(label);
}

bool menuIsOpen(const MenuState &m) {
    return m.page != MENU_CLOSED;
}

void menuOpen(MenuState &m, uint32_t nowMs) {
    m.page = MENU_MAIN;
    m.lastActivityMs = nowMs;
    audioPlay(SFX_CLICK);
}

void menuClose(MenuState &m) {
    m.page = MENU_CLOSED;
    audioPlay(SFX_CLICK);
}

bool menuHandleInput(MenuState &m, AppSettings &cfg, EyeEngineState &eye, const HardwareState &hw, uint32_t nowMs) {
    if (m.page == MENU_CLOSED) return false;

    // Auto-close non-debug menu after 30s of inactivity
    if (m.page != MENU_DEBUG && (nowMs - m.lastActivityMs) > 30000) {
        m.page = MENU_CLOSED;
        return false;
    }

    // Swipe up or short PWR press backs out
    if (hw.gesture == GESTURE_SWIPE_UP || hw.pwrShortPressEvent) {
        m.lastActivityMs = nowMs;
        if (m.page == MENU_MAIN) menuClose(m);
        else { m.page = MENU_MAIN; audioPlay(SFX_CLICK); }
        return false;
    }

    // Interactive touch slider dragging on Audio/Display page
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

    if (hw.gesture != GESTURE_TAP && hw.gesture != GESTURE_DOUBLE_TAP) {
        return false;
    }

    m.lastActivityMs = nowMs;
    const int16_t tx = hw.tapX;
    const int16_t ty = hw.tapY;
    bool changed = false;

    // Bottom Close / Back button shared across all pages (centered inside round bottom)
    if (hitRect(tx, ty, 158, 384, 150, 44)) {
        if (m.page == MENU_MAIN) menuClose(m);
        else { m.page = MENU_MAIN; audioPlay(SFX_CLICK); }
        return false;
    }

    if (m.page == MENU_MAIN) {
        // Row 1: Character Presets (3 pills)
        if (hitRect(tx, ty, 64, 126, 108, 48)) {
            cfg.character = CHAR_GRINCHY;
            cfg.colorId = defaultColorForCharacter(CHAR_GRINCHY);
            audioPlay(SFX_SMUG);
            changed = true;
        } else if (hitRect(tx, ty, 179, 126, 108, 48)) {
            cfg.character = CHAR_PUP;
            cfg.colorId = defaultColorForCharacter(CHAR_PUP);
            audioPlay(SFX_BARK);
            changed = true;
        } else if (hitRect(tx, ty, 294, 126, 108, 48)) {
            cfg.character = CHAR_ORBIT;
            cfg.colorId = defaultColorForCharacter(CHAR_ORBIT);
            audioPlay(SFX_CLICK);
            changed = true;
        }
        // Row 2: Emotions | Colors
        else if (hitRect(tx, ty, 78, 194, 148, 52)) {
            m.page = MENU_EMOTIONS;
            audioPlay(SFX_CLICK);
        } else if (hitRect(tx, ty, 240, 194, 148, 52)) {
            m.page = MENU_COLORS;
            audioPlay(SFX_CLICK);
        }
        // Row 3: Sound/Disp | Hardware Debug
        else if (hitRect(tx, ty, 78, 260, 148, 52)) {
            m.page = MENU_AUDIO_DISP;
            audioPlay(SFX_CLICK);
        } else if (hitRect(tx, ty, 240, 260, 148, 52)) {
            m.page = MENU_DEBUG;
            audioPlay(SFX_CLICK);
        }
        // Row 4: Quick Pet / Test Chime
        else if (hitRect(tx, ty, 128, 326, 210, 44)) {
            eyeEngineTriggerEmotion(eye, EMO_HAPPY, 3500, nowMs);
            audioPlay(SFX_PET);
            m.page = MENU_CLOSED;
        }
    } else if (m.page == MENU_EMOTIONS) {
        // Auto unlock pill at top
        if (hitRect(tx, ty, 143, 102, 180, 42)) {
            cfg.emotionLocked = false;
            eyeEngineTriggerEmotion(eye, EMO_IDLE, 0, nowMs);
            audioPlay(SFX_CLICK);
            changed = true;
        } else {
            // 2x3 grid of manual emotion previews (Idle..Sleepy/Surprised)
            const EmotionId list[6] = { EMO_HAPPY, EMO_SMUG, EMO_ANGRY, EMO_DIZZY, EMO_SLEEPY, EMO_SURPRISED };
            for (int i = 0; i < 6; ++i) {
                int col = i % 2;
                int row = i / 2;
                int16_t bx = 86 + col * 154;
                int16_t by = 158 + row * 62;
                if (hitRect(tx, ty, bx, by, 140, 48)) {
                    cfg.emotionLocked = true;
                    cfg.lockedEmotion = list[i];
                    eyeEngineTriggerEmotion(eye, list[i], 0, nowMs);
                    audioPlay(list[i] == EMO_DIZZY ? SFX_DIZZY : SFX_CLICK);
                    changed = true;
                }
            }
        }
    } else if (m.page == MENU_COLORS) {
        // 3x2 circular color swatches
        for (int i = 0; i < COLOR_COUNT; ++i) {
            int col = i % 3;
            int row = i / 3;
            int16_t cx = 133 + col * 100;
            int16_t cy = 180 + row * 108;
            int32_t dx = tx - cx;
            int32_t dy = ty - cy;
            if (dx * dx + dy * dy <= 44 * 44) {
                cfg.colorId = static_cast<EyeColorId>(i);
                audioPlay(SFX_CLICK);
                changed = true;
            }
        }
    } else if (m.page == MENU_AUDIO_DISP) {
        // SFX Toggle
        if (hitRect(tx, ty, 88, 120, 138, 48)) {
            cfg.soundEnabled = !cfg.soundEnabled;
            audioSetConfig(cfg.soundEnabled, cfg.volume);
            if (cfg.soundEnabled) audioPlay(SFX_CLICK);
            changed = true;
        }
        // Test Chime
        else if (hitRect(tx, ty, 240, 120, 138, 48)) {
            audioPlay(SFX_BOOT);
        }
        // Brightness 4-way cycle buttons
        for (int i = 0; i < BRIGHT_COUNT; ++i) {
            int16_t bx = 72 + i * 82;
            if (hitRect(tx, ty, bx, 286, 76, 48)) {
                cfg.brightnessMode = static_cast<BrightnessMode>(i);
                audioPlay(SFX_CLICK);
                changed = true;
            }
        }
    }

    return changed;
}

static void renderHeader(Arduino_GFX *g, const char *title, const HardwareState &hw, uint16_t accent) {
    g->fillScreen(kColBg);
    // Subtle circular bezel ring guide
    g->drawCircle(kCx, kCy, 229, kColCardHi);
    g->drawCircle(kCx, kCy, 228, accent);

    // Battery pill at top 12 o'clock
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
    int16_t bw = static_cast<int16_t>(strlen(batBuf)) * 12;
    g->setCursor(kCx - bw / 2, 34);
    g->print(batBuf);

    // Page title
    g->setTextColor(kColText);
    int16_t tw = static_cast<int16_t>(strlen(title)) * 12;
    g->setCursor(kCx - tw / 2, 68);
    g->print(title);
}

static void renderFooter(Arduino_GFX *g, const char *btnLabel) {
    drawPillBtn(g, 158, 384, 150, 44, btnLabel, false, kColCardHi);
}

void menuRender(Arduino_GFX *g, const MenuState &m, const AppSettings &cfg, const HardwareState &hw, float fps) {
    const uint16_t accent = kEyeColors[cfg.colorId].primary565;

    if (m.page == MENU_MAIN) {
        renderHeader(g, "EYES SETTINGS", hw, accent);

        // Character row
        drawPillBtn(g,  64, 126, 108, 48, "Grinch", cfg.character == CHAR_GRINCHY, accent);
        drawPillBtn(g, 179, 126, 108, 48, "Pup",    cfg.character == CHAR_PUP,     accent);
        drawPillBtn(g, 294, 126, 108, 48, "Orbit",  cfg.character == CHAR_ORBIT,   accent);

        // Navigation grid
        drawPillBtn(g,  78, 194, 148, 52, "Emotions", cfg.emotionLocked, accent);
        drawPillBtn(g, 240, 194, 148, 52, "Colors",   false, accent);
        drawPillBtn(g,  78, 260, 148, 52, "Sfx/Dim",  false, accent);
        drawPillBtn(g, 240, 260, 148, 52, "Debug",    false, accent);

        drawPillBtn(g, 128, 326, 210, 44, "Pet / Happy", false, accent);
        renderFooter(g, "Close");
    }
    else if (m.page == MENU_EMOTIONS) {
        renderHeader(g, "EMOTION PREVIEW", hw, accent);
        drawPillBtn(g, 143, 102, 180, 42, "Auto Live", !cfg.emotionLocked, accent);

        const EmotionId list[6] = { EMO_HAPPY, EMO_SMUG, EMO_ANGRY, EMO_DIZZY, EMO_SLEEPY, EMO_SURPRISED };
        for (int i = 0; i < 6; ++i) {
            int col = i % 2;
            int row = i / 2;
            int16_t bx = 86 + col * 154;
            int16_t by = 158 + row * 62;
            bool sel = cfg.emotionLocked && cfg.lockedEmotion == list[i];
            drawPillBtn(g, bx, by, 140, 48, kEmotionNames[list[i]], sel, accent);
        }
        renderFooter(g, "< Back");
    }
    else if (m.page == MENU_COLORS) {
        renderHeader(g, "EYE COLOR", hw, accent);
        for (int i = 0; i < COLOR_COUNT; ++i) {
            int col = i % 3;
            int row = i / 3;
            int16_t cx = 133 + col * 100;
            int16_t cy = 180 + row * 108;
            bool sel = (cfg.colorId == i);
            if (sel) {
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

        // Volume Slider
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

        // Brightness Mode Row
        g->setTextColor(kColMuted);
        g->setCursor(150, 256);
        g->print("OLED Brightness");

        const char *bShort[4] = { "Low", "Med", "High", "Auto" };
        for (int i = 0; i < BRIGHT_COUNT; ++i) {
            int16_t bx = 72 + i * 82;
            drawPillBtn(g, bx, 286, 76, 48, bShort[i], cfg.brightnessMode == i, accent);
        }
        renderFooter(g, "< Back");
    }
    else if (m.page == MENU_DEBUG) {
        renderHeader(g, "HW DEBUG & I2C", hw, accent);

        g->setTextSize(2);
        char line[48];

        // FPS & Touch
        snprintf(line, sizeof(line), "FPS:%4.1f  TP:%3d,%3d", fps, hw.touchX, hw.touchY);
        g->setTextColor(kColText);
        g->setCursor(92, 106);
        g->print(line);

        // IMU Accelerometer
        snprintf(line, sizeof(line), "IMU: %+.2f %+.2f %+.2fG", hw.accelX, hw.accelY, hw.accelZ);
        g->setTextColor(hw.imuOnline ? kColOk : kColErr);
        g->setCursor(82, 132);
        g->print(line);

        // Battery / SD / PWR
        snprintf(line, sizeof(line), "SD:%s  PWR:%d", hw.sdMounted ? "OK" : "NONE", hw.pwrPressed ? 1 : 0);
        g->setTextColor(hw.sdMounted ? kColOk : kColWarn);
        g->setCursor(118, 158);
        g->print(line);

        // 7-Chip I2C Bus Matrix (5-second hardware verification!)
        snprintf(line, sizeof(line), "I2C BUS (%u/7 FOUND)", hw.i2cFoundCount);
        g->setTextColor(hw.i2cFoundCount == 7 ? kColOk : kColWarn);
        g->setCursor(118, 190);
        g->print(line);

        for (int i = 0; i < 7; ++i) {
            int col = i % 2;
            int row = i / 2;
            int16_t rx = 74 + col * 164;
            int16_t ry = 218 + row * 38;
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

        // Live touch crosshair indicator
        if (hw.touchDown) {
            g->drawCircle(hw.touchX, hw.touchY, 16, accent);
            g->fillCircle(hw.touchX, hw.touchY, 4, RGB565_WHITE);
        }

        renderFooter(g, "< Back");
    }
}
