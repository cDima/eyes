/**
 * EYES — Open-Source Interactive Desk Companion Firmware
 * Hardware: Waveshare ESP32-S3-Touch-AMOLED-1.75 (Bare Board, SKU 31261)
 *
 * Features:
 *   - 60 FPS flicker-free PSRAM double-buffered 466x466 round CO5300 AMOLED engine
 *   - 3 Expressive Characters: Grinchy (default v1), Scruffy Pup, Orbit Bot
 *   - Full Emotions Engine: idle saccades, natural blinks, tap/pet happy reaction,
 *     QMI8658 IMU gravity pupil tracking & shake-to-dizzy spirals, auto-dim sleepy mode
 *   - Round-UI Touch Settings Menu (Double-Tap or Swipe Down) + NVS Persistence
 *   - Synthesized Retro Audio via ES8311 + NS4150B (GPIO46) + optional SD WAV playback
 *   - 5-Second On-Device Hardware Debug & 7-Chip I2C Bus Scanner
 *   - 100% Offline-First (zero Wi-Fi or cloud dependencies)
 */

#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <esp_heap_caps.h>

#include "pin_config.h"
#include "settings.h"
#include "hardware_hal.h"
#include "audio_synth.h"
#include "eye_engine.h"
#include "menu_ui.h"

// ---------------------------------------------------------------------------
// Display Pipeline: CO5300 QSPI + Full 466x466 PSRAM Offscreen Canvas
// ---------------------------------------------------------------------------
static Arduino_DataBus *s_bus = new Arduino_ESP32QSPI(
    LCD_CS, LCD_SCLK, LCD_SDIO0, LCD_SDIO1, LCD_SDIO2, LCD_SDIO3
);

static Arduino_CO5300 *s_display = new Arduino_CO5300(
    s_bus,
    LCD_RESET,
    0,               // rotation
    LCD_WIDTH,
    LCD_HEIGHT,
    LCD_COL_OFFSET1, // Mandatory 6px shift on Waveshare 1.75" CO5300
    LCD_ROW_OFFSET1,
    LCD_COL_OFFSET2,
    LCD_ROW_OFFSET2
);

static Arduino_Canvas *s_canvas = nullptr;

// ---------------------------------------------------------------------------
// Application State
// ---------------------------------------------------------------------------
static AppSettings    s_settings;
static HardwareState  s_hw;
static EyeEngineState s_eyes;
static MenuState      s_menu;

static uint32_t s_lastFrameMs   = 0;
static uint32_t s_fpsFrames     = 0;
static uint32_t s_fpsWindowMs   = 0;
static float    s_currentFps    = 60.0f;
static uint8_t  s_appliedBright = 255;

static void applyDisplayBrightness(bool force = false) {
    bool dim = s_eyes.autoSleepDim && !menuIsOpen(s_menu);
    uint8_t target = brightnessModeToHwLevel(s_settings.brightnessMode, dim);
    if (force || target != s_appliedBright) {
        s_display->setBrightness(target);
        s_appliedBright = target;
    }
}

static void handleSerialDebugCommands() {
    if (!Serial.available()) return;
    char cmd = static_cast<char>(Serial.read());
    uint32_t now = millis();
    switch (cmd) {
        case '1': s_settings.character = CHAR_GRINCHY; s_settings.colorId = COLOR_YELLOW_GREEN; settingsSave(s_settings); break;
        case '2': s_settings.character = CHAR_PUP;     s_settings.colorId = COLOR_WARM_AMBER;   settingsSave(s_settings); break;
        case '3': s_settings.character = CHAR_ORBIT;   s_settings.colorId = COLOR_ICE_CYAN;     settingsSave(s_settings); break;
        case 'h': eyeEngineTriggerEmotion(s_eyes, EMO_HAPPY, 3500, now); audioPlay(SFX_PET); break;
        case 'd': eyeEngineTriggerEmotion(s_eyes, EMO_DIZZY, 4000, now); audioPlay(SFX_DIZZY); break;
        case 'm': menuIsOpen(s_menu) ? menuClose(s_menu) : menuOpen(s_menu, now); break;
        case 'i':
            halScanI2c(s_hw);
            Serial.printf("[EYES] I2C found %u/7 | Batt: %d%% (%umV) | SD: %s | FPS: %.1f\n",
                          s_hw.i2cFoundCount, s_hw.batteryPercent, s_hw.batteryMv,
                          s_hw.sdMounted ? "OK" : "NONE", s_currentFps);
            break;
        default:
            break;
    }
}

