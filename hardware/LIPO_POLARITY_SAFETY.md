# LiPo Battery Polarity & Safety Guide (`803040` / MX1.25)

> [!CAUTION]
> **STOP AND CHECK POLARITY BEFORE CONNECTING ANY LIPO BATTERY!**
> There is **NO universal standard** for wire polarity on 2-pin `MX1.25` (1.25 mm pitch) LiPo batteries purchased online. Roughly 50% of third-party `803040` cells are wired **reversed** compared to Waveshare's board header. Plugging a reversed LiPo into the AXP2101 battery header can permanently destroy the PMIC or cause rapid cell heating.

---

## 1. Visual Polarity Check (Mandatory — Takes 30 Seconds)

1. **Locate the Battery Header** on the back of the Waveshare ESP32-S3-Touch-AMOLED-1.75 PCB. It is clearly silkscreened **`BAT`** (do NOT confuse it with the adjacent 2-pin **`SPK`** speaker header!).
2. **Read the `+` and `-` Silkscreen Markings** printed directly next to the `BAT` MX1.25 receptacle on the PCB.
3. **Hold the Battery Plug** in the exact orientation it will insert (locking tabs/ribs aligned with the receptacle keying):
   - The **RED (`+`) wire** MUST align with the PCB **`+`** pin.
   - The **BLACK (`-`) wire** MUST align with the PCB **`-`** pin.

```text
   Waveshare PCB Back (BAT MX1.25 Header)
   ┌───────────────────────┐
   │   (+)           (-)   │   <-- Verify silkscreen on your PCB!
   │  [ Pin 1 ]   [ Pin 2 ]│
   └───┬───────────────┬───┘
       │               │
      RED            BLACK     <-- Must match! Verify with multimeter!
     (+3.7V)         (GND)
```

4. **Confirm With a Multimeter (Best Practice):**
   - Set multimeter to **DC Volts (`20V` range)**.
   - Touch the **red probe** to the metal crimp contact on the **RED wire** side and the **black probe** to the **BLACK wire** side.
   - Verify the reading is **positive `+3.6V` to `+4.2V`** (not `-3.8V`).

---

## 2. How to Safely Re-Pin a Reversed MX1.25 Connector (No Soldering!)

If your `803040` battery has RED and BLACK reversed relative to the PCB silkscreen:

1. **Work on ONE wire at a time** so the bare metal contacts can **NEVER** touch each other and short-circuit the cell.
2. Place the white plastic MX1.25 plug flat on the table with the small plastic retention flaps facing UP.
3. Use the tip of a sewing needle, tweezers, or an X-Acto blade to gently lift the tiny white plastic retention tab over the **RED** wire's crimp contact by ~0.5 mm (do not snap it off).
4. Gently pull the **RED** wire straight back out of the plastic housing and wrap its exposed metal tip temporarily with a tiny piece of electrical/Kapton tape.
5. Repeat for the **BLACK** wire, pull it out, and immediately insert it into the now-empty opposite slot until you hear/feel a subtle *click*.
6. Unwrap the **RED** wire and insert it into the remaining slot until it clicks securely.
7. Gently tug both wires to verify they are locked, then re-verify polarity visually and with a multimeter!

---

## 3. Electrical & Mechanical Safety Rules

- **Charge Rate:** The EYES firmware configures the **AXP2101** PMIC to **`4.20V`** cutoff and **`500 mA`** constant-current charge (`0.5C` for a `1000 mAh` `803040` cell), keeping cell temperature cool inside the enclosed 3D-printed housing.
- **Anti-Puncture Barrier:** Never omit the solid `1.6 mm` internal bulkhead inside `core_body.stl`. Never press the LiPo directly against sharp through-hole pins or PCB corners.
- **Zero-Glue Cell Mounting:** Hold the `803040` battery in its bay using a small strip of removable double-sided foam tape or Kapton tape—never permanent superglue, so the cell can be safely replaced in the future.
- **Inspect Before Use:** Never use a LiPo cell that is puffed/swollen, punctured, dented, or reads below `2.5V`.
- **Thermal Operating Range:** Do not leave the assembled desk buddy in direct hot car sunlight (`>50 °C` degrades both PLA and LiPo cells).
