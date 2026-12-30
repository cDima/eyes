# Automated Verification Report — EYES v2.0 (Phase 2 Complete)

**Status:** **ALL CHECKS PASSED**  
**Target Hardware:** Waveshare ESP32-S3-Touch-AMOLED-1.75 (Bare Board, SKU 31261)  
**Target Printer:** Bambu Lab P1S (`256 × 256 × 256 mm`, `0.4 mm` nozzle)

---

## Summary Dashboard

| Verification Suite | Checks Run | Result |
|---|---:|---|
| **1. Parametric CAD STL Mesh Verification (`scripts/verify_cad.py`)** | 21 STL parts | **PASS (21/21)** |
| **2. Bambu Lab P1S Geometry `.3mf` Plates (`scripts/verify_cad.py`)** | 6 `.3mf` plates | **PASS (6/6)** |
| **3. Pre-Sliced Single-Color Black P1S `.gcode.3mf` Kits (`BambuStudio` CLI)** | 3 single-plate kits | **PASS (3/3)** |
| **4. ESP32-S3 v2.0 Firmware Build & Binary Integrity (`scripts/build_firmware.sh`)** | Compile + Merge + Image Info | **PASS (0 errors, 0 src warnings)** |
| **5. Static Web Hub & Headless Chrome Three.js Check (`scripts/build_site.sh`)** | Syntax + 21 STLs + Live DOM/WebGL | **PASS (0 console errors)** |

---

## 1. CAD Verification Results (`trimesh` + `build123d 0.15.0`)

All **21** exported `.stl` files passed: strictly watertight/manifold (`is_watertight == True`, `is_winding_consistent == True`), single solid body (`bodies == 1`), seated flat at `Z = 0.0 mm`, and well within `256 × 256 × 256 mm`.

### Phase 1 Parts (14 STLs)
| STL Part | Triangles | Dimensions (mm) | Volume (cm³) | Watertight | Bodies | Status |
|---|---:|---|---:|---|---:|---|
| `core_body.stl` | 5,866 | `74.0 × 74.0 × 23.6` | 36.63 | Yes | 1 | **PASS** |
| `core_backplate.stl` | 5,386 | `74.0 × 74.0 × 13.2` | 36.54 | Yes | 1 | **PASS** |
| `grinchy_shell.stl` | 5,546 | `85.36 × 77.91 × 20.8` | 38.08 | Yes | 1 | **PASS** |
| `grinchy_fur_crown.stl` | 11,452 | `25.1 × 14.0 × 25.0` | 2.58 | Yes | 1 | **PASS** |
| `grinchy_hat_body.stl` | 3,620 | `42.1 × 32.99 × 32.72` | 12.87 | Yes | 1 | **PASS** |
| `grinchy_hat_brim.stl` | 5,078 | `49.6 × 49.6 × 8.4` | 7.01 | Yes | 1 | **PASS** |
| `grinchy_hat_pom.stl` | 1,652 | `15.58 × 15.56 × 14.8` | 1.80 | Yes | 1 | **PASS** |
| `pup_shell.stl` | 10,544 | `84.56 × 83.91 × 20.8` | 38.73 | Yes | 1 | **PASS** |
| `pup_ear_left.stl` | 3,328 | `34.5 × 21.25 × 8.74` | 2.61 | Yes | 1 | **PASS** |
| `pup_ear_right.stl` | 3,252 | `41.0 × 32.07 × 8.43` | 3.41 | Yes | 1 | **PASS** |
| `pup_antler_band.stl` | 1,296 | `70.09 × 59.25 × 11.4` | 7.05 | Yes | 1 | **PASS** |
| `cyber_telemetry_shell.stl` | 5,576 | `73.99 × 85.0 × 22.8` | 44.82 | Yes | 1 | **PASS** |
| `charging_dock_base.stl` | 1,750 | `87.99 × 87.93 × 40.0` | 131.43 | Yes | 1 | **PASS** |
| `charging_dock_cap.stl` | 2,328 | `55.46 × 55.3 × 5.4` | 6.90 | Yes | 1 | **PASS** |

