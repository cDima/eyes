"""
Bonus Remix Shell: Cyber Telemetry Shell.

A sleek, minimalist industrial round gauge bezel with precision chamfered aperture,
12 radial clock/telemetry tick notches, fluted perimeter grip rings, integrated
standalone angled desk foot, and 4x N52 magnet pockets.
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
    Rectangle,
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


def build_cyber_telemetry_shell() -> Part:
    """
    Sleek Cyber Telemetry Gauge Bezel with integrated standalone desk stand foot.
    Print orientation: flat front bezel face on Z = 0 (100% support-free!).
    """
    outer_r = P.SHELL_OUTER_D / 2.0        # 37.0 mm
    inner_r = P.SHELL_INNER_D / 2.0        # 29.25 mm
    depth = P.SHELL_DEPTH + 2.0            # 22.8 mm

    # 1. Precision chamfered industrial bezel cylinder
    part = _loft_circles(0.0, outer_r - 3.0, 3.0, outer_r)
    part += Cylinder(
        radius=outer_r,
        height=depth - 3.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, 3.0)))

    # 2. Integrated minimalist angled desk pedestal foot along bottom (-Y)
    with BuildPart() as foot_bp:
        with BuildSketch(Plane.XY):
            with Locations((0.0, -outer_r + 4.0)):
                Rectangle(44.0, 14.0)
        with BuildSketch(Plane.XY.offset(depth)):
            with Locations((0.0, -outer_r - 2.0)):
                Rectangle(50.0, 18.0)
        loft()
    part += foot_bp.part

    # --- SUBTRACTIONS ---
    # A. Precision stepped chamfer around AMOLED gauge window (42° self-supporting bevel!)
    part -= _loft_circles(-0.2, P.BEZEL_APERTURE_D / 2.0 + 2.0, 2.4, P.BEZEL_APERTURE_D / 2.0 + 0.1)
    part -= Cylinder(
        radius=P.BEZEL_APERTURE_D / 2.0 + 0.1,
        height=P.SHELL_FRONT_THICK + 3.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, 1.8)))

    # B. 12 radial telemetry / clock tick notches etched around front face (0.6mm crisp recessed lines)
    for i in range(12):
        ang = i * 30.0
        rad = math.radians(ang)
        is_cardinal = (i % 3 == 0)
        tick_len = 3.8 if is_cardinal else 2.4
        tick_w = 1.6 if is_cardinal else 1.1
        tr = P.BEZEL_APERTURE_D / 2.0 + 5.2
        part -= (
            Box(tick_len, tick_w, 0.8, align=(Align.CENTER, Align.CENTER, Align.MIN))
            .rotate(Axis.Z, ang)
            .translate((tr * math.cos(rad), tr * math.sin(rad), -0.2))
        )

    # C. 24 precision perimeter grip flutes running cleanly to rear plane (ZERO overhang roof!)
    for i in range(24):
        ang = i * 15.0
        if 225.0 <= ang <= 315.0:
            continue
        rad = math.radians(ang)
        part -= Cylinder(
            radius=1.4,
            height=depth,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).locate(Location(((outer_r + 0.4) * math.cos(rad), (outer_r + 0.4) * math.sin(rad), 3.0)))

    # D. Inner bore sliding over Universal Core body
    part -= Cylinder(
        radius=inner_r,
        height=depth + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, P.SHELL_FRONT_THICK)))

    # E. Anti-rotation index keyway at 6 o'clock
    part -= Box(
        P.INDEX_KEY_W + 2 * P.SNAP_CLEARANCE,
        P.INDEX_KEY_H + 2.0,
        depth,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, -(inner_r + P.INDEX_KEY_H / 2.0 - 0.5), P.SHELL_FRONT_THICK)))

    # F. 4x N52 10x3mm Magnet pockets on rear rim (opening UPWARD -> 0° overhang!)
    for ang_deg in P.CORE_MAG_ANGLES:
        rad = math.radians(ang_deg)
        mx = P.CORE_MAG_RING_R * math.cos(rad)
        my = P.CORE_MAG_RING_R * math.sin(rad)
        part -= Cylinder(
            radius=P.MAG_POCKET_D / 2.0,
            height=P.MAG_POCKET_H + 1.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).locate(Location((mx, my, depth - P.MAG_POCKET_H)))

    # G. Bottom USB-C cable pass-through opening cleanly UPWARD to rear plane (ZERO bridge roof!)
    part -= Box(
        P.USBC_SLOT_W + 2.0,
        34.0,
        depth - 5.5 + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, -outer_r - 2.0, 5.5)))

    # H. Dual-mic front acoustic pinholes
    for sign in (-1.0, 1.0):
        ang = math.radians(90.0 + sign * P.MIC_ANGLE_DEG)
        mx = 24.4 * math.cos(ang)
        my = 24.4 * math.sin(ang)
        part -= Cylinder(
            radius=P.MIC_HOLE_D / 2.0 + 0.2,
            height=P.SHELL_FRONT_THICK + 4.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).locate(Location((mx, my, -1.0)))

    return _ground_to_z0(part)
