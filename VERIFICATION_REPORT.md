# Automated Verification Report — EYES Desk Companion

**Status:** **ALL CHECKS PASSED**  
**Target Hardware:** Waveshare ESP32-S3-Touch-AMOLED-1.75 (Bare Board, SKU 31261)  
**Target Printer:** Bambu Lab P1S (`256 × 256 × 256 mm`, `0.4 mm` nozzle)

---

## Summary Dashboard

| Verification Suite | Checks Run | Result |
|---|---:|---|
| **1. Parametric CAD STL Mesh Verification (`scripts/verify_cad.py`)** | 14 STL parts | **PASS (14/14)** |
| **2. Bambu Lab P1S `.3mf` Plate Verification (`scripts/verify_cad.py`)** | 5 `.3mf` plates | **PASS (5/5)** |
| **3. ESP32-S3 Firmware Build & Binary Integrity (`scripts/build_firmware.sh`)** | Compile + Merge + Image Info | **PASS (0 errors, 0 src warnings)** |
| **4. Static Web Hub & Headless Chrome Three.js Check (`scripts/build_site.sh`)** | Syntax + Assets + Live DOM/WebGL | **PASS (0 console errors)** |

---

## 1. CAD Verification Results (`trimesh` + `build123d 0.15.0`)

Every exported `.stl` was verified to be:
- Strictly **watertight / manifold** (`is_watertight == True`, `is_winding_consistent == True`)
- A **single contiguous solid body** (`bodies == 1`, zero floating islands)
- Positive volume, scaled accurately in **millimeters**, seated flat on **`Z = 0.0 mm`**
- Inside Bambu Lab P1S build envelope (`≤ 256 × 256 × 256 mm`)

| STL Part | Triangles | Dimensions (mm) | Volume (cm³) | Est. Weight | Watertight | Bodies | Status |
|---|---:|---|---:|---:|---|---:|---|
| `core_body.stl` | 5,866 | `74.0 × 74.0 × 23.6` | 36.63 | ~19.1 g | Yes | 1 | **PASS** |
| `core_backplate.stl` | 5,386 | `74.0 × 74.0 × 13.2` | 36.54 | ~19.0 g | Yes | 1 | **PASS** |
| `grinchy_shell.stl` | 5,546 | `85.36 × 77.91 × 20.8` | 38.08 | ~19.9 g | Yes | 1 | **PASS** |
| `grinchy_fur_crown.stl` | 11,452 | `25.1 × 14.0 × 25.0` | 2.58 | ~1.3 g | Yes | 1 | **PASS** |
| `grinchy_hat_body.stl` | 3,620 | `42.1 × 32.99 × 32.72` | 12.87 | ~6.8 g | Yes | 1 | **PASS** |
| `grinchy_hat_brim.stl` | 5,078 | `49.6 × 49.6 × 8.4` | 7.01 | ~3.7 g | Yes | 1 | **PASS** |
| `grinchy_hat_pom.stl` | 1,652 | `15.58 × 15.56 × 14.8` | 1.80 | ~1.0 g | Yes | 1 | **PASS** |
| `pup_shell.stl` | 10,544 | `84.56 × 83.91 × 20.8` | 38.73 | ~20.2 g | Yes | 1 | **PASS** |
| `pup_ear_left.stl` | 3,328 | `34.5 × 21.25 × 8.74` | 2.61 | ~1.4 g | Yes | 1 | **PASS** |
| `pup_ear_right.stl` | 3,252 | `41.0 × 32.07 × 8.43` | 3.41 | ~1.8 g | Yes | 1 | **PASS** |
| `pup_antler_band.stl` | 1,296 | `70.09 × 59.25 × 11.4` | 7.05 | ~3.7 g | Yes | 1 | **PASS** |
| `cyber_telemetry_shell.stl` | 5,576 | `73.99 × 85.0 × 22.8` | 44.82 | ~23.3 g | Yes | 1 | **PASS** |
| `charging_dock_base.stl` | 1,750 | `87.99 × 87.93 × 40.0` | 131.43 | ~69.3 g | Yes | 1 | **PASS** |
| `charging_dock_cap.stl` | 2,328 | `55.46 × 55.3 × 5.4` | 6.90 | ~3.6 g | Yes | 1 | **PASS** |

