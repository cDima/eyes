/**
 * EYES — Open-Source Interactive Desk Companion Firmware (Phase 2)
 * Hardware: Waveshare ESP32-S3-Touch-AMOLED-1.75 (Bare Board, SKU 31261)
 *
 * Phase 2 Features:
 *   - QMI8658 Accel+Gyro: Gravity pupil tracking, Shake-to-Snowglobe/Dizzy particle bursts,
 *     "Don't Wake Me" desk-knock suspicious one-eye peek & startled wake, Magic 8-Ball / Dice roller
 *   - Offline ES7210 Dual-Mic RMS Reactivity: sharp clap startle + sustained music groove bounce
 *   - Quick-Flip Utility Mode (Swipe Up or Triple-Tap): Dimmable PCF85063 Nightstand Clock
 *     & 25/5 Pomodoro Focus Timer with reactive mini character eyes
 *   - Toggleable ESP-NOW Desk Buddy social beacon (OFF by default — 100% offline!)
 *   - Full NVS persistence across all toggles
 */

#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <esp_heap_caps.h>

#include "pin_config.h"
#include "settings.h"
#include "hardware_hal.h"
#include "audio_synth.h"
#include "eye_engine.h"
#include "utility_modes.h"
#include "espnow_buddy.h"
#include "menu_ui.h"

static Arduino_DataBus *s_bus = new Arduino_ESP32QSPI(
    LCD_CS, LCD_SCLK, LCD_SDIO0, LCD_SDIO1, LCD_SDIO2, LCD_SDIO3
);

static Arduino_CO5300 *s_display = new Arduino_CO5300(
    s_bus, LCD_RESET, 0, LCD_WIDTH, LCD_HEIGHT,
    LCD_COL_OFFSET1, LCD_ROW_OFFSET1, LCD_COL_OFFSET2, LCD_ROW_OFFSET2
);

static Arduino_Canvas *s_canvas = nullptr;

static AppSettings    s_settings;
static HardwareState  s_hw;
static EyeEngineState s_eyes;
static UtilityState   s_util;
static BuddyStatus    s_buddy;
static MenuState      s_menu;
static AppScreenMode  s_screen = SCREEN_EYES;

static uint32_t s_lastFrameMs   = 0;
static uint32_t s_fpsFrames     = 0;
static uint32_t s_fpsWindowMs   = 0;
static float    s_currentFps    = 60.0f;
static uint8_t  s_appliedBright = 255;

static void applyDisplayBrightness(bool force = false) {
    bool dim = false;
    if (s_screen == SCREEN_EYES && !menuIsOpen(s_menu) && s_eyes.autoSleepDim) dim = true;
    if (s_screen == SCREEN_UTILITY && s_settings.utilityTab == UTIL_CLOCK && s_util.clockDimmed) dim = true;

    uint8_t target = (s_screen == SCREEN_UTILITY && s_util.clockDimmed)
                         ? 26
                         : brightnessModeToHwLevel(s_settings.brightnessMode, dim);
    if (force || target != s_appliedBright) {
        s_display->setBrightness(target);
        s_appliedBright = target;
    }
}

static void syncRuntimeSettings() {
    audioSetConfig(s_settings.soundEnabled, s_settings.volume);
    audioSetMicConfig(s_settings.micEnabled, s_settings.micSensitivity);
    espNowBuddySetEnabled(s_buddy, s_settings.espNowEnabled);
    applyDisplayBrightness();
}

static void handleSerialDebugCommands() {
    if (!Serial.available()) return;
    char cmd = static_cast<char>(Serial.read());
    uint32_t now = millis();
    switch (cmd) {
        case '1': s_settings.character = CHAR_GRINCHY; s_settings.colorId = COLOR_YELLOW_GREEN; settingsSave(s_settings); break;
        case '2': s_settings.character = CHAR_PUP;     s_settings.colorId = COLOR_WARM_AMBER;   settingsSave(s_settings); break;
        case '3': s_settings.character = CHAR_ORBIT;   s_settings.colorId = COLOR_ICE_CYAN;     settingsSave(s_settings); break;
        case '4': s_settings.character = CHAR_AVOCADO; s_settings.colorId = COLOR_PURE_WHITE;   settingsSave(s_settings); break;
        case '5': s_settings.character = CHAR_NEKO;    s_settings.colorId = COLOR_WARM_AMBER;   settingsSave(s_settings); break;
        case '6': s_settings.character = CHAR_BLOUB;   s_settings.colorId = COLOR_PURE_WHITE;   settingsSave(s_settings); break;
        case 'f': eyeEngineSpawnFirefly(s_eyes, now); break;
        case 'h': eyeEngineTriggerEmotion(s_eyes, EMO_HAPPY, 3500, now); audioPlay(SFX_PET); break;
        case 'd': eyeEngineTriggerEmotion(s_eyes, EMO_DIZZY, 4200, now); audioPlay(SFX_DIZZY); break;
        case 'k': eyeEngineTriggerEmotion(s_eyes, EMO_PEEK,  2200, now); audioPlay(SFX_KNOCK_PEEK); break;
        case '8': s_screen = SCREEN_MAGIC8; oracleTriggerRoll(s_util, now); break;
        case 'c': s_screen = (s_screen == SCREEN_UTILITY) ? SCREEN_EYES : SCREEN_UTILITY; break;
        case 'm': menuIsOpen(s_menu) ? menuClose(s_menu) : menuOpen(s_menu, now); break;
        case 'i':
            halScanI2c(s_hw);
            Serial.printf("[EYES v2] I2C:%u/7 | Batt:%d%%(%umV) | Gyr:%.0f | Mic:%d%% | SD:%s | FPS:%.1f\n",
                          s_hw.i2cFoundCount, s_hw.batteryPercent, s_hw.batteryMv,
                          s_hw.gyroMag, static_cast<int>(audioGetMicRms() * 100.0f),
                          s_hw.sdMounted ? "OK" : "NONE", s_currentFps);
            break;
        default: break;
    }
}

