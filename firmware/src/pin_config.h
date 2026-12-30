#pragma once
/**
 * Verified Hardware Pinout & Bus Assignments
 * Board: Waveshare ESP32-S3-Touch-AMOLED-1.75 (Bare Board, SKU 31261)
 *
 * DO NOT MODIFY unless targeting a different hardware revision.
 */

// ---------------------------------------------------------------------------
// Display: 1.75" Round AMOLED 466x466, CO5300 over QSPI
// ---------------------------------------------------------------------------
#define LCD_WIDTH        466
#define LCD_HEIGHT       466
#define LCD_COL_OFFSET1  6     // Mandatory 6px shift for Waveshare 1.75" CO5300
#define LCD_ROW_OFFSET1  0
#define LCD_COL_OFFSET2  0
#define LCD_ROW_OFFSET2  0

#define LCD_SDIO0        4
#define LCD_SDIO1        5
#define LCD_SDIO2        6
#define LCD_SDIO3        7
#define LCD_SCLK         38
#define LCD_CS           12
#define LCD_TE           13
#define LCD_RESET        39

// ---------------------------------------------------------------------------
// Shared I2C Bus (400 kHz Fast Mode)
// ---------------------------------------------------------------------------
#define I2C_SDA_PIN      15
#define I2C_SCL_PIN      14
#define I2C_FREQ_HZ      400000

// Verified 7-bit I2C Device Addresses
#define I2C_ADDR_ES8311    0x18  // Audio Codec (DAC Playback)
#define I2C_ADDR_TCA9554   0x20  // 8-bit I/O Expander (PWR button on P4)
#define I2C_ADDR_AXP2101   0x34  // PMIC & 803040 LiPo Charger
#define I2C_ADDR_ES7210    0x40  // Dual-Mic + Echo Ref Audio ADC
#define I2C_ADDR_PCF85063  0x51  // Real-Time Clock
#define I2C_ADDR_CST9217   0x5A  // Capacitive Touch Controller
#define I2C_ADDR_QMI8658   0x6B  // 6-Axis IMU (Accel + Gyro)

// ---------------------------------------------------------------------------
// Capacitive Touch (CST9217)
// ---------------------------------------------------------------------------
#define TP_INT_PIN       11
#define TP_RST_PIN       40

// ---------------------------------------------------------------------------
// Audio I2S Bus (ES8311 Playback + ES7210 Capture) & NS4150B Amp
// ---------------------------------------------------------------------------
#define I2S_MCLK_PIN     42
#define I2S_BCLK_PIN     9
#define I2S_WS_PIN       45
#define I2S_DOUT_PIN     8     // ESP32 -> ES8311 DAC
#define I2S_DIN_PIN      10    // ES7210 ADC -> ESP32
#define AUDIO_PA_PIN     46    // NS4150B Class-D amp enable (Active High, strapping pin)

// ---------------------------------------------------------------------------
// IMU, Buttons & Expander
// ---------------------------------------------------------------------------
#define IMU_INT2_PIN     21    // QMI8658 INT2 (INT1 via TCA9554)
#define BOOT_BTN_PIN     0     // Active-Low BOOT switch
#define TCA9554_PWR_BIT  4     // Conditioned PWR button on P4 (Active-High)

// ---------------------------------------------------------------------------
// MicroSD (TF) Slot — 1-bit SDMMC
// NOTE: GPIO41 is wired to D3/CS, NOT card-detect!
// ---------------------------------------------------------------------------
#define SD_CMD_PIN       1
#define SD_CLK_PIN       2
#define SD_D0_PIN        3
#define SD_D3_CS_PIN     41

// ---------------------------------------------------------------------------
// Native USB & Expansion Header (3.3V Logic Only)
// ---------------------------------------------------------------------------
#define USB_DN_PIN       19
#define USB_DP_PIN       20
#define EXP_UART_TX_PIN  43
#define EXP_UART_RX_PIN  44
#define EXP_GPIO16       16
#define EXP_GPIO17       17
#define EXP_GPIO18       18
