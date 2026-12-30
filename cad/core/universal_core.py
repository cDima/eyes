"""
Universal Magnetic Core Housing for Waveshare ESP32-S3-Touch-AMOLED-1.75 (SKU 31261).

Parts generated (oriented flat on Z = 0 for support-free Bambu Lab P1S printing):
  1. core_body       — Main chassis with AMOLED bezel, PCB bay, anti-puncture bulkhead,
                       803040 LiPo bay, USB-C / BOOT / PWR / microSD / dual-mic cutouts,
                       and 6x N52 10x3mm magnet sockets (4 shell + top + bottom).
  2. core_backplate  — Snap-fit rear cover with integrated 8Ω 2W speaker acoustic chamber,
                       radial sound vents, and rear dock alignment ring.
"""

import math
from build123d import (
    Align,
    Axis,
    Box,
    BuildPart,
    BuildSketch,
    Circle,
    Cylinder,
    Location,
    Locations,
    Part,
    Plane,
    RectangleRounded,
    extrude,
    loft,
)
from cad import params as P


def _ground_to_z0(part: Part) -> Part:
    bb = part.bounding_box()
    if abs(bb.min.Z) > 1e-6:
        part = part.translate((0.0, 0.0, -bb.min.Z))
    return part


def _loft_circles(z0: float, r0: float, z1: float, r1: float) -> Part:
    with BuildPart() as bp:
        with BuildSketch(Plane.XY.offset(z0)):
            Circle(radius=r0)
        with BuildSketch(Plane.XY.offset(z1)):
            Circle(radius=r1)
        loft()
    return bp.part


def _extrude_rounded_rect(w: float, h: float, r: float, depth: float, z0: float = 0.0) -> Part:
    with BuildPart() as bp:
        with BuildSketch(Plane.XY.offset(z0)):
            RectangleRounded(w, h, radius=r)
        extrude(amount=depth)
    return bp.part


def build_core_body() -> Part:
    """
    Build the main Universal Core chassis (pure Algebra Mode booleans).
    Print orientation: front bezel face flat on Z = 0 (100% support-free).
    """
    flange_z0 = P.CORE_BODY_H - P.CORE_FLANGE_H  # 18.2 mm
    ramp_z0 = flange_z0 - (P.CORE_FLANGE_OD - P.CORE_OD) / 2.0  # 10.2 mm (45° ramp)

    # 1. Main cylindrical body
    part = Cylinder(
        radius=P.CORE_OD / 2.0,
        height=P.CORE_BODY_H,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    )

    # 2. Self-supporting 45-deg flare into rear magnetic flange
    part += _loft_circles(ramp_z0, P.CORE_OD / 2.0, flange_z0, P.CORE_FLANGE_OD / 2.0)

    # 3. Rear magnetic flange ring
    part += Cylinder(
        radius=P.CORE_FLANGE_OD / 2.0,
        height=P.CORE_FLANGE_H,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, flange_z0)))

    # 4. Anti-rotation index key rib at 6 o'clock (-Y) for Character Shells
    part += Box(
        P.INDEX_KEY_W,
        P.INDEX_KEY_H + 2.0,
        ramp_z0 - 2.2,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, -(P.CORE_OD / 2.0 + P.INDEX_KEY_H / 2.0 - 1.0), 2.2)))

    # --- SUBTRACTIONS ---
    # A. Front AMOLED visible aperture (Ø44.40 mm)
    part -= Cylinder(
        radius=P.BEZEL_APERTURE_D / 2.0,
        height=P.FRONT_LIP_THICK + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, -1.0)))

    # B. Waveshare PCB cradle bay (Ø49.60 mm x 11.0 mm)
    part -= Cylinder(
        radius=P.PCB_BAY_D / 2.0,
        height=P.PCB_BAY_DEPTH,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, P.FRONT_LIP_THICK)))

    # C. 803040 LiPo Battery bay behind 1.8 mm solid anti-puncture bulkhead
    bat_z0 = P.FRONT_LIP_THICK + P.PCB_BAY_DEPTH + P.BULKHEAD_THICK  # 14.6 mm
    part -= _extrude_rounded_rect(P.BAT_W, P.BAT_H, 4.0, P.BAT_D + 2.0, z0=bat_z0)

    # D. Wire pass-through slot through bulkhead (MX1.25 battery + speaker leads)
    part -= _extrude_rounded_rect(6.5, 4.8, 1.2, P.BULKHEAD_THICK + 1.4, z0=bat_z0 - P.BULKHEAD_THICK - 0.6).translate(
        (15.0, 9.0, 0.0)
    )

    # E. Rear backplate snap-fit mating step (Ø52.6 mm x 3.2 mm deep)
    part -= Cylinder(
        radius=26.3,
        height=4.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, P.CORE_BODY_H - 3.2)))

    # F. 6x N52 10x3mm Magnet pockets on rear flange (45/135/225/315 shell + 90 top + 270 bottom)
    for ang_deg in (*P.CORE_MAG_ANGLES, 90.0, 270.0):
        rad = math.radians(ang_deg)
        mx = P.CORE_MAG_RING_R * math.cos(rad)
        my = P.CORE_MAG_RING_R * math.sin(rad)
        part -= Cylinder(
            radius=P.MAG_POCKET_D / 2.0,
            height=P.MAG_POCKET_H + 1.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).locate(Location((mx, my, P.CORE_BODY_H - P.MAG_POCKET_H)))

    # G. USB-C cutout at 6 o'clock (-Y)
    part -= Box(
        P.USBC_SLOT_W,
        24.0,
        P.USBC_SLOT_H,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, -P.CORE_OD / 2.0, 5.2)))

    # H. BOOT (3 o'clock, +X) and PWR (9 o'clock, -X) tactile button access ports
    for sign in (-1.0, 1.0):
        part -= (
            Cylinder(radius=P.BTN_HOLE_D / 2.0, height=20.0)
            .rotate(Axis.Y, 90.0)
            .translate((sign * P.CORE_OD / 2.0, 0.0, 8.2))
        )

    # I. MicroSD (TF) card slot at 8 o'clock (-X, 30 deg below horizontal)
    sd_rad = math.radians(210.0)
    part -= (
        Box(22.0, P.SD_SLOT_W, P.SD_SLOT_H, align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.Z, 30.0)
        .translate((26.5 * math.cos(sd_rad), 26.5 * math.sin(sd_rad), 9.4))
    )

    # J. Dual-microphone front acoustic pinholes (±22 deg from 12 o'clock)
    for sign in (-1.0, 1.0):
        ang = math.radians(90.0 + sign * P.MIC_ANGLE_DEG)
        mx = 24.4 * math.cos(ang)
        my = 24.4 * math.sin(ang)
        part -= Cylinder(
            radius=P.MIC_HOLE_D / 2.0,
            height=P.FRONT_LIP_THICK + 3.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).locate(Location((mx, my, -1.0)))

    return _ground_to_z0(part)


