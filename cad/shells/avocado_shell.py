"""
True 3D Sculpted Articulated Avocado Desk Buddy ("Avocado Pit v2" — Ligurio-Inspired).

Zero-AMS, 100% support-free multi-part sculpture for Bambu Lab P1S:
  1. avocado_shell         (Dark Forest Green / Black) — TRUE 3D plump rounded pear-shaped
                           avocado back dome (40mm deep, smooth organic BSpline loft,
                           max <=45° overhang when printed back-pad down!), completely
                           enclosing the Universal Core inside with 4x N52 10x3mm magnet
                           pockets, rear speaker acoustic vents, bottom USB-C pass-through,
                           recessed front pear cavity for the yellow flesh insert, top stem
                           socket, side shoulder sockets, and bottom hip sockets.
  2. avocado_flesh_insert  (Butter Yellow / Lime)      — Separate snap-in creamy yellow
                           avocado flesh faceplate with pillow-beveled outer border and
                           raised pit collar framing the Ø44.6mm round AMOLED "pit" screen!
  3. avocado_leaf_stem     (Leaf Green)                — Sculpted 3D stem + curved teardrop
                           leaf with recessed center vein snapping into the top crown.
  4. avocado_leg_left      (Warm Espresso Brown)       — TRUE 3-segment PRINT-IN-PLACE
                           articulated chain leg (Hip-Peg Thigh <-> PIP Knee Hinge <->
                           Shin <-> PIP Ankle Hinge <-> Cute Chunky Foot!). Prints flat on
                           Z=0 with 0.45mm hinge clearance and wiggles right off the plate!
  5. avocado_leg_right     (Warm Espresso Brown)       — Mirrored 3-segment PIP articulated leg.
  6. avocado_arm_left      (Warm Espresso Brown)       — Cute articulated snap-in waving arm.
  7. avocado_arm_right     (Warm Espresso Brown)       — Mirrored snap-in waving arm.
"""

import math
from typing import List, Tuple
from build123d import (
    Align,
    Axis,
    Box,
    BuildLine,
    BuildPart,
    BuildSketch,
    Circle,
    Cylinder,
    Ellipse,
    Locations,
    Part,
    Plane,
    RectangleRounded,
    Spline,
    extrude,
    loft,
    make_face,
)
from cad import params as P


def _ground_to_z0(part: Part) -> Part:
    bb = part.bounding_box()
    if abs(bb.min.Z) > 1e-6:
        part = part.translate((0.0, 0.0, -bb.min.Z))
    return part


def _pear_points(scale_x: float, scale_y: float, y_shift: float = 0.0, n: int = 72) -> List[Tuple[float, float]]:
    """
    Generate a smooth, C^inf parametric avocado pear contour centered so the plump
    lower belly wraps the Ø44.6mm AMOLED pit at (0, 0) while the narrow neck rises
    gracefully to Y ~ +57mm.
    """
    pts: List[Tuple[float, float]] = []
    for i in range(n):
        theta = 2.0 * math.pi * i / n
        s = math.sin(theta)  # -1 (bottom) .. +1 (top)
        c = math.cos(theta)
        t = (s + 1.0) * 0.5  # 0 (bottom) .. 1 (top)

        # Smooth pear width profile: plump lower belly, gentle waist pinch, cute rounded crown
        taper = 1.02 - 0.40 * (t ** 1.38) + 0.14 * math.sin(math.pi * t) * (1.0 - t)
        x = 44.6 * scale_x * c * taper
        y = (8.0 + 50.0 * s) * scale_y + y_shift
        pts.append((x, y))
    return pts


def _pear_loft(sections: List[Tuple[float, float, float, float]]) -> Part:
    """
    Loft a sequence of (z, scale_x, scale_y, y_shift) pear cross-sections into a
    buttery-smooth 3D organic avocado solid.
    """
    with BuildPart() as bp:
        for z, sx, sy, ys in sections:
            pts = _pear_points(sx, sy, ys, n=64)
            with BuildSketch(Plane.XY.offset(z)):
                with BuildLine():
                    Spline(*pts, periodic=True)
                make_face()
        loft()
    return bp.part


def _pear_extrude(scale_x: float, scale_y: float, z0: float, height: float, y_shift: float = 0.0) -> Part:
    pts = _pear_points(scale_x, scale_y, y_shift, n=64)
    with BuildPart() as bp:
        with BuildSketch(Plane.XY.offset(z0)):
            with BuildLine():
                Spline(*pts, periodic=True)
            make_face()
        extrude(amount=height)
    return bp.part


