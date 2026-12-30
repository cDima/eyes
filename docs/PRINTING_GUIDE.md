# 3D Printing Guide — Bambu Lab P1S (Zero-AMS Friendly)

Every STL and `.3mf` plate in [`/cad/exports/`](../cad/exports/) is parametrically engineered for the **Bambu Lab P1S (`256 × 256 × 256 mm`)** with `0.4 mm` nozzle, flat-down bed orientation, `≥ 1.6 mm` walls, and **zero AMS filament purges required**—every accent color snaps in as a dedicated piece!

---

## 1. Recommended Bambu Studio Slicer Settings

| Parameter | Core & Dock (Structural) | Character Shells & Accessories (Cosmetic) |
|---|---|---|
| **Printer** | Bambu Lab P1S (`0.4 mm` hardened/stainless nozzle) | Bambu Lab P1S (`0.4 mm` nozzle) |
| **Build Plate** | Textured PEI Plate (`55 °C`) | Textured PEI Plate (`55 °C`) |
| **Material** | Bambu PLA Matte / PLA Basic (or PETG for Dock) | Bambu PLA Matte (hides layer lines best!) |
| **Layer Height** | `0.20 mm` Standard | `0.16 mm` Optimal (smoother brows, fur & ears) |
| **Wall Loops** | `4` (`1.68 mm` walls — rock-solid magnet pockets) | `3–4` |
| **Sparse Infill** | `15%` Gyroid | `15%` Gyroid |
| **Supports** | **None needed** (oriented flat-down!) | **Tree (Auto), On Build Plate Only, 30° threshold** *(only for Grinchy fur crown overhang & Pup floppy ear tips)* |
| **Brim** | None (or Outer Brim `3 mm` on small hat pom-pom) | `3 mm` Outer Brim for small snap-in pieces (`grinchy_hat_pom`, `pup_antler`) |
| **Seam Position** | Aligned (Back) | Back |
| **XY Contour Compensation** | `0.00 mm` (clearances `0.25 mm` snap / `+0.18 mm` magnet already baked into CAD) | `0.00 mm` |

---

## 2. Plate-by-Plate Zero-AMS Print Plan

Open the ready-to-slice `.3mf` build plates in **Bambu Studio** directly from [`/cad/exports/plates/`](../cad/exports/plates/):

| Order | Plate File (`.3mf`) | Filament Color | Parts Included | Est. Time (P1S) | Est. Weight |
|---:|---|---|---|---|---|
| **1 (Print First!)** | `plate1_core_and_dock_charcoal.3mf` | Matte Charcoal / Black | `core_body`, `core_backplate`, `charging_dock_base`, `charging_dock_cap` | ~1h 55m | ~74 g |
| **2 (Hero v1)** | `plate2_grinchy_green.3mf` | Apple / Grinch Green | `grinchy_shell`, `grinchy_fur_crown` | ~1h 20m | ~48 g |
| **3 (Hero Hat)** | `plate3_grinchy_hat_red_and_white.3mf` | **Two single-color runs** (or 1 AMS swap): Red (`grinchy_hat_body`) + White (`grinchy_hat_brim`, `grinchy_hat_pom`) | Santa hat pieces (zero mid-layer purges!) | ~42m | ~24 g |
| **4 (Co-Hero Pup)** | `plate4_pup_tan_and_antler.3mf` | Caramel Tan (`pup_shell`, `pup_ear_left`, `pup_ear_right`) + Dark Brown (`pup_antler_band`) | Max-type Pup full shell + clip-on antler | ~1h 35m | ~66 g |
| **5 (Bonus Remix)** | `plate5_cyber_telemetry_charcoal.3mf` | Matte Charcoal / Silver | `cyber_telemetry_shell` | ~55m | ~34 g |

> **Zero-AMS Tip for Plates 3 & 4:** Either print the individual STLs one color at a time (e.g. `grinchy_hat_body.stl` in Red, then `grinchy_hat_brim.stl` + `grinchy_hat_pom.stl` in White) OR enable **"Print Sequence: By Object"** in Bambu Studio if you have an AMS—it performs **only ONE filament switch total** instead of 100+ layer purges!

---

## 3. Magnet Press-Fit Calibration Tip

All magnet pockets are designed at **`Ø 10.18 × 3.15 mm`** for standard **`10 × 3 mm` N52** discs (actual measured diameter of typical N52 discs is `9.85–10.00 mm`).
- Push each magnet flush using a flat wooden block or the back of a non-magnetic handle.
- If a magnet slides in loosely (varies slightly by PLA brand), place **1 tiny drop of gel CA superglue** at the bottom of the pocket before pressing it in.
- **ALWAYS double-check magnet polarity** against the Core before gluing! See [`ASSEMBLY.md`](./ASSEMBLY.md).
