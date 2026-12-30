# Hardware Specifications Overview

EYES is engineered exclusively around the **Waveshare ESP32-S3-Touch-AMOLED-1.75 (Standard Bare Board, SKU 31261)**—no custom PCB fabrication or soldering required.

## System Block Diagram

```text
                    ┌─────────────────────────────────────────┐
                    │       Waveshare SKU 31261 Board         │
   USB-C (5V/Data) ─┤──► Native USB (GPIO19/20)               │
                    │──► AXP2101 PMIC (I2C 0x34) ◄──► 803040  │
                    │                                1000mAh  │
                    │   ESP32-S3R8 (240MHz Dual-Core)         │
                    │   16MB QIO Flash | 8MB OPI PSRAM        │
                    │                                         │
                    │   ├── QSPI (4,5,6,7,38,12,39) ──► CO5300 466×466 AMOLED
                    │   ├── I2C  (SDA=15, SCL=14)             │
                    │   │    ├─ 0x5A CST9217 Touch (INT=11, RST=40)
                    │   │    ├─ 0x6B QMI8658 6-Axis IMU (INT2=21)
                    │   │    ├─ 0x34 AXP2101 PMIC             │
                    │   │    ├─ 0x20 TCA9554 Expander (PWR=P4)│
                    │   │    ├─ 0x51 PCF85063 RTC             │
                    │   │    ├─ 0x18 ES8311 Audio DAC         │
                    │   │    └─ 0x40 ES7210 Dual-Mic ADC      │
                    │   ├── I2S  (42,9,45,8,10) ──► NS4150B (PA=GPIO46) ──► 8Ω 2W Spk
                    │   └── SDMMC 1-bit (CMD=1, CLK=2, D0=3) ──► MicroSD Slot
                    └─────────────────────────────────────────┘
```

## Detailed Hardware Documents

- **[Pinout & I2C Bus Map](../hardware/PINOUT_AND_BUS_MAP.md)** — Every verified GPIO, I2C address, QSPI offset (`col_offset1=6`), and bring-up note.
- **[Mechanical Envelope & Tolerances](../hardware/MECHANICAL_ENVELOPE.md)** — Board dimensions, `803040` battery bay, `8Ω 2W` speaker acoustic chamber, and `10×3 mm` N52 magnet pockets.
- **[Bill of Materials (BOM)](../hardware/BOM.md)** — Exact parts list, magnet count, and Bambu PLA filament estimates.
- **[LiPo Polarity & Safety Guide](../hardware/LIPO_POLARITY_SAFETY.md)** — Mandatory MX1.25 check before connecting your battery.