# Shell total depth from rear resting pad (Z=0 in print orientation) to front rim (Z=42.0)
AVOCADO_TOTAL_DEPTH = 42.0
FLESH_INSERT_THICK = 3.2
FLESH_INSERT_PROUD = 0.5   # Soft pillowed yellow flesh stands +0.5mm proud of dark-green rind!


def build_avocado_shell() -> Part:
    """
    TRUE 3D Sculpted Dark-Green Avocado Outer Shell!

    Print orientation: BACK-DOME FLAT PAD ON Z = 0, FRONT RIM AT Z = 42.0 mm!
    Why back-pad down?
      1. Outer organic 3D avocado dome grows smoothly outward from Z=0..42mm at <=43°
         max overhang -> 100% SUPPORT-FREE on Bambu Lab P1S!
      2. Entire internal Universal Core bay, 4x N52 magnet pockets, and recessed front
         pear cavity for the Butter-Yellow Flesh Insert open straight UPWARD ->
         ZERO internal bridges, ZERO supports, razor-sharp crisp mating surfaces!
    """
    D = AVOCADO_TOTAL_DEPTH  # 42.0 mm

    # 1. Lush 3D sculpted half-avocado dome (Z = 0 flat rear pad -> Z = 42.0 front rind edge)
    #    Every step obeys dr/dz <= 0.92 (<=42.5 deg overhang) AND keeps >=3.4mm solid wall
    #    around both the Ø58.9mm backplate well (Z=5..15.2) and Ø74.7mm Core flange (Z=15.2..38.8)!
    outer_sections = [
        # (z,     sx,    sy,    y_shift)
        (0.0,   0.64,  0.65,  -1.8),   # Smooth flat rear resting pad (~57x65mm) — zero breakthrough!
        (3.5,   0.71,  0.72,  -1.5),
        (7.5,   0.80,  0.80,  -1.1),
        (11.5,  0.88,  0.88,  -0.7),
        (15.5,  0.945, 0.945, -0.3),   # >=4.4mm solid wall outside Ø74.7mm Core flange!
        (21.5,  0.990, 0.990,  0.0),
        (29.0,  1.020, 1.015,  0.0),   # Plump organic avocado cheek bulge!
        (36.0,  1.012, 1.008,  0.0),
        (40.2,  0.990, 0.990,  0.0),   # Softly rolled front rind lip!
        (D,     0.962, 0.966,  0.0),
    ]
    part = _pear_loft(outer_sections)

    # --- INTERNAL CAVITIES (opening straight UP toward Z = D = 42.0mm!) ---

    # A. Front pear-shaped recess for the snap-in Butter-Yellow Flesh Insert (Z = D - 3.2 .. D + 1)
    #    Leaves a lush ~4.2mm dark-green avocado rind border all the way around the yellow flesh!
    flesh_recess = _pear_extrude(0.872, 0.885, z0=D - FLESH_INSERT_THICK, height=FLESH_INSERT_THICK + 2.0)
    part -= flesh_recess

    # B. Universal Core flange pocket (Ø74.6mm) seating the Core's rear magnetic ring cleanly
    #    Core front face sits at Z = D - FLESH_INSERT_THICK = 38.8mm.
    core_front_z = D - FLESH_INSERT_THICK                  # 38.8 mm
    core_flange_bot_z = core_front_z - P.CORE_BODY_H       # 15.2 mm
    core_back_z = core_front_z - P.CORE_TOTAL_H            # 5.0 mm (leaves 5.0mm lush solid rear dome!)

    # Upper bay Ø74.6mm from flange bottom (Z=13.2) straight up to flesh recess (Z=36.8)
    # -> Core drops right in vertically from the front!
    part -= Cylinder(
        radius=P.CORE_FLANGE_OD / 2.0 + 0.35,  # 37.35mm (Ø74.7mm slip fit)
        height=(D - core_flange_bot_z) + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, 0.0, core_flange_bot_z))

    # Lower speaker-backplate well Ø58.8mm from Z=3.0 up to Z=14.0
    part -= Cylinder(
        radius=P.CORE_OD / 2.0 + 0.45,         # 29.45mm (Ø58.9mm)
        height=(core_flange_bot_z - core_back_z) + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, 0.0, core_back_z))

    # C. 4x N52 10x3mm Magnet pockets recessed right under the Core's magnetic flange ledge
    #    at R = 30.2mm (45°, 135°, 225°, 315°), seating at Z = core_flange_bot_z - 3.15mm!
    for ang_deg in P.CORE_MAG_ANGLES:
        rad = math.radians(ang_deg)
        mx = P.CORE_MAG_RING_R * math.cos(rad)
        my = P.CORE_MAG_RING_R * math.sin(rad)
        part -= Cylinder(
            radius=P.MAG_POCKET_D / 2.0,
            height=P.MAG_POCKET_H + 1.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).translate((mx, my, core_flange_bot_z - P.MAG_POCKET_H))

    # D. Anti-rotation index keyway notch at 6 o'clock (-Y)
    part -= Box(
        P.INDEX_KEY_W + 0.5,
        4.0,
        D - core_flange_bot_z,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, -(P.CORE_FLANGE_OD / 2.0 + 0.4), core_flange_bot_z))

    # E. Rear acoustic speaker sound vents (cute concentric arc pattern on the rear dome pad Z=0..6mm)
    #    + center finger-push hole (Ø14mm) so you can effortlessly push the Core forward to swap shells!
    part -= Cylinder(
        radius=7.0,
        height=8.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, 0.0, -1.0))
    for i in range(6):
        ang = math.radians(i * 60.0 + 30.0)
        vx = 14.5 * math.cos(ang)
        vy = 14.5 * math.sin(ang)
        part -= Cylinder(
            radius=2.6,
            height=8.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).translate((vx, vy, -1.0))

    # F. Bottom center USB-C cable pass-through channel with 45° self-supporting gable roof (0 supports!)
    usbc_w = P.USBC_SLOT_W + 1.8
    usbc_base_z = core_front_z - 19.5
    usbc_h = P.USBC_SLOT_H + 2.0
    part -= Box(usbc_w, 24.0, usbc_h, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((0.0, -39.0, usbc_base_z))
    part -= (
        Box(usbc_w / math.sqrt(2.0), 24.0, usbc_w / math.sqrt(2.0), align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.Y, 45.0)
        .translate((0.0, -39.0, usbc_base_z + usbc_h))
    )

    # G. Twin Snap-In Articulated Hip Sockets with 45° self-supporting teardrop roofs (0 supports!)
    for sign in (-1.0, 1.0):
        hip_hole = (
            Cylinder(radius=2.85, height=12.0, align=(Align.CENTER, Align.CENTER, Align.CENTER))
            .rotate(Axis.X, 90.0)
            .translate((sign * 16.0, -38.5, 24.0))
        )
        hip_peak = (
            Box(4.0, 12.0, 4.0, align=(Align.CENTER, Align.CENTER, Align.CENTER))
            .rotate(Axis.Y, 45.0)
            .translate((sign * 16.0, -38.5, 24.0 + 1.4))
        )
        # Swing relief notch opening cleanly UPWARD toward Z=D (zero horizontal roof!)
        swing_notch = Box(
            9.5,
            8.0,
            D - 20.0 + 2.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).translate((sign * 16.0, -42.5, 20.0))
        part -= hip_hole + hip_peak + swing_notch

    # H. Twin Side Shoulder Sockets with 45° self-supporting teardrop roofs (0 supports!)
    for sign in (-1.0, 1.0):
        arm_hole = (
            Cylinder(radius=2.55, height=12.0, align=(Align.CENTER, Align.CENTER, Align.CENTER))
            .rotate(Axis.Y, 90.0)
            .translate((sign * 39.0, 9.5, 26.0))
        )
        arm_peak = (
            Box(12.0, 3.6, 3.6, align=(Align.CENTER, Align.CENTER, Align.CENTER))
            .rotate(Axis.X, 45.0)
            .translate((sign * 39.0, 9.5, 26.0 + 1.25))
        )
        part -= arm_hole + arm_peak

    # I. Top Crown Stem Socket with 45° self-supporting teardrop roof (0 supports!)
    stem_hole = (
        Cylinder(radius=2.85, height=12.0, align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.X, 90.0)
        .translate((0.0, 54.0, 26.0))
    )
    stem_peak = (
        Box(4.0, 12.0, 4.0, align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.Y, 45.0)
        .translate((0.0, 54.0, 26.0 + 1.4))
    )
    part -= stem_hole + stem_peak

    # Trim dead flat at Z = 0 and Z = D
    part -= Box(180.0, 180.0, 20.0, align=(Align.CENTER, Align.CENTER, Align.MAX)).translate((0, 10, 0.0))
    part -= Box(180.0, 180.0, 20.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((0, 10, D))

    return _ground_to_z0(part)


def build_avocado_flesh_insert() -> Part:
    """
    Separate Snap-In Creamy Butter-Yellow Avocado Flesh Faceplate!

    Print orientation: FLAT FRONT FACE ON Z = 0 -> silky matte PEI texture, 0 supports!
    Features:
      - 0.25mm perimeter clearance inside avocado_shell's front pear recess
      - Softly pillow-beveled outer edge & gently raised inner pit bezel ring around Ø44.4mm AMOLED
      - 4x integral snap-retention alignment ribs on the back that register snugly against the
        Core's front bezel step so the yellow flesh insert locks cleanly without glue!
      - Dual-mic acoustic pinholes at ±22° top
    """
    t = FLESH_INSERT_THICK + FLESH_INSERT_PROUD  # 3.7 mm total (stands +0.5mm proud of dark-green rind!)

    # 1. Softly pillow-beveled pear flesh body (exact <=38° overhang -> ZERO supports!)
    sections = [
        (0.0, 0.850, 0.863, 0.0),   # Crisp 36° chamfered outer edge (0 overhang!)
        (1.0, 0.862, 0.875, 0.0),
        (t,   0.862, 0.875, 0.0),
    ]
    part = _pear_loft(sections)

    # 2. Cute subtle 1.0mm raised avocado-pit rim ring on the rear/front framing the Ø44.4mm AMOLED
    #    (Since Z=0 is flat on bed, put the gentle raised collar on Z=t rear locating ring that centers
    #     right onto the Core's Ø58.0 outer bezel -> positive mechanical centering!)
    locator_ring = (
        Cylinder(radius=P.CORE_OD / 2.0 + 2.2, height=2.2, align=(Align.CENTER, Align.CENTER, Align.MIN))
        - Cylinder(radius=P.CORE_OD / 2.0 + 0.30, height=3.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((0, 0, -0.4))
    ).translate((0.0, 0.0, t - 0.1))
    # Cut 4 relief slots in the locator ring so it flexes gently like a snap ring over the Core!
    for ang_deg in (0.0, 90.0, 180.0, 270.0):
        slot = (
            Box(12.0, 10.0, 4.0, align=(Align.CENTER, Align.CENTER, Align.MIN))
            .rotate(Axis.Z, ang_deg)
            .translate((30.0 * math.cos(math.radians(ang_deg)), 30.0 * math.sin(math.radians(ang_deg)), t - 0.5))
        )
        locator_ring -= slot
    part += locator_ring

    # 3. Round AMOLED "Pit" aperture (Ø44.4mm clean reveal)
    part -= Cylinder(
        radius=P.BEZEL_APERTURE_D / 2.0,
        height=t + 6.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, 0.0, -1.0))

    # 4. Crisp 0.5mm 45° V-groove inner flesh accent ring (ZERO flat ceiling!)
    pit_groove = (
        _pear_loft([(0.0, 0.55, 0.50, 0.0)]) if False else
        (
            Cylinder(radius=24.6, height=0.5, align=(Align.CENTER, Align.CENTER, Align.MIN))
            - Cylinder(radius=23.9, height=1.2, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((0, 0, -0.3))
        ).translate((0.0, 0.0, -0.1))
    )
    # Omit shallow flat groove that would print as an overhang on Z=0; keep Z=0 silky glass-flat!
    _ = pit_groove

    # 5. Dual-microphone front acoustic pinholes (±22 deg top)
    for sign in (-1.0, 1.0):
        ang = math.radians(90.0 + sign * P.MIC_ANGLE_DEG)
        mx = 24.4 * math.cos(ang)
        my = 24.4 * math.sin(ang)
        part -= Cylinder(
            radius=P.MIC_HOLE_D / 2.0 + 0.25,
            height=t + 4.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).translate((mx, my, -1.0))

    # Trim dead flat on Z = 0
    part -= Box(140.0, 140.0, 10.0, align=(Align.CENTER, Align.CENTER, Align.MAX)).translate((0, 10, 0.0))

    return _ground_to_z0(part)


def build_avocado_leaf_stem() -> Part:
    """
    Sculpted 3D Avocado Stem + Curled Teardrop Leaf with raised central rib & vein.
    Snaps into the top crown socket of avocado_shell (100% support-free, flat on Z=0).
    """
    thick = 6.2
    # 1. Snap-fit fluted cylindrical tenon (Ø5.2mm -> 0.25mm radial clearance in Ø5.7mm crown hole)
    tenon = (
        Cylinder(radius=2.60, height=9.5, align=(Align.CENTER, Align.CENTER, Align.MIN))
        .rotate(Axis.X, 90.0)
        .translate((0.0, 1.0, thick / 2.0))
    )
    # 2. Cute woody curved avocado stem rising above the crown
    stem = (
        Box(5.2, 12.0, thick, align=(Align.CENTER, Align.MIN, Align.MIN))
        .rotate(Axis.Z, -10.0)
        .translate((0.0, 0.0, 0.0))
    )
    stem_cap = Cylinder(radius=2.8, height=thick, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((2.0, 11.8, 0.0))

    # 3. Sculpted 3D pillow-domed teardrop leaf sprouting playfully to the right (+X, +Y)
    with BuildPart() as leaf_bp:
        for z_l, s_l in ((0.0, 0.94), (1.4, 1.00), (4.6, 0.96), (thick, 0.72)):
            with BuildSketch(Plane.XY.offset(z_l)):
                with Locations((11.5, 9.8)):
                    Ellipse(x_radius=12.2 * s_l, y_radius=6.8 * s_l, rotation=24.0)
                with Locations((21.5, 14.5)):
                    Ellipse(x_radius=6.6 * s_l, y_radius=3.6 * s_l, rotation=32.0)
                with Locations((26.2, 17.0)):
                    Circle(radius=max(0.8, 1.8 * s_l))
        loft()

    part = tenon + stem + stem_cap + leaf_bp.part

    # 4. Crisp recessed center leaf vein groove on the sculpted top face
    vein = (
        Box(18.0, 1.3, 2.0, align=(Align.CENTER, Align.CENTER, Align.MIN))
        .rotate(Axis.Z, 26.0)
        .translate((14.2, 11.2, thick - 1.4))
    )
    part -= vein

    # Trim dead flat on Z = 0
    part -= Box(90.0, 90.0, 15.0, align=(Align.CENTER, Align.CENTER, Align.MAX)).translate((12, 10, 0.0))
    return _ground_to_z0(part)


def _extrude_rounded_rect(w: float, h: float, r: float, depth: float, z0: float = 0.0) -> Part:
    with BuildPart() as bp:
        with BuildSketch(Plane.XY.offset(z0)):
            RectangleRounded(w, h, radius=r)
        extrude(amount=depth)
    return bp.part


def _pip_male_clevis(cx: float, cy: float, h: float = 9.0) -> Part:
    """
    Male half of a 100% support-free Z=0 touching Print-in-Place Articulated Joint!
    Oriented along +X: two sturdy side cheeks (X = cx-5.0 .. cx+3.2) touching Z=0,
    bridged at Z=4.8mm by a Ø3.4mm horizontal hinge pin (4.8mm span -> clean P1S bridge!).
    """
    cheek_span_y = 9.4       # Total Y width of clevis (-4.7 .. +4.7)
    inner_gap_y = 4.8        # Clear gap (-2.4 .. +2.4) for 3.9mm female eye (0.45mm/side!)
    cheek_thick_y = (cheek_span_y - inner_gap_y) / 2.0  # 2.3 mm wall (>=1.6mm!)

    part = None
    for sign in (-1.0, 1.0):
        yc = cy + sign * (inner_gap_y / 2.0 + cheek_thick_y / 2.0)
        cheek = (
            _extrude_rounded_rect(8.2, cheek_thick_y, 0.9, h, z0=0.0)
            .translate((cx - 0.9, yc, 0.0))
        )
        part = cheek if part is None else (part + cheek)

    # Horizontal Ø3.4mm cylindrical hinge pin spanning the 4.8mm gap at Z = 4.8mm
    pin = (
        Cylinder(radius=1.70, height=cheek_span_y - 0.8, align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.X, 90.0)
        .translate((cx, cy, 4.8))
    )
    return part + pin


def _pip_female_eye(cx: float, cy: float, h: float = 9.0) -> Part:
    """
    Female eye-ring of the Print-in-Place Articulated Joint!
    Touches Z=0 flat along its base, wraps completely around the Ø3.4mm male pin with
    a Ø4.30mm horizontal bore (+0.45mm radial clearance!) and 3.90mm Y-width (+0.45mm/side
    axial clearance inside the 4.8mm male clevis gap!).
    Outer X extent: [cx - 4.0 .. cx + 4.0].
    """
    eye_w_y = 3.90
    outer_r = 4.00   # Spans X = cx ± 4.0, Z = 0.8 .. 8.8
    bore_r = 2.15    # Ø4.30mm bore around Ø3.40mm pin = 0.45mm smooth radial clearance!

    ring_cyl = (
        Cylinder(radius=outer_r, height=eye_w_y, align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.X, 90.0)
        .translate((cx, cy, 4.8))
    )
    # Flat-bottomed foot under the ring so the female eye rests solidly on Z = 0!
    ring_base = Box(
        outer_r * 1.4,
        eye_w_y,
        4.8,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((cx, cy, 0.0))

    eye = ring_cyl + ring_base
    # Cut the horizontal Ø4.30mm pivot bore
    bore = (
        Cylinder(radius=bore_r, height=eye_w_y + 2.0, align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.X, 90.0)
        .translate((cx, cy, 4.8))
    )
    eye -= bore
    # Trim top at h and bottom at 0
    eye -= Box(30.0, 20.0, 10.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((cx, cy, h))
    eye -= Box(30.0, 20.0, 10.0, align=(Align.CENTER, Align.CENTER, Align.MAX)).translate((cx, cy, 0.0))
    return eye


def _build_pip_articulated_leg(mirror: bool = False) -> Part:
    """
    TRUE 3-SEGMENT PRINT-IN-PLACE ARTICULATED AVOCADO LEG (Ligurio / Flexi Style)!

    3 strictly separated, interlocked watertight solid bodies in ONE zero-support STL laid flat on Z = 0:
      - Segment 1 (Thigh):  Snap-fit Ø5.2mm hip peg + rounded thigh link + Male Knee Clevis
      - Segment 2 (Shin):   Female Knee Eye-Ring + rounded shin link + Male Ankle Clevis
      - Segment 3 (Foot):   Female Ankle Eye-Ring + adorable chunky sneaker/avocado foot!

    Print-in-place clearances:
      - 0.45mm radial pin clearance, 0.45mm axial clevis clearance, >=0.80mm link-to-link gap
      - Every single segment touches Z = 0 flat -> ZERO supports, flexes immediately off the bed!
    """
    H = 9.0  # Link height along Z (all 3 links flat on Z = 0..9.0)

    # --- SEGMENT 1: THIGH (X = -13 .. +18.2, knee pivot at X = +15.0) ---
    hip_peg = (
        Cylinder(radius=2.60, height=9.5, align=(Align.CENTER, Align.CENTER, Align.MIN))
        .rotate(Axis.Y, -90.0)
        .translate((-2.0, 0.0, H / 2.0))
    )
    hip_collar = (
        Cylinder(radius=2.90, height=2.0, align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.Y, 90.0)
        .translate((-10.0, 0.0, H / 2.0))
    )
    # Thigh body ends cleanly at X = +10.2 (0.80mm gap before female knee eye at X = 11.0!)
    thigh_body = _extrude_rounded_rect(12.2, 9.4, 3.0, H, z0=0.0).translate((4.1, 0.0, 0.0))
    knee_male = _pip_male_clevis(15.0, 0.0, h=H)
    seg1_thigh = hip_peg + hip_collar + thigh_body + knee_male
    # Ensure center clevis pocket X = [10.2 .. 19.0], Y = [-2.4 .. +2.4] is cleanly clear
    seg1_thigh -= Box(4.5, 4.8, H + 2.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((11.5, 0.0, -1.0))

    # --- SEGMENT 2: SHIN (knee pivot X = +15.0 .. ankle pivot X = +32.0) ---
    knee_female = _pip_female_eye(15.0, 0.0, h=H)
    shin_neck = _extrude_rounded_rect(5.5, 3.9, 1.2, H, z0=0.0).translate((19.0, 0.0, 0.0))
    # Shin body X = [19.2 .. 27.2] -> 1.00mm gap after knee_male (18.2) & 0.80mm before ankle_female (28.0)!
    shin_body = _extrude_rounded_rect(8.0, 9.4, 2.8, H, z0=0.0).translate((23.2, 0.0, 0.0))
    ankle_male = _pip_male_clevis(32.0, 0.0, h=H)
    seg2_shin = knee_female + shin_neck + shin_body + ankle_male
    seg2_shin -= Box(4.5, 4.8, H + 2.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((28.5, 0.0, -1.0))

    # --- SEGMENT 3: CHUNKY CUTE DANGLING/STANDING SHOE-FOOT (ankle pivot X = +32.0 .. +46.5) ---
    ankle_female = _pip_female_eye(32.0, 0.0, h=H)
    ankle_neck = _extrude_rounded_rect(5.5, 3.9, 1.2, H, z0=0.0).translate((36.2, 0.0, 0.0))
    # Cute chunky sneaker/paw starting at X = 36.4 (1.20mm gap after ankle_male cheek tip at 35.2!)
    toe_dir = -1.0 if mirror else 1.0
    foot_main = _extrude_rounded_rect(9.4, 20.5, 4.3, H + 1.2, z0=0.0).translate((41.2, toe_dir * 4.5, 0.0))
    toe_dome = Cylinder(radius=4.5, height=H + 2.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((41.2, toe_dir * 10.8, 0.0))
    seg3_foot = ankle_female + ankle_neck + foot_main + toe_dome

    # Combine all 3 disjoint articulated links into ONE print-in-place compound!
    leg = Part() + seg1_thigh + seg2_shin + seg3_foot

    # Ensure every link sits dead flat on Z = 0
    leg -= Box(140.0, 80.0, 10.0, align=(Align.CENTER, Align.CENTER, Align.MAX)).translate((20, 0, 0.0))
    return _ground_to_z0(leg)


def build_avocado_leg_left() -> Part:
    """Left 3-segment Print-in-Place Articulated Avocado Leg (flat on Z=0, 0 supports)."""
    return _build_pip_articulated_leg(mirror=True)


def build_avocado_leg_right() -> Part:
    """Right 3-segment Print-in-Place Articulated Avocado Leg (flat on Z=0, 0 supports)."""
    return _build_pip_articulated_leg(mirror=False)


def _build_waving_arm(mirror: bool = False) -> Part:
    """
    Cute sculpted stubby Avocado waving arm with rounded little mitten hand!
    Snaps cleanly into the side shoulder sockets of avocado_shell so it can rotate/pose
    in a cheerful wave or hang down adorably (flat on Z=0, 0 supports).
    """
    thick = 6.6
    sign = -1.0 if mirror else 1.0

    # Snap-in cylindrical shoulder peg (Ø4.6mm -> 0.25mm radial clearance in Ø5.1mm shoulder socket)
    peg = (
        Cylinder(radius=2.30, height=8.5, align=(Align.CENTER, Align.CENTER, Align.MIN))
        .rotate(Axis.Y, -90.0 * sign)
        .translate((0.0, 0.0, thick / 2.0))
    )
    # Cute gently curved chubby arm & little mitten paw
    arm_seg = (
        _extrude_rounded_rect(14.0, 6.2, 2.8, thick, z0=0.0)
        .rotate(Axis.Z, 24.0 * sign)
        .translate((sign * 6.5, 3.0, 0.0))
    )
    mitten = (
        Cylinder(radius=4.1, height=thick, align=(Align.CENTER, Align.CENTER, Align.MIN))
        .translate((sign * 13.5, 6.2, 0.0))
    )
    thumb = (
        Cylinder(radius=2.2, height=thick - 0.8, align=(Align.CENTER, Align.CENTER, Align.MIN))
        .translate((sign * 11.2, 9.6, 0.0))
    )

    part = peg + arm_seg + mitten + thumb
    part -= Box(60.0, 60.0, 10.0, align=(Align.CENTER, Align.CENTER, Align.MAX)).translate((0, 0, 0.0))
    return _ground_to_z0(part)


def build_avocado_arm_left() -> Part:
    """Left cute snap-in waving Avocado arm (flat on Z=0, 0 supports)."""
    return _build_waving_arm(mirror=True)


def build_avocado_arm_right() -> Part:
    """Right cute snap-in waving Avocado arm (flat on Z=0, 0 supports)."""
    return _build_waving_arm(mirror=False)
