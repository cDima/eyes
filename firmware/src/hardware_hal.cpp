#include "hardware_hal.h"
#include "pin_config.h"

#include <Wire.h>
#include <SD_MMC.h>
#include <math.h>

#include "XPowersLib.h"
#include "SensorQMI8658.hpp"
#include "TouchDrvCSTXXX.hpp"

static XPowersAXP2101 s_pmu;
static SensorQMI8658  s_imu;
static TouchDrvCST92xx s_touch;

// Touch gesture recognizer state
static bool     s_wasDown         = false;
static uint32_t s_downMs          = 0;
static int16_t  s_startX          = 0;
static int16_t  s_startY          = 0;
static int16_t  s_lastX           = 0;
static int16_t  s_lastY           = 0;
static uint32_t s_lastTapMs       = 0;
static bool     s_pendingSingleTap = false;
static int16_t  s_pendingTapX     = 233;
static int16_t  s_pendingTapY     = 233;

// Shake & polling timers
static uint32_t s_lastPmuPollMs   = 0;
static uint32_t s_lastImuPollMs   = 0;
static uint32_t s_lastShakeMs     = 0;
static bool     s_prevPwrPressed  = false;

static inline uint8_t bcdToDec(uint8_t bcd) {
    return ((bcd >> 4) * 10) + (bcd & 0x0F);
}

static void initI2cTable(HardwareState &hw) {
    const I2cDeviceStatus defaults[7] = {
        { I2C_ADDR_ES8311,   "ES8311 DAC",  false },
        { I2C_ADDR_TCA9554,  "TCA9554 IO",  false },
        { I2C_ADDR_AXP2101,  "AXP2101 PMU", false },
        { I2C_ADDR_ES7210,   "ES7210 ADC",  false },
        { I2C_ADDR_PCF85063, "PCF85063 RTC",false },
        { I2C_ADDR_CST9217,  "CST9217 TP",  false },
        { I2C_ADDR_QMI8658,  "QMI8658 IMU", false },
    };
    for (int i = 0; i < 7; ++i) {
        hw.i2cDevices[i] = defaults[i];
    }
}

void halScanI2c(HardwareState &hw) {
    hw.i2cFoundCount = 0;
    for (int i = 0; i < 7; ++i) {
        Wire.beginTransmission(hw.i2cDevices[i].addr);
        bool ok = (Wire.endTransmission() == 0);
        hw.i2cDevices[i].present = ok;
        if (ok) {
            hw.i2cFoundCount++;
        }
    }
}

static bool readTca9554PwrButton() {
    Wire.beginTransmission(I2C_ADDR_TCA9554);
    Wire.write(0x00); // Input Port register
    if (Wire.endTransmission(false) != 0) {
        return false;
    }
    if (Wire.requestFrom(static_cast<uint8_t>(I2C_ADDR_TCA9554), static_cast<uint8_t>(1)) != 1) {
        return false;
    }
    uint8_t val = Wire.read();
    return ((val >> TCA9554_PWR_BIT) & 0x01) != 0;
}

static void pollRtc(HardwareState &hw) {
    if (!hw.rtcOnline) return;
    Wire.beginTransmission(I2C_ADDR_PCF85063);
    Wire.write(0x04); // Seconds register
    if (Wire.endTransmission(false) != 0) return;
    if (Wire.requestFrom(static_cast<uint8_t>(I2C_ADDR_PCF85063), static_cast<uint8_t>(3)) != 3) return;
    uint8_t sec = Wire.read() & 0x7F;
    uint8_t min = Wire.read() & 0x7F;
    uint8_t hr  = Wire.read() & 0x3F;
    hw.rtcSecond = bcdToDec(sec);
    hw.rtcMinute = bcdToDec(min);
    hw.rtcHour   = bcdToDec(hr);
}

static void pollPmu(HardwareState &hw) {
    if (!hw.pmuOnline) return;
    hw.batteryPresent = s_pmu.isBatteryConnect();
    hw.vbusPresent    = s_pmu.isVbusIn();
    hw.charging       = s_pmu.isCharging();
    hw.batteryMv      = s_pmu.getBattVoltage();
    hw.vbusMv         = s_pmu.getVbusVoltage();
    hw.batteryPercent = hw.batteryPresent ? s_pmu.getBatteryPercent() : -1;
}

