# EYES Documentation Hub

Welcome to the documentation index for **EYES** (Open-Source Modular Desk Companion for Waveshare ESP32-S3-Touch-AMOLED-1.75, SKU 31261).

## Guides

1. **[Hardware Specs Overview](./HARDWARE_SPECS.md)** — System block diagram & architecture.
2. **[Verified Pinout & I2C Address Map](../hardware/PINOUT_AND_BUS_MAP.md)** — Exact GPIO table, QSPI `col_offset1=6` rule, 7-chip I2C map (`0x18..0x6B`), and `GPIO46`/`GPIO41` hardware notes.
3. **[Mechanical Envelope & Tolerances](../hardware/MECHANICAL_ENVELOPE.md)** — Shared parametric dimensions (`cad/params.py`), clearances (`0.25 mm` snap, `Ø10.18 mm` N52 magnet press-fit), and `803040` LiPo / `8Ω 2W` speaker bays.
4. **[Bill of Materials (BOM)](../hardware/BOM.md)** — Electronics, magnets, and Bambu PLA Matte filament breakdown.
5. **[LiPo Polarity & Safety Guide](../hardware/LIPO_POLARITY_SAFETY.md)** — Mandatory MX1.25 polarity check and needle re-pinning walkthrough.
6. **[Bambu Lab P1S Printing Guide](./PRINTING_GUIDE.md)** — Slicer profiles, zero-AMS plate plan, and support tips.
7. **[Zero-Solder Assembly Guide](./ASSEMBLY.md)** — Magnet polarity rule (`NORTH-OUT` Core / `SOUTH-IN` Shells & Dock) and step-by-step build.
8. **[Firmware Flash Instructions](../firmware/release/FLASH_INSTRUCTIONS.md)** — `esptool` one-liners and Web Serial workflow.
9. **[Automated Verification Report](../VERIFICATION_REPORT.md)** — CAD manifold checks, firmware memory/checksum verification, and headless Chrome Web/Three.js results.
