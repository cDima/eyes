# Mechanical Envelope & CAD Design Reference

All parametric CAD assemblies in [`/cad/`](../cad/) derive directly from a single shared parameter file [`/cad/params.py`](../cad/params.py) so clearances, magnet pockets, and board retention tolerances stay synchronized across the Universal Core, Character Shells, and Charging Dock.

---

## 1. Waveshare ESP32-S3-Touch-AMOLED-1.75 (Bare Board, SKU 31261)

| Feature | Nominal Dimension | CAD Clearance / Pocket | Notes |
|---|---|---|---|
| **Outer Circular Assembly Diameter** | `Ø 48.96 mm` | `Ø 49.60 mm` (`+0.32 mm/side`) | Snug slip-fit inside Core front cradle with silicone/foam shim margin |
| **Active AMOLED Visible Aperture** | `Ø 43.76 mm` | `Ø 44.40 mm` bezel window | Leaves `0.32 mm` radial reveal so edge touch gestures remain unobstructed |
| **Bare Board + Display Stack Height** | `10.40 mm` | `11.00 mm` PCB bay depth | Seated flush against front bezel step (`1.60 mm` front flange) |
| **USB-C Receptacle Cutout** | `9.2 × 3.4 mm` port | `12.6 × 7.6 mm` overmold slot | Located at `6 o'clock` (bottom center, `-Y` / rear-bottom exit) to accommodate bulky USB-C plugs |
| **BOOT & PWR Tactile Buttons** | Side-edge SMD switches | `2 × Ø 4.0 mm` access ports + captive flex-plunger relief | Positioned on right/left perimeter flanks for tool-less finger or stylus press |
| **Dual Microphone Pinholes** | Front/top acoustic ports | `2 × Ø 1.6 mm` acoustic tunnels at `±22°` top rim | Direct unobstructed sound path through both Core and Character Shells |
| **MicroSD (TF) Card Slot** | Side-edge push-push slot | `14.5 × 3.4 mm` recessed access slot | Accessible on the Core side wall when the character shell is removed |

---

## 2. Internal Core Sub-Components

### 803040 LiPo Battery (`3.7V 1000mAh`)
- **Cell Dimensions:** `40.0 × 30.0 × 8.0 mm` (includes protection PCB fold at wire end; allow `+2.0 mm` length for wire exit).
- **CAD Battery Bay:** `42.4 × 31.6 × 9.0 mm` cushioned rectangular cavity directly behind the PCB divider bulkhead, with an anti-puncture solid `1.6 mm` floor separating the cell from all PCB solder joints!
- **Wire Channel:** `5.0 × 3.5 mm` strain-relieved slot routing the MX1.25 leads cleanly to the PCB battery header.

### 8Ω 2W Speaker Acoustic Chamber
- **Speaker Driver Envelope:** Fits Waveshare's bundled miniature `8Ω 2W` speaker (round `Ø 20–28 mm × 5.0 mm` or compact `20×14 mm` / `28 mm` circular capsule).
- **CAD Acoustic Chamber:** Rear sealed back-volume cavity (`Ø 29.0 mm × 6.4 mm`) behind the battery bulkhead with radial rear sound-vent louvres (`12 × 2.2 mm` slots) for clear, rattle-free retro chirps without muffled bass.
- **Speaker Wire Conduit:** `4.0 × 3.0 mm` internal channel routed alongside the battery bay.

---

## 3. Universal Magnetic & Mechanical Interface

### Core Exterior Envelope
- **Core Outer Diameter:** `Ø 56.0 mm` (wall thickness `≥ 2.4 mm` around PCB bay, `≥ 1.6 mm` everywhere).
- **Core Total Depth (Front Face to Rear Cap):** `34.0 mm` (front PCB bay `11.0 mm` + protective mid-wall `1.6 mm` + `803040` battery bay `9.4 mm` + speaker chamber & rear cap `12.0 mm`).
- **Two-Piece Core Assembly:**
  - `core_body.stl` — Main cylindrical chassis holding the AMOLED PCB, front bezel lip, battery cavity, and outer magnet ring.
  - `core_backplate.stl` — Twist-lock / snap-fit rear cap (`0.25 mm` radial clearance) with integrated acoustic speaker chamber, sound vents, and rear dock alignment ring.

### Magnet Pocket Standard (`N52 10 × 3 mm` Disc Magnets)
- **Nominal Magnet Size:** `Ø 10.00 mm × 3.00 mm`
- **Press-Fit Pocket Dimensions:** `Ø 10.18 mm × 3.15 mm` (`+0.18 mm` diametral press-fit clearance for Bambu Lab P1S 0.4 mm nozzle; add 1 drop of CA superglue if filament shrinks less).
- **Magnet Locations on Core:**
  - **4× Shell Ring Magnets** at `90°` intervals (`N, E, S, W` around rear perimeter flange) + **1× Top Accessory Magnet** (`12 o'clock` crown socket) for snap-on hats & antler headbands.
  - **2× Bottom Dock Magnets** recessed into the base flat (`6 o'clock` cradle interface) so the Core locks solidly onto the Universal Charging Dock with a satisfying tactile snap.
- **Index Keying:** Every character shell includes an integrated `3.0 × 1.8 mm` anti-rotation alignment key at `6 o'clock` so shells never twist crooked when tapping the touchscreen.

---

## 4. Printability Design Rules (Bambu Lab P1S — `256 × 256 × 256 mm`)

| Rule | Target Value | Enforced In |
|---|---|---|
| **Max Bounding Box** | `≤ 250 × 250 × 250 mm` | `verify_cad.py` |
| **Minimum Wall Thickness** | `≥ 1.60 mm` (4 perimeters @ 0.4 mm nozzle) | `cad/params.py` |
| **Snap-Fit Clearance** | `0.25 mm` (within `0.20–0.30 mm` spec) | `cad/params.py` |
| **Magnet Press-Fit** | `Ø 10.18 mm` (`+0.18 mm` over `10.0 mm`) | `cad/params.py` |
| **Zero-AMS Multi-Color** | Separate snap-in color sub-parts (e.g. red hat + white brim + white pom + green fur crown) | `cad/shells/*.py` |
| **Flat Bed Orientation** | Every exported STL sits flat on `Z = 0` to eliminate or minimize supports | `cad/build_all.py` |
