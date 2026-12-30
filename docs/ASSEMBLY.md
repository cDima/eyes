# Step-by-Step Zero-Solder Assembly Guide

Time required: **10–15 minutes**. Tools required: **None** (optional: multimeter for LiPo polarity check, CA superglue gel for magnets, Kapton/foam tape).

---

## Step 1: Magnet Polarity Convention (CRITICAL!)

To guarantee every Character Shell, Hat, Antler, and the Charging Dock snap together interchangeably without ever repelling, follow **one simple polarity rule**:

> **THE EYES POLARITY RULE:**
> - **CORE (`core_body` & `core_backplate`):** All magnets face **NORTH-OUT** (mark the outside face of a reference stack of N52 magnets with a Sharpie dot).
> - **SHELLS, HATS, ANTLERS & CHARGING DOCK:** All mating magnets face **SOUTH-IN** (attracted to the Sharpie-marked face of your reference stack).

### Install Core Magnets (6× `10 × 3 mm` N52)
1. Press **4× magnets** (Sharpie dot facing OUT) into the 4 perimeter flange pockets on `core_body.stl`.
2. Press **1× magnet** (Sharpie dot facing OUT) into the `12 o'clock` top accessory socket on `core_body.stl`.
3. Press **1× magnet** (Sharpie dot facing OUT) into the `6 o'clock` bottom dock seat on `core_body.stl`.

---

## Step 2: Mandatory LiPo Polarity Verification

> [!CAUTION]
> **DO NOT SKIP THIS STEP.** Read [`/hardware/LIPO_POLARITY_SAFETY.md`](../hardware/LIPO_POLARITY_SAFETY.md) before plugging the `803040` battery into your Waveshare board.

1. Confirm the `803040` battery's **RED (`+`)** and **BLACK (`-`)** leads match the **`+` / `-`** silkscreen next to the **`BAT`** MX1.25 connector on the back of the board.
2. Re-pin the MX1.25 plug if reversed (takes 60 seconds with a needle).
3. Do NOT plug the battery in yet until Step 4.

---

## Step 3: Flash & Bench-Test the Bare Board

Before enclosing the board, flash the firmware over USB-C and verify all hardware peripherals:
1. Plug the bare **Waveshare ESP32-S3-Touch-AMOLED-1.75** into your computer via USB-C.
2. Flash `/firmware/release/eyes_merged_0x0.bin` (see `README.md` or use the Web Serial Flasher).
3. Confirm the glowing yellow-green **Grinchy** eyes appear!
4. **Double-tap** the screen → tap **Debug** → verify all 7 I2C chips (`0x18, 0x20, 0x34, 0x40, 0x51, 0x5A, 0x6B`) report **OK**.
5. Unplug USB-C before final mechanical assembly.

---

## Step 4: Assemble the Universal Magnetic Core

1. **Seat the Waveshare Board:**
   - Align the board's **USB-C port** with the `6 o'clock` bottom cutout in `core_body.stl`.
   - Gently seat the AMOLED display face-down against the inner front bezel ledge (`Ø 44.4 mm` aperture). Verify the two top microphone ports align with the top rim pinholes and the `BOOT`/`PWR` buttons align with the side access slots.
2. **Connect Speaker & Battery:**
   - Plug the `8Ω 2W` speaker's MX1.25 plug into the **`SPK`** header on the board.
   - Plug the polarity-verified `803040` 1000mAh LiPo into the **`BAT`** header.
3. **Seat the Battery Safely:**
   - Route the battery wires through the side strain-relief channel into the rear rectangular battery bay (`42.4 × 31.6 × 9.0 mm`) behind the solid anti-puncture bulkhead.
   - Secure the `803040` cell gently with a small piece of removable foam tape (do not crush the leads).
4. **Seat the Speaker & Snap the Rear Cap:**
   - Place the `8Ω 2W` speaker face-out (facing the acoustic sound vents) inside the circular speaker cup of `core_backplate.stl`.
   - Align the `6 o'clock` USB-C notch on `core_backplate.stl` with `core_body.stl` and press firmly until the perimeter snap lip clicks flush around the entire circumference.

---

## Step 5: Assemble Your Character Shells

### Grinchy (Hero v1)
1. Press **4× magnets** into `grinchy_shell.stl` (test attraction against the Core first!) and **1× magnet** into the top crown pass-through if desired.
2. Snap `grinchy_fur_crown.stl` onto the top alignment dovetail/pegs of `grinchy_shell.stl`.
3. Assemble the detachable Santa Hat (zero AMS!):
   - Snap `grinchy_hat_brim.stl` (white) onto the lower rim of `grinchy_hat_body.stl` (red).
   - Snap `grinchy_hat_pom.stl` (white) onto the tip peg of `grinchy_hat_body.stl`.
   - Press **1× magnet** into the hat base pocket so it snaps magnetically onto Grinchy's `12 o'clock` crown socket!
4. Slide the completed Grinchy shell over the front of the Universal Core—the `6 o'clock` alignment key locks orientation and the 4 N52 magnets snap it home!

### Max-Type Scruffy Pup (Co-Hero v1)
1. Press **4× magnets** into `pup_shell.stl` (matching Core attraction).
2. Snap `pup_ear_left.stl` and `pup_ear_right.stl` into the asymmetrical side ear sockets (left ear slightly perked, right ear floppy-drooped).
3. Press **1× magnet** into `pup_antler_band.stl` (dark brown wooden-twig antler headband) and snap it onto the top crown magnet!

### Cyber Telemetry Shell (Bonus Desk Gauge)
1. Press **4× magnets** into `cyber_telemetry_shell.stl` and snap directly onto the Core for a sleek 15°-angled minimalist desk clock / telemetry gauge.

---

## Step 6: Assemble the Universal Charging Dock

1. Press **2× magnets** into the cradle recess of `charging_dock_base.stl` (confirm attraction to the bottom of the Core).
2. *(Optional)* Drop 2–4 heavy steel washers or M12 nuts into the underside ballast pocket so the dock stays planted when you lift your desk buddy off one-handed.
3. Route your USB-C cable through the rear/underside cable channel so the connector tip sits cleanly at the cradle slot.
4. Snap `charging_dock_cap.stl` into the underside of the dock and apply 4 self-adhesive silicone feet.

**Power On:** Hold the `PWR` button for 2 seconds (or set on the USB-C dock) — your EYES desk companion wakes up!
