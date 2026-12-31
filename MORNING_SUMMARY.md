# EYES v3.0 — True 3D Avocado v2, Kawaii Neko Cat & Community-Best Firmware Ready!

All phases (Core + Grinchy + Pup + Cyber + Outfits/Rocker + **True 3D Articulated Avocado v2** + **True 3D Kawaii Neko Cat** + **v3.0 Community Firmware**) are built, visually QA-rendered from 4 angles, manifold-verified, compiled with zero errors, sliced for your **Bambu Lab P1S**, and live at **`https://cdima.github.io/eyes/`**.

---

## What's New in v3.0 (Phase 4 — Community-Inspired True 3D Upgrade)

1. **True 3D Sculpted Avocado v2 (`cad/shells/avocado_shell.py`, Ligurio-Inspired, 7 Zero-AMS Parts, 0 Supports):**
   - **Plump 3D Half-Avocado Outer Shell (`avocado_shell.stl`, `42.0 mm` deep):** Smooth organic BSpline-lofted 3D pear dome back that completely encloses the Universal Core inside (zero flat pancake slab, zero core sticking out the back!), prints back-pad down at `<=42.5°` max overhang with **zero supports**, includes 4× N52 `10×3 mm` magnet pockets, rear acoustic speaker vents + finger-pop hole, and bottom USB-C pass-through.
   - **Separate Snap-In Butter-Yellow Flesh Insert (`avocado_flesh_insert.stl`):** Creamy yellow/lime pillow-beveled pear faceplate that snaps cleanly (`+0.5 mm` proud!) inside the dark-green avocado rind rim, framing the round AMOLED screen right where the brown avocado pit belongs—zero AMS purge waste!
   - **TRUE 3-Segment Print-in-Place Articulated Legs (`avocado_leg_left.stl`, `avocado_leg_right.stl`):** Each leg prints flat on `Z = 0` as **3 strictly separated, interlocked watertight links** (`Thigh ⟷ PIP Knee Hinge ⟷ Shin ⟷ PIP Ankle Hinge ⟷ Chunky Foot`) with `0.45 mm` hinge clearances so they flex, wiggle, and dangle right off the PEI build plate!
   - **Cute Snap-In Waving Arms (`avocado_arm_left.stl`, `avocado_arm_right.stl`) + Sculpted 3D Leaf & Stem (`avocado_leaf_stem.stl`).**

2. **True 3D Chubby Kawaii Cat ("Neko Buddy", `cad/shells/cat_shell.py`, 5 Zero-AMS Parts, 0 Supports):**
   - Plump 3D rounded chubby cat dome (`cat_shell.stl`, `41.0 mm` deep) with sculpted 3D triangular ears, embossed cheek whiskers, paw-print rear speaker vents, snap-in front bezel (`cat_face_ring.stl`), **twin Sakura Pink inner-ear inlays** (`cat_ear_inlay_left/right.stl`), and an adorable **Curled S-Curve Cat Tail Rear Kickstand** (`cat_tail_stand.stl`).

