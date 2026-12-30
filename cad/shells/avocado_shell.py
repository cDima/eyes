"""
Standing Articulated Avocado Desk Buddy Shell ("Avocado Pit").

The 1.75" round AMOLED screen sits right where the avocado pit belongs!
Zero-AMS multi-part design for Bambu Lab P1S:
  1. avocado_shell     (Avocado Green / Black) — Iconic pear-shaped avocado half with raised
                                                 flesh rim framing the Ø44.6mm AMOLED pit,
                                                 4x N52 10x3mm magnet pockets, Core slip bore,
                                                 top stem socket, and twin snap-in C-clip hip
                                                 sockets with standing stop-ledges.
  2. avocado_leaf_stem (Leaf Green / Black)    — Cute stubby stem with sculpted curled teardrop
                                                 leaf & recessed vein; snaps into top crown.
  3. avocado_leg_left  (Dark Brown / Black)    — Articulated snap-in swinging leg with chunky
                                                 flat standing foot (CG-balanced to stand
                                                 upright on desk OR dangle off a shelf edge!).
  4. avocado_leg_right (Dark Brown / Black)    — Mirrored articulated snap-in right leg & foot.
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


def _extrude_rounded_rect(w: float, h: float, r: float, depth: float, z0: float = 0.0) -> Part:
    with BuildPart() as bp:
        with BuildSketch(Plane.XY.offset(z0)):
            RectangleRounded(w, h, radius=r)
        extrude(amount=depth)
    return bp.part


def _pear_profile_solid(scale_xy: float, z0: float, z1: float) -> Part:
    """
    Create a smooth iconic pear-shaped Avocado silhouette extruded from z0 to z1.
    Lower plump belly centered at (0, 0) wrapping the Ø44.6mm AMOLED pit,
    tapering organically upward to a cute rounded narrow pear crown at Y = +53mm.
    """
    h = z1 - z0
    r_belly = 38.8 * scale_xy
    r_mid   = 31.2 * scale_xy
    r_top   = 21.5 * scale_xy

    # Smooth pear hull formed by lofting/uniting overlapping rounded discs + tangent bridge
    belly = Cylinder(radius=r_belly, height=h, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((0.0, 0.0, z0))
    waist = Cylinder(radius=r_mid, height=h, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((0.0, 17.5 * scale_xy, z0))
    crown = Cylinder(radius=r_top, height=h, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((0.0, 34.0 * scale_xy, z0))

    # Tapered side-cheek bridge connecting belly (R=38.8 @ Y=0) smoothly to crown (R=21.5 @ Y=34)
    with BuildPart() as bridge_bp:
        with BuildSketch(Plane.XY.offset(z0)):
            with Locations((0.0, 0.0)):
                Circle(radius=r_belly)
            with Locations((0.0, 17.5 * scale_xy)):
                Circle(radius=r_mid)
            with Locations((0.0, 34.0 * scale_xy)):
                Circle(radius=r_top)
        extrude(amount=h)

    # Add smooth side tangents via rotated rounded boxes bridging Y=0..34 on ±X
    part = belly + waist + crown
    for sign in (-1.0, 1.0):
        # Angle of tangent line from (sign*38.8, 0) to (sign*21.5, 34)
        dx = (r_top - r_belly) * sign
        dy = 34.0 * scale_xy
        length = math.hypot(dx, dy)
        ang_deg = math.degrees(math.atan2(dy, dx))
        mid_x = sign * (r_belly + r_top) * 0.5 - sign * 5.0
        mid_y = 17.0 * scale_xy
        cheek = (
            Box(length, 13.0 * scale_xy, h, align=(Align.CENTER, Align.CENTER, Align.MIN))
            .rotate(Axis.Z, ang_deg)
            .translate((mid_x, mid_y, z0))
        )
        part += cheek

    return part


def build_avocado_shell() -> Part:
    """
    Standing Pear-Shaped Avocado Character Shell with twin articulated hip C-clip sockets.
    Print orientation: flat front face on Z = 0, rear magnet mating plane at Z = SHELL_DEPTH (20.8mm).
    100% support-free!
    """
    inner_r = P.SHELL_INNER_D / 2.0        # 29.25 mm (+0.25mm slip over Universal Core)
    depth = P.SHELL_DEPTH                  # 20.8 mm

    # 1. Softly beveled pear-shaped Avocado body (subtle 2.2mm front chamfer)
    #    Use layered pear body with clean flat front face on Z = 0
    part = _pear_profile_solid(0.955, 0.0, 2.0)
    part += _pear_profile_solid(1.000, 1.8, depth)

    # 2. Twin sturdy hip mounting bosses at bottom-left & bottom-right (X = ±16.5, Y = -37.5)
    #    Housing the snap-in C-clip articulation sockets for the swinging legs!
    for sign in (-1.0, 1.0):
        hip_boss = Box(
            13.0,
            10.5,
            depth,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).translate((sign * 16.5, -37.0, 0.0))
        part += hip_boss

    # Trim dead flat at Z = 0 and Z = depth
    part -= Box(160.0, 180.0, 30.0, align=(Align.CENTER, Align.CENTER, Align.MAX)).translate((0, 10, 0.0))
    part -= Box(160.0, 180.0, 30.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((0, 10, depth))

    # --- FUNCTIONAL SUBTRACTIONS ---
    # A. Subtle carved avocado flesh step framing the round AMOLED "pit" (Ø44.6mm aperture)
    part -= Cylinder(
        radius=P.BEZEL_APERTURE_D / 2.0 + 0.1,
        height=P.SHELL_FRONT_THICK + 5.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, 0.0, -1.0))

    # Decorative shallow flesh ring groove around the pit (gives crisp two-tone look even in 1 color!)
    flesh_groove = (
        Cylinder(radius=27.2, height=1.2, align=(Align.CENTER, Align.CENTER, Align.MIN))
        - Cylinder(radius=25.4, height=2.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((0, 0, -0.4))
    ).translate((0.0, 0.0, -0.3))
    part -= flesh_groove

    # B. Inner bore sliding cleanly over Universal Core (Ø58.50 mm)
    part -= Cylinder(
        radius=inner_r,
        height=depth + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, 0.0, P.SHELL_FRONT_THICK))

    # C. Anti-rotation index keyway at 6 o'clock (-Y)
    part -= Box(
        P.INDEX_KEY_W + 2 * P.SNAP_CLEARANCE,
        P.INDEX_KEY_H + 2.0,
        depth,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, -(inner_r + P.INDEX_KEY_H / 2.0 - 0.5), P.SHELL_FRONT_THICK))

    # D. 4x N52 10x3mm Magnet pockets on rear rim (45/135/225/315 deg)
    for ang_deg in P.CORE_MAG_ANGLES:
        rad = math.radians(ang_deg)
        mx = P.CORE_MAG_RING_R * math.cos(rad)
        my = P.CORE_MAG_RING_R * math.sin(rad)
        part -= Cylinder(
            radius=P.MAG_POCKET_D / 2.0,
            height=P.MAG_POCKET_H + 1.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).translate((mx, my, depth - P.MAG_POCKET_H))

    # E. Twin snap-in C-clip articulation hip sockets (horizontal X-axis barrel sockets!)
    #    Each socket accepts a Ø5.4mm horizontal hinge barrel on avocado_leg_left/right
    #    with +0.30mm smooth swing clearance (Ø6.0mm bore) and a 4.6mm snap-in mouth at bottom (-Y).
    for sign in (-1.0, 1.0):
        # Horizontal cylindrical pivot bore along X (centered at Y = -39.0, Z = 10.4)
        bore = (
            Cylinder(radius=3.05, height=16.0, align=(Align.CENTER, Align.CENTER, Align.CENTER))
            .rotate(Axis.Y, 90.0)
            .translate((sign * 16.5, -39.0, 10.4))
        )
        # Snap-in entry slot opening downward (-Y) narrower than Ø6.1mm (4.6mm) so barrel snaps captive!
        mouth = Box(
            16.0,
            6.5,
            4.5,
            align=(Align.CENTER, Align.MAX, Align.CENTER),
        ).translate((sign * 16.5, -39.0, 10.4))
        # Center vertical leg-neck clearance slot (5.6mm wide) so leg stem swings freely forward/backward!
        neck_slot = Box(
            5.8,
            10.0,
            16.0,
            align=(Align.CENTER, Align.MAX, Align.CENTER),
        ).translate((sign * 16.5, -35.5, 10.4))
        part -= bore + mouth + neck_slot

    # F. Top crown stem socket at 12 o'clock (+Y = 55.5mm) for snap-on Cute Leaf + Stem!
    stem_hole = (
        Cylinder(radius=2.75, height=9.0, align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.X, 90.0)
        .translate((0.0, 53.0, 10.4))
    )
    part -= stem_hole

    # G. Bottom center USB-C cable pass-through between the two legs (X = 0, -Y)
    part -= Box(
        P.USBC_SLOT_W + 1.5,
        24.0,
        P.USBC_SLOT_H + 3.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, -36.0, 6.2))

    # H. Dual-microphone front acoustic pinholes (±22 deg from top)
    for sign in (-1.0, 1.0):
        ang = math.radians(90.0 + sign * P.MIC_ANGLE_DEG)
        mx = 24.4 * math.cos(ang)
        my = 24.4 * math.sin(ang)
        part -= Cylinder(
            radius=P.MIC_HOLE_D / 2.0 + 0.2,
            height=P.SHELL_FRONT_THICK + 4.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).translate((mx, my, -1.0))

    return _ground_to_z0(part)


def build_avocado_leaf_stem() -> Part:
    """
    Cute stubby avocado stem + sculpted curled teardrop leaf with recessed center vein.
    Snaps into the top crown socket of avocado_shell.
    Print orientation: laid flat on Z = 0 (100% support-free!).
    """
    thick = 5.4
    # 1. Snap-fit cylindrical stem tenon (Ø5.0mm -> 0.25mm radial clearance into Ø5.5mm hole)
    tenon = (
        Cylinder(radius=2.5, height=8.5, align=(Align.CENTER, Align.CENTER, Align.MIN))
        .rotate(Axis.X, 90.0)
        .translate((0.0, 1.0, thick / 2.0))
    )
    # 2. Cute woody stem stub rising above the avocado crown
    stem = (
        Box(4.8, 11.0, thick, align=(Align.CENTER, Align.MIN, Align.MIN))
        .rotate(Axis.Z, -8.0)
        .translate((0.0, 0.0, 0.0))
    )
    stem_cap = Cylinder(radius=2.5, height=thick, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((1.5, 11.0, 0.0))

    # 3. Expressive teardrop leaf sprouting playfully to the right (+X, +Y)
    #    Built as smooth overlapping ellipses extruded cleanly along Z (watertight, zero overhangs!)
    with BuildPart() as leaf_bp:
        with BuildSketch(Plane.XY):
            with Locations((10.5, 9.5)):
                Ellipse(x_radius=11.0, y_radius=6.2, rotation=24.0)
            with Locations((19.5, 13.5)):
                Ellipse(x_radius=6.2, y_radius=3.4, rotation=32.0)
            with Locations((24.0, 15.8)):
                Circle(radius=1.8)
        extrude(amount=thick)

    part = tenon + stem + stem_cap + leaf_bp.part

    # 4. Crisp recessed center leaf vein groove on top face for crisp 3D printed texture
    vein = (
        Box(16.0, 1.4, 1.6, align=(Align.CENTER, Align.CENTER, Align.MIN))
        .rotate(Axis.Z, 26.0)
        .translate((13.0, 10.6, thick - 1.1))
    )
    part -= vein

    # Trim bottom dead flat at Z = 0 so the entire leaf + stem prints effortlessly on PEI!
    part -= Box(80.0, 80.0, 15.0, align=(Align.CENTER, Align.CENTER, Align.MAX)).translate((10, 10, 0.0))

    return _ground_to_z0(part)


def _build_articulated_leg(mirror_x: bool = False) -> Part:
    """
    Build one articulated snap-in Avocado leg with chunky CG-balanced standing foot!

    Print orientation: lying FLAT ON ITS SIDE (X-Z silhouette extruded along Z = 11.0mm width,
    with horizontal Ø5.4mm snap-in hinge barrel extending across the full hip!).
    Wait: let's keep the print-bed orientation 100% flat & support-free:
      - In local leg coords (before grounding):
          X = front-to-back foot depth (+X = toe forward, -X = heel backward balancing Core CG!)
          Y = vertical height (+Y = hip up at Y = +24mm, Y = 0 = flat shoe sole!)
          Z = leg width (11.6 mm thick; barrel spans full 11.6 mm, leg neck is 5.0 mm centered
              so it passes cleanly through the 5.8mm neck slot on avocado_shell!).
      - Wait: if leg neck is 5.0mm centered on Z = 5.8mm and hip barrel is 11.6mm wide,
        laying it flat on Z = 0 would leave a 3.3mm step under the leg neck.
      - EVEN BETTER FOR ZERO-SUPPORT PRINTING:
        Print the leg **UPRIGHT STANDING ON ITS FLAT SHOE SOLE (Z = 0)**!!
        Let's check overhang angles when standing upright on its flat shoe sole:
          - Shoe sole (`14 mm wide × 28 mm deep`) sits DEAD FLAT on the PEI plate (huge adhesion!).
          - Chunky cylindrical/pill ankle rises vertically (`Ø 5.0 mm` neck, `0°` overhang!).
          - Hip T-barrel (`Ø 5.4 mm × 11.6 mm`) flares out at 45° chamfered shoulders from the
            5.0 mm ankle (`3.3 mm` side flare over `3.3 mm` vertical rise = exact **45° self-supporting**!).
        BOOM!! **100% SUPPORT-FREE, STANDS FLAT ON ITS OWN SHOE SOLE ON THE PEI PLATE,
        AND SNAPS STRAIGHT INTO THE AVOCADO HIP C-CLIP!!**
    """
    foot_w = 13.5      # X width of cute chunky shoe
    foot_d = 28.0      # Y front-to-back sole depth (+Y = toe forward, -Y = stabilizer heel back!)
    foot_h = 7.6       # Shoe height
    neck_w = 5.0       # Fits cleanly inside 5.8mm avocado hip neck slot (+0.4mm/side free swing!)
    neck_d = 6.2
    leg_h  = 24.5      # Hip pivot center height above desk (Z = 24.5mm)
    barrel_r = 2.70    # Ø5.40mm barrel snaps into Ø6.10mm C-clip (+0.35mm radial smooth swing!)
    barrel_len = 11.6  # Spans inside 13.0mm hip boss!

    # Slight cute outward toe splay (+6 deg for right foot, -6 deg for left foot)
    toe_ang = -6.0 if mirror_x else 6.0

    # 1. Cute chunky rounded sneaker/foot sole (flat on Z = 0, shifted slightly backward toward -Y
    #    so the sole extends directly beneath the Core's center of gravity at Z_assembly = -13mm!)
    foot_sole = _extrude_rounded_rect(foot_w, foot_d, 5.2, foot_h, z0=0.0).translate((0.0, -3.5, 0.0))
    # Cute raised rounded toe-cap bump on front (+Y)
    toe_cap = (
        Cylinder(radius=foot_w / 2.0 - 0.8, height=foot_h + 2.2, align=(Align.CENTER, Align.CENTER, Align.MIN))
        .translate((0.0, 4.2, 0.0))
    )
    foot = (foot_sole + toe_cap).rotate(Axis.Z, toe_ang)

    # 2. Vertical sturdy leg shaft rising from ankle (Z = foot_h - 1) to hip pivot (Z = leg_h)
    leg_shaft = _extrude_rounded_rect(neck_w, neck_d, 2.0, leg_h - foot_h + 1.5, z0=foot_h - 1.0)

    # 3. 45-degree self-supporting hip collar flare up to the horizontal snap-in hinge barrel
    with BuildPart() as flare_bp:
        with BuildSketch(Plane.XY.offset(leg_h - 6.0)):
            RectangleRounded(neck_w, neck_d, radius=2.0)
        with BuildSketch(Plane.XY.offset(leg_h - 2.0)):
            RectangleRounded(barrel_len - 0.4, barrel_r * 1.9, radius=1.8)
        loft()

    # 4. Horizontal cylindrical snap-in hip hinge barrel along X-axis (centered at Z = leg_h)
    barrel = (
        Cylinder(radius=barrel_r, height=barrel_len, align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.Y, 90.0)
        .translate((0.0, 0.0, leg_h))
    )

    part = foot + leg_shaft + flare_bp.part + barrel

    # Trim dead flat at Z = 0
    part -= Box(60.0, 60.0, 10.0, align=(Align.CENTER, Align.CENTER, Align.MAX)).translate((0, 0, 0.0))
    return _ground_to_z0(part)


def build_avocado_leg_left() -> Part:
    """Left articulated standing Avocado leg (prints upright on flat shoe sole, 0 supports)."""
    return _build_articulated_leg(mirror_x=True)


def build_avocado_leg_right() -> Part:
    """Right articulated standing Avocado leg (prints upright on flat shoe sole, 0 supports)."""
    return _build_articulated_leg(mirror_x=False)
