"""
Co-Hero Character Shell v1: Scruffy Pup ("Max-type").

Zero-AMS multi-part design for Bambu Lab P1S:
  1. pup_shell        (Caramel Tan) — Warm rounded pup head with scruffy chin beard tuft,
                                      gentle brow ridge, side ear mortise sockets, 4x N52
                                      magnet pockets, top crown magnet, dual-mic & USB-C slots.
  2. pup_ear_left     (Caramel Tan) — Semi-perked, playfully cocked asymmetrical left ear.
  3. pup_ear_right    (Caramel Tan) — Longer droopy floppy right ear.
  4. pup_antler_band  (Dark Brown)  — Curved headband with embedded N52 magnet & iconic single
                                      branched wooden-twig antler rising off-center!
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
    Ellipse,
    Location,
    Locations,
    Mode,
    Part,
    Plane,
    Sphere,
    extrude,
    loft,
)
from cad import params as P


def _ground_to_z0(part: Part) -> Part:
    bb = part.bounding_box(optimal=True)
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


def build_pup_shell() -> Part:
    """
    Main Scruffy Pup head shell (pure Algebra Mode).
    Print orientation: flat front bezel on Z = 0, rear magnet ring at Z = SHELL_DEPTH.
    """
    outer_r = P.SHELL_OUTER_D / 2.0        # 37.0 mm
    inner_r = P.SHELL_INNER_D / 2.0        # 29.25 mm
    depth = P.SHELL_DEPTH                  # 20.8 mm

    # 1. Softly rounded outer pup head silhouette
    part = _loft_circles([(0, 0, 0.0, outer_r - 2.6), (0, 0, 3.2, outer_r + 0.6)])
    part += Cylinder(
        radius=outer_r + 0.6,
        height=depth - 3.2,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, 3.2)))

    # 2. Scruffy layered cheek fur tufts seated cleanly from Z=0 at <=44° (ZERO mid-air spheres!)
    for sign in (-1.0, 1.0):
        for ox, oy, rad in [
            (34.0, -6.0, 6.8),
            (32.5, -16.0, 6.5),
            (26.5, -24.5, 6.2),
        ]:
            tuft = _loft_circles([
                (sign * ox, oy,  0.0, rad * 0.72),
                (sign * ox, oy,  2.8, rad),
                (sign * ox, oy, 17.5, rad),
                (sign * ox, oy, depth, rad * 0.78),
            ])
            part += tuft

    # 3. Scruffy chin beard tuft seated cleanly from Z=0 at <=44° (ZERO supports!)
    for cx, cy, r_chin in [(-9.5, -34.5, 6.2), (0.0, -36.5, 7.2), (9.5, -34.5, 6.2)]:
        lobe = _loft_circles([
            (cx, cy,  0.0, r_chin * 0.72),
            (cx, cy,  2.8, r_chin),
            (cx, cy, 17.5, r_chin),
            (cx, cy, depth, r_chin * 0.78),
        ])
        part += lobe

    # 4. Cute doggie nose button seated flat at Z=0
    part += _loft_circles([
        (0.0, -26.8, 0.0, 4.6),
        (0.0, -26.8, 2.2, 5.2),
        (0.0, -26.8, 4.6, 3.4),
    ])

    # 5. Friendly curved puppy brow arch seated cleanly from Z=0
    part += _loft_circles([
        (0.0, 29.0, 0.0, 8.2),
        (0.0, 29.5, 3.2, 10.5),
        (0.0, 29.5, 11.0, 9.2),
    ])

    # 6. Top crown magnet landing pad seated cleanly from Z=0 to depth (ZERO mid-air boss!)
    part += Box(
        18.0,
        8.5,
        depth,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, outer_r - 1.2, 0.0)))

    # Trim dead flat at Z = 0 and Z = depth
    part -= Box(160.0, 160.0, 40.0, align=(Align.CENTER, Align.CENTER, Align.MAX)).locate(Location((0, 0, 0.0)))
    part -= Box(160.0, 160.0, 40.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).locate(Location((0, 0, depth)))

    # --- FUNCTIONAL SUBTRACTIONS ---
    # A. Round AMOLED aperture (Ø44.6 mm)
    part -= Cylinder(
        radius=P.BEZEL_APERTURE_D / 2.0 + 0.1,
        height=P.SHELL_FRONT_THICK + 4.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, -1.0)))

    # B. Inner bore sliding over Universal Core (Ø58.50 mm)
    part -= Cylinder(
        radius=inner_r,
        height=depth + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, 0.0, P.SHELL_FRONT_THICK)))

    # C. Anti-rotation index keyway at 6 o'clock (-Y)
    part -= Box(
        P.INDEX_KEY_W + 2 * P.SNAP_CLEARANCE,
        P.INDEX_KEY_H + 2.0,
        depth,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, -(inner_r + P.INDEX_KEY_H / 2.0 - 0.5), P.SHELL_FRONT_THICK)))

    # D. 4x N52 10x3mm Magnet pockets on rear rim
    for ang_deg in P.CORE_MAG_ANGLES:
        rad = math.radians(ang_deg)
        mx = P.CORE_MAG_RING_R * math.cos(rad)
        my = P.CORE_MAG_RING_R * math.sin(rad)
        part -= Cylinder(
            radius=P.MAG_POCKET_D / 2.0,
            height=P.MAG_POCKET_H + 1.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).locate(Location((mx, my, depth - P.MAG_POCKET_H)))

    # E. Top crown N52 10x3mm magnet pocket with 45° self-supporting teardrop roof (0 supports!)
    top_mag = (
        Cylinder(radius=P.MAG_POCKET_D / 2.0, height=P.MAG_POCKET_H + 1.5)
        .rotate(Axis.X, 90.0)
        .translate((0.0, outer_r + 3.0 - P.MAG_POCKET_H / 2.0, 11.5))
    )
    top_peak = (
        Box(P.MAG_POCKET_D / math.sqrt(2.0), P.MAG_POCKET_H + 1.5, P.MAG_POCKET_D / math.sqrt(2.0),
            align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.Y, 45.0)
        .translate((0.0, outer_r + 3.0 - P.MAG_POCKET_H / 2.0, 11.5 + P.MAG_POCKET_D * 0.25))
    )
    part -= top_mag + top_peak

    # F. Left (-X) & Right (+X) ear mortise slots opening cleanly UPWARD to rear plane (0 bridge roofs!)
    for sign, ey in [(-1.0, 14.0), (1.0, 10.5)]:
        part -= Box(
            9.0,
            11.0 + 2 * P.SNAP_CLEARANCE,
            depth - 8.0 + 2.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).locate(Location((sign * (outer_r - 1.0), ey, 8.0)))

    # G. Bottom USB-C cable pass-through opening cleanly UPWARD to rear plane (0 bridge roofs!)
    part -= Box(
        P.USBC_SLOT_W + 2.0,
        36.0,
        depth - 6.0 + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, -outer_r - 2.0, 6.0)))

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


def build_pup_ear_left() -> Part:
    """
    Playful semi-perked left ear (shorter, cocked outward & slightly upward).
    Print orientation: flat inner side on Z = 0.
    """
    with BuildPart() as bp:
        with BuildSketch(Plane.YZ.offset(0.0)):
            Ellipse(x_radius=5.2, y_radius=3.4)
        with BuildSketch(Plane.YZ.offset(11.0)):
            with Locations((1.5, 2.2)):
                Ellipse(x_radius=7.8, y_radius=4.2)
        with BuildSketch(Plane.YZ.offset(21.0)):
            with Locations((-3.5, 1.0)):
                Ellipse(x_radius=6.8, y_radius=3.6)
        with BuildSketch(Plane.YZ.offset(28.0)):
            with Locations((-8.5, -1.2)):
                Ellipse(x_radius=3.2, y_radius=2.2)
        loft()
    part = bp.part

    part += Box(
        7.5,
        10.8,
        6.8,
        align=(Align.MAX, Align.CENTER, Align.CENTER),
    ).locate(Location((1.0, 0.0, 0.0)))

    part = _ground_to_z0(part).translate((0.0, 0.0, -3.4))
    # Cut cleanly right on the Z = 0 plane so the entire inner ear & tenon rest DEAD FLAT on Z = 0!
    part -= Box(120.0, 120.0, 20.0, align=(Align.CENTER, Align.CENTER, Align.MAX))
    return part


def build_pup_ear_right() -> Part:
    """
    Asymmetrical longer droopy floppy right ear (hangs down with soft curved tip).
    Print orientation: dead-flat inner side on Z = 0 (100% support-free!).
    """
    with BuildPart() as bp:
        with BuildSketch(Plane.YZ.offset(0.0)):
            Ellipse(x_radius=5.2, y_radius=3.4)
        with BuildSketch(Plane.YZ.offset(12.0)):
            with Locations((-4.5, 0.8)):
                Ellipse(x_radius=8.4, y_radius=4.4)
        with BuildSketch(Plane.YZ.offset(24.0)):
            with Locations((-14.0, -0.4)):
                Ellipse(x_radius=7.8, y_radius=3.8)
        with BuildSketch(Plane.YZ.offset(34.5)):
            with Locations((-22.5, -1.4)):
                Ellipse(x_radius=3.8, y_radius=2.4)
        loft()
    part = bp.part

    part += Box(
        7.5,
        10.8,
        6.8,
        align=(Align.MAX, Align.CENTER, Align.CENTER),
    ).locate(Location((1.0, 0.0, 0.0)))

    part = _ground_to_z0(part).translate((0.0, 0.0, -3.4))
    # Cut cleanly right on the Z = 0 plane so the entire inner ear & tenon rest DEAD FLAT on Z = 0!
    part -= Box(120.0, 120.0, 20.0, align=(Align.CENTER, Align.CENTER, Align.MAX))
    return part


def _twig_2d_part(p0: tuple[float, float], p1: tuple[float, float], half_w: float, height: float) -> Part:
    """Create a clean extruded 2D rounded capsule between XY points p0 and p1."""
    dx, dy = p1[0] - p0[0], p1[1] - p0[1]
    length = math.hypot(dx, dy)
    ang_deg = math.degrees(math.atan2(dy, dx))
    cx, cy = (p0[0] + p1[0]) / 2.0, (p0[1] + p1[1]) / 2.0
    bar = (
        Box(length, half_w * 2.0, height, align=(Align.CENTER, Align.CENTER, Align.MIN))
        .rotate(Axis.Z, ang_deg)
        .translate((cx, cy, 0.0))
    )
    end0 = Cylinder(radius=half_w, height=height, align=(Align.CENTER, Align.CENTER, Align.MIN)).locate(
        Location((p0[0], p0[1], 0.0))
    )
    end1 = Cylinder(radius=half_w, height=height, align=(Align.CENTER, Align.CENTER, Align.MIN)).locate(
        Location((p1[0], p1[1], 0.0))
    )
    return bar + end0 + end1


def build_pup_antler_band() -> Part:
    """
    Classic wooden-twig single strapped antler headband (Dark Brown separate print).
    Built via clean flat-extruded 2.5D profiles so the entire branched wooden-twig antler
    is guaranteed single-body watertight and prints strongly along the XY plane!
    """
    arch_r_in = P.SHELL_OUTER_D / 2.0 + 0.6     # 37.6 mm
    arch_r_out = arch_r_in + 4.4                # 42.0 mm
    band_w = 11.4                               # Z height on build plate
    twig_h = 7.8                                # Organic twig thickness seated DEAD FLAT on Z = 0!
    twig_z0 = 0.0                               # ZERO floating overhang!

    # 1. Curved headband strap spanning ±52 deg around top (+Y)
    with BuildPart() as strap_bp:
        with BuildSketch(Plane.XY):
            Circle(radius=arch_r_out)
            Circle(radius=arch_r_in, mode=Mode.SUBTRACT)
        extrude(amount=band_w)
    part = strap_bp.part

    y_cut = arch_r_in * math.cos(math.radians(52.0))
    part -= Box(120.0, 120.0, 30.0, align=(Align.CENTER, Align.MAX, Align.MIN)).locate(Location((0.0, y_cut, -5.0)))

    # 2. Central thickened strap knot / magnet housing boss at 12 o'clock (+Y)
    part += Box(
        16.0,
        8.5,
        band_w,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).locate(Location((0.0, arch_r_in + 3.0, 0.0)))

    # 3. Single iconic crooked wooden-twig antler with 3 branched side tines
    p_root = (1.5, arch_r_out - 2.0)
    p_mid1 = (4.5, arch_r_out + 11.0)
    p_mid2 = (2.0, arch_r_out + 24.0)
    p_tip = (-2.5, arch_r_out + 38.0)

    tine_left = (-8.5, arch_r_out + 21.0)
    tine_right = (14.5, arch_r_out + 20.5)
    tine_top_right = (10.5, arch_r_out + 35.0)

    twig = _twig_2d_part(p_root, p_mid1, 3.3, twig_h)
    twig += _twig_2d_part(p_mid1, p_mid2, 2.9, twig_h)
    twig += _twig_2d_part(p_mid2, p_tip, 2.4, twig_h)
    twig += _twig_2d_part(p_mid1, tine_left, 2.3, twig_h)
    twig += _twig_2d_part(p_mid1, tine_right, 2.3, twig_h)
    twig += _twig_2d_part(p_mid2, tine_top_right, 2.0, twig_h)
    part += twig.translate((0.0, 0.0, twig_z0))

    # Embedded N52 10x3mm magnet pocket with 45° self-supporting teardrop roof (0 supports!)
    mag_c = (
        Cylinder(radius=P.MAG_POCKET_D / 2.0, height=P.MAG_POCKET_H + 1.5)
        .rotate(Axis.X, 90.0)
        .translate((0.0, arch_r_in + P.MAG_POCKET_H / 2.0 - 0.5, band_w / 2.0))
    )
    mag_p = (
        Box(P.MAG_POCKET_D / math.sqrt(2.0), P.MAG_POCKET_H + 1.5, P.MAG_POCKET_D / math.sqrt(2.0),
            align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.Y, 45.0)
        .translate((0.0, arch_r_in + P.MAG_POCKET_H / 2.0 - 0.5, band_w / 2.0 + P.MAG_POCKET_D * 0.25))
    )
    part -= mag_c + mag_p

    return _ground_to_z0(part)
