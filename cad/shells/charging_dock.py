"""
Universal Weighted Charging Dock (2-piece support-free print).

  1. charging_dock_base — Ergonomic 15°-tilted circular cradle that holds the Universal Core
                          (bare or with any Character Shell!), featuring:
                          - 2x recessed N52 10x3mm magnet pockets
                          - Recessed USB-C plug & rear cable routing channel
                          - Underside ballast chamber for steel washers / M12 hex nuts
  2. charging_dock_cap  — Snap-fit bottom cover sealing the ballast chamber with 4x recessed
                          Ø8.4mm silicone foot pads.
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
    Mode,
    Part,
    Plane,
    extrude,
    loft,
)
from cad import params as P


def _ground_to_z0(part: Part) -> Part:
    bb = part.bounding_box()
    if abs(bb.min.Z) > 1e-6:
        part = part.translate((0.0, 0.0, -bb.min.Z))
    return part


def build_charging_dock_base() -> Part:
    """
    Weighted Universal Charging Dock cradle (pure Algebra Mode).
    Print orientation: flat underside on Z = 0, cradle opening upward (+Z).
    +Y = back (cable exit), -Y = front (viewer side).
    """
    base_r = P.DOCK_BASE_D / 2.0           # 44.0 mm
    top_r = base_r - 5.0                   # 39.0 mm tapered plinth
    h = P.DOCK_HEIGHT                      # 28.0 mm
    cradle_r = P.SHELL_OUTER_D / 2.0 + 1.2 # 38.2 mm cradle saddle radius

    # 1. Sculpted tapered circular plinth base
    with BuildPart() as plinth_bp:
        with BuildSketch(Plane.XY):
            Circle(radius=base_r)
        with BuildSketch(Plane.XY.offset(4.0)):
            Circle(radius=base_r)
        with BuildSketch(Plane.XY.offset(h)):
            Circle(radius=top_r)
        loft()
    part = plinth_bp.part

    # 2. Rear crescent backrest saddle wall supporting the Core at 15° ergonomic tilt
    backrest = Cylinder(
        radius=top_r - 0.5,
        height=16.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, h - 4.0)))
    backrest -= Box(
        120.0,
        80.0,
        30.0,
        align=(Align.CENTER, Align.MAX, Align.MIN),
    ).locate(Location((0.0, 14.0, h - 6.0)))
    part += backrest

    # --- SUBTRACTIONS ---
    # A. Curved 15°-tilted cylindrical cradle seat matching Core/Shell body
    seat_cut = (
        Cylinder(radius=cradle_r, height=40.0, align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.X, 90.0 - P.DOCK_TILT_DEG)
        .translate((0.0, -5.0, h + 24.0))
    )
    part -= seat_cut

    # B. 2x recessed N52 10x3mm magnet pockets in the cradle saddle floor
    for sx in (-13.5, 13.5):
        part -= Cylinder(
            radius=P.MAG_POCKET_D / 2.0,
            height=P.MAG_POCKET_H + 3.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).locate(Location((sx, -4.0, h - 10.0)))

    # C. Recessed USB-C plug seat + rear cable routing channel exiting out +Y back
    part -= Box(
        P.DOCK_USBC_CHANNEL_W,
        20.0,
        16.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, -6.0, h - 15.0)))

    # Rear cable exit channel running along bottom underside toward +Y back
    part -= Box(
        P.DOCK_CABLE_GROOVE_W,
        base_r + 12.0,
        7.5,
        align=(Align.CENTER, Align.MIN, Align.MIN),
    ).locate(Location((0.0, -8.0, -0.5)))

    # Vertical transition throat connecting USB-C plug pocket to bottom cable trough
    part -= Box(
        P.DOCK_CABLE_GROOVE_W + 2.0,
        10.0,
        h - 4.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, -4.0, 0.0)))

    # D. Underside ballast weight chamber (Ø48 mm x 9 mm) for washers / M12 nuts
    part -= Cylinder(
        radius=P.DOCK_BALLAST_D / 2.0,
        height=P.DOCK_BALLAST_H + 0.5,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, -0.5)))

    # E. Snap-fit recess step for charging_dock_cap (Ø56 mm x 3.2 mm)
    part -= Cylinder(
        radius=28.0,
        height=3.5,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, -0.5)))

    return _ground_to_z0(part)


def build_charging_dock_cap() -> Part:
    """
    Snap-fit bottom ballast cover for the Charging Dock with 4x recessed silicone foot pads
    and rear USB-C cable relief notch.
    Print orientation: flat outer bottom face on Z = 0.
    """
    cap_r = 28.0 - P.SNAP_CLEARANCE  # 27.75 mm (0.25mm snap clearance)
    cap_h = 2.8

    part = Cylinder(radius=cap_r, height=cap_h, align=(Align.CENTER, Align.CENTER, Align.MIN))

    # Inner alignment ring engaging ballast chamber
    with BuildPart() as ring_bp:
        with BuildSketch(Plane.XY.offset(cap_h)):
            Circle(radius=P.DOCK_BALLAST_D / 2.0 - P.SNAP_CLEARANCE)
            Circle(radius=P.DOCK_BALLAST_D / 2.0 - 2.4, mode=Mode.SUBTRACT)
        extrude(amount=2.6)
    part += ring_bp.part

    # Rear cable exit clearance notch (+Y)
    part -= Box(
        P.DOCK_CABLE_GROOVE_W + 1.0,
        28.0,
        8.0,
        align=(Align.CENTER, Align.MIN, Align.MIN),
    ).locate(Location((0.0, 4.0, -1.0)))

    # 4x recessed Ø8.4 x 0.9 mm silicone rubber foot pads on underside
    for ang_deg in (45.0, 135.0, 225.0, 315.0):
        rad = math.radians(ang_deg)
        fx = 18.0 * math.cos(rad)
        fy = 18.0 * math.sin(rad)
        part -= Cylinder(
            radius=4.2,
            height=1.1,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).locate(Location((fx, fy, -0.2)))

    return _ground_to_z0(part)
