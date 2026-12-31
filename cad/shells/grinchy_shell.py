"""
Hero Character Shell v1: Mean Green Grumpy Character ("Grinchy").

Designed for ZERO-AMS / single-extruder Bambu Lab P1S multi-color printing:
  1. grinchy_shell      (Green) — Sculpted pear-cheek faceplate with iconic furrowed slanted
                                  V-brow bezel, mischievous lower smirk collar, 4x N52 magnet
                                  pockets, top crown magnet socket, dual-mic & USB-C cutouts.
  2. grinchy_fur_crown  (Green) — Expressive 5-tuft swooping fur crest with N52 magnet seat.
  3. grinchy_hat_body   (Red)   — Playfully drooping curved Santa hat with N52 magnet pocket
                                  and tip peg for the white pom-pom.
  4. grinchy_hat_brim   (White) — Fluffy scalloped white fur trim cuff (snaps onto hat base).
  5. grinchy_hat_pom    (White) — Fluffy pom-pom with flat print pad & snap socket for hat tip.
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
    Sphere,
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


def build_grinchy_shell() -> Part:
    """
    Main Grinchy character faceplate & collar (pure Algebra Mode).
    Print orientation: front bezel rim flat on Z = 0, rear magnet face at Z = SHELL_DEPTH.
    """
    outer_r = P.SHELL_OUTER_D / 2.0        # 37.0 mm
    inner_r = P.SHELL_INNER_D / 2.0        # 29.25 mm (+0.25mm slip over Core)
    depth = P.SHELL_DEPTH                  # 20.8 mm

    # 1. Base chamfered outer cylinder
    part = _loft_circles([(0, 0, 0.0, outer_r - 2.2), (0, 0, 2.4, outer_r)])
    part += Cylinder(
        radius=outer_r,
        height=depth - 2.4,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, 2.4)))

    # 2. Iconic puffed Grinchy lower cheeks seated cleanly from Z=0 at <=44° (ZERO floating overhangs!)
    for sign in (-1.0, 1.0):
        cheek = _loft_circles([
            (sign * 26.5, -13.0,  0.0, 11.2),
            (sign * 27.5, -13.0,  4.0, 14.5),
            (sign * 27.5, -13.0, 16.5, 14.5),
            (sign * 26.5, -13.0, depth, 12.2),
        ])
        part += cheek

    # 3. Sculpted chin & mischievous smirk collar seated flat on Z=0 at <=44° (ZERO supports!)
    chin = _loft_circles([
        (0.0, -25.5,  0.0, 14.5),
        (0.0, -26.5,  4.0, 17.8),
        (0.0, -26.5, 16.5, 17.8),
        (0.0, -25.5, depth, 15.2),
    ])
    part += chin

    # 4. Sculpted Furrowed V-Brow Forehead Ridge framing the upper AMOLED perimeter
    for sign in (-1.0, 1.0):
        brow = (
            Box(22.0, 7.2, 6.4, align=(Align.CENTER, Align.CENTER, Align.MIN))
            .rotate(Axis.Z, sign * 20.0)
            .translate((sign * 13.5, 25.8, 0.0))
        )
        part += brow

    part += Cylinder(
        radius=5.0,
        height=5.6,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 22.8, 0.0)))

    # 5. Top crown mounting boss seated cleanly from Z=0 to depth (ZERO mid-air overhang!)
    part += Box(
        22.0,
        10.0,
        depth,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, outer_r - 1.5, 0.0)))

    # Trim dead flat at Z = 0 (print bed) and Z = depth (rear magnet mating plane)
    part -= Box(140.0, 140.0, 40.0, align=(Align.CENTER, Align.CENTER, Align.MAX)).locate(Location((0, 0, 0.0)))
    part -= Box(140.0, 140.0, 40.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).locate(Location((0, 0, depth)))

    # --- FUNCTIONAL SUBTRACTIONS ---
    # A. Clean unobstructed round AMOLED viewing aperture (Ø44.6 mm)
    #    No interior overhanging tips -> unobstructed touch & zero double-eyebrow overlap!
    part -= Cylinder(
        radius=P.BEZEL_APERTURE_D / 2.0 + 0.1,
        height=P.SHELL_FRONT_THICK + 6.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, -1.0)))

    # C. Mischievous carved smirk groove across front chin (-Y) using clean non-tangent pills
    for i in range(-3, 4):
        t = i / 3.0
        sx = t * 12.5
        sy = -31.2 + 3.2 * (t * t)
        ang = math.degrees(math.atan2(6.4 * t, 12.5))
        part -= (
            Box(5.2, 2.2, 2.4, align=(Align.CENTER, Align.CENTER, Align.MIN))
            .rotate(Axis.Z, ang)
            .translate((sx, sy, -0.4))
        )

    # D. Inner bore sliding over Universal Core body (Ø58.50 mm)
    part -= Cylinder(
        radius=inner_r,
        height=depth + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, P.SHELL_FRONT_THICK)))

    # E. Anti-rotation index keyway slot at 6 o'clock (-Y)
    part -= Box(
        P.INDEX_KEY_W + 2 * P.SNAP_CLEARANCE,
        P.INDEX_KEY_H + 2.0,
        depth,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, -(inner_r + P.INDEX_KEY_H / 2.0 - 0.5), P.SHELL_FRONT_THICK)))

    # F. 4x N52 10x3mm Magnet pockets on rear rim (45/135/225/315 deg)
    for ang_deg in P.CORE_MAG_ANGLES:
        rad = math.radians(ang_deg)
        mx = P.CORE_MAG_RING_R * math.cos(rad)
        my = P.CORE_MAG_RING_R * math.sin(rad)
        part -= Cylinder(
            radius=P.MAG_POCKET_D / 2.0,
            height=P.MAG_POCKET_H + 1.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).locate(Location((mx, my, depth - P.MAG_POCKET_H)))

    # G. Top crown N52 10x3mm magnet pocket with 45° self-supporting teardrop roof (0 supports!)
    top_mag = (
        Cylinder(radius=P.MAG_POCKET_D / 2.0, height=P.MAG_POCKET_H + 1.5)
        .rotate(Axis.X, 90.0)
        .translate((0.0, outer_r + 3.5 - P.MAG_POCKET_H / 2.0, 11.5))
    )
    top_mag_peak = (
        Box(P.MAG_POCKET_D / math.sqrt(2.0), P.MAG_POCKET_H + 1.5, P.MAG_POCKET_D / math.sqrt(2.0),
            align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.Y, 45.0)
        .translate((0.0, outer_r + 3.5 - P.MAG_POCKET_H / 2.0, 11.5 + P.MAG_POCKET_D * 0.25))
    )
    part -= top_mag + top_mag_peak

    # H. Bottom USB-C cable pass-through opening cleanly UPWARD to rear plane (ZERO bridge roof!)
    part -= Box(
        P.USBC_SLOT_W + 2.0,
        28.0,
        depth - 6.0 + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, -outer_r + 1.0, 6.0)))

    # I. Dual microphone front acoustic pinholes (±22 deg from top)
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


def build_grinchy_fur_crown() -> Part:
    """
    Tufted 5-spike green fur hair crest that snaps magnetically onto the top crown of Grinchy.
    Print orientation: flat base pad on Z = 0, tufts pointing upward (+Z).
    """
    with BuildPart() as base_bp:
        with BuildSketch(Plane.XY):
            RectangleRounded(24.0, 14.0, radius=4.5)
        extrude(amount=4.6)
    part = base_bp.part

    # 5 expressive swept fur spikes
    tuft_specs = [
        (-8.2, 0.0, 3.6, 13.5, -22.0),
        (-4.0, 0.4, 4.2, 18.0,  -9.0),
        (0.2,  0.0, 4.8, 22.5,   6.0),
        (4.6, -0.4, 4.0, 17.0,  16.0),
        (8.4,  0.2, 3.4, 12.0,  26.0),
    ]
    for tx, ty, r_base, h_tuft, tilt in tuft_specs:
        dx1 = math.sin(math.radians(tilt)) * 3.5
        dx2 = math.sin(math.radians(tilt)) * 7.5
        tuft = _loft_circles([
            (tx, ty, 2.5, r_base),
            (tx + dx1, ty, 2.5 + h_tuft * 0.6, r_base * 0.58),
            (tx + dx2, ty, 2.5 + h_tuft, 1.2),
        ])
        part += tuft

    # Embedded N52 10x3mm magnet pocket with 45° self-supporting conical dome roof (0 supports!)
    part -= Cylinder(
        radius=P.MAG_POCKET_D / 2.0,
        height=P.MAG_POCKET_H + 0.2,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, -0.2)))
    part -= _loft_circles([
        (0.0, 0.0, P.MAG_POCKET_H - 0.05, P.MAG_POCKET_D / 2.0),
        (0.0, 0.0, P.MAG_POCKET_H + P.MAG_POCKET_D / 2.0, 0.4),
    ])

    return _ground_to_z0(part)


def build_grinchy_hat_body() -> Part:
    """
    Detachable Red Santa Hat body (zero-AMS separate print, 100% support-free!).
    Playful <=44° curve with 45° self-supporting magnet cone roof and 45° tip peg!
    """
    part = _loft_circles([
        (0.0,  0.0,  0.0, 16.5),
        (1.5,  0.0,  9.5, 13.8),
        (5.2,  0.0, 19.0, 10.2),
        (10.5, 0.0, 26.5,  6.2),
        (14.5, 0.0, 30.5,  3.5),
    ])

    # Snap-fit tip peg at 45° (100% support-free!)
    tip_peg = (
        Cylinder(radius=2.4, height=8.0, align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.Y, 45.0)
        .translate((16.5, 0.0, 32.0))
    )
    part += tip_peg

    # Recessed N52 10x3mm magnet pocket with 45° self-supporting conical dome roof
    part -= Cylinder(
        radius=P.MAG_POCKET_D / 2.0,
        height=P.MAG_POCKET_H + 0.2,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, -0.2)))
    part -= _loft_circles([
        (0.0, 0.0, P.MAG_POCKET_H - 0.05, P.MAG_POCKET_D / 2.0),
        (0.0, 0.0, P.MAG_POCKET_H + P.MAG_POCKET_D / 2.0, 0.4),
    ])

    return _ground_to_z0(part)


def build_grinchy_hat_brim() -> Part:
    """
    Fluffy White Santa Hat fur trim cuff (zero-AMS separate print).
    Snaps cleanly over the lower base of grinchy_hat_body with 0.25 mm clearance.
    Print orientation: flat bottom on Z = 0 (100% support-free).
    """
    inner_r = 16.5 + P.SNAP_CLEARANCE  # 16.75 mm
    outer_r = 22.0
    h = 8.4

    # Smooth solid torus-like cuff base
    part = _loft_circles([
        (0, 0, 0.0, outer_r - 1.0),
        (0, 0, h * 0.5, outer_r + 0.8),
        (0, 0, h, outer_r - 1.0),
    ])

    # 12 overlapping fluffy vertical rounded scallops merged cleanly into perimeter
    for i in range(12):
        ang = math.radians(i * (360.0 / 12.0))
        px = (outer_r - 0.8) * math.cos(ang)
        py = (outer_r - 0.8) * math.sin(ang)
        part += Cylinder(
            radius=3.6,
            height=h,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).locate(Location((px, py, 0.0)))

    # Clean center snap-fit bore matching grinchy_hat_body
    part -= Cylinder(
        radius=inner_r,
        height=h + 4.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, -2.0)))

    return _ground_to_z0(part)


def build_grinchy_hat_pom() -> Part:
    """
    Fluffy White Santa Hat pom-pom (zero-AMS separate print).
    Clean revolved puffy pom-pom with flat print-bed pad at Z = 0 and snap-fit socket.
    """
    # Smoothly lofted puffy pom-pom (zero sphere-pole tangent artifacts!)
    part = _loft_circles([
        (0.0, 0.0,  0.0, 4.6),
        (0.0, 0.0,  2.4, 6.8),
        (0.0, 0.0,  6.2, 7.8),
        (0.0, 0.0, 10.4, 6.6),
        (0.0, 0.0, 13.6, 3.6),
        (0.0, 0.0, 14.8, 1.2),
    ])

    # Snap-fit socket for red hat tip peg with 45° self-supporting cone ceiling (0 supports!)
    sock_r = 2.4 + P.SNAP_CLEARANCE
    part -= Cylinder(
        radius=sock_r,
        height=6.5,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, -0.5)))
    part -= _loft_circles([
        (0.0, 0.0, 5.95, sock_r),
        (0.0, 0.0, 5.95 + sock_r, 0.35),
    ])

    return _ground_to_z0(part)
