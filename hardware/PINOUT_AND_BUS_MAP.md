# Hardware Pinout & Bus Map — Waveshare ESP32-S3-Touch-AMOLED-1.75 (SKU 31261)

This document is the single source of truth for all GPIO, bus, and peripheral assignments on the **bare Waveshare ESP32-S3-Touch-AMOLED-1.75 (SKU 31261)**. Every firmware driver in [`/firmware/src/pin_config.h`](../firmware/src/pin_config.h) matches these exact verified assignments.

---

## 1. Core Compute & Memory

| Parameter | Specification |
|---|---|
| **MCU** | ESP32-S3R8 (Dual-core Xtensa LX7 @ 240 MHz) |
| **Flash** | 16 MB QIO SPI Flash (`16MB` partition table) |
| **PSRAM** | 8 MB Octal (OPI) PSRAM (`BOARD_HAS_PSRAM`, `opi`) |
| **Wireless** | 2.4 GHz Wi-Fi (802.11 b/g/n) & Bluetooth 5 LE *(disabled by default for 100% offline battery life)* |
| **USB Interface** | Native USB-OTG (`D- = GPIO19`, `D+ = GPIO20`), USB-C receptacle |

---

## 2. Shared I2C Bus (`Wire`)

| Signal | GPIO | Notes |
|---|---|---|
| **I2C SDA** | `GPIO15` | 400 kHz Fast Mode supported |
| **I2C SCL** | `GPIO14` | Shared across all 7 onboard I2C peripherals |

### Verified I2C Address Map (7-bit)

| 7-bit Addr | Device | Function | Driver / Firmware Use |
|---|---|---|---|
| `0x18` | **ES8311** | Low-power Mono Audio Codec / DAC | Synthesized chimes, chirps & SD WAV playback |
| `0x20` | **TCA9554** | 8-bit I2C I/O Expander | Conditioned `PWR` button on `P4` (active-high) & IMU `INT1` |
| `0x34` | **AXP2101** | PMIC & LiPo Charger | Live battery %, mV, VBUS detect, 500 mA charge management |
| `0x40` | **ES7210** | 4-ch Audio ADC | Dual digital microphones + speaker echo reference |
| `0x51` | **PCF85063** | Real-Time Clock (RTC) | Timekeeping & night-mode dimming schedule |
| `0x5A` | **CST9217** | Capacitive Touch Controller | 16-bit register protocol (`0xD000`, ACK `0xAB`), `mirrorXY(true, true)` |
| `0x6B` | **QMI8658** | 6-Axis IMU (Accel + Gyro) | Gravity pupil tracking, shake-to-dizzy detection, tap wake |

> **Bring-up Tip:** Open the on-device **Debug Overlay** (double-tap screen → `Debug`) to run a live I2C bus scan. All 7 addresses above should appear immediately in green on a healthy board.

---

## 3. Display — 1.75" Round QSPI AMOLED (CO5300)

| Signal | GPIO | Notes |
|---|---|---|
| **QSPI D0** | `GPIO4` | Quad-SPI Data 0 |
| **QSPI D1** | `GPIO5` | Quad-SPI Data 1 |
| **QSPI D2** | `GPIO6` | Quad-SPI Data 2 |
| **QSPI D3** | `GPIO7` | Quad-SPI Data 3 |
| **QSPI CLK** | `GPIO38` | QSPI Clock (up to 80 MHz) |
| **CS** | `GPIO12` | Chip Select (active-low) |
| **TE** | `GPIO13` | Tearing Effect sync input |
| **RST** | `GPIO39` | Hardware Reset (active-low) |

