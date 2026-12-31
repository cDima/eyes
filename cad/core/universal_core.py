"""
Universal Magnetic Core Housing for Waveshare ESP32-S3-Touch-AMOLED-1.75 (SKU 31261).

100% SUPPORT-FREE DFM Redesign (Zero ceilings, zero support scars!):
  1. core_body       — Main chassis printed flat front-bezel down (Z=0):
                       Ø44.4mm AMOLED aperture -> Ø49.6mm PCB bay -> 45° self-supporting
                       internal step to Ø52.6mm rear bay -> 45° self-supporting flare
                       into Ø74mm 6x N52 magnet flange! Zero mid-air ceilings!
  2. core_bulkhead   — 1.8mm flat anti-puncture separator disc with wire pass-through
                       notch that drops cleanly onto the internal step between PCB and
                       803040 LiPo battery (prints flat on Z=0 in 3 minutes!).
  3. core_backplate  — Snap-fit rear cover with integrated 8Ω 2W speaker acoustic chamber,
                       radial sound vents, and 45° V-groove dock alignment ring.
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


def _pitched_slot(w: float, length: float, h: float) -> Part:
    """Create a horizontal slot with a 45-degree gable roof so it prints 100% support-free!"""
    base_h = max(1.0, h - w / 2.0)
    roof_h = w / 2.0
    body = Box(w, length, base_h, align=(Align.CENTER, Align.CENTER, Align.MIN))
    # 45° pitched triangular prism roof along Y
    roof = (
        Box(w / math.sqrt(2.0), length, w / math.sqrt(2.0), align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.Y, 45.0)
        .translate((0.0, 0.0, base_h))
    )
    # Trim below base_h cleanly
    roof -= Box(w * 2.0, length + 2.0, w, align=(Align.CENTER, Align.CENTER, Align.MAX)).translate((0.0, 0.0, base_h))
    _ = roof_h
    return body + roof


def build_core_body() -> Part:
    """
    Build the main Universal Core chassis (100% SUPPORT-FREE!).
    Print orientation: front bezel face flat on Z = 0.
    Every internal & external diameter widens monotonically with Z at <=45°!
    """
    flange_z0 = P.CORE_BODY_H - P.CORE_FLANGE_H  # 18.2 mm
    ramp_z0 = flange_z0 - (P.CORE_FLANGE_OD - P.CORE_OD) / 2.0  # 10.2 mm (exact 45° ramp)

    # 1. Main cylindrical body + 45° self-supporting flare into rear magnetic flange
    part = Cylinder(
        radius=P.CORE_OD / 2.0,
        height=P.CORE_BODY_H,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    )
    part += _loft_circles(ramp_z0, P.CORE_OD / 2.0, flange_z0, P.CORE_FLANGE_OD / 2.0)
    part += Cylinder(
        radius=P.CORE_FLANGE_OD / 2.0,
        height=P.CORE_FLANGE_H,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, flange_z0)))

    # 2. Anti-rotation index key rib at 6 o'clock (-Y), starting right on Z=0 (zero overhang!)
    part += Box(
        P.INDEX_KEY_W,
        P.INDEX_KEY_H + 2.0,
        ramp_z0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, -(P.CORE_OD / 2.0 + P.INDEX_KEY_H / 2.0 - 1.0), 0.0)))

    # --- SUBTRACTIONS (Monotonically widening upward -> ZERO flat ceilings!) ---
    # A. Front AMOLED visible aperture (Ø44.40 mm) with 45° internal ramp into PCB bay (Ø49.60 mm)
    part -= Cylinder(
        radius=P.BEZEL_APERTURE_D / 2.0,
        height=P.FRONT_LIP_THICK + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, -1.0)))

    # Smooth 45° bevel from Ø44.40 -> Ø49.60 over 2.6mm? Wait: PCB glass sits flat on Z=1.8mm lip!
    # The step from R=22.2 to R=24.8 is only 2.6mm (easily bridged? No, circular overhang!).
    # Make a tiny 1.4mm flat seat + 45° bevel: Ø44.4 -> Ø49.6 over Z=1.8..4.4 -> PCB outer rim
    # rests cleanly on the 45° conical bezel ring with ZERO overhang!
    part -= _loft_circles(P.FRONT_LIP_THICK, P.BEZEL_APERTURE_D / 2.0, P.FRONT_LIP_THICK + 2.6, P.PCB_BAY_D / 2.0)

    # B. Waveshare PCB bay (Ø49.60 mm from Z = 4.4 up to Z = 12.8)
    bulkhead_seat_z = P.FRONT_LIP_THICK + P.PCB_BAY_DEPTH  # 12.8 mm
    part -= Cylinder(
        radius=P.PCB_BAY_D / 2.0,
        height=bulkhead_seat_z - P.FRONT_LIP_THICK + 1.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, P.FRONT_LIP_THICK + 2.4)))

    # C. Smooth 45° step widening from PCB bay (Ø49.60) to LiPo + Bulkhead + Backplate bay (Ø52.60)
    #    The separate flat core_bulkhead disc drops right onto this 45°/flat ledge at Z=12.8mm!
    part -= _loft_circles(bulkhead_seat_z, P.PCB_BAY_D / 2.0, bulkhead_seat_z + 1.6, 26.3)
    part -= Cylinder(
        radius=26.3,
        height=(P.CORE_BODY_H - bulkhead_seat_z) + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, bulkhead_seat_z + 1.5)))

    # D. 6x N52 10x3mm Magnet pockets opening UPWARD on rear flange (0° overhang!)
    for ang_deg in (*P.CORE_MAG_ANGLES, 90.0, 270.0):
        rad = math.radians(ang_deg)
        mx = P.CORE_MAG_RING_R * math.cos(rad)
        my = P.CORE_MAG_RING_R * math.sin(rad)
        part -= Cylinder(
            radius=P.MAG_POCKET_D / 2.0,
            height=P.MAG_POCKET_H + 1.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).locate(Location((mx, my, P.CORE_BODY_H - P.MAG_POCKET_H)))

    # E. USB-C cutout at 6 o'clock (-Y) opening cleanly UPWARD to the rear plane (ZERO bridge roof!)
    part -= Box(
        P.USBC_SLOT_W,
        28.0,
        P.CORE_BODY_H - 5.2 + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, -P.CORE_OD / 2.0 - 2.0, 5.2)))

    # F. BOOT (3 o'clock, +X) & PWR (9 o'clock, -X) teardrop/45° diamond tactile button ports (0 supports!)
    for sign in (-1.0, 1.0):
        btn_cut = (
            Box(3.4, 3.4, 24.0, align=(Align.CENTER, Align.CENTER, Align.CENTER))
            .rotate(Axis.Z, 45.0)
            .rotate(Axis.Y, 90.0)
            .translate((sign * P.CORE_OD / 2.0, 0.0, 8.2))
        )
        part -= btn_cut

    # G. MicroSD (TF) card slot at 8 o'clock opening cleanly upward with 45° chamfer (ZERO bridge!)
    sd_rad = math.radians(210.0)
    part -= (
        Box(26.0, P.SD_SLOT_W, P.CORE_BODY_H - 8.0 + 2.0, align=(Align.CENTER, Align.CENTER, Align.MIN))
        .rotate(Axis.Z, 30.0)
        .translate((27.5 * math.cos(sd_rad), 27.5 * math.sin(sd_rad), 8.0))
    )

    # H. Dual-microphone front acoustic pinholes (±22 deg from 12 o'clock)
    for sign in (-1.0, 1.0):
        ang = math.radians(90.0 + sign * P.MIC_ANGLE_DEG)
        mx = 24.4 * math.cos(ang)
        my = 24.4 * math.sin(ang)
        part -= Cylinder(
            radius=P.MIC_HOLE_D / 2.0,
            height=P.FRONT_LIP_THICK + 4.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).locate(Location((mx, my, -1.0)))

    return _ground_to_z0(part)


def build_core_bulkhead() -> Part:
    """
    Separate 1.8mm Anti-Puncture LiPo Separator Disc (prints flat on Z=0 in 3 minutes, 0 supports!).
    Drops right onto the internal Ø52.6mm shelf inside core_body between the Waveshare PCB
    and the 803040 1000mAh LiPo battery, with a generous MX1.25 + speaker wire pass-through notch.
    """
    r_disc = 26.3 - P.SNAP_CLEARANCE  # 26.05 mm slip fit inside Ø52.6mm rear bay
    h = P.BULKHEAD_THICK              # 1.8 mm solid wall

    part = Cylinder(radius=r_disc, height=h, align=(Align.CENTER, Align.CENTER, Align.MIN))

    # Wire pass-through slot for MX1.25 battery & speaker leads
    part -= _extrude_rounded_rect(8.5, 5.6, 1.6, h + 2.0, z0=-1.0).translate((14.5, 8.5, 0.0))

    # Bottom USB-C plug clearance notch so bulkhead never blocks the USB-C header
    part -= Box(P.USBC_SLOT_W + 1.0, 10.0, h + 2.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate(
        (0.0, -r_disc + 2.0, -1.0)
    )

    return _ground_to_z0(part)


def build_core_backplate() -> Part:
    """
    Snap-fit rear cap with integrated 8Ω 2W speaker acoustic chamber,
    radial sound vents, and 45° V-groove dock alignment ring.
    Print orientation: flat rear outer face on Z = 0 (100% support-free!).
    """
    outer_r = P.CORE_FLANGE_OD / 2.0        # 37.0 mm
    cap_wall = 2.2
    plug_r = 26.3 - P.SNAP_CLEARANCE        # 26.05 mm (0.25mm snap clearance)
    plug_h = 3.0

    # 1. 45° chamfered outer rear disc + main backplate wall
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
    # A. Sealed 8Ω 2W Speaker Acoustic Chamber (Ø29.0 mm) widening cleanly at 45° to hollow interior!
    part -= Cylinder(
        radius=P.SPK_CHAMBER_D / 2.0,
        height=P.CORE_BACKPLATE_H + plug_h + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, cap_wall)))

    step_z = cap_wall + P.SPK_CHAMBER_DEPTH - 2.0
    part -= _loft_circles(step_z, P.SPK_CHAMBER_D / 2.0, step_z + 5.0, plug_r - 2.4)
    part -= Cylinder(
        radius=plug_r - 2.4,
        height=plug_h + 4.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, step_z + 4.8)))

    # B. Acoustic sound-vent grille slots on rear face (straight vertical cuts -> 0° overhang!)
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

    # C. USB-C cable relief notch at 6 o'clock (-Y) opening upward (0° overhang!)
    part -= Box(
        P.USBC_SLOT_W + 1.0,
        16.0,
        6.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, -outer_r + 3.0, P.CORE_BACKPLATE_H - 2.0)))

    return _ground_to_z0(part)
