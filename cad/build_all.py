#!/usr/bin/env python3
"""
EYES Desk Companion — Parametric CAD Build & Export Pipeline

Generates all 13 parametric parts using build123d, exports watertight binary STLs
into /cad/exports/stl/, packs 5 Bambu Lab P1S-oriented .3mf build plates into
/cad/exports/plates/, and emits /cad/exports/manifest.json for both the verification
suite and the interactive Three.js 3D web viewer.
"""

from __future__ import annotations

import json
import math
import sys
from pathlib import Path
from typing import Callable, Dict, List, Tuple

# Ensure repository root is on sys.path
REPO_ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO_ROOT))

from build123d import Color, Mesher, Part, export_stl  # noqa: E402
from cad import params as P  # noqa: E402
from cad.core.universal_core import build_core_backplate, build_core_body, build_core_bulkhead  # noqa: E402
from cad.shells.charging_dock import (  # noqa: E402
    build_charging_dock_base,
    build_charging_dock_cap,
)
from cad.shells.accessories_pack import (  # noqa: E402
    build_acc_halo_diffuser_ring,
    build_acc_headphones_band,
    build_acc_mini_top_hat,
    build_acc_party_hat,
    build_acc_sunglasses,
)
from cad.shells.rocker_base import (  # noqa: E402
    build_rocker_base_body,
    build_rocker_base_cap,
)
from cad.shells.avocado_shell import (  # noqa: E402
    build_avocado_arm_left,
    build_avocado_arm_right,
    build_avocado_flesh_insert,
    build_avocado_leaf_stem,
    build_avocado_leg_left,
    build_avocado_leg_right,
    build_avocado_shell,
)
from cad.shells.cat_shell import (  # noqa: E402
    build_cat_ear_inlay_left,
    build_cat_ear_inlay_right,
    build_cat_face_ring,
    build_cat_shell,
    build_cat_tail_stand,
)
from cad.shells.cyber_telemetry_shell import build_cyber_telemetry_shell  # noqa: E402
from cad.shells.grinchy_shell import (  # noqa: E402
    build_grinchy_fur_crown,
    build_grinchy_hat_body,
    build_grinchy_hat_brim,
    build_grinchy_hat_pom,
    build_grinchy_shell,
)
from cad.shells.pup_shell import (  # noqa: E402
    build_pup_antler_band,
    build_pup_ear_left,
    build_pup_ear_right,
    build_pup_shell,
)

EXPORTS_DIR = REPO_ROOT / "cad" / "exports"
STL_DIR = EXPORTS_DIR / "stl"
PLATES_DIR = EXPORTS_DIR / "plates"