static void pollImu(HardwareState &hw, uint32_t nowMs) {
    hw.shakeTriggered = false;
    if (!hw.imuOnline) return;

    float ax = 0.0f, ay = 0.0f, az = 1.0f;
    if (s_imu.getAccelerometer(ax, ay, az)) {
        hw.accelX = ax;
        hw.accelY = ay;
        hw.accelZ = az;

        // Smooth tilt vector for natural gravity-tracking eye pupils
        float targetX = constrain(ax * 1.15f, -1.0f, 1.0f);
        float targetY = constrain(ay * 1.15f, -1.0f, 1.0f);
        hw.tiltX += (targetX - hw.tiltX) * 0.22f;
        hw.tiltY += (targetY - hw.tiltY) * 0.22f;

        // Shake detection: deviation from 1.0 G gravity vector
        float mag = sqrtf(ax * ax + ay * ay + az * az);
        float deltaG = fabsf(mag - 1.0f);
        hw.shakeMagnitude = hw.shakeMagnitude * 0.72f + deltaG * 0.28f;

        if (deltaG > 1.35f && (nowMs - s_lastShakeMs) > 2200) {
            hw.shakeTriggered = true;
            s_lastShakeMs = nowMs;
        }
    }
}

static void pollTouch(HardwareState &hw, uint32_t nowMs) {
    hw.gesture = GESTURE_NONE;

    // Emit deferred single-tap once double-tap window expires
    if (s_pendingSingleTap && (nowMs - s_lastTapMs) > 310) {
        s_pendingSingleTap = false;
        hw.gesture = GESTURE_TAP;
        hw.tapX = s_pendingTapX;
        hw.tapY = s_pendingTapY;
    }

    if (!hw.touchOnline) return;

    int16_t tx[2] = { 0, 0 };
    int16_t ty[2] = { 0, 0 };
    uint8_t count = s_touch.getPoint(tx, ty, 1);

    if (count > 0) {
        int16_t cx = constrain(tx[0], 0, LCD_WIDTH - 1);
        int16_t cy = constrain(ty[0], 0, LCD_HEIGHT - 1);
        hw.touchDown = true;
        hw.touchX = cx;
        hw.touchY = cy;

        if (!s_wasDown) {
            s_wasDown = true;
            s_downMs  = nowMs;
            s_startX  = cx;
            s_startY  = cy;
        }
        s_lastX = cx;
        s_lastY = cy;
    } else {
        hw.touchDown = false;
        if (s_wasDown) {
            s_wasDown = false;
            uint32_t dur = nowMs - s_downMs;
            int16_t dx = s_lastX - s_startX;
            int16_t dy = s_lastY - s_startY;
            int16_t adx = abs(dx);
            int16_t ady = abs(dy);

            if (dur < 550 && (adx > 58 || ady > 58)) {
                s_pendingSingleTap = false;
                if (ady >= adx) {
                    hw.gesture = (dy > 0) ? GESTURE_SWIPE_DOWN : GESTURE_SWIPE_UP;
                } else {
                    hw.gesture = (dx > 0) ? GESTURE_SWIPE_RIGHT : GESTURE_SWIPE_LEFT;
                }
                hw.tapX = s_lastX;
                hw.tapY = s_lastY;
            } else if (dur < 380 && adx < 32 && ady < 32) {
                if (s_pendingSingleTap && (nowMs - s_lastTapMs) <= 310) {
                    s_pendingSingleTap = false;
                    hw.gesture = GESTURE_DOUBLE_TAP;
                    hw.tapX = s_lastX;
                    hw.tapY = s_lastY;
                } else {
                    s_pendingSingleTap = true;
                    s_lastTapMs = nowMs;
                    s_pendingTapX = s_lastX;
                    s_pendingTapY = s_lastY;
                }
            }
        }
    }
}

