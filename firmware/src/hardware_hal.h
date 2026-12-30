#pragma once
#include <Arduino.h>
#include <stdint.h>

enum TouchGesture : uint8_t {
    GESTURE_NONE       = 0,
    GESTURE_TAP        = 1,
    GESTURE_DOUBLE_TAP = 2,
    GESTURE_TRIPLE_TAP = 3,  // Phase 2: Quick-Flip Utility Mode
    GESTURE_SWIPE_DOWN = 4,
    GESTURE_SWIPE_UP   = 5,
    GESTURE_SWIPE_LEFT = 6,
    GESTURE_SWIPE_RIGHT = 7,
};

struct I2cDeviceStatus {
    uint8_t addr;
    const char *name;
    bool present;
};

struct HardwareState {
    // I2C diagnostic table (all 7 expected chips on SKU 31261)
    I2cDeviceStatus i2cDevices[7];
    uint8_t i2cFoundCount = 0;

    // AXP2101 Power & Battery
    bool     pmuOnline       = false;
    bool     batteryPresent  = false;
    bool     vbusPresent     = false;
    bool     charging        = false;
    int      batteryPercent  = -1;
    uint16_t batteryMv       = 0;
    uint16_t vbusMv          = 0;

    // QMI8658 6-Axis IMU (Accel + Gyro)
    bool  imuOnline          = false;
    float accelX             = 0.0f;
    float accelY             = 0.0f;
    float accelZ             = 1.0f;
    float gyroX              = 0.0f;
    float gyroY              = 0.0f;
    float gyroZ              = 0.0f;
    float gyroMag            = 0.0f;  // deg/s magnitude
    float tiltX              = 0.0f;  // Smoothed -1.0 .. +1.0 for pupil gravity tracking
    float tiltY              = 0.0f;
    float shakeMagnitude     = 0.0f;
    bool  shakeTriggered     = false; // Sustained shake or fast spin
    bool  smallBumpTriggered = false; // Desk knock (gentle bump while sleeping)
    bool  bigBumpTriggered   = false; // Hard bump / slam wake

    // CST9217 Capacitive Touch
    bool         touchOnline = false;
    bool         touchDown   = false;
    int16_t      touchX      = 233;
    int16_t      touchY      = 233;
    TouchGesture gesture     = GESTURE_NONE;
    int16_t      tapX        = 233;
    int16_t      tapY        = 233;

    // TCA9554 PWR button (P4, active-high) & BOOT button (GPIO0, active-low)
    bool pwrPressed          = false;
    bool pwrShortPressEvent  = false;
    bool bootPressed         = false;

    // PCF85063 RTC
    bool    rtcOnline        = false;
    uint8_t rtcHour          = 12;
    uint8_t rtcMinute        = 0;
    uint8_t rtcSecond        = 0;

    // MicroSD (1-bit SDMMC)
    bool     sdMounted       = false;
    uint32_t sdSizeMb        = 0;
};

void halInit(HardwareState &hw);
void halScanI2c(HardwareState &hw);
void halUpdate(HardwareState &hw, uint32_t nowMs);
void halSetRtcTime(HardwareState &hw, uint8_t hour, uint8_t minute);