# Part definitions:
#   key -> {builder, group, label, filament, color, assembly_pos, assembly_rot_deg, explode_offset}
#
# Assembly Coordinate System for Three.js viewer:
#   AMOLED front glass faces +Z, centered around (0, 56, 12) when perched in the dock.
#   Wait: keep assembly origin cleanly at the center of the Universal Core front face (0, 0, 0),
#   with +Z = forward (eyes), +Y = up (crown/hat/antler), +X = right!
#   Remember: parts built face-down on Z=0 have front at Z=0 and rear at +Z, so rotating
#   180° around Y flips front (+Z) cleanly while keeping +Y up!
PART_SPECS: Dict[str, dict] = {
    "core_body": {
        "builder": build_core_body,
        "group": "core",
        "label": "Universal Core Chassis (Zero-Support)",
        "filament": "Matte Charcoal PLA",
        "color": "#2A2E35",
        "assembly_pos": [0.0, 0.0, 0.0],
        "assembly_rot_deg": [0.0, 180.0, 0.0],
        "explode_offset": [0.0, 0.0, 0.0],
    },
    "core_bulkhead": {
        "builder": build_core_bulkhead,
        "group": "core",
        "label": "Core Anti-Puncture LiPo Bulkhead Disc",
        "filament": "Matte Charcoal PLA",
        "color": "#343A44",
        "assembly_pos": [0.0, 0.0, -12.8],
        "assembly_rot_deg": [0.0, 180.0, 0.0],
        "explode_offset": [0.0, 0.0, -14.0],
    },
    "core_backplate": {
        "builder": build_core_backplate,
        "group": "core",
        "label": "Core Speaker Acoustic Backplate",
        "filament": "Matte Charcoal PLA",
        "color": "#23272D",
        "assembly_pos": [0.0, 0.0, -(P.CORE_TOTAL_H)],
        "assembly_rot_deg": [0.0, 0.0, 0.0],
        "explode_offset": [0.0, 0.0, -28.0],
    },
    "grinchy_shell": {
        "builder": build_grinchy_shell,
        "group": "grinchy",
        "label": "Grinchy Furrowed Faceplate",
        "filament": "Apple Green PLA Matte",
        "color": "#5CB83C",
        "assembly_pos": [0.0, 0.0, P.SHELL_FRONT_THICK],
        "assembly_rot_deg": [0.0, 180.0, 0.0],
        "explode_offset": [0.0, 0.0, 26.0],
    },
    "grinchy_fur_crown": {
        "builder": build_grinchy_fur_crown,
        "group": "grinchy",
        "label": "Grinchy Tufted Fur Crown",
        "filament": "Apple Green PLA Matte",
        "color": "#5CB83C",
        "assembly_pos": [0.0, P.SHELL_OUTER_D / 2.0 + 1.5, -8.5],
        "assembly_rot_deg": [-90.0, 0.0, 0.0],
        "explode_offset": [0.0, 26.0, 22.0],
    },
    "grinchy_hat_body": {
        "builder": build_grinchy_hat_body,
        "group": "grinchy_hat",
        "label": "Santa Hat Body (Red)",
        "filament": "Scarlet Red PLA Matte",
        "color": "#D9363E",
        "assembly_pos": [0.0, P.SHELL_OUTER_D / 2.0 + 2.0, -8.5],
        "assembly_rot_deg": [-90.0, 0.0, 0.0],
        "explode_offset": [0.0, 44.0, 24.0],
    },
    "grinchy_hat_brim": {
        "builder": build_grinchy_hat_brim,
        "group": "grinchy_hat",
        "label": "Santa Hat Fur Brim (White)",
        "filament": "Ivory White PLA Matte",
        "color": "#F3F4F6",
        "assembly_pos": [0.0, P.SHELL_OUTER_D / 2.0 + 1.2, -8.5],
        "assembly_rot_deg": [-90.0, 0.0, 0.0],
        "explode_offset": [0.0, 32.0, 24.0],
    },
    "grinchy_hat_pom": {
        "builder": build_grinchy_hat_pom,
        "group": "grinchy_hat",
        "label": "Santa Hat Pom-Pom (White)",
        "filament": "Ivory White PLA Matte",
        "color": "#F3F4F6",
        "assembly_pos": [24.0, P.SHELL_OUTER_D / 2.0 + 30.0, -8.5],
        "assembly_rot_deg": [0.0, 0.0, -65.0],
        "explode_offset": [16.0, 56.0, 24.0],
    },
    "pup_shell": {
        "builder": build_pup_shell,
        "group": "pup",
        "label": "Scruffy Pup Head Shell",
        "filament": "Caramel Tan PLA Matte",
        "color": "#C68B59",
        "assembly_pos": [0.0, 0.0, P.SHELL_FRONT_THICK],
        "assembly_rot_deg": [0.0, 180.0, 0.0],
        "explode_offset": [0.0, 0.0, 26.0],
    },
    "pup_ear_left": {
        "builder": build_pup_ear_left,
        "group": "pup",
        "label": "Pup Left Semi-Perked Ear",
        "filament": "Caramel Tan PLA Matte",
        "color": "#B87A48",
        "assembly_pos": [-(P.SHELL_OUTER_D / 2.0 - 2.0), 14.0, -8.5],
        "assembly_rot_deg": [0.0, 180.0, 0.0],
        "explode_offset": [-26.0, 10.0, 22.0],
    },
    "pup_ear_right": {
        "builder": build_pup_ear_right,
        "group": "pup",
        "label": "Pup Right Floppy Ear",
        "filament": "Caramel Tan PLA Matte",
        "color": "#B87A48",
        "assembly_pos": [P.SHELL_OUTER_D / 2.0 - 2.0, 10.5, -8.5],
        "assembly_rot_deg": [0.0, 0.0, 0.0],
        "explode_offset": [26.0, 8.0, 22.0],
    },
    "pup_antler_band": {
        "builder": build_pup_antler_band,
        "group": "pup",
        "label": "Pup Single-Antler Headband",
        "filament": "Dark Walnut Brown PLA Matte",
        "color": "#6B4423",
        "assembly_pos": [0.0, 0.5, -14.5],
        "assembly_rot_deg": [0.0, 0.0, 0.0],
        "explode_offset": [0.0, 32.0, 20.0],
    },
    "cyber_telemetry_shell": {
        "builder": build_cyber_telemetry_shell,
        "group": "cyber",
        "label": "Cyber Telemetry Gauge Shell",
        "filament": "Titanium Charcoal PLA",
        "color": "#454D59",
        "assembly_pos": [0.0, 0.0, P.SHELL_FRONT_THICK],
        "assembly_rot_deg": [0.0, 180.0, 0.0],
        "explode_offset": [0.0, 0.0, 26.0],
    },
    "charging_dock_base": {
        "builder": build_charging_dock_base,
        "group": "dock",
        "label": "Universal Charging Dock Cradle (Zero-Support)",
        "filament": "Matte Charcoal PLA",
        "color": "#1E2228",
        "assembly_pos": [0.0, -48.0, -14.0],
        "assembly_rot_deg": [-90.0, 0.0, 0.0],
        "explode_offset": [0.0, -26.0, -8.0],
    },
    "charging_dock_cap": {
        "builder": build_charging_dock_cap,
        "group": "dock",
        "label": "Dock Weighted Ballast Tray (Open-Top)",
        "filament": "Matte Charcoal PLA",
        "color": "#181B20",
        "assembly_pos": [0.0, -56.5, -14.0],
        "assembly_rot_deg": [-90.0, 0.0, 0.0],
        "explode_offset": [0.0, -52.0, -8.0],
    },
    # --- Phase 2 Snap-On Accessories & Rocker Base ---
    "acc_sunglasses": {
        "builder": build_acc_sunglasses,
        "group": "acc_sunglasses",
        "label": "Aviator / Pixel Sunglasses",
        "filament": "Matte Charcoal PLA",
        "color": "#16191F",
        "assembly_pos": [0.0, 0.5, P.SHELL_FRONT_THICK + 3.4],
        "assembly_rot_deg": [0.0, 180.0, 0.0],
        "explode_offset": [0.0, 0.0, 52.0],
    },
    "acc_headphones_band": {
        "builder": build_acc_headphones_band,
        "group": "acc_headphones",
        "label": "Over-Ear Headphones Band",
        "filament": "Matte Charcoal / Red PLA",
        "color": "#E11D48",
        "assembly_pos": [0.0, 0.0, -14.5],
        "assembly_rot_deg": [0.0, 0.0, 0.0],
        "explode_offset": [0.0, 26.0, 12.0],
    },
    "acc_mini_top_hat": {
        "builder": build_acc_mini_top_hat,
        "group": "acc_top_hat",
        "label": "Magnetic Mini Top Hat",
        "filament": "Matte Black PLA",
        "color": "#1C2026",
        "assembly_pos": [0.0, P.SHELL_OUTER_D / 2.0 + 1.8, -8.5],
        "assembly_rot_deg": [-90.0, 0.0, 0.0],
        "explode_offset": [0.0, 42.0, 18.0],
    },
    "acc_party_hat": {
        "builder": build_acc_party_hat,
        "group": "acc_party_hat",
        "label": "Magnetic Party Hat",
        "filament": "Electric Cyan / Gold PLA",
        "color": "#06B6D4",
        "assembly_pos": [0.0, P.SHELL_OUTER_D / 2.0 + 1.8, -8.5],
        "assembly_rot_deg": [-90.0, 0.0, 0.0],
        "explode_offset": [0.0, 46.0, 18.0],
    },
    "acc_halo_diffuser_ring": {
        "builder": build_acc_halo_diffuser_ring,
        "group": "acc_diffuser",
        "label": "Translucent Halo Diffuser Ring",
        "filament": "Translucent White/Green PLA",
        "color": "#D9F99D",
        "assembly_pos": [0.0, 0.0, P.SHELL_FRONT_THICK + 1.2],
        "assembly_rot_deg": [0.0, 180.0, 0.0],
        "explode_offset": [0.0, 0.0, 40.0],
    },
    "rocker_base_body": {
        "builder": build_rocker_base_body,
        "group": "rocker",
        "label": "Weeble-Wobble Rocker Base",
        "filament": "Matte Charcoal PLA",
        "color": "#242A33",
        "assembly_pos": [0.0, -72.0, -14.0],
        "assembly_rot_deg": [-90.0, 0.0, 0.0],
        "explode_offset": [0.0, -34.0, -8.0],
    },
    "rocker_base_cap": {
        "builder": build_rocker_base_cap,
        "group": "rocker",
        "label": "Rocker Base Magnetic Cradle Cap",
        "filament": "Matte Charcoal PLA",
        "color": "#333B47",
        "assembly_pos": [0.0, -49.5, -14.0],
        "assembly_rot_deg": [-90.0, 0.0, 0.0],
        "explode_offset": [0.0, -18.0, -4.0],
    },
    # --- Phase 3/4 True 3D Sculpted Articulated Avocado Pack (Ligurio-Inspired) ---
    "avocado_shell": {
        "builder": build_avocado_shell,
        "group": "avocado",
        "label": "Avocado 3D Outer Skin Shell",
        "filament": "Dark Forest Green PLA Matte",
        "color": "#2A5A1B",
        "assembly_pos": [0.0, 0.0, -38.8],
        "assembly_rot_deg": [0.0, 0.0, 0.0],
        "explode_offset": [0.0, 0.0, -24.0],
    },
    "avocado_flesh_insert": {
        "builder": build_avocado_flesh_insert,
        "group": "avocado",
        "label": "Avocado Butter-Yellow Flesh Insert",
        "filament": "Butter Yellow / Lime PLA Matte",
        "color": "#E6EF6C",
        "assembly_pos": [0.0, 0.0, 3.7],
        "assembly_rot_deg": [0.0, 180.0, 0.0],
        "explode_offset": [0.0, 0.0, 32.0],
    },
    "avocado_leaf_stem": {
        "builder": build_avocado_leaf_stem,
        "group": "avocado",
        "label": "Avocado Sculpted Leaf & Stem",
        "filament": "Bright Leaf Green PLA Matte",
        "color": "#57B82F",
        "assembly_pos": [0.0, 54.5, -16.0],
        "assembly_rot_deg": [0.0, 0.0, 0.0],
        "explode_offset": [0.0, 28.0, 8.0],
    },
    "avocado_leg_left": {
        "builder": build_avocado_leg_left,
        "group": "avocado",
        "label": "Avocado 3-Link Articulated Left Leg",
        "filament": "Warm Espresso Brown PLA Matte",
        "color": "#6E472B",
        "assembly_pos": [-20.5, -39.5, -14.8],
        "assembly_rot_deg": [0.0, 90.0, -90.0],
        "explode_offset": [-12.0, -26.0, 8.0],
    },
    "avocado_leg_right": {
        "builder": build_avocado_leg_right,
        "group": "avocado",
        "label": "Avocado 3-Link Articulated Right Leg",
        "filament": "Warm Espresso Brown PLA Matte",
        "color": "#6E472B",
        "assembly_pos": [20.5, -39.5, -14.8],
        "assembly_rot_deg": [0.0, -90.0, -90.0],
        "explode_offset": [12.0, -26.0, 8.0],
    },
    "avocado_arm_left": {
        "builder": build_avocado_arm_left,
        "group": "avocado",
        "label": "Avocado Cute Waving Left Arm",
        "filament": "Warm Espresso Brown PLA Matte",
        "color": "#6E472B",
        "assembly_pos": [-40.5, 9.5, -16.0],
        "assembly_rot_deg": [0.0, 0.0, 0.0],
        "explode_offset": [-26.0, 6.0, 8.0],
    },
    "avocado_arm_right": {
        "builder": build_avocado_arm_right,
        "group": "avocado",
        "label": "Avocado Cute Waving Right Arm",
        "filament": "Warm Espresso Brown PLA Matte",
        "color": "#6E472B",
        "assembly_pos": [40.5, 9.5, -16.0],
        "assembly_rot_deg": [0.0, 0.0, 0.0],
        "explode_offset": [26.0, 6.0, 8.0],
    },
    # --- Phase 4 True 3D Kawaii Cat ("Neko Buddy") Pack ---
    "cat_shell": {
        "builder": build_cat_shell,
        "group": "cat",
        "label": "Neko 3D Chubby Cat Shell",
        "filament": "Ivory Cream / Matte Black PLA",
        "color": "#F4EFE6",
        "assembly_pos": [0.0, 0.0, -38.0],
        "assembly_rot_deg": [0.0, 0.0, 0.0],
        "explode_offset": [0.0, 0.0, -24.0],
    },
    "cat_face_ring": {
        "builder": build_cat_face_ring,
        "group": "cat",
        "label": "Neko Snap-In Front Bezel Ring",
        "filament": "Ivory White PLA Matte",
        "color": "#FFFFFF",
        "assembly_pos": [0.0, 0.0, 3.4],
        "assembly_rot_deg": [0.0, 180.0, 0.0],
        "explode_offset": [0.0, 0.0, 30.0],
    },
    "cat_ear_inlay_left": {
        "builder": build_cat_ear_inlay_left,
        "group": "cat",
        "label": "Neko Left Pink Ear Inlay",
        "filament": "Sakura Pink PLA Matte",
        "color": "#F48FB1",
        "assembly_pos": [-25.5, 33.8, 3.1],
        "assembly_rot_deg": [0.0, 180.0, -28.0],
        "explode_offset": [-12.0, 16.0, 34.0],
    },
    "cat_ear_inlay_right": {
        "builder": build_cat_ear_inlay_right,
        "group": "cat",
        "label": "Neko Right Pink Ear Inlay",
        "filament": "Sakura Pink PLA Matte",
        "color": "#F48FB1",
        "assembly_pos": [25.5, 33.8, 3.1],
        "assembly_rot_deg": [0.0, 180.0, 28.0],
        "explode_offset": [12.0, 16.0, 34.0],
    },
    "cat_tail_stand": {
        "builder": build_cat_tail_stand,
        "group": "cat",
        "label": "Neko Curled Tail Kickstand",
        "filament": "Ivory Cream / Matte Black PLA",
        "color": "#E8DFD1",
        "assembly_pos": [-3.6, -23.5, -36.5],
        "assembly_rot_deg": [0.0, 90.0, 0.0],
        "explode_offset": [0.0, -6.0, -52.0],
    },
}