void setup() {
    Serial.begin(115200);
    delay(250);
    Serial.println("\n==========================================");
    Serial.println(" EYES Desk Companion v1.0 (SKU 31261)");
    Serial.println(" 100% Offline | 466x466 CO5300 AMOLED");
    Serial.println("==========================================");

    // 1. Load persistent user preferences from NVS
    settingsLoad(s_settings);

    // 2. Bring up all onboard I2C, PMIC, IMU, Touch, RTC, and 1-bit SDMMC peripherals
    halInit(s_hw);
    Serial.printf("[HAL] I2C devices online: %u/7 | PSRAM free: %u KB\n",
                  s_hw.i2cFoundCount,
                  static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024));

    // 3. Initialize CO5300 QSPI AMOLED + 466x466 PSRAM Canvas framebuffer
    if (!s_display->begin()) {
        Serial.println("[LCD] CO5300 begin() failed!");
    }
    s_display->fillScreen(RGB565_BLACK);

    s_canvas = new Arduino_Canvas(LCD_WIDTH, LCD_HEIGHT, s_display);
    if (!s_canvas->begin(GFX_SKIP_OUTPUT_BEGIN)) {
        Serial.println("[LCD] PSRAM Canvas allocation failed — falling back to direct output");
    }

    // 4. Initialize Audio Synth (ES8311 + I2S + GPIO46 NS4150B)
    audioInit(s_settings.soundEnabled, s_settings.volume, s_hw.sdMounted);

    // 5. Initialize Eye Animation Engine & apply OLED brightness
    uint32_t now = millis();
    eyeEngineInit(s_eyes, now);
    applyDisplayBrightness(true);

    // Welcome chime & quick happy blink on boot
    audioPlay(SFX_BOOT);
    s_lastFrameMs = now;
    s_fpsWindowMs = now;
}

void loop() {
    const uint32_t now = millis();
    float dtSec = (now - s_lastFrameMs) / 1000.0f;
    if (dtSec > 0.1f) dtSec = 0.016f;
    s_lastFrameMs = now;

    // 1. Poll sensors, touch gestures, IMU tilt/shake, and PMIC
    halUpdate(s_hw, now);
    handleSerialDebugCommands();

    // 2. Route Input: Settings Menu vs Live Eyes Mode
    if (menuIsOpen(s_menu)) {
        if (menuHandleInput(s_menu, s_settings, s_eyes, s_hw, now)) {
            settingsSave(s_settings);
            audioSetConfig(s_settings.soundEnabled, s_settings.volume);
            applyDisplayBrightness();
        }
    } else {
        // Double-tap or Swipe Down opens the Round Touch Settings Menu
        if (s_hw.gesture == GESTURE_DOUBLE_TAP || s_hw.gesture == GESTURE_SWIPE_DOWN) {
            menuOpen(s_menu, now);
        }
        // Single Tap / Pet triggers joyful reaction + character-themed chirp
        else if (s_hw.gesture == GESTURE_TAP) {
            if (s_eyes.activeEmotion == EMO_SLEEPY) {
                eyeEngineTriggerEmotion(s_eyes, EMO_SURPRISED, 1400, now);
                audioPlay(SFX_CLICK);
            } else {
                eyeEngineTriggerEmotion(s_eyes, EMO_HAPPY, 3200, now);
                if (s_settings.character == CHAR_PUP)          audioPlay(SFX_BARK);
                else if (s_settings.character == CHAR_GRINCHY) audioPlay(SFX_SMUG);
                else                                           audioPlay(SFX_PET);
            }
        }
        // Left/Right swipe cycles characters quickly without even opening the menu!
        else if (s_hw.gesture == GESTURE_SWIPE_LEFT || s_hw.gesture == GESTURE_SWIPE_RIGHT) {
            int dir = (s_hw.gesture == GESTURE_SWIPE_LEFT) ? 1 : -1;
            int nextChar = (static_cast<int>(s_settings.character) + dir + CHAR_COUNT) % CHAR_COUNT;
            s_settings.character = static_cast<CharacterId>(nextChar);
            s_settings.colorId = defaultColorForCharacter(s_settings.character);
            settingsSave(s_settings);
            eyeEngineTriggerEmotion(s_eyes, EMO_HAPPY, 1800, now);
            audioPlay(SFX_CLICK);
        }

        // QMI8658 Shake -> Dizzy spiral eyes + groan!
        if (s_hw.shakeTriggered) {
            eyeEngineTriggerEmotion(s_eyes, EMO_DIZZY, 4200, now);
            audioPlay(SFX_DIZZY);
        }

        // Short PWR button toggles sleepy night-dim mode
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

    // 3. Step animation physics & update auto-dim OLED brightness
    eyeEngineUpdate(s_eyes, s_settings, s_hw, now, dtSec);
    applyDisplayBrightness();

    // 4. Render frame to offscreen PSRAM canvas, then flush atomically via QSPI DMA
    Arduino_GFX *target = (s_canvas != nullptr) ? static_cast<Arduino_GFX *>(s_canvas)
                                                : static_cast<Arduino_GFX *>(s_display);

    if (menuIsOpen(s_menu)) {
        menuRender(target, s_menu, s_settings, s_hw, s_currentFps);
    } else {
        eyeEngineRender(target, s_eyes, s_settings, s_hw);
    }

    if (s_canvas != nullptr) {
        s_canvas->flush();
    }

    // 5. Measure live FPS (updated every 500ms)
    s_fpsFrames++;
    if (now - s_fpsWindowMs >= 500) {
        s_currentFps = (s_fpsFrames * 1000.0f) / static_cast<float>(now - s_fpsWindowMs);
        s_fpsFrames = 0;
        s_fpsWindowMs = now;
    }

    // Pace gently to ~60 FPS max (prevents watchdog starvation, saves LiPo battery)
    uint32_t frameElapsed = millis() - now;
    if (frameElapsed < 16) {
        delay(16 - frameElapsed);
    }
}
