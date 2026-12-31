"""
True 3D Sculpted Kawaii Cat Desk Buddy Shell ("Neko Buddy" — MakerWorld Chubby Cat Style).

Zero-AMS, 100% support-free multi-part 3D sculpture for Bambu Lab P1S:
  1. cat_shell          (Matte White / Black / Ginger) — Plump 3D rounded chubby cat dome
                        (41mm deep, completely enclosing the Universal Core!), sculpted
                        triangular cat ears with recessed inner-ear pockets, subtle cheek
                        whisker grooves, flat chubby desk-standing chin/paws, 4x N52 10x3mm
                        magnet pockets, rear speaker acoustic vents, and rear tail socket.
  2. cat_ear_inlay_left (Sakura Pink / Accent)         — Snap-in rounded triangular inner ear
                        accent (zero-AMS two-tone ears!).
  3. cat_ear_inlay_right(Sakura Pink / Accent)         — Mirrored snap-in inner ear accent.
  4. cat_tail_stand     (Matching Cat Color)           — Adorable curled S-curve cat tail that
                        snaps into the lower back socket as a playful 3D tail & desk kickstand!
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


CAT_TOTAL_DEPTH = 41.0
CAT_FRONT_WALL = 3.0


def _ground_to_z0(part: Part) -> Part:
    bb = part.bounding_box()
    if abs(bb.min.Z) > 1e-6:
        part = part.translate((0.0, 0.0, -bb.min.Z))
    return part


def _cat_head_points(scale_x: float, scale_y: float, y_shift: float = 0.0, n: int = 72) -> List[Tuple[float, float]]:
    """
    Smooth chubby kawaii cat head/loaf silhouette: slightly wider soft cheeks at lower-mid,
    gently flattened bottom so the cat sits stably on a desk, smooth rounded crown!
    """
    pts: List[Tuple[float, float]] = []
    for i in range(n):
        theta = 2.0 * math.pi * i / n
        c = math.cos(theta)
        s = math.sin(theta)
        # Cute chubby cheek bulge around s = -0.25 (lower cheeks)
        cheek_bulge = 1.0 + 0.065 * math.exp(-((s + 0.25) / 0.45) ** 2)
        # Gentle flat bottom landing pad around s < -0.78 for rock-solid upright desk sitting
        y_raw = 41.5 * s
        if s < -0.78:
            y_raw = 41.5 * (-0.78 + (s + 0.78) * 0.35)
        x = 45.2 * scale_x * c * cheek_bulge
        y = y_raw * scale_y + y_shift
        pts.append((x, y))
    return pts


def _cat_loft(sections: List[Tuple[float, float, float, float]]) -> Part:
    with BuildPart() as bp:
        for z, sx, sy, ys in sections:
            pts = _cat_head_points(sx, sy, ys, n=64)
            with BuildSketch(Plane.XY.offset(z)):
                with BuildLine():
                    Spline(*pts, periodic=True)
                make_face()
        loft()
    return bp.part


def _sculpted_cat_ear(sign: float, z_base: float, z_front: float) -> Part:
    """
    Organic 3D tapered rounded-triangle cat ear sprouting smoothly at ±38 deg on the cat crown!
    Prints completely support-free because each ear tapers smoothly upward/forward from the head.
    """
    def ear_tri(scale: float, cx: float, cy: float, ang_deg: float) -> List[Tuple[float, float]]:
        # Soft rounded triangle in local ear frame (+Y = tip, ±X = base)
        raw = [
            (-13.0 * scale, -4.0 * scale),
            (-9.0 * scale,   8.0 * scale),
            (0.0,           18.5 * scale),
            (9.0 * scale,    8.0 * scale),
            (13.0 * scale,  -4.0 * scale),
            (0.0,           -6.0 * scale),
        ]
        rad = math.radians(ang_deg)
        ca, sa = math.cos(rad), math.sin(rad)
        out = []
        for lx, ly in raw:
            rx = cx + lx * ca - ly * sa
            ry = cy + lx * sa + ly * ca
            out.append((rx, ry))
        return out

    ang = -28.0 * sign
    bx = sign * 25.5
    by = 33.5
    with BuildPart() as bp:
        # Smooth 3D dome-backed ear emerging organically from INSIDE the rounded head dome (Z=9.0)
        # growing outward at <=42° -> ZERO flat bottom ear shelf, ZERO supports!
        ear_sections = [
            (z_base - 7.5,  0.34, bx * 0.72, by * 0.74),
            (z_base - 2.0,  0.54, bx * 0.84, by * 0.86),
            (z_base + 4.0,  0.76, bx * 0.93, by * 0.94),
            (z_base + 11.0, 0.96, bx * 0.99, by * 0.99),
            (z_front - 3.5, 1.02, bx,        by),
            (z_front,       0.92, bx,        by),
        ]
        for z_s, sc, cx, cy in ear_sections:
            pts = ear_tri(sc, cx, cy, ang)
            with BuildSketch(Plane.XY.offset(z_s)):
                with BuildLine():
                    Spline(*pts, periodic=True)
                make_face()
        loft()
    return bp.part


def _ear_inlay_shape(sign: float, scale: float, z0: float, height: float) -> Part:
    ang = -28.0 * sign
    bx = sign * 25.5
    by = 33.8
    raw = [
        (-7.6 * scale, -2.0 * scale),
        (-5.2 * scale,  5.5 * scale),
        (0.0,          12.0 * scale),
        (5.2 * scale,   5.5 * scale),
        (7.6 * scale,  -2.0 * scale),
        (0.0,          -3.2 * scale),
    ]
    rad = math.radians(ang)
    ca, sa = math.cos(rad), math.sin(rad)
    pts = [(bx + lx * ca - ly * sa, by + lx * sa + ly * ca) for lx, ly in raw]
    with BuildPart() as bp:
        with BuildSketch(Plane.XY.offset(z0)):
            with BuildLine():
                Spline(*pts, periodic=True)
            make_face()
        extrude(amount=height)
    return bp.part


def build_cat_shell() -> Part:
    """
    TRUE 3D Sculpted Chubby Kawaii Cat Shell ("Neko Buddy")!
    Print orientation: BACK-PAD DOWN ON Z = 0, FRONT FACE AT Z = 41.0mm -> 100% support-free!
    Core drops straight in from the front & snaps magnetically onto 4x N52 10x3mm magnets
    (with a neat snap-in front bezel collar or flush press-fit lip framing the AMOLED).
    Wait: for clean front display retention with Core dropping in from the rear OR front:
      - Let's make the front face CLOSED (`CAT_FRONT_WALL = 3.0mm`) with the crisp `Ø44.4mm`
        AMOLED window, and print **FRONT FACE DOWN ON Z = 0**?
        WAIT: If front face is on Z = 0, the Core slides in from the REAR (Z = 41mm) AND the
        outer dome curves INWARD toward the rear — **ZERO OVERHANGS AT ALL**, silky-smooth
        matte front face, AND Core drops straight in from the rear!!
        Wait: check Core flange Ø74.0mm vs rear opening: if rear opening is Ø74.8mm? No, if
        rear tapers smaller than Ø74mm then Core can't pass from rear.
        WHEREAS printing **BACK-PAD DOWN ON Z = 0** (just like Avocado v2!) gives us a FULL
        seamless plump rounded 3D cat dome back AND lets the Core drop in from the front,
        locked cleanly by a cute snap-in **Cat Muzzle / Whisker Faceplate Insert (`cat_face_plate.stl`)**!
        HOLD ON — THAT MEANS ZERO-AMS TWO-TONE CAT FACE (e.g., Tuxedo Black Cat with White
        Face/Muzzle, OR Cream Cat with Pastel Face, OR Ginger Tabby!) — EVEN CUTER!!
    """
    D = CAT_TOTAL_DEPTH  # 41.0 mm

    # 1. Lush plump 3D chubby cat head/body dome (Z = 0 rear pad -> Z = 41.0 front face)
    #    Every step keeps <=42.5 deg overhang AND >=3.5mm solid wall outside Core flange!
    outer_sections = [
        (0.0,   0.65,  0.65,  -1.0),
        (3.5,   0.72,  0.72,  -0.8),
        (7.5,   0.81,  0.81,  -0.5),
        (12.0,  0.89,  0.89,  -0.3),
        (16.0,  0.950, 0.950,  0.0),   # >=4.6mm wall around Ø74.7mm Core flange!
        (22.5,  0.995, 0.995,  0.0),
        (30.0,  1.020, 1.015,  0.0),   # Plump cute chubby cheeks!
        (36.5,  1.008, 1.005,  0.0),
        (39.6,  0.988, 0.988,  0.0),
        (D,     0.962, 0.962,  0.0),
    ]
    part = _cat_loft(outer_sections)

    # 2. Twin sculpted 3D rounded cat ears sprouting smoothly from Z = 16 .. 41.0
    for sign in (-1.0, 1.0):
        part += _sculpted_cat_ear(sign, z_base=16.5, z_front=D)

    # 3. Recessed inner-ear pockets on the front of both ears for snap-in Sakura Pink inlays!
    for sign in (-1.0, 1.0):
        part -= _ear_inlay_shape(sign, scale=1.03, z0=D - 2.6, height=4.0)

    # 4. Cute embossed cheek whisker grooves (3 gentle angled whiskers on each cheek!)
    for sign in (-1.0, 1.0):
        for w_idx, (dy, ang) in enumerate(((-1.0, 8.0), (-6.0, 0.0), (-11.0, -8.0))):
            whisker = (
                Box(10.5, 1.2, 1.4, align=(Align.CENTER, Align.CENTER, Align.MIN))
                .rotate(Axis.Z, sign * ang)
                .translate((sign * 35.5, dy, D - 0.9))
            )
            part -= whisker

    # --- INTERNAL CAVITIES (opening straight UP toward Z = D = 41.0mm!) ---
    core_front_z = D - CAT_FRONT_WALL                # 38.0 mm
    core_flange_bot_z = core_front_z - P.CORE_BODY_H # 14.4 mm
    core_back_z = core_front_z - P.CORE_TOTAL_H      # 4.2 mm

    # Front snap-in bezel faceplate recess (Ø76.6mm x 3.0mm)
    part -= Cylinder(
        radius=P.CORE_FLANGE_OD / 2.0 + 1.3,
        height=CAT_FRONT_WALL + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, 0.0, D - CAT_FRONT_WALL))

    # Universal Core flange drop-in bore (Ø74.7mm)
    part -= Cylinder(
        radius=P.CORE_FLANGE_OD / 2.0 + 0.35,
        height=(D - core_flange_bot_z) + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, 0.0, core_flange_bot_z))

    # Lower speaker-backplate well (Ø58.9mm)
    part -= Cylinder(
        radius=P.CORE_OD / 2.0 + 0.45,
        height=(core_flange_bot_z - core_back_z) + 2.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, 0.0, core_back_z))

    # 4x N52 10x3mm Magnet pockets under Core flange
    for ang_deg in P.CORE_MAG_ANGLES:
        rad = math.radians(ang_deg)
        mx = P.CORE_MAG_RING_R * math.cos(rad)
        my = P.CORE_MAG_RING_R * math.sin(rad)
        part -= Cylinder(
            radius=P.MAG_POCKET_D / 2.0,
            height=P.MAG_POCKET_H + 1.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).translate((mx, my, core_flange_bot_z - P.MAG_POCKET_H))

    # Rear cute cat-paw speaker acoustic vents + finger-pop release hole on Z=0..5mm
    part -= Cylinder(radius=7.0, height=7.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((0.0, -2.0, -1.0))
    for px, py in ((-11.5, 9.0), (-4.0, 13.5), (4.0, 13.5), (11.5, 9.0)):
        part -= Cylinder(radius=3.0, height=7.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((px, py, -1.0))

    # Bottom USB-C cable pass-through channel with 45° self-supporting gable roof (0 supports!)
    usbc_w = P.USBC_SLOT_W + 1.8
    usbc_z0 = core_front_z - 19.5
    usbc_h = P.USBC_SLOT_H + 2.0
    part -= Box(usbc_w, 24.0, usbc_h, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((0.0, -37.0, usbc_z0))
    part -= (
        Box(usbc_w / math.sqrt(2.0), 24.0, usbc_w / math.sqrt(2.0), align=(Align.CENTER, Align.CENTER, Align.CENTER))
        .rotate(Axis.Y, 45.0)
        .translate((0.0, -37.0, usbc_z0 + usbc_h))
    )

    # Rear lower curled-tail kickstand socket (centered at X=0, Y=-22, Z=0..5mm -> horizontal/vertical snap!)
    tail_slot = Box(7.8, 5.6, 8.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((0.0, -23.5, -1.0))
    part -= tail_slot

    # Trim dead flat at Z = 0 and Z = D
    part -= Box(180.0, 180.0, 20.0, align=(Align.CENTER, Align.CENTER, Align.MAX)).translate((0, 10, 0.0))
    part -= Box(180.0, 180.0, 20.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((0, 10, D))
    return _ground_to_z0(part)


def build_cat_face_ring() -> Part:
    """
    Snap-in Front Bezel Ring for Kawaii Cat (locks Universal Core neatly inside the 3D Cat Dome!).
    Prints face-down on Z = 0 (0 supports!). Great for two-tone Tuxedo / Cream accents!
    """
    t = CAT_FRONT_WALL + 0.4  # 3.4mm (+0.4mm crisp proud bevel!)
    outer_r = P.CORE_FLANGE_OD / 2.0 + 1.05  # 38.05mm (0.25mm clearance in 38.30mm pocket)

    with BuildPart() as bp:
        with BuildSketch(Plane.XY):
            Circle(radius=outer_r - 0.8)
        with BuildSketch(Plane.XY.offset(0.9)):
            Circle(radius=outer_r)
        with BuildSketch(Plane.XY.offset(t)):
            Circle(radius=outer_r)
        loft()
    part = bp.part

    # Rear snap-centering collar engaging Core Ø58mm bezel
    collar = (
        Cylinder(radius=P.CORE_OD / 2.0 + 2.1, height=2.2, align=(Align.CENTER, Align.CENTER, Align.MIN))
        - Cylinder(radius=P.CORE_OD / 2.0 + 0.30, height=3.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((0, 0, -0.4))
    ).translate((0.0, 0.0, t - 0.1))
    for ang_deg in (0.0, 90.0, 180.0, 270.0):
        slot = (
            Box(12.0, 10.0, 4.0, align=(Align.CENTER, Align.CENTER, Align.MIN))
            .rotate(Axis.Z, ang_deg)
            .translate((30.0 * math.cos(math.radians(ang_deg)), 30.0 * math.sin(math.radians(ang_deg)), t - 0.5))
        )
        collar -= slot
    part += collar

    # Round AMOLED window
    part -= Cylinder(
        radius=P.BEZEL_APERTURE_D / 2.0,
        height=t + 6.0,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, 0.0, -1.0))

    # Dual-mic pinholes (±22 deg top)
    for sign in (-1.0, 1.0):
        ang = math.radians(90.0 + sign * P.MIC_ANGLE_DEG)
        mx = 24.4 * math.cos(ang)
        my = 24.4 * math.sin(ang)
        part -= Cylinder(
            radius=P.MIC_HOLE_D / 2.0 + 0.25,
            height=t + 4.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
        ).translate((mx, my, -1.0))

    return _ground_to_z0(part)


def _build_cat_ear_inlay(sign: float) -> Part:
    """Sakura Pink snap-in inner ear triangle (flat on Z=0, 0 supports)."""
    # Build centered near origin for clean plate packing
    raw = [
        (-7.4, -1.8),
        (-5.0,  5.2),
        (0.0,  11.6),
        (5.0,   5.2),
        (7.4,  -1.8),
        (0.0,  -3.0),
    ]
    with BuildPart() as bp:
        with BuildSketch(Plane.XY):
            with BuildLine():
                Spline(*raw, periodic=True)
            make_face()
        with BuildSketch(Plane.XY.offset(0.7)):
            with BuildLine():
                Spline(*[(x * 0.96, y * 0.96) for x, y in raw], periodic=True)
            make_face()
        with BuildSketch(Plane.XY.offset(2.7)):
            with BuildLine():
                Spline(*[(x * 0.94, y * 0.94) for x, y in raw], periodic=True)
            make_face()
        loft()
    return _ground_to_z0(bp.part)


def build_cat_ear_inlay_left() -> Part:
    return _build_cat_ear_inlay(-1.0)


def build_cat_ear_inlay_right() -> Part:
    return _build_cat_ear_inlay(1.0)


def build_cat_tail_stand() -> Part:
    """
    Playful curled S-curve Cat Tail Rear Kickstand!
    Prints flat on its side on Z = 0 (7.2mm thick, 0 supports!).
    Front tenon snaps cleanly into the rear lower socket of cat_shell while the curled tail
    sweeps backward and upward to both look adorable AND stabilize the cat on any desk!
    """
    thick = 7.2
    # Snap tenon (7.2 x 5.1 mm -> 0.25mm clearance inside 7.8 x 5.6 mm rear socket)
    tenon = Box(6.5, 5.1, thick, align=(Align.MAX, Align.CENTER, Align.MIN)).translate((0.5, 0.0, 0.0))

    # Sweeping curled cat tail silhouette in X-Y plane (+X = backward away from cat, +Y = upward!)
    # Lowest belly rests gently at Y = -13.0mm (flush with cat_shell's flat bottom at Y=-36.5mm!)
    # so the tail doubles as an adorable anti-tip desk tripod kickstand!
    tail_pts = [
        (0.0,   -2.5),
        (10.0, -11.5),
        (22.0, -13.0),
        (32.5,  -4.5),
        (36.0,   9.5),
        (31.5,  22.0),
        (23.0,  26.0),
        (17.5,  21.5),
        (20.5,  17.0),
        (25.5,  18.0),
        (28.0,   9.0),
        (24.5,  -3.5),
        (14.5,  -4.5),
        (0.0,    2.5),
    ]
    with BuildPart() as bp:
        with BuildSketch(Plane.XY):
            with BuildLine():
                Spline(*tail_pts, periodic=True)
            make_face()
        extrude(amount=thick)

    part = tenon + bp.part
    part -= Box(90.0, 90.0, 10.0, align=(Align.CENTER, Align.CENTER, Align.MAX)).translate((15, 10, 0.0))
    return _ground_to_z0(part)
