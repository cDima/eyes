# EYES — Open-Source Modular AMOLED Desk Companion

An open-source, zero-solder, zero-AMS modular evolution of the interactive desk companion—engineered around the bare **Waveshare ESP32-S3-Touch-AMOLED-1.75 (SKU 31261)**, a **Universal N52 Magnetic Core**, swappable character shells, a 60 FPS offline-first ESP32-S3 eye engine, and an interactive Three.js showcase hub.

---

## Highlights

- **Universal Magnetic Core (`/cad/core/`):** Houses the bare Waveshare 1.75" round AMOLED board, `803040` 1000mAh LiPo (behind a solid `1.8 mm` anti-puncture bulkhead), bundled `8Ω 2W` speaker acoustic chamber, USB-C cutout, BOOT/PWR ports, dual-mic pinholes, microSD access, and 6× press-fit `10×3 mm` N52 magnets.
- **Zero-AMS Interchangeable Character Shells (`/cad/shells/`):**
  1. **Grinchy (Hero v1):** Furrowed slanted V-brow bezel, sculpted pear cheeks & smirk collar, magnetic tufted fur crown, plus a 3-piece detachable Red/White Santa hat (prints with **zero AMS purges**!).
  2. **Scruffy Pup ("Max-type" Co-Hero v1):** Rounded scruffy chin-tuft shell, asymmetrical snap-in floppy ears, and a magnetic wooden-twig single-antler headband.
  3. **Cyber Telemetry Gauge (Bonus Remix):** Minimalist chamfered desk clock/gauge shell with 12 etched radial ticks, fluted grip, and integrated angled pedestal foot.
  4. **Universal Weighted Charging Dock:** `15°` ergonomic cradle with 2× N52 magnet seats, recessed USB-C cable channel, and underside washer/nut ballast bay.
- **60 FPS Offline-First ESP32-S3 Firmware (`/firmware/`):**
  - Double-buffered `466×466` PSRAM canvas pushed to the **CO5300** QSPI AMOLED (`col_offset1 = 6`).
  - **3 Characters** (`Grinchy`, `Scruffy Pup`, `Orbit Bot`), **7 Emotions**, **6 Eye Colors**, NVS persistence.
  - **CST9217 Touch** (`mirrorXY(true, true)`): tap/pet happy reaction, drag look-at, swipe left/right character switch, double-tap or swipe down for the Round Touch Settings Menu.
  - **QMI8658 IMU:** gravity pupil tilt tracking + shake-to-dizzy spiral eyes.
  - **ES8311 + NS4150B (`GPIO46`) Audio:** built-in polyphonic retro chime synth on Core 0 + optional MicroSD `/sounds/*.wav` loader.
  - **5-Second Hardware Bring-Up:** On-device Debug Overlay with live **7-Chip I2C Scanner**, FPS, touch crosshair, IMU bars, AXP2101 battery telemetry, and SD status.
- **Interactive Static Web Hub (`/web/`):** Live 466×466 HTML5 Canvas eye simulator, Three.js 3D STL viewer with exploded view & filament preview, searchable pinout/BOM explorer, P1S print & assembly checklist, and Chrome/Edge Web Serial console.

---

## Repository Structure

```text
eyes/
├── hardware/       # Verified SKU 31261 pinout, I2C map, mechanical envelope, BOM, LiPo safety
├── cad/            # build123d parametric CAD (core/, shells/) + verified STLs & P1S 3MF plates
├── firmware/       # PlatformIO ESP32-S3 project + compiled release binaries (firmware/release/)
├── web/            # Zero-build static HTML/CSS/Three.js showcase, live simulator & Web Serial UI
├── docs/           # Printing guide (Bambu Lab P1S), zero-solder assembly guide, hardware overview
├── scripts/        # CAD verification, firmware build/merge, and web verification scripts
├── VERIFICATION_REPORT.md
└── MORNING_SUMMARY.md
```

---

## Quick Start

### 1. Slice & Print (Bambu Lab P1S)
Open [`cad/exports/plates/plate1_core_and_dock_charcoal.3mf`](./cad/exports/plates/plate1_core_and_dock_charcoal.3mf) first in Bambu Studio (`0.20 mm` Structural, 4 walls, 15% Gyroid, 0 supports), followed by `plate2_grinchy_green.3mf` and `plate3_grinchy_hat_red_and_white.3mf`. See [`docs/PRINTING_GUIDE.md`](./docs/PRINTING_GUIDE.md).

### 2. Flash Pre-Compiled Firmware
Plug in the **Waveshare ESP32-S3-Touch-AMOLED-1.75** over USB-C and flash the merged factory image at `0x0`:

```bash
esptool --chip esp32s3 --port /dev/cu.usbmodem* --baud 921600 \
  write-flash --flash-mode qio --flash-freq 80m --flash-size 16MB \
  0x0 firmware/release/eyes_merged_0x0.bin
```

> **Safety First:** Before connecting an `803040` LiPo battery to the `BAT` MX1.25 connector, **always verify RED (`+`) and BLACK (`-`) polarity**! See [`hardware/LIPO_POLARITY_SAFETY.md`](./hardware/LIPO_POLARITY_SAFETY.md).

### 3. Open the Interactive Web Hub
```bash
python3 -m http.server 8000
# Open http://localhost:8000/web/
```

### 4. Rebuild Everything From Source
```bash
# Regenerate all 14 STLs & 5 Bambu P1S 3MF plates and verify watertightness
python3 cad/build_all.py && python3 scripts/verify_cad.py

# Recompile firmware & rebuild merged 0x0 factory binary
./scripts/build_firmware.sh

# Validate web assets & JS syntax
./scripts/build_site.sh
```

---

## Documentation Index

- **[Morning Quick-Start Summary](./MORNING_SUMMARY.md)**
- **[Automated Verification Report](./VERIFICATION_REPORT.md)**
- **[Pinout & I2C Bus Map (SKU 31261)](./hardware/PINOUT_AND_BUS_MAP.md)**
- **[LiPo Polarity & Safety Guide](./hardware/LIPO_POLARITY_SAFETY.md)**
- **[Bill of Materials (BOM)](./hardware/BOM.md)**
- **[Bambu Lab P1S Printing Guide](./docs/PRINTING_GUIDE.md)**
- **[Zero-Solder Assembly Guide](./docs/ASSEMBLY.md)**

## License

MIT License — see [`LICENSE`](./LICENSE).