### Critical Panel Configuration Notes
- **Resolution:** `466 × 466` px round active display (`Ø43.76 mm` visible aperture).
- **Column Offset:** **`col_offset1 = 6`** is mandatory in `Arduino_CO5300` (`col_offset2 = 0`, `row_offset1 = 0`, `row_offset2 = 0`). Omitting `col_offset1 = 6` shifts the framebuffer by 6 pixels and produces a vertical edge artifact.
- **Coordinate Alignment:** CO5300 partial window updates require even start coordinates (`x1, y1`) and odd end coordinates (`x2, y2`). Full-screen `466 × 466` PSRAM framebuffer flushes `(0,0)→(465,465)` naturally satisfy this alignment and eliminate tearing.
- **Brightness Control:** Hardware OLED dimming via CO5300 command `0x51` (`gfx->setBrightness(0..255)`). Pure black (`#000000`) pixels draw zero current.

---

## 4. Capacitive Touch (CST9217)

| Signal | GPIO | Notes |
|---|---|---|
| **SDA / SCL** | `GPIO15` / `GPIO14` | I2C address `0x5A` |
| **INT** | `GPIO11` | Active-low touch interrupt (`INPUT_PULLUP`, `FALLING`) |
| **RST** | `GPIO40` | Active-low hardware reset |
| **Orientation** | — | Mounted 180° relative to display → configure `setMirrorXY(true, true)` |

---

## 5. Audio Subsystem (ES8311 + ES7210 + NS4150B)

| Signal | GPIO | Direction | Notes |
|---|---|---|---|
| **I2S MCLK** | `GPIO42` | ESP32 → Codecs | `256 × Fs` (e.g. `4.096 MHz` @ 16 kHz) |
| **I2S BCLK (SCLK)** | `GPIO9` | ESP32 → Codecs | Bit clock |
| **I2S WS (LRCK)** | `GPIO45` | ESP32 → Codecs | Word select / Left-Right clock |
| **I2S DOUT** | `GPIO8` | ESP32 → ES8311 | Playback audio data |
| **I2S DIN** | `GPIO10` | ES7210 → ESP32 | Dual-mic + echo-ref capture |
| **PA_CTRL** | `GPIO46` | ESP32 → NS4150B | Active-high Class-D speaker amp enable. **Strapping pin** — drive HIGH only after boot, and wait `≥175 ms` for charge-pump ramp before streaming audio. |

- **Speaker Header:** Onboard 2-pin `MX1.25` connector for `8Ω 2W` speaker.

---

## 6. Storage — MicroSD (TF) Card Slot (1-bit SDMMC)

| Signal | GPIO | Notes |
|---|---|---|
| **SD_CMD** | `GPIO1` | SDMMC Command |
| **SD_CLK** | `GPIO2` | SDMMC Clock |
| **SD_D0** | `GPIO3` | SDMMC 1-bit Data 0 |
| **SD_D3 / CS** | `GPIO41` | Wired to D3/CS — **NOT a card-detect switch!** |

> **Firmware Caution:** Never poll `GPIO41` as a card-detect pin. Always mount via `SD_MMC.setPins(2, 1, 3)` followed by `SD_MMC.begin("/sdcard", true)` (1-bit mode) and handle graceful absence if no card is inserted.

---

## 7. IMU, Buttons & Expansion Header

| Peripheral / Pin | GPIO / Source | Notes |
|---|---|---|
| **QMI8658 INT2** | `GPIO21` | Direct ESP32-S3 interrupt (`INT1` routed via TCA9554) |
| **BOOT Button** | `GPIO0` | Active-low; hold while tapping reset/power to force ROM download mode |
| **PWR Button** | `TCA9554 P4` | Conditioned active-high input via I2C expander `0x20` (also connected to AXP2101 PKEY) |
| **USB D- / D+** | `GPIO19` / `GPIO20` | Native USB CDC Serial + JTAG |
| **8-Pin Expansion Header** | `VBUS`, `GND`, `3V3`, `TX=GPIO43`, `RX=GPIO44`, `GPIO16`, `GPIO17`, `GPIO18` | **3.3V logic ONLY.** Do not apply 5V to any GPIO! |
