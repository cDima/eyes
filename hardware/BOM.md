# Bill of Materials (BOM) — EYES Desk Companion

Zero soldering is required for the complete build. Every electrical connection uses plug-in JST/MX1.25 headers or USB-C.

---

## 1. Electronics

| Qty | Component | Exact Spec / SKU | Notes | Est. Cost (USD) |
|---:|---|---|---|---|
| 1 | **Waveshare ESP32-S3-Touch-AMOLED-1.75** | Bare board, **SKU 31261** | Includes CO5300 466×466 AMOLED, CST9217 touch, AXP2101, QMI8658, ES8311, ES7210, PCF85063, TCA9554, and bundled 8Ω 2W speaker | $32–$38 |
| 1 | **3.7V 1000mAh LiPo Battery** | `803040` cell (`40 × 30 × 8 mm`), **MX1.25 2-pin** connector | **CHECK POLARITY BEFORE PLUGGING IN!** See [LIPO_POLARITY_SAFETY.md](./LIPO_POLARITY_SAFETY.md) | $6–$9 |
| 1 | **8Ω 2W Mini Speaker** | `Ø 20–28 mm`, MX1.25 2-pin | Usually included in the Waveshare SKU 31261 kit | Included ($2 spare) |
| 1 | **USB-C Data Cable** | Right-angle or straight, USB 2.0 data-capable | Must support data lines (not charge-only) for flashing & Web Serial | $4–$6 |
| 0–1 | **MicroSD (TF) Card** *(Optional)* | `4–32 GB`, FAT32 formatted | Optional for custom WAV sound packs (firmware synthesizes chimes natively without SD) | $5 |

---

## 2. Hardware & Magnets

| Qty | Component | Exact Spec | Where Used | Est. Cost (USD) |
|---:|---|---|---|---|
| 12–16 | **Neodymium Disc Magnets** | **`10 × 3 mm` N52** (axial magnetization) | 6× in Core (4 shell + 1 top accessory + 1 base), 4× per Character Shell, 1× per Hat/Antler accessory, 2× in Charging Dock | $8–$12 (pack of 20) |
| 1 | **Cyanoacrylate (CA) Superglue** *(Optional)* | Gel formula (e.g. Loctite Ultra Gel) | Optional dab inside magnet pockets & permanent felt/rubber feet | $4 |
| 4 | **Silicone Rubber Feet** *(Optional)* | `Ø 8 × 2 mm` self-adhesive dots | Recessed into underside of Universal Charging Dock for desk grip | $3 |
| 2–4 | **M12 Hex Nuts or Steel Washers** *(Optional)* | Heavy hardware ballast | Drop into the Charging Dock weight bay before snapping the dock base cap shut | $1 |

---

## 3. 3D Printing Filament (Bambu Lab P1S — PLA / PLA Matte)

All multi-color characters are split into separate snap-in parts so you can print everything on a **single-extruder P1S or with 0 AMS filament swaps per plate**!

| Filament Color | Recommended Material | Used For | Est. Weight |
|---|---|---|---|
| **Matte Charcoal / Black** | Bambu PLA Matte Charcoal | Universal Core (`core_body`, `core_backplate`), Cyber Telemetry Shell, Universal Charging Dock | ~92 g |
| **Lime / Grinch Green** | Bambu PLA Matte Apple Green / Grass Green | Grinchy Hero Shell (furrowed brow faceplate, fur crown tuft, smirk collar) | ~48 g |
| **Crimson / Holiday Red** | Bambu PLA Matte Scarlet Red | Grinchy detachable Santa Hat body | ~16 g |
| **Ivory / Matte White** | Bambu PLA Matte Ivory White | Santa Hat fur brim + pom-pom (separate snap-on parts!) | ~8 g |
| **Warm Caramel / Tan** | Bambu PLA Matte Latte Brown / Desert Tan | Max-type Pup Shell (snout/collar + asymmetrical floppy ears) | ~54 g |
| **Dark Walnut Brown** | Bambu PLA Matte Dark Brown | Pup single-antler headband & twig antler | ~12 g |

**Total Filament for Complete Core + All 3 Shells + Charging Dock:** ~230 g (~$5–$6 of PLA).