void setup() {
    Serial.begin(115200);
    delay(250);
    Serial.println("\n=============================================");
    Serial.println(" EYES Desk Companion v2.0 (SKU 31261)");
    Serial.println(" Offline-First | IMU+Mic+Clock+Pomo+8Ball");
    Serial.println("=============================================");

    settingsLoad(s_settings);
    halInit(s_hw);
    Serial.printf("[HAL] I2C online: %u/7 | PSRAM free: %u KB\n",
                  s_hw.i2cFoundCount,
                  static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024));

    if (!s_display->begin()) {
        Serial.println("[LCD] CO5300 begin() failed!");
    }
    s_display->fillScreen(RGB565_BLACK);

    s_canvas = new Arduino_Canvas(LCD_WIDTH, LCD_HEIGHT, s_display);
    if (!s_canvas->begin(GFX_SKIP_OUTPUT_BEGIN)) {
        Serial.println("[LCD] PSRAM Canvas allocation failed — using direct display");
    }

    audioInit(s_settings.soundEnabled, s_settings.volume, s_settings.micEnabled, s_settings.micSensitivity, s_hw.sdMounted);
    espNowBuddySetEnabled(s_buddy, s_settings.espNowEnabled);

    uint32_t now = millis();
    eyeEngineInit(s_eyes, now);
    utilityInit(s_util, now);
    applyDisplayBrightness(true);

    audioPlay(SFX_BOOT);
    s_lastFrameMs = now;
    s_fpsWindowMs = now;
}

