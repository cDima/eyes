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

// Touch multi-tap (single / double / triple) & swipe recognizer
static bool     s_wasDown       = false;
static uint32_t s_downMs        = 0;
static int16_t  s_startX        = 0;
static int16_t  s_startY        = 0;
static int16_t  s_lastX         = 0;
static int16_t  s_lastY         = 0;
static uint8_t  s_tapCount      = 0;
static uint32_t s_lastTapMs     = 0;
static int16_t  s_pendingTapX   = 233;
static int16_t  s_pendingTapY   = 233;

// IMU shake, spin & desk-knock state
static uint32_t s_lastPmuPollMs = 0;
static uint32_t s_lastImuPollMs = 0;
static uint32_t s_lastShakeMs   = 0;
static uint32_t s_lastBumpMs    = 0;
static float    s_shakeEnergy   = 0.0f;
static bool     s_prevPwrPressed = false;

static inline uint8_t bcdToDec(uint8_t bcd) {
    return ((bcd >> 4) * 10) + (bcd & 0x0F);
}

static inline uint8_t decToBcd(uint8_t dec) {
    return ((dec / 10) << 4) | (dec % 10);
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
        if (ok) hw.i2cFoundCount++;
    }
}

static bool readTca9554PwrButton() {
    Wire.beginTransmission(I2C_ADDR_TCA9554);
    Wire.write(0x00);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(static_cast<uint8_t>(I2C_ADDR_TCA9554), static_cast<uint8_t>(1)) != 1) return false;
    return ((Wire.read() >> TCA9554_PWR_BIT) & 0x01) != 0;
}

static void pollRtc(HardwareState &hw, uint32_t nowMs) {
    if (!hw.rtcOnline) {
        // Monotonic fallback clock when running without RTC hardware
        uint32_t totalSec = (12UL * 3600UL) + (nowMs / 1000UL);
        hw.rtcHour   = (totalSec / 3600UL) % 24;
        hw.rtcMinute = (totalSec / 60UL) % 60;
        hw.rtcSecond = totalSec % 60;
        return;
    }
    Wire.beginTransmission(I2C_ADDR_PCF85063);
    Wire.write(0x04);
    if (Wire.endTransmission(false) != 0) return;
    if (Wire.requestFrom(static_cast<uint8_t>(I2C_ADDR_PCF85063), static_cast<uint8_t>(3)) != 3) return;
    uint8_t sRaw = Wire.read() & 0x7F;
    uint8_t mRaw = Wire.read() & 0x7F;
    uint8_t hRaw = Wire.read() & 0x3F;
    hw.rtcSecond = min(static_cast<uint8_t>(59), bcdToDec(sRaw));
    hw.rtcMinute = min(static_cast<uint8_t>(59), bcdToDec(mRaw));
    hw.rtcHour   = min(static_cast<uint8_t>(23), bcdToDec(hRaw));
}

void halSetRtcTime(HardwareState &hw, uint8_t hour, uint8_t minute) {
    hour %= 24;
    minute %= 60;
    hw.rtcHour = hour;
    hw.rtcMinute = minute;
    hw.rtcSecond = 0;
    if (!hw.rtcOnline) return;
    Wire.beginTransmission(I2C_ADDR_PCF85063);
    Wire.write(0x04); // Seconds register
    Wire.write(0x00); // Reset seconds
    Wire.write(decToBcd(minute));
    Wire.write(decToBcd(hour));
    Wire.endTransmission();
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
    hw.shakeTriggered     = false;
    hw.smallBumpTriggered = false;
    hw.bigBumpTriggered   = false;
    if (!hw.imuOnline) return;

    float ax = 0.0f, ay = 0.0f, az = 1.0f;
    bool gotAcc = s_imu.getAccelerometer(ax, ay, az);
    float gx = 0.0f, gy = 0.0f, gz = 0.0f;
    bool gotGyr = s_imu.getGyroscope(gx, gy, gz);

    if (gotGyr) {
        hw.gyroX   = gx;
        hw.gyroY   = gy;
        hw.gyroZ   = gz;
        hw.gyroMag = sqrtf(gx * gx + gy * gy + gz * gz);
    }

    if (gotAcc) {
        hw.accelX = ax;
        hw.accelY = ay;
        hw.accelZ = az;

        // Smooth gravity vector for natural pupil tilt tracking (also works on Rocker Base!)
        float targetX = constrain(ax * 1.25f, -1.0f, 1.0f);
        float targetY = constrain(ay * 1.25f, -1.0f, 1.0f);
        hw.tiltX += (targetX - hw.tiltX) * 0.24f;
        hw.tiltY += (targetY - hw.tiltY) * 0.24f;

        float mag = sqrtf(ax * ax + ay * ay + az * az);
        float deltaG = fabsf(mag - 1.0f);
        hw.shakeMagnitude = hw.shakeMagnitude * 0.72f + deltaG * 0.28f;

        // Sustained shake or rapid spin triggers Shake-to-Snowglobe / Dizzy / 8-Ball Roll
        if (deltaG > 0.75f || hw.gyroMag > 240.0f) {
            s_shakeEnergy += deltaG * 0.65f + (hw.gyroMag / 450.0f);
        } else {
            s_shakeEnergy *= 0.80f;
        }

        if ((deltaG > 1.30f || s_shakeEnergy > 2.1f || hw.gyroMag > 310.0f) &&
            (nowMs - s_lastShakeMs) > 2000) {
            hw.shakeTriggered = true;
            s_shakeEnergy = 0.0f;
            s_lastShakeMs = nowMs;
            s_lastBumpMs  = nowMs;
        }
        // Desk-knock bump detection (small vs big bump with 900ms debounce)
        else if ((nowMs - s_lastBumpMs) > 900 && (nowMs - s_lastShakeMs) > 1200) {
            if (deltaG >= 0.72f) {
                hw.bigBumpTriggered = true;
                s_lastBumpMs = nowMs;
            } else if (deltaG >= 0.22f) {
                hw.smallBumpTriggered = true;
                s_lastBumpMs = nowMs;
            }
        }
    }
}