3. **Firmware v3.0 (`/firmware/`, 100% Offline-First, Inspired by Top GitHub Waveshare 1.75" Projects):**
   - **Autonomous Glass Firefly Chaser** (inspired by `thehexpet/hex`): A glowing golden-lime firefly lands on the AMOLED glass and flutters around—the character's eyes lock onto it and track it! Tap to boop it into happy sparkles.
   - **2 New Characters (`6` total):** **Neko Cat** (dynamic vertical feline slit-to-wide pupils, pink nose, `:3` smile & whiskers) and **Bloub** (inspired by `atq-ren/esp32-robot-face` — organic squash-and-stretch morphing silhouette + orbit halo dot).
   - **Tamagotchi Mini-Care Tab** (inspired by `TamaPoke` & `Pip-KeyPet`): Optional 3rd tab (`Clock | Pomo | Care`) in Quick-Flip Utility Mode with NVS-persisted `FOOD / JOY / ENE` bars and tactile **Feed / Play / Nap** buttons.
   - Plus all Phase 2 features: QMI8658 accel+gyro tilt pupils, Shake-to-Snowglobe particles, "Don't Wake Me" desk-knock peek, Magic 8-Ball/D6/D20, ES7210 offline mic clap & groove, PCF85063 Nightstand Clock, Pomodoro 25/5, and toggleable ESP-NOW Desk Buddy (OFF by default).

4. **Visual QA Tooling (`scripts/render_preview.py`) & Web Hub v3 (`/web/`):**
   - Multi-angle offline 3D CAD QA renderer (`Front`, `Front 3/4`, `Side`, `Back 3/4`) used to verify zero wall breakthrough and true 3D dome geometry.
   - Updated Three.js viewer (`33/33` watertight STLs loaded, live `466×466` AMOLED eye texture overlaid on the 3D model) + upgraded Eye Simulator with **Firefly Chase**, **Tamagotchi Care**, **Neko Cat**, and **Bloub**.

---

## 1. Ready-to-Print Bambu Lab P1S Plates

### Option A: One-Color Matte Black Pre-Sliced `.gcode.3mf` (100% Zero-Support, Ready for P1S MicroSD / Bambu Handy!)
Every single STL was redesigned for **100% support-free printing** (97% overhang reduction: `9,424 mm² → 292 mm²`, `0` support moves in G-code, hidden back Z-seams, inner-before-outer walls, `0.15 mm` elephant-foot comp, zero brims):

1. **[EYES_1_Core_And_Dock_ZeroSupport_P1S.gcode.3mf](./cad/exports/sliced/EYES_1_Core_And_Dock_ZeroSupport_P1S.gcode.3mf)** — Core + Snap-In Bulkhead Disc + Backplate + Split Zero-Support Charging Dock, 5 parts (`0.20 mm`, 4 walls, `2h 48m`, `121.5 g`, **0 supports**)
2. **[EYES_2_Avocado_v2_3D_ZeroSupport_P1S.gcode.3mf](./cad/exports/sliced/EYES_2_Avocado_v2_3D_ZeroSupport_P1S.gcode.3mf)** — Complete True 3D Avocado v2 (3D Dome + Yellow Flesh Insert + Leaf + Twin 3-Link PIP Legs + Twin Arms), 7 parts (`0.16 mm`, `2h 28m`, `78.0 g`, **0 supports**)
3. **[EYES_3_Neko_Cat_3D_ZeroSupport_P1S.gcode.3mf](./cad/exports/sliced/EYES_3_Neko_Cat_3D_ZeroSupport_P1S.gcode.3mf)** — Complete True 3D Kawaii Neko Cat (3D Cat Dome + Bezel Ring + Twin Ear Inlays + Curled Tail), 5 parts (`0.16 mm`, `1h 58m`, `63.8 g`, **0 supports**)
4. **[EYES_4_Grinchy_Pup_Cyber_ZeroSupport_P1S.gcode.3mf](./cad/exports/sliced/EYES_4_Grinchy_Pup_Cyber_ZeroSupport_P1S.gcode.3mf)** — Grinchy + Santa Hat + Fur Crown + Scruffy Pup + Ears + Antler + Cyber Telemetry Shell, 10 parts (`0.20 mm`, `3h 18m`, `111.5 g`, **0 supports**)
5. **[EYES_5_Rocker_And_Outfits_ZeroSupport_P1S.gcode.3mf](./cad/exports/sliced/EYES_5_Rocker_And_Outfits_ZeroSupport_P1S.gcode.3mf)** — Zero-Support 44° Rocker Base + Cap + Sunglasses + Headphones + Mini Top Hat + Party Hat + Halo Diffuser, 7 parts (`0.16 mm`, `3h 10m`, `97.2 g`, **0 supports**)

Upload directly to your P1S microSD card over LAN FTPS (then launch from **Bambu Handy → Devices → MicroSD Card → Models**):
```bash
cd /Users/yuliavostrikova/cdima/eyes
./scripts/upload_to_p1s.sh <PRINTER_IP> <8_DIGIT_ACCESS_CODE>
```

### Option B: Zero-AMS Multi-Color Geometry Plates (`cad/exports/plates/`)
Open directly in Bambu Studio to assign colors per part with **0 purge waste**:
- `plate1_core_and_dock_charcoal.3mf` (Core + Dock)
- `plate2_grinchy_green.3mf` & `plate3_grinchy_hat_red_and_white.3mf` (Grinchy + Santa Hat)
- `plate4_pup_tan_and_antler.3mf` (Scruffy Pup + Twig Antler)
- `plate5_cyber_telemetry_charcoal.3mf` (Cyber Telemetry Gauge)
- `plate6_phase2_accessories_and_rocker.3mf` (Rocker Base + Outfits + Halo Diffuser)
- `plate7_avocado_v2_3d_articulated.3mf` (**True 3D Avocado v2** — Dark Green Skin + Butter-Yellow Flesh Insert + Bright Green Leaf + Espresso Brown PIP Legs & Arms!)
- `plate8_neko_cat_3d_buddy.3mf` (**True 3D Neko Cat** — Cream/Black Body + White Bezel + Sakura Pink Inner Ears + Curled Tail!)

---

## 2. Flash Verified Firmware v3.0 Once Your Board Arrives

> **Safety Reminder:** Always check `803040` LiPo **RED (`+`) / BLACK (`-`)** polarity against the Waveshare `BAT` silkscreen before plugging in! See [`hardware/LIPO_POLARITY_SAFETY.md`](./hardware/LIPO_POLARITY_SAFETY.md).

```bash
cd /Users/yuliavostrikova/cdima/eyes
./.venv-pio/bin/esptool --chip esp32s3 --port /dev/cu.usbmodem* --baud 921600 \
  write-flash --flash-mode qio --flash-freq 80m --flash-size 16MB \
  0x0 firmware/release/eyes_merged_0x0.bin
```

### Verified v3.0 Release Checksums (SHA-256)
- `firmware/release/eyes_merged_0x0.bin` (`1.1 MB`): `76fda6540ddbafba713ba2fab8c7b2fb407c34478b316ef0f39f3e034ac9fd86`
- `firmware/release/firmware.bin` (`1.1 MB`): `b1860b74d5e3fe6109af51aa3a3bafd8bb10ba515d4342ff03188974f04d44ad`

---

## 3. Open the Interactive Web Hub

- **Live GitHub Pages:** **`https://cdima.github.io/eyes/`**
- **Local Preview:**
  ```bash
  cd /Users/yuliavostrikova/cdima/eyes
  python3 -m http.server 8000
  # Open http://localhost:8000/web/
  ```