void loop() {
    const uint32_t now = millis();
    float dtSec = (now - s_lastFrameMs) / 1000.0f;
    if (dtSec > 0.1f) dtSec = 0.016f;
    s_lastFrameMs = now;

    // 1. Poll sensors, touch gestures, Pomodoro/Care tick, and optional ESP-NOW beacon
    halUpdate(s_hw, now);
    utilityUpdate(s_util, s_settings, now);
    espNowBuddyUpdate(s_buddy, s_settings, s_eyes.activeEmotion, now);
    handleSerialDebugCommands();

    // 2. Route Input by active screen
    if (menuIsOpen(s_menu)) {
        if (menuHandleInput(s_menu, s_settings, s_eyes, s_screen, s_hw, now)) {
            settingsSave(s_settings);
            syncRuntimeSettings();
        }
    } else if (s_screen == SCREEN_UTILITY) {
        if (utilityHandleInput(s_util, s_settings, s_hw, s_screen, now)) {
            settingsSave(s_settings);
        }
    } else if (s_screen == SCREEN_MAGIC8) {
        oracleHandleInput(s_util, s_hw, s_screen, now);
    } else {
        // --- LIVE EYES MODE ---
        // Double-Tap or Swipe Down -> Round Touch Settings Menu
        if (s_hw.gesture == GESTURE_DOUBLE_TAP || s_hw.gesture == GESTURE_SWIPE_DOWN) {
            menuOpen(s_menu, now);
        }
        // Quick-Flip Utility Mode (Swipe Up or Triple-Tap)
        else if (s_hw.gesture == GESTURE_SWIPE_UP || s_hw.gesture == GESTURE_TRIPLE_TAP) {
            s_screen = SCREEN_UTILITY;
            audioPlay(SFX_CLICK);
        }
        // Single Tap / Pet -> Boop Firefly if present, else Happy reaction + Care joy bump!
        else if (s_hw.gesture == GESTURE_TAP) {
            if (eyeEngineBoopFirefly(s_eyes, now)) {
                s_settings.petJoy = min<uint8_t>(100, s_settings.petJoy + 6);
                audioPlay(SFX_BUDDY_HI);
            } else if (s_eyes.activeEmotion == EMO_SLEEPY || s_eyes.activeEmotion == EMO_PEEK) {
                eyeEngineTriggerEmotion(s_eyes, EMO_SURPRISED, 1400, now);
                audioPlay(SFX_CLICK);
            } else {
                eyeEngineTriggerEmotion(s_eyes, EMO_HAPPY, 3200, now);
                s_settings.petJoy = min<uint8_t>(100, s_settings.petJoy + 3);
                if (s_settings.character == CHAR_PUP)          audioPlay(SFX_BARK);
                else if (s_settings.character == CHAR_GRINCHY) audioPlay(SFX_SMUG);
                else                                           audioPlay(SFX_PET);
            }
        }
        // Swipe Left/Right -> Instant Character Swap
        else if (s_hw.gesture == GESTURE_SWIPE_LEFT || s_hw.gesture == GESTURE_SWIPE_RIGHT) {
            int dir = (s_hw.gesture == GESTURE_SWIPE_LEFT) ? 1 : -1;
            int nextChar = (static_cast<int>(s_settings.character) + dir + CHAR_COUNT) % CHAR_COUNT;
            s_settings.character = static_cast<CharacterId>(nextChar);
            s_settings.colorId = defaultColorForCharacter(s_settings.character);
            settingsSave(s_settings);
            eyeEngineTriggerEmotion(s_eyes, EMO_HAPPY, 1800, now);
            audioPlay(SFX_CLICK);
        }

        // IMU 1: Shake-to-Snowglobe / Dizzy Spiral + Particle Burst
        if (s_hw.shakeTriggered) {
            eyeEngineTriggerEmotion(s_eyes, EMO_DIZZY, 4400, now);
            audioPlay(SFX_DIZZY);
        }
        // IMU 2: Desk-Knock Wake ("Don't Wake Me") while sleeping!
        else if (s_eyes.activeEmotion == EMO_SLEEPY || s_eyes.activeEmotion == EMO_PEEK) {
            if (s_hw.bigBumpTriggered) {
                EmotionId wakeEmo = (s_settings.character == CHAR_GRINCHY) ? EMO_ANGRY : EMO_SURPRISED;
                eyeEngineTriggerEmotion(s_eyes, wakeEmo, 2600, now);
                audioPlay(SFX_CLAP_GASP);
            } else if (s_hw.smallBumpTriggered) {
                eyeEngineTriggerEmotion(s_eyes, EMO_PEEK, 2400, now);
                audioPlay(SFX_KNOCK_PEEK);
            }
        }

        // Offline ES7210 Mic Clap Reactivity
        if (s_settings.micEnabled && audioConsumeClap()) {
            if (s_eyes.activeEmotion == EMO_SLEEPY) {
                eyeEngineTriggerEmotion(s_eyes, EMO_PEEK, 2200, now);
                audioPlay(SFX_KNOCK_PEEK);
            } else if (s_eyes.activeEmotion != EMO_DIZZY) {
                eyeEngineTriggerEmotion(s_eyes, EMO_SURPRISED, 1100, now);
                audioPlay(SFX_CLAP_GASP);
            }
        }

        // ESP-NOW Buddy Synced Greeting
        if (s_buddy.newChirpEvent) {
            eyeEngineTriggerEmotion(s_eyes, EMO_HAPPY, 2600, now);
            audioPlay(SFX_BUDDY_HI);
        }

        // Short PWR button toggles sleep/wake
        if (s_hw.pwrShortPressEvent) {
            if (s_eyes.activeEmotion == EMO_SLEEPY) {
                eyeEngineTriggerEmotion(s_eyes, EMO_IDLE, 0, now);
                audioPlay(SFX_BOOT);
            } else {
                eyeEngineTriggerEmotion(s_eyes, EMO_SLEEPY, 0, now);
                s_eyes.autoSleepDim = true;
            }
        }
    }

    // 3. Step Eye Engine & Brightness
    float groove = s_settings.micEnabled ? audioGetGrooveLevel() : 0.0f;
    eyeEngineUpdate(s_eyes, s_settings, s_hw, groove, now, dtSec);
    applyDisplayBrightness();

    // 4. Render frame to PSRAM canvas & flush atomically via QSPI DMA
    Arduino_GFX *target = (s_canvas != nullptr) ? static_cast<Arduino_GFX *>(s_canvas)
                                                : static_cast<Arduino_GFX *>(s_display);

    if (menuIsOpen(s_menu)) {
        menuRender(target, s_menu, s_settings, s_hw, s_buddy, s_currentFps);
    } else if (s_screen == SCREEN_UTILITY) {
        utilityRender(target, s_util, s_settings, s_hw, s_eyes.animPhase);
    } else if (s_screen == SCREEN_MAGIC8) {
        oracleRender(target, s_util, s_settings, s_eyes.animPhase);
    } else {
        eyeEngineRender(target, s_eyes, s_settings, s_hw, s_buddy.peerDetected);
    }

    if (s_canvas != nullptr) {
        s_canvas->flush();
    }

    // 5. FPS tracker
    s_fpsFrames++;
    if (now - s_fpsWindowMs >= 500) {
        s_currentFps = (s_fpsFrames * 1000.0f) / static_cast<float>(now - s_fpsWindowMs);
        s_fpsFrames = 0;
        s_fpsWindowMs = now;
    }

    uint32_t frameElapsed = millis() - now;
    if (frameElapsed < 16) delay(16 - frameElapsed);
}
