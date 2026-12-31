"""
Universal Weighted Charging Dock (100% SUPPORT-FREE 2-piece split!).

  1. charging_dock_base — Solid flat-bottomed 15°-tilted circular cradle that sits cleanly
                          atop the ballast tray (ZERO underside ceiling, ZERO supports!):
                          - 2x recessed N52 10x3mm magnet pockets opening upward
                          - Recessed USB-C plug seat & open-bottom cable channel
  2. charging_dock_cap  — Open-top weighted ballast tray (Ø88 mm x 11 mm) printed flat on Z=0
                          with ZERO ceilings! Drop US quarters / M12 nuts / washers right in
                          from the top, snap charging_dock_base onto it, and route USB-C cable
                          cleanly out the rear channel!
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
    Upper Weighted Charging Dock Cradle (100% SUPPORT-FREE!).
    Solid flat underside on Z = 0 snaps directly onto charging_dock_cap ballast tray.
    +Y = back (cable exit), -Y = front (viewer side).
    """
    base_r = P.DOCK_BASE_D / 2.0 - 2.5     # 41.5 mm sits cleanly inside ballast tray rim
    top_r = base_r - 3.0                   # 38.5 mm sleek tapered plinth
    h = 20.0                               # Upper cradle height (combined dock = 30 mm)
    cradle_r = P.SHELL_OUTER_D / 2.0 + 1.2 # 38.2 mm cradle saddle radius

    # 1. Solid flat-bottomed tapered plinth (0° overhang!)
    with BuildPart() as plinth_bp:
        with BuildSketch(Plane.XY):
            Circle(radius=base_r)
        with BuildSketch(Plane.XY.offset(3.0)):
            Circle(radius=base_r)
        with BuildSketch(Plane.XY.offset(h)):
            Circle(radius=top_r)
        loft()
    part = plinth_bp.part

    # 2. Rear crescent backrest saddle wall supporting Core at 15° ergonomic tilt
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

    # --- SUBTRACTIONS (all opening cleanly UPWARD or through vertical walls -> 0 supports!) ---
    # A. Curved 15°-tilted cylindrical cradle seat
    seat_cut = (
        Cylinder(radius=cradle_r, height=40.0, align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.X, 90.0 - P.DOCK_TILT_DEG)
        .translate((0.0, -5.0, h + 24.0))
    )
    part -= seat_cut

    # B. 2x recessed N52 10x3mm magnet pockets in cradle floor (opening UPWARD!)
    for sx in (-13.5, 13.5):
        part -= Cylinder(
            radius=P.MAG_POCKET_D / 2.0,
            height=P.MAG_POCKET_H + 3.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).locate(Location((sx, -4.0, h - 10.0)))

    # C. Vertical USB-C plug seat & pass-through throat straight down to ballast tray cable trough!
    part -= Box(
        P.DOCK_USBC_CHANNEL_W,
        18.0,
        h + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, -5.0, -1.0)))

    return _ground_to_z0(part)


def build_charging_dock_cap() -> Part:
    """
    Open-Top Weighted Ballast Base Tray (100% SUPPORT-FREE!).
    Print orientation: dead-flat solid bottom on Z = 0, ballast chamber & rear cable trough
    opening UPWARD (+Z). Drop US quarters / M12 nuts inside, lay USB-C cable into the rear
    trough, and snap charging_dock_base cleanly into the upper lip!
    """
    outer_r = P.DOCK_BASE_D / 2.0          # 44.0 mm wide stable desk footprint
    seat_r = P.DOCK_BASE_D / 2.0 - 2.5 + P.SNAP_CLEARANCE  # 41.75 mm snap rim for dock base
    tray_h = 11.5
    floor_t = 2.4

    # 1. Outer base plinth (45° bottom bevel for clean no-elephant-foot aesthetic)
    with BuildPart() as bp:
        with BuildSketch(Plane.XY):
            Circle(radius=outer_r - 1.2)
        with BuildSketch(Plane.XY.offset(1.2)):
            Circle(radius=outer_r)
        with BuildSketch(Plane.XY.offset(tray_h)):
            Circle(radius=outer_r)
        loft()
    part = bp.part

    # 2. Upper snap-fit recess step receiving charging_dock_base (Z = 8.5 .. 11.5)
    part -= Cylinder(
        radius=seat_r,
        height=4.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, tray_h - 3.0)))

    # 3. Generous open-top ballast pocket (Ø56 mm x 6.5 mm deep, fits quarters / M12 washers / nuts!)
    part -= Cylinder(
        radius=28.0,
        height=tray_h,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, floor_t)))

    # 4. Open-top rear USB-C cable exit trough (+Y back) — zero bridge, zero supports!
    part -= Box(
        P.DOCK_CABLE_GROOVE_W + 1.0,
        outer_r + 12.0,
        tray_h,
        align=(Align.CENTER, Align.MIN, Align.MIN),
    ).locate(Location((0.0, -4.0, floor_t)))

    return _ground_to_z0(part)