### Bambu Lab P1S `.3mf` Build Plates

| Plate File | Objects | Plate Bounds (mm) | Size | Fits `256³ mm` | Status |
|---|---:|---|---:|---|---|
| `plate1_core_and_dock_charcoal.3mf` | 4 | `[39.0, 43.0, 0.0] .. [217.0, 223.94, 40.0]` | 203.0 KB | Yes | **PASS** |
| `plate2_grinchy_green.3mf` | 2 | `[65.32, 90.59, 0.0] .. [188.89, 168.5, 25.0]` | 258.8 KB | Yes | **PASS** |
| `plate3_grinchy_hat_red_and_white.3mf` | 3 | `[75.51, 85.2, 0.0] .. [180.8, 161.78, 32.72]` | 150.2 KB | Yes | **PASS** |
| `plate4_pup_tan_and_antler.3mf` | 4 | `[43.72, 40.14, 0.0] .. [204.5, 224.4, 20.8]` | 281.8 KB | Yes | **PASS** |
| `plate5_cyber_telemetry_charcoal.3mf` | 1 | `[91.0, 80.0, 0.0] .. [165.0, 165.0, 22.8]` | 71.0 KB | Yes | **PASS** |

---

## 2. Firmware Verification Results (PlatformIO + `pioarduino` ESP32-S3)

- **Target Environment:** `waveshare_amoled_1_75` (`ESP32-S3R8`, `240 MHz`, `16 MB QIO Flash`, `8 MB OPI PSRAM`, `qio_opi`)
- **Compiler Flags:** `-Wall -Wextra -DBOARD_HAS_PSRAM -DARDUINO_USB_MODE=1 -DARDUINO_USB_CDC_ON_BOOT=1`
- **Build Exit Code:** `0` (`SUCCESS`)
- **Compiler Warnings in `firmware/src/`:** `0`
- **Memory Utilization:**
  - **Internal SRAM:** `22,224 / 327,680` bytes (`6.8%`) — full `466 × 466 × 2` (`434 KB`) canvas allocated in 8 MB OPI PSRAM
  - **App Flash (`app0` 4 MB partition):** `570,760 / 4,194,304` bytes (`13.6%`)
- **Image Validation (`esptool v5.7.0 image-info`):**
  - `firmware/release/firmware.bin` (`558 KB`): Valid ESP32-S3 image, `16MB` flash, `80m`, checksum `0x7b (valid)`, SHA-256 `ee7c6faef7ec6a812b35e2cf7632b344bb697e6fb8f3b15af97629e7d39f9551`
  - `firmware/release/eyes_merged_0x0.bin` (`622 KB`): Valid ESP32-S3 merged image (`0x0` bootloader + `0x8000` partitions + `0xe000` `boot_app0` + `0x10000` app), `QIO 80m 16MB`, checksum `0xc9 (valid)`, SHA-256 `239029969385cd976bdb30aa123b498109eb13939ed62bbea7c7b65bb1ea9c30`

---

## 3. Web Hub Verification Results (`scripts/build_site.sh` + Headless Chrome)

- **JavaScript Module Syntax (`node --check`):** `web/eye-sim.js`, `web/viewer3d.js`, `web/app.js` — **ALL PASS**
- **Relative Asset Integrity:** All 14 STLs, 5 `.3mf` plates, `cad/exports/manifest.json`, and both release `.bin` files verified present and non-empty.
- **Headless Chrome Live Execution (`--headless=new` + SwiftShader WebGL against local HTTP server):**
  - Manifest parts list populated (`Universal Core Chassis` + all 14 STLs): **PASS**
  - Bambu P1S `.3mf` plates table populated: **PASS**
  - Firmware binary HEAD verification (`Verified Release Ready`): **PASS**
  - Searchable SKU 31261 pinout table rendered: **PASS**
  - Interactive assembly checklist rendered: **PASS**
  - Three.js `STLLoader` parsed and rendered `14/14 STLs loaded`: **PASS**
  - Console / uncaught JS errors: **0**
