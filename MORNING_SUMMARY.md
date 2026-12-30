# Good Morning! Your EYES Desk Companion Is Ready

Everything built, verified, and pushed cleanly overnight—parametric CAD (`14` watertight STLs + `5` Bambu Lab P1S `.3mf` plates), compiled ESP32-S3 firmware (`firmware.bin` + merged `eyes_merged_0x0.bin`), hardware docs, and the interactive Three.js web hub.

---

## 1. What to Slice & Print First on Your Bambu Lab P1S

Open these ready-to-slice `.3mf` plates in **Bambu Studio** (already oriented flat on the PEI plate, zero AMS purges required):

1. **Print First — Core + Weighted Dock (`Matte Charcoal PLA`):**
   - File: [`cad/exports/plates/plate1_core_and_dock_charcoal.3mf`](./cad/exports/plates/plate1_core_and_dock_charcoal.3mf)
   - Parts: `core_body`, `core_backplate`, `charging_dock_base`, `charging_dock_cap` (~111 g)
   - Settings: `0.20 mm` Standard, **4 wall loops**, `15%` Gyroid, **0 supports**.
2. **Print Second — Grinchy Hero Shell (`Apple / Grinch Green PLA Matte`):**
   - File: [`cad/exports/plates/plate2_grinchy_green.3mf`](./cad/exports/plates/plate2_grinchy_green.3mf)
   - Parts: `grinchy_shell`, `grinchy_fur_crown` (~21 g)
   - Settings: `0.16 mm` Optimal, 3–4 walls, `15%` Gyroid, Tree Supports (Build Plate Only) if desired for fur tips.
3. **Print Third — Grinchy Santa Hat (`Red` + `White`, Zero-AMS):**
   - File: [`cad/exports/plates/plate3_grinchy_hat_red_and_white.3mf`](./cad/exports/plates/plate3_grinchy_hat_red_and_white.3mf) (or slice individual STLs from `cad/exports/stl/`: `grinchy_hat_body.stl` in Red, then `grinchy_hat_brim.stl` + `grinchy_hat_pom.stl` in White).
4. **Print Fourth (Optional Co-Hero & Bonus):**
   - Scruffy Pup + Twig Antler: [`cad/exports/plates/plate4_pup_tan_and_antler.3mf`](./cad/exports/plates/plate4_pup_tan_and_antler.3mf) (Tan shell/ears + Dark Brown antler)
   - Cyber Telemetry Desk Gauge: [`cad/exports/plates/plate5_cyber_telemetry_charcoal.3mf`](./cad/exports/plates/plate5_cyber_telemetry_charcoal.3mf)

> **Magnet Polarity Rule (`10×3 mm` N52):** Put a Sharpie dot on one face of your magnet stack. Press all **Core** magnets with the **dot facing OUT**, and all **Shell, Hat, Antler, and Dock** magnets with the **dot facing IN** so every accessory snaps interchangeably.

---

## 2. Exact Command to Flash Your Waveshare 1.75" Board Today

1. **Before plugging in any `803040` LiPo battery:** Check RED (`+`) and BLACK (`-`) wire order against the PCB `BAT` silkscreen! See [`hardware/LIPO_POLARITY_SAFETY.md`](./hardware/LIPO_POLARITY_SAFETY.md).
2. Plug the bare **Waveshare ESP32-S3-Touch-AMOLED-1.75 (SKU 31261)** into your Mac via a data-capable USB-C cable (hold `BOOT` while plugging in if the serial port doesn't appear).
3. Run this single command from the repo root (using the already-installed `esptool` in `.venv-pio`, or global `esptool`):

```bash
./.venv-pio/bin/esptool --chip esp32s3 --port /dev/cu.usbmodem* --baud 921600 \
  write-flash --flash-mode qio --flash-freq 80m --flash-size 16MB \
  0x0 firmware/release/eyes_merged_0x0.bin
```

4. **5-Second Board Verification:** Once Grinchy's glowing yellow-green eyes appear, **double-tap** the AMOLED → tap **Debug** → confirm all **7 I2C chips** (`0x18, 0x20, 0x34, 0x40, 0x51, 0x5A, 0x6B`) light up green!

---

## 3. How to Open the Interactive Web Hub

### Locally (Zero Build Step)
```bash
cd /Users/yuliavostrikova/cdima/eyes
python3 -m http.server 8000
```
Then open **[http://localhost:8000/web/](http://localhost:8000/web/)** in Chrome or Edge (enables Web Serial live diagnostics over USB-C!).

### GitHub & GitHub Pages
- **Repository:** `https://github.com/cDima/eyes`
- **GitHub Pages:** Enable Pages in repo Settings → Pages → Source: `Deploy from a branch` (`main` / `/ (root)`). The root `index.html` automatically redirects to `/web/index.html`, and all Three.js STLs + firmware download links resolve cleanly at `https://cdima.github.io/eyes/`.