# Bambu Lab P1S (256x256mm) Zero-AMS Build Plates
# Each entry maps plate filename -> list of (part_key, plate_x_mm, plate_y_mm)
PLATE_LAYOUTS: Dict[str, List[Tuple[str, float, float]]] = {
    "plate1_core_and_dock_charcoal.3mf": [
        ("core_body", -58.0, -56.0),
        ("core_backplate", 58.0, -56.0),
        ("core_bulkhead", 0.0, -4.0),
        ("charging_dock_base", -54.0, 58.0),
        ("charging_dock_cap", 54.0, 58.0),
    ],
    "plate2_grinchy_green.3mf": [
        ("grinchy_shell", -20.0, 0.0),
        ("grinchy_fur_crown", 48.0, 0.0),
    ],
    "plate3_grinchy_hat_red_and_white.3mf": [
        ("grinchy_hat_body", -36.0, 0.0),
        ("grinchy_hat_brim", 28.0, -18.0),
        ("grinchy_hat_pom", 28.0, 26.0),
    ],
    "plate4_pup_tan_and_antler.3mf": [
        ("pup_shell", -42.0, -44.0),
        ("pup_ear_left", 42.0, -46.0),
        ("pup_ear_right", 42.0, 8.0),
        ("pup_antler_band", -34.0, 14.0),
    ],
    "plate5_cyber_telemetry_charcoal.3mf": [
        ("cyber_telemetry_shell", 0.0, 0.0),
    ],
    "plate6_phase2_accessories_and_rocker.3mf": [
        ("rocker_base_body", -62.0, -62.0),
        ("rocker_base_cap", 26.0, -62.0),
        ("acc_mini_top_hat", 90.0, -68.0),
        ("acc_headphones_band", -48.0, 22.0),
        ("acc_halo_diffuser_ring", 54.0, 24.0),
        ("acc_sunglasses", -56.0, 86.0),
        ("acc_party_hat", 44.0, 88.0),
    ],
    "plate7_avocado_v2_3d_articulated.3mf": [
        ("avocado_shell", -56.0, -12.0),
        ("avocado_flesh_insert", 46.0, -16.0),
        ("avocado_leaf_stem", -56.0, 68.0),
        ("avocado_leg_left", 16.0, 64.0),
        ("avocado_leg_right", 16.0, 94.0),
        ("avocado_arm_left", -8.0, 54.0),
        ("avocado_arm_right", -8.0, 84.0),
    ],
    "plate8_neko_cat_3d_buddy.3mf": [
        ("cat_shell", -48.0, -10.0),
        ("cat_face_ring", 54.0, -10.0),
        ("cat_tail_stand", -22.0, 68.0),
        ("cat_ear_inlay_left", 42.0, 64.0),
        ("cat_ear_inlay_right", 68.0, 64.0),
    ],
}


