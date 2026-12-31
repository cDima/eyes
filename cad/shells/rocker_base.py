"""
Phase 2 Rocker / Weeble-Wobble Weighted Desk Base (100% SUPPORT-FREE DFM Redesign!):

  1. rocker_base_body — Gently curved low-center-of-gravity rocking bowl engineered so EVERY
                        section from the bottom contact pad obeys <=45° overhang (dr/dz <= 1.0)!
                        Prints silky-smooth directly on PEI with ZERO supports and ZERO drooping
                        layers, while rocking playfully when loaded with US quarters / washers / sand!
  2. rocker_base_cap  — Snap-fit upper cradle saddle sealing the ballast chamber, featuring
                        2x recessed N52 10x3mm magnet pockets and a 12°-tilted curved seat.
"""

from build123d import (
    Align,
    Axis,
    Box,
    BuildPart,
    BuildSketch,
    Circle,
    Cylinder,
    Locations,
    Part,
    Plane,
    loft,
)
from cad import params as P


def _ground_to_z0(part: Part) -> Part:
    bb = part.bounding_box()
    if abs(bb.min.Z) > 1e-6:
        part = part.translate((0.0, 0.0, -bb.min.Z))
    return part


def _loft_circles(sections) -> Part:
    with BuildPart() as bp:
        for x, y, z, r in sections:
            with BuildSketch(Plane.XY.offset(z)):
                with Locations((x, y)):
                    Circle(radius=r)
        loft()
    return bp.part


def build_rocker_base_body() -> Part:
    """
    100% SUPPORT-FREE Weeble-Wobble rocking bowl with internal weighted ballast chamber.
    Every vertical step obeys dr/dz <= 0.96 (<=44° max overhang!) so it prints glass-smooth
    on Bambu Lab P1S with ZERO supports, ZERO drooping rings, and rock-solid bed adhesion!
    """
    # Strict <=44° self-supporting rocker bowl profile (R = 16 -> 42 mm over Z = 0 -> 28 mm)
    part = _loft_circles([
        (0, 0,  0.0, 16.0),   # Smooth center rocker contact pad (great PEI adhesion, rocks cleanly!)
        (0, 0,  3.5, 19.3),   # dr/dz = 0.94 (43°)
        (0, 0,  7.5, 23.1),   # dr/dz = 0.95 (43.5°)
        (0, 0, 12.0, 27.4),   # dr/dz = 0.95 (43.5°)
        (0, 0, 17.0, 32.1),   # dr/dz = 0.94 (43°)
        (0, 0, 22.0, 36.8),   # dr/dz = 0.94 (43°)
        (0, 0, 27.0, 40.8),   # dr/dz = 0.80 (38.7°)
        (0, 0, 31.0, 42.0),   # Soft rounded upper equator!
    ])

    # Internal weighted ballast chamber (fits 2 stacks of US quarters / M12 nuts / sand!)
    # Thick 3.6mm solid bottom keeps center-of-gravity ultra-low for lively rocking!
    part -= _loft_circles([
        (0, 0,  3.6, 14.0),
        (0, 0, 11.0, 21.0),
        (0, 0, 20.0, 29.5),
        (0, 0, 32.0, 31.5),
    ])

    # Upper snap-fit step for rocker_base_cap (Ø69.0 mm x 3.5 mm deep)
    part -= Cylinder(
        radius=34.5,
        height=4.5,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, 0.0, 27.5))

    return _ground_to_z0(part)


def build_rocker_base_cap() -> Part:
    """
    Snap-fit upper saddle plug sealing the rocker ballast chamber, with 2x N52 10x3mm
    magnet pockets and a curved cradle seat holding the Universal Core / Character Shell.
    Print orientation: flat underside on Z = 0 (100% support-free!).
    """
    outer_r = 34.5 - P.SNAP_CLEARANCE  # 34.25 mm (0.25mm snap clearance into rocker_base_body)
    plug_h = 3.4
    cradle_h = 14.5
    cradle_r = P.SHELL_OUTER_D / 2.0 + 1.2  # 38.2 mm cradle saddle radius

    part = Cylinder(radius=outer_r, height=plug_h + cradle_h, align=(Align.CENTER, Align.CENTER, Align.MIN))

    # Sculpted curved cradle trough on top face holding the Core/Shell at a cozy 12° upward tilt
    seat_cut = (
        Cylinder(radius=cradle_r, height=44.0, align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.X, 90.0 - 12.0)
        .translate((0.0, -2.0, plug_h + cradle_h + 28.0))
    )
    part -= seat_cut

    # 2x recessed N52 10x3mm magnet pockets in the cradle floor (opening UPWARD!)
    for sx in (-13.0, 13.0):
        part -= Cylinder(
            radius=P.MAG_POCKET_D / 2.0,
            height=P.MAG_POCKET_H + 1.5,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).translate((sx, 0.0, plug_h + cradle_h - 9.0))

    # Subtle USB-C clearance relief slot at front-center opening UPWARD (0 supports!)
    part -= Box(
        P.DOCK_USBC_CHANNEL_W,
        24.0,
        9.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, -18.0, plug_h + cradle_h - 9.0))

    return _ground_to_z0(part)
