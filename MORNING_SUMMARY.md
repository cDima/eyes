# Good Morning! EYES v2.0 (Phase 2 Polish) Is Built, Verified & Ready

Both Phase 1 and Phase 2 are complete, verified end-to-end, compiled, sliced for your **Bambu Lab P1S**, and pushed to **`https://github.com/cDima/eyes`** (live web hub at **`https://cdima.github.io/eyes/`**).

---

## What's New in Phase 2

1. **Firmware v2.0 (`/firmware/`, 100% Offline-First, 0 Errors, 0 Warnings):**
   - **QMI8658 Accel + Gyro Physics:** Smooth gravity pupil tracking, **Shake-to-Snowglobe / Dizzy Mode** (snowflakes for Grinchy, golden sparkles for Pup, cyan matrix dots for Orbit + chime), and **"Don't Wake Me" Desk-Knock Wake** (small bump cracks one eye open suspiciously; big bump triggers a grumpy/startled wake).
   - **Magic 8-Ball & Dice Mode:** Launch from Settings Menu (`8-Ball`) → shake or tap to roll **Grinchy 8-Ball** (sarcastic yes/no answers), **D6**, or **D20**.
   - **ES7210 Dual-Mic Offline Audio Reactivity:** Local RMS capture on Core 0 (zero cloud/Wi-Fi) — sharp claps trigger a startled blink; sustained music/voice makes the pupils groove & bounce softly with EQ pulse bars. Includes **Mic Enable + Low/Med/High Sensitivity** in the Touch Menu.
   - **Quick-Flip Utility Mode (Swipe Up or Triple-Tap):** Switch instantly between a dimmable **PCF85063 RTC Nightstand Clock** (`+1 Hr` / `+1 Mn` / `Dim` touch controls) and a **25/5 Pomodoro Focus Timer** with a circular progress arc and reactive mini character eyes (narrowed Focus brow vs. smiling Break squint).
   - **ESP-NOW Desk Buddy Stub:** Toggleable in `Settings → Mic/Sync` (**OFF by default** for zero radio power draw). When enabled, two `eyes` bots on the same desk detect each other and trigger synced glances & chirps.
   - **Full NVS Persistence:** Every new toggle (mic reactivity, sensitivity, clock/pomodoro tab, ESP-NOW buddy mode) survives reboots.

2. **Phase 2 Snap-On CAD Outfits & Rocker Base (`21/21` Watertight STLs + `6/6` `.3mf` Plates):**
   - **Magnetic Accessories Pack (`cad/shells/accessories_pack.py`):** Aviator/Pixel **Sunglasses** (bezel-lip hooks), Over-Ear **Headphones Band**, Magnetic **Mini Top Hat**, Magnetic **Party Hat**, and a snap-in **Translucent Halo Diffuser Ring** (`acc_halo_diffuser_ring.stl` — print in translucent white/green PLA!).
   - **Weeble-Wobble Rocker Base (`cad/shells/rocker_base.py`):** Gently curved weighted rocking base (`rocker_base_body.stl` + `rocker_base_cap.stl`) with an internal ballast chamber sized for US quarters, M12 washers/nuts, or dry sand so tapping the bot rocks it while the QMI8658 IMU reacts!

3. **Interactive Web Hub v2 (`/web/`):**
   - **Three.js 3D Outfit & Rocker Viewer:** Loads all `21` binary STLs, lets you toggle Sunglasses, Headphones, Mini Top Hat, Party Hat, Translucent Halo Diffuser, switch between **Charging Dock** and **Weeble-Wobble Rocker Base**, and click **Tap to Rock Base!** to watch the damped wobble physics.
   - **466×466 Live Eye Simulator:** Test Shake+Particles, Desk-Knock Peek, Mic Clap, Music Groove, Magic 8-Ball/D6/D20, and Nightstand Clock / Pomodoro Flip Mode right in your browser.

---

## 1. Ready-to-Print Bambu Lab P1S Plates

### Option A: One-Color Matte Black Pre-Sliced `.gcode.3mf` (Ready for P1S MicroSD Card / Bambu Handy!)
Already sliced by Bambu Studio (`Bambu Lab P1S 0.4 nozzle`, `0.20 mm`, 4 walls, `15%` Gyroid, Textured PEI `55 °C`, `220 °C` PLA Matte, auto tree supports on build plate only):