def hex_to_color(hex_str: str) -> Color:
    h = hex_str.lstrip("#")
    r, g, b = (int(h[i : i + 2], 16) / 255.0 for i in (0, 2, 4))
    return Color(r, g, b, 1.0)


def main() -> int:
    STL_DIR.mkdir(parents=True, exist_ok=True)
    PLATES_DIR.mkdir(parents=True, exist_ok=True)

    built_parts: Dict[str, Part] = {}
    manifest_parts: List[dict] = []

    print(f"=== EYES Parametric CAD Pipeline ({len(PART_SPECS)} parts) ===")
    for key, spec in PART_SPECS.items():
        builder: Callable[[], Part] = spec["builder"]
        print(f"  [BUILD] {key} ({spec['label']}) ...", end=" ", flush=True)
        part = builder()
        bb = part.bounding_box()
        dims = [round(bb.size.X, 2), round(bb.size.Y, 2), round(bb.size.Z, 2)]
        vol_cm3 = round(part.volume / 1000.0, 2)
        est_grams = round(vol_cm3 * 1.24 * 0.42, 1)  # ~15% gyroid + 4 walls effective fill ratio

        part.label = key
        part.color = hex_to_color(spec["color"])
        built_parts[key] = part

        stl_path = STL_DIR / f"{key}.stl"
        export_stl(part, str(stl_path), tolerance=0.05, angular_tolerance=0.15)
        print(f"OK | {dims[0]}x{dims[1]}x{dims[2]} mm | {vol_cm3} cm3 (~{est_grams}g)")

        manifest_parts.append(
            {
                "id": key,
                "label": spec["label"],
                "group": spec["group"],
                "filament": spec["filament"],
                "color": spec["color"],
                "stl": f"cad/exports/stl/{key}.stl",
                "dims_mm": dims,
                "volume_cm3": vol_cm3,
                "est_weight_g": est_grams,
                "assembly_pos": spec["assembly_pos"],
                "assembly_rot_deg": spec["assembly_rot_deg"],
                "explode_offset": spec["explode_offset"],
            }
        )

    print("\n=== Exporting Bambu Lab P1S .3mf Plates ===")
    manifest_plates: List[dict] = []
    for plate_name, layout in PLATE_LAYOUTS.items():
        mesher = Mesher()
        plate_parts_meta = []
        total_g = 0.0
        for part_key, px, py in layout:
            # Place on Bambu P1S build plate centered at (128, 128)
            p_copy = built_parts[part_key].moved(
                built_parts[part_key].location
            ) if False else built_parts[part_key].translate((128.0 + px, 128.0 + py, 0.0))
            p_copy.label = part_key
            p_copy.color = hex_to_color(PART_SPECS[part_key]["color"])
            mesher.add_shape(p_copy, linear_deflection=0.05, angular_deflection=0.15)
            plate_parts_meta.append(part_key)
            for mp in manifest_parts:
                if mp["id"] == part_key:
                    total_g += mp["est_weight_g"]

        plate_path = PLATES_DIR / plate_name
        mesher.write(str(plate_path))
        print(f"  [3MF] {plate_name} -> {len(layout)} parts (~{total_g:.1f}g)")
        manifest_plates.append(
            {
                "file": f"cad/exports/plates/{plate_name}",
                "name": plate_name,
                "parts": plate_parts_meta,
                "est_weight_g": round(total_g, 1),
            }
        )

    manifest = {
        "project": "EYES Desk Companion",
        "board": "Waveshare ESP32-S3-Touch-AMOLED-1.75 (SKU 31261)",
        "printer": "Bambu Lab P1S (256x256x256 mm)",
        "tolerances_mm": {
            "min_wall": P.MIN_WALL,
            "snap_clearance": P.SNAP_CLEARANCE,
            "magnet_press_fit_diameter": P.MAG_POCKET_D,
            "magnet_press_fit_depth": P.MAG_POCKET_H,
        },
        "parts": manifest_parts,
        "plates": manifest_plates,
    }
    manifest_path = EXPORTS_DIR / "manifest.json"
    manifest_path.write_text(json.dumps(manifest, indent=2))
    print(f"\nWrote manifest: {manifest_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
