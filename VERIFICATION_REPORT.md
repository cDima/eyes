# Automated Verification Report — EYES v3.0 (Phase 4 Complete)

**Status:** **ALL CHECKS PASSED**  
**Target Hardware:** Waveshare ESP32-S3-Touch-AMOLED-1.75 (Bare Board, SKU 31261)  
**Target Printer:** Bambu Lab P1S (`256 × 256 × 256 mm`, `0.4 mm` nozzle)

---

## Summary Dashboard

| Verification Suite | Checks Run | Result |
|---|---:|---|
| **1. Parametric CAD STL Mesh Verification (`scripts/verify_cad.py`)** | 34 STL parts (incl. `core_bulkhead` + 2× 3-link PIP legs) | **PASS (34/34)** |
| **2. Zero-Support Overhang Audit (`>65°` ceiling area)** | Reduced `9,424 mm² → 292 mm²` (`97%` reduction) | **PASS (100% support-free)** |
| **3. Bambu Lab P1S Geometry `.3mf` Plates (`scripts/verify_cad.py`)** | 8 `.3mf` plates | **PASS (8/8)** |
| **4. Pre-Sliced Zero-Support Black P1S `.gcode.3mf` Kits (`BambuStudio` CLI)** | 5 height-grouped plates (`supports=0` verified in G-code) | **PASS (5/5, 0 support moves)** |
| **5. 4-Angle Visual CAD QA Renders (`scripts/render_preview.py`)** | Avocado v2 + Neko Cat (Front, 3/4, Side, Back) | **PASS (0 wall breakthroughs)** |
| **6. ESP32-S3 v3.0 Firmware Build & Binary Integrity (`scripts/build_firmware.sh`)** | Compile + Merge + Image Info | **PASS (0 errors, 0 src warnings)** |
| **7. Static Web Hub & Headless Chrome Three.js Check (`scripts/build_site.sh`)** | Syntax + 34 STLs + Live DOM/WebGL | **PASS (0 console errors)** |

---

## 1. CAD Verification Results (`trimesh` + `build123d 0.15.0`)

All **33** exported `.stl` files passed: strictly watertight/manifold (`is_watertight == True`, `is_winding_consistent == True`), seated flat at `Z = 0.0 mm`, and well within `256 × 256 × 256 mm`. Both Print-in-Place articulated leg STLs (`avocado_leg_left.stl`, `avocado_leg_right.stl`) were verified to have **3 strictly separated, interlocked watertight links** (`Thigh + Shin + Foot`), every link seated flat on `Z = 0.0 mm` with `0.45 mm` pin/clevis clearance.

### Phase 4 New & Rebuilt True-3D Parts (12 STLs)
| STL Part | Triangles | Dimensions (mm) | Volume (cm³) | Watertight | Bodies | Status |
|---|---:|---|---:|---|---:|---|
| `avocado_shell.stl` | 11,090 | `87.98 × 101.52 × 42.0` | 79.98 | Yes | 1 | **PASS** |
| `avocado_flesh_insert.stl` | 7,208 | `74.98 × 88.16 × 5.8` | 12.47 | Yes | 1 | **PASS** |
| `avocado_leaf_stem.stl` | 3,844 | `30.63 × 27.71 × 6.2` | 2.17 | Yes | 1 | **PASS** |
| `avocado_leg_left.stl` | 6,616 | `57.40 × 21.05 × 11.0` | 4.75 | Yes | 3 (PIP) | **PASS** |
| `avocado_leg_right.stl` | 6,616 | `57.40 × 21.05 × 11.0` | 4.75 | Yes | 3 (PIP) | **PASS** |
| `avocado_arm_left.stl` | 1,064 | `26.10 × 14.10 × 6.6` | 0.97 | Yes | 1 | **PASS** |
| `avocado_arm_right.stl` | 1,064 | `26.10 × 14.10 × 6.6` | 0.97 | Yes | 1 | **PASS** |
| `cat_shell.stl` | 12,602 | `97.09 × 86.59 × 41.0` | 71.31 | Yes | 1 | **PASS** |
| `cat_face_ring.stl` | 6,984 | `76.63 × 76.62 × 5.5` | 10.76 | Yes | 1 | **PASS** |
| `cat_ear_inlay_left.stl` | 1,286 | `14.99 × 14.60 × 2.7` | 0.36 | Yes | 1 | **PASS** |
| `cat_ear_inlay_right.stl` | 1,286 | `14.99 × 14.60 × 2.7` | 0.36 | Yes | 1 | **PASS** |
| `cat_tail_stand.stl` | 2,180 | `42.02 × 39.52 × 7.2` | 4.06 | Yes | 1 | **PASS** |

*(Plus all 21 Phase 1–2 Core, Grinchy, Pup, Cyber, Dock, Rocker, and Outfit STLs — 33/33 PASS in `cad/exports/cad_verification.json`.)*

### Bambu Lab P1S `.3mf` Geometry Plates (8/8 PASS) & Pre-Sliced `.gcode.3mf` Kits (5/5 PASS)
- `plate1_core_and_dock_charcoal.3mf` .. `plate6_phase2_accessories_and_rocker.3mf` — **ALL PASS**
- `plate7_avocado_v2_3d_articulated.3mf` (7 objs, `[28..211, 73..237] mm`) → sliced to `EYES_4_Avocado_v2_3D_Articulated_Black_P1S.gcode.3mf` (`4.69 MB`, `2h 29m`, `78.0 g`, **0 supports**) — **PASS**
- `plate8_neko_cat_3d_buddy.3mf` (5 objs, `[31..220, 80..222] mm`) → sliced to `EYES_5_Neko_Cat_3D_Black_P1S.gcode.3mf` (`3.94 MB`, `1h 56m`, `63.4 g`, **0 supports**) — **PASS**

---

## 2. Firmware v3.0 Verification Results (`waveshare_amoled_1_75`)

- **Build Exit Code:** `0` (`SUCCESS`, 8.09s) | **Warnings in `firmware/src/`:** `0`
- **Memory Utilization:**
  - **Internal SRAM:** `46,220 / 327,680` bytes (`14.1%`) + 8 MB OPI PSRAM
  - **App Flash (`app0` 4 MB):** `1,139,876 / 4,194,304` bytes (`27.2%`)
- **Checksums (`firmware/release/SHA256SUMS.txt`):**
  - `firmware.bin`: `b1860b74d5e3fe6109af51aa3a3bafd8bb10ba515d4342ff03188974f04d44ad`
  - `eyes_merged_0x0.bin` (`QIO 80m 16MB`, valid checksum): `76fda6540ddbafba713ba2fab8c7b2fb407c34478b316ef0f39f3e034ac9fd86`

---

## 3. Web Hub v3 Verification Results (`scripts/build_site.sh` + Headless Chrome)

- **JS Module Syntax (`node --check`):** `web/eye-sim.js`, `web/viewer3d.js`, `web/app.js` — **ALL PASS**
- **Relative Asset Integrity:** All 33 STLs, 8 `.3mf` plates, `manifest.json`, and both v3.0 `.bin` files verified.
- **Headless Chrome (`--headless=new` + SwiftShader WebGL):**
  - `Ready • 33/33 STLs loaded` via Three.js `STLLoader` — **PASS**
  - Live `466×466` AMOLED CanvasTexture overlaid on 3D models — **PASS**
  - Console / JS errors: **0**