static void pollTouch(HardwareState &hw, uint32_t nowMs) {
    hw.gesture = GESTURE_NONE;

    // Emit deferred single or double tap once multi-tap window (280ms) expires
    if (s_tapCount > 0 && (nowMs - s_lastTapMs) > 280) {
        hw.gesture = (s_tapCount >= 2) ? GESTURE_DOUBLE_TAP : GESTURE_TAP;
        hw.tapX = s_pendingTapX;
        hw.tapY = s_pendingTapY;
        s_tapCount = 0;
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
                s_tapCount = 0;
                if (ady >= adx) {
                    hw.gesture = (dy > 0) ? GESTURE_SWIPE_DOWN : GESTURE_SWIPE_UP;
                } else {
                    hw.gesture = (dx > 0) ? GESTURE_SWIPE_RIGHT : GESTURE_SWIPE_LEFT;
                }
                hw.tapX = s_lastX;
                hw.tapY = s_lastY;
            } else if (dur < 360 && adx < 34 && ady < 34) {
                s_tapCount++;
                s_lastTapMs = nowMs;
                s_pendingTapX = s_lastX;
                s_pendingTapY = s_lastY;
                if (s_tapCount >= 3) {
                    s_tapCount = 0;
                    hw.gesture = GESTURE_TRIPLE_TAP;
                    hw.tapX = s_lastX;
                    hw.tapY = s_lastY;
                }
            }
        }
    }
}

void halInit(HardwareState &hw) {
    initI2cTable(hw);

    pinMode(BOOT_BTN_PIN, INPUT_PULLUP);
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN, I2C_FREQ_HZ);

    halScanI2c(hw);

    // AXP2101 PMIC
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

    // QMI8658 6-Axis IMU (Accel + Gyro!)
    hw.imuOnline = s_imu.begin(Wire, I2C_ADDR_QMI8658, I2C_SDA_PIN, I2C_SCL_PIN);
    if (hw.imuOnline) {
        s_imu.configAccelerometer(
            SensorQMI8658::ACC_RANGE_4G,
            SensorQMI8658::ACC_ODR_125Hz,
            SensorQMI8658::LPF_MODE_0
        );
        s_imu.configGyroscope(
            SensorQMI8658::GYR_RANGE_512DPS,
            SensorQMI8658::GYR_ODR_112_1Hz,
            SensorQMI8658::LPF_MODE_0
        );
        s_imu.enableAccelerometer();
        s_imu.enableGyroscope();
    }

    // CST9217 Capacitive Touch
    s_touch.setPins(TP_RST_PIN, TP_INT_PIN);
    hw.touchOnline = s_touch.begin(Wire, I2C_ADDR_CST9217, I2C_SDA_PIN, I2C_SCL_PIN);
    if (hw.touchOnline) {
        s_touch.setMaxCoordinates(LCD_WIDTH, LCD_HEIGHT);
        s_touch.setMirrorXY(true, true);
    }

    // PCF85063 RTC
    hw.rtcOnline = hw.i2cDevices[4].present;
    pollRtc(hw, millis());

    // MicroSD (1-bit SDMMC: CMD=1, CLK=2, D0=3; GPIO41 is D3/CS, NOT card detect)
    SD_MMC.setPins(SD_CLK_PIN, SD_CMD_PIN, SD_D0_PIN);
    if (SD_MMC.begin("/sdcard", true, false, SDMMC_FREQ_DEFAULT, 5)) {
        if (SD_MMC.cardType() != CARD_NONE) {
            hw.sdMounted = true;
            hw.sdSizeMb = static_cast<uint32_t>(SD_MMC.cardSize() / (1024ULL * 1024ULL));
        } else {
            SD_MMC.end();
        }
    }

    halScanI2c(hw);
}

void halUpdate(HardwareState &hw, uint32_t nowMs) {
    pollTouch(hw, nowMs);

    if (nowMs - s_lastImuPollMs >= 20) {
        s_lastImuPollMs = nowMs;
        pollImu(hw, nowMs);
    }

    hw.pwrShortPressEvent = false;
    if (nowMs - s_lastPmuPollMs >= 250) {
        s_lastPmuPollMs = nowMs;
        pollPmu(hw);
        pollRtc(hw, nowMs);
        bool pwrNow = hw.i2cDevices[1].present ? readTca9554PwrButton() : false;
        if (!pwrNow && s_prevPwrPressed) {
            hw.pwrShortPressEvent = true;
        }
        s_prevPwrPressed = pwrNow;
        hw.pwrPressed = pwrNow;
        hw.bootPressed = (digitalRead(BOOT_BTN_PIN) == LOW);
    }
}