1. **[EYES_1_Core_And_Accessories_Black_P1S.gcode.3mf](./cad/exports/sliced/EYES_1_Core_And_Accessories_Black_P1S.gcode.3mf)** — **8 parts on 1 plate** (`2h 57m`, `92.1 g`)
2. **[EYES_2_Dock_And_All_3_Shells_Black_P1S.gcode.3mf](./cad/exports/sliced/EYES_2_Dock_And_All_3_Shells_Black_P1S.gcode.3mf)** — **6 parts on 1 plate** (`4h 50m`, `165.9 g`)
3. **[EYES_3_Phase2_Accessories_Rocker_Black_P1S.gcode.3mf](./cad/exports/sliced/EYES_3_Phase2_Accessories_Rocker_Black_P1S.gcode.3mf)** — **All 7 Phase 2 parts on 1 plate** (`110.6 g`: Rocker Base + Cap + Sunglasses + Headphones + Mini Top Hat + Party Hat + Halo Ring)
4. **[EYES_4_Avocado_Standing_Black_P1S.gcode.3mf](./cad/exports/sliced/EYES_4_Avocado_Standing_Black_P1S.gcode.3mf)** — **Standing Articulated Avocado Buddy on 1 plate** (`1h 16m`, `46.2 g`, **0 supports**: Avocado Pear Shell + Cute Leaf & Stem + Left & Right Articulated Standing Legs!)

Upload all 3 straight to your P1S microSD card over LAN FTPS (then launch from **Bambu Handy → Devices → MicroSD Card → Models**):
```bash
cd /Users/yuliavostrikova/cdima/eyes
./scripts/upload_to_p1s.sh <PRINTER_IP> <8_DIGIT_ACCESS_CODE>
```

### Option B: Zero-AMS Multi-Color Geometry Plates (`cad/exports/plates/`)
Open directly in Bambu Studio by color:
- `plate1_core_and_dock_charcoal.3mf` (Core + Dock — Matte Charcoal)
- `plate2_grinchy_green.3mf` (Grinchy + Fur Crown — Apple Green)
- `plate3_grinchy_hat_red_and_white.3mf` (Santa Hat — Red + White)
- `plate4_pup_tan_and_antler.3mf` (Scruffy Pup + Twig Antler — Tan + Walnut)
- `plate5_cyber_telemetry_charcoal.3mf` (Cyber Telemetry Gauge — Charcoal)
- `plate6_phase2_accessories_and_rocker.3mf` (Rocker Base + Sunglasses + Headphones + Mini Top Hat + Party Hat + Halo Diffuser Ring)
- `plate7_avocado_standing_buddy.3mf` (Standing Avocado Shell + Cute Leaf & Stem + Left/Right Articulated Legs — zero-AMS Green/Brown!)

---

## 2. Flash Verified Firmware v2.0 Once Your Board Arrives Today

> **Safety Reminder:** Always check `803040` LiPo **RED (`+`) / BLACK (`-`)** polarity against the Waveshare `BAT` silkscreen before plugging in! See [`hardware/LIPO_POLARITY_SAFETY.md`](./hardware/LIPO_POLARITY_SAFETY.md).

```bash
cd /Users/yuliavostrikova/cdima/eyes
./.venv-pio/bin/esptool --chip esp32s3 --port /dev/cu.usbmodem* --baud 921600 \
  write-flash --flash-mode qio --flash-freq 80m --flash-size 16MB \
  0x0 firmware/release/eyes_merged_0x0.bin
```

### Verified v2.0 Release Checksums (SHA-256)
- `firmware/release/eyes_merged_0x0.bin` (`1.1 MB`): `fe08c5dd81a7e90e3fb95d11210e77f488b7a1b38e3934489beb8d9065d574d3`
- `firmware/release/firmware.bin` (`1.1 MB`): `2b3f463230526cde6e0596e71456397ba4596d23232f2e65a51a76b77311a840`

---

## 3. Open the Interactive Web Hub

- **Live GitHub Pages:** **`https://cdima.github.io/eyes/`**
- **Local Preview:**
  ```bash
  cd /Users/yuliavostrikova/cdima/eyes
  python3 -m http.server 8000
  # Open http://localhost:8000/web/
  ```
