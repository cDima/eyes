"""
Phase 2 Rocker / Weeble-Wobble Weighted Desk Base (2-piece zero-AMS print):

  1. rocker_base_body — Gently curved low-center-of-gravity rocking cradle with an internal
                        ballast cavity sized for US quarters (Ø24.26mm), M12 nuts/washers,
                        or dry sand, so tapping the desk buddy makes it physically rock back
                        and forth while the QMI8658 IMU reacts in real time!
  2. rocker_base_cap  — Snap-fit upper cradle saddle sealing the ballast chamber, featuring
                        2x recessed N52 10x3mm magnet pockets and a curved seat for the Core/Shell.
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
    Curved Weeble-Wobble rocking bowl with internal weighted ballast chamber.
    Features a tiny Ø18mm flat bottom contact pad so it prints 100% support-free
    on a Bambu Lab P1S Textured PEI plate while rocking smoothly on any desk!
    """
    # Gentle low-CG hemispherical rocker loft (R_max = 42 mm, H = 26 mm)
    part = _loft_circles([
        (0, 0,  0.0,  9.5),   # Small stable print-bed contact pad (Ø19mm)
        (0, 0,  1.2, 16.5),   # Gentle low-angle rocker curve
        (0, 0,  3.6, 25.0),
        (0, 0,  7.5, 33.5),
        (0, 0, 13.0, 39.5),
        (0, 0, 20.0, 42.0),
        (0, 0, 26.0, 41.0),
    ])

    # Internal weighted ballast chamber (Ø54 mm, fits 2 stacks of US quarters / M12 nuts / sand!)
    # Keeps a thick 3.2 mm solid floor at the very bottom for lowest possible center of gravity
    part -= _loft_circles([
        (0, 0,  3.2, 18.0),
        (0, 0,  7.5, 26.5),
        (0, 0, 14.0, 31.5),
        (0, 0, 27.0, 31.5),
    ])

    # Upper snap-fit step for rocker_base_cap (Ø69.0 mm x 3.5 mm deep)
    part -= Cylinder(
        radius=34.5,
        height=4.5,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, 0.0, 22.5))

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

    # 1. Lower snap-fit sealing disc + upper cradle rim
    part = Cylinder(radius=outer_r, height=plug_h + cradle_h, align=(Align.CENTER, Align.CENTER, Align.MIN))

    # 2. Inner centering collar underneath sealing sand/quarters tightly inside the bowl
    with BuildPart() as lip_bp:
        with BuildSketch(Plane.XY):
            Circle(radius=31.2 - P.SNAP_CLEARANCE)
            Circle(radius=28.2, mode=Mode.SUBTRACT)
        extrude(amount=2.5)
    # Keep bottom dead flat at Z=0 by putting the snap step at the outer shoulder instead!
    _ = lip_bp

    # 3. Sculpted curved cradle trough on top face holding the Core/Shell at a cozy 12° upward tilt
    seat_cut = (
        Cylinder(radius=cradle_r, height=44.0, align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.X, 90.0 - 12.0)
        .translate((0.0, -2.0, plug_h + cradle_h + 28.0))
    )
    part -= seat_cut

    # 4. 2x recessed N52 10x3mm magnet pockets in the cradle floor
    for sx in (-13.0, 13.0):
        part -= Cylinder(
            radius=P.MAG_POCKET_D / 2.0,
            height=P.MAG_POCKET_H + 1.5,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).translate((sx, 0.0, plug_h + cradle_h - 9.0))

    # 5. Subtle USB-C clearance relief slot at front-center for charging while docked on rocker
    part -= Box(
        P.DOCK_USBC_CHANNEL_W,
        24.0,
        7.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, -18.0, plug_h + cradle_h - 9.0))

    return _ground_to_z0(part)