### Phase 2 Parts (7 New STLs)
| STL Part | Triangles | Dimensions (mm) | Volume (cm³) | Watertight | Bodies | Status |
|---|---:|---|---:|---|---:|---|
| `acc_sunglasses.stl` | 1,376 | `63.0 × 16.5 × 12.4` | 1.69 | Yes | 1 | **PASS** |
| `acc_headphones_band.stl` | 1,888 | `105.5 × 57.15 × 13.0` | 17.50 | Yes | 1 | **PASS** |
| `acc_mini_top_hat.stl` | 6,834 | `46.56 × 46.54 × 29.0` | 23.95 | Yes | 1 | **PASS** |
| `acc_party_hat.stl` | 5,172 | `39.6 × 37.97 × 41.8` | 14.64 | Yes | 1 | **PASS** |
| `acc_halo_diffuser_ring.stl` | 8,072 | `64.14 × 64.14 × 6.8` | 5.47 | Yes | 1 | **PASS** |
| `rocker_base_body.stl` | 3,944 | `84.03 × 84.0 × 26.0` | 41.80 | Yes | 1 | **PASS** |
| `rocker_base_cap.stl` | 896 | `68.5 × 68.5 × 17.9` | 50.39 | Yes | 1 | **PASS** |

### Bambu Lab P1S `.3mf` Geometry Plates (6/6 PASS)
- `plate1_core_and_dock_charcoal.3mf` (4 objs, `[39..217, 43..224] mm`) — **PASS**
- `plate2_grinchy_green.3mf` (2 objs, `[65..189, 91..169] mm`) — **PASS**
- `plate3_grinchy_hat_red_and_white.3mf` (3 objs, `[76..181, 85..162] mm`) — **PASS**
- `plate4_pup_tan_and_antler.3mf` (4 objs, `[44..205, 40..224] mm`) — **PASS**
- `plate5_cyber_telemetry_charcoal.3mf` (1 obj, `[91..165, 80..165] mm`) — **PASS**
- `plate6_phase2_accessories_and_rocker.3mf` (7 objs, `[24..241, 24..235] mm`) — **PASS**

---

## 2. Firmware v2.0 Verification Results (`waveshare_amoled_1_75`)

- **Build Exit Code:** `0` (`SUCCESS`, 21.1s) | **Warnings in `firmware/src/`:** `0`
- **Memory Utilization:**
  - **Internal SRAM:** `46,148 / 327,680` bytes (`14.1%`) + 8 MB OPI PSRAM
  - **App Flash (`app0` 4 MB):** `1,134,476 / 4,194,304` bytes (`27.0%`)
- **Checksums (`firmware/release/SHA256SUMS.txt`):**
  - `firmware.bin`: `39d84c6717d9bdb4c16254f00aadc99de3e554243f7f93656f33952da74fa86d`
  - `eyes_merged_0x0.bin` (`1,200,384` bytes, `QIO 80m 16MB`, valid checksum `0xc9`): `6b0f4bc600e6cba1ec123d5ec4151df4341bd43b98e9fc02e5d09975cdad2e48`

---

## 3. Web Hub v2 Verification Results (`scripts/build_site.sh` + Headless Chrome)

- **JS Module Syntax (`node --check`):** `web/eye-sim.js`, `web/viewer3d.js`, `web/app.js` — **ALL PASS**
- **Relative Asset Integrity:** All 21 STLs, 6 `.3mf` plates, `manifest.json`, and both v2.0 `.bin` files verified.
- **Headless Chrome (`--headless=new` + SwiftShader WebGL):**
  - `21/21 STLs loaded` via Three.js `STLLoader` — **PASS**
  - Phase 2 outfit accessories, Rocker Base, and `plate6` rendered — **PASS**
  - `Verified v2.0 Release` binary check — **PASS**
  - Phase 2 simulator triggers (`8-Ball / Dice`, `Pomodoro 25/5`, `Mic Clap`) — **PASS**
  - Console / JS errors: **0**