def build_core_backplate() -> Part:
    """
    Snap-fit rear cap with integrated 8Ω 2W speaker acoustic chamber,
    radial rear sound vents, and dock alignment ring.
    Print orientation: flat rear outer face on Z = 0 (100% support-free).
    """
    outer_r = P.CORE_FLANGE_OD / 2.0        # 37.0 mm
    cap_wall = 2.2
    plug_r = 26.3 - P.SNAP_CLEARANCE        # 26.05 mm (0.25mm snap clearance)
    plug_h = 3.0

    # 1. Chamfered outer rear disc + main backplate wall
    part = _loft_circles(0.0, outer_r - 2.0, 2.0, outer_r)
    part += Cylinder(
        radius=outer_r,
        height=P.CORE_BACKPLATE_H - 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, 2.0)))

    # 2. Inner snap-fit mating plug engaging Core body
    part += Cylinder(
        radius=plug_r,
        height=plug_h,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, P.CORE_BACKPLATE_H)))

    # --- SUBTRACTIONS ---
    # A. Hollow interior clearance behind speaker cup
    part -= Cylinder(
        radius=plug_r - 2.4,
        height=plug_h + 4.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, cap_wall + P.SPK_CHAMBER_DEPTH)))

    # B. Sealed 8Ω 2W Speaker Acoustic Chamber (Ø29.0 mm)
    part -= Cylinder(
        radius=P.SPK_CHAMBER_D / 2.0,
        height=P.CORE_BACKPLATE_H + plug_h + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, cap_wall)))

    # C. Acoustic sound-vent grille slots on rear face
    part -= Cylinder(
        radius=3.2,
        height=cap_wall + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, -1.0)))

    for i in range(8):
        ang = i * 45.0
        rad = math.radians(ang)
        sx = 9.5 * math.cos(rad)
        sy = 9.5 * math.sin(rad)
        slot = _extrude_rounded_rect(7.2, 2.2, 0.9, cap_wall + 2.0, z0=-1.0).rotate(Axis.Z, ang).translate((sx, sy, 0.0))
        part -= slot

    # D. Rear perimeter dock alignment ring groove
    groove = (
        Cylinder(radius=21.5, height=1.2, align=(Align.CENTER, Align.CENTER, Align.MIN))
        - Cylinder(radius=19.2, height=2.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).locate(Location((0, 0, -0.4)))
    ).locate(Location((0.0, 0.0, -0.2)))
    part -= groove

    # E. USB-C cable relief notch at 6 o'clock (-Y)
    part -= Box(
        P.USBC_SLOT_W + 1.0,
        16.0,
        5.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, -outer_r + 3.0, P.CORE_BACKPLATE_H - 2.0)))

    return _ground_to_z0(part)