void halInit(HardwareState &hw) {
    initI2cTable(hw);

    pinMode(BOOT_BTN_PIN, INPUT_PULLUP);
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN, I2C_FREQ_HZ);

    // 1. Scan all 7 onboard I2C chips first
    halScanI2c(hw);

    // 2. AXP2101 PMIC — preserve factory OTP rails, set safe 500mA/4.2V 803040 LiPo charge
    hw.pmuOnline = s_pmu.begin(Wire, AXP2101_SLAVE_ADDRESS, I2C_SDA_PIN, I2C_SCL_PIN);
    if (hw.pmuOnline) {
        s_pmu.setChargeTargetVoltage(XPOWERS_AXP2101_CHG_VOL_4V2);
        s_pmu.setChargerConstantCurr(XPOWERS_AXP2101_CHG_CUR_500MA);
        s_pmu.enableTemperatureMeasure();
        s_pmu.enableBattDetection();
        s_pmu.enableVbusVoltageMeasure();
        s_pmu.enableBattVoltageMeasure();
        s_pmu.enableSystemVoltageMeasure();
        s_pmu.disableIRQ(XPOWERS_AXP2101_ALL_IRQ);
        s_pmu.clearIrqStatus();
        pollPmu(hw);
    }

    // 3. QMI8658 6-axis IMU
    hw.imuOnline = s_imu.begin(Wire, I2C_ADDR_QMI8658, I2C_SDA_PIN, I2C_SCL_PIN);
    if (hw.imuOnline) {
        s_imu.configAccelerometer(
            SensorQMI8658::ACC_RANGE_4G,
            SensorQMI8658::ACC_ODR_125Hz,
            SensorQMI8658::LPF_MODE_0
        );
        s_imu.enableAccelerometer();
    }

    // 4. CST9217 Capacitive Touch (180-deg mirrored relative to AMOLED on SKU 31261!)
    s_touch.setPins(TP_RST_PIN, TP_INT_PIN);
    hw.touchOnline = s_touch.begin(Wire, I2C_ADDR_CST9217, I2C_SDA_PIN, I2C_SCL_PIN);
    if (hw.touchOnline) {
        s_touch.setMaxCoordinates(LCD_WIDTH, LCD_HEIGHT);
        s_touch.setMirrorXY(true, true);
    }

    // 5. PCF85063 RTC presence check
    hw.rtcOnline = hw.i2cDevices[4].present;
    if (hw.rtcOnline) {
        pollRtc(hw);
    }

    // 6. MicroSD (1-bit SDMMC: CMD=1, CLK=2, D0=3 — NEVER use GPIO41 as card detect!)
    SD_MMC.setPins(SD_CLK_PIN, SD_CMD_PIN, SD_D0_PIN);
    if (SD_MMC.begin("/sdcard", true, false, SDMMC_FREQ_DEFAULT, 5)) {
        if (SD_MMC.cardType() != CARD_NONE) {
            hw.sdMounted = true;
            hw.sdSizeMb = static_cast<uint32_t>(SD_MMC.cardSize() / (1024ULL * 1024ULL));
        } else {
            SD_MMC.end();
        }
    }

    // Rescan after resets/init to ensure fresh status
    halScanI2c(hw);
}

void halUpdate(HardwareState &hw, uint32_t nowMs) {
    // Poll touch every frame (~60Hz)
    pollTouch(hw, nowMs);

    // Poll IMU at ~50Hz
    if (nowMs - s_lastImuPollMs >= 20) {
        s_lastImuPollMs = nowMs;
        pollImu(hw, nowMs);
    }

    // Poll PMIC, RTC, and TCA9554 PWR button at ~4Hz
    hw.pwrShortPressEvent = false;
    if (nowMs - s_lastPmuPollMs >= 250) {
        s_lastPmuPollMs = nowMs;
        pollPmu(hw);
        pollRtc(hw);
        bool pwrNow = hw.i2cDevices[1].present ? readTca9554PwrButton() : false;
        if (!pwrNow && s_prevPwrPressed) {
            hw.pwrShortPressEvent = true;
        }
        s_prevPwrPressed = pwrNow;
        hw.pwrPressed = pwrNow;
        hw.bootPressed = (digitalRead(BOOT_BTN_PIN) == LOW);
    }
}
