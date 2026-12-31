"""
Phase 2 Snap-On Accessories Pack (Zero-AMS single-color parts for Bambu Lab P1S):

  1. acc_sunglasses         — Bold Aviator / Pixel-Frame Sunglasses rim hooking onto bezel lip
  2. acc_headphones_band    — Over-ear arched Headphones band with twin earcups hugging sides
  3. acc_mini_top_hat       — Classic Mini Top Hat with N52 10x3mm magnetic base pocket
  4. acc_party_hat          — Festive fluted Party Hat with top bobble & N52 magnet pocket
  5. acc_halo_diffuser_ring — Thin snap-in translucent bezel diffuser collar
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
    RectangleRounded,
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


def _rounded_rect(w: float, h: float, r: float, depth: float, z0: float = 0.0) -> Part:
    with BuildPart() as bp:
        with BuildSketch(Plane.XY.offset(z0)):
            RectangleRounded(w, h, radius=r)
        extrude(amount=depth)
    return bp.part


def build_acc_sunglasses() -> Part:
    """
    Bold Aviator / Pixel-Frame Sunglasses that hook cleanly over the bezel lip.
    Print orientation: flat front face on Z = 0, rear bezel hooks extending up (+Z).
    Zero supports required!
    """
    frame_t = 3.2
    lens_w = 22.0
    lens_h = 16.0
    eye_sep = 12.2  # Aligns open lenses cleanly over the AMOLED eyes (±8.3mm centers)

    # 1. Left & right outer pixel-aviator frames
    left_outer = _rounded_rect(lens_w, lens_h, 3.8, frame_t).translate((-eye_sep, 0.0, 0.0))
    right_outer = _rounded_rect(lens_w, lens_h, 3.8, frame_t).translate((eye_sep, 0.0, 0.0))
    part = left_outer + right_outer

    # 2. Classic aviator double-bridge bars (upper brow bar + nose bridge)
    part += _rounded_rect(32.0, 2.8, 1.0, frame_t).translate((0.0, 6.0, 0.0))
    part += _rounded_rect(10.0, 2.6, 1.0, frame_t).translate((0.0, 2.0, 0.0))

    # 3. Bold pixel side-temple wings extending toward bezel perimeter
    for sign in (-1.0, 1.0):
        part += Box(11.0, 4.4, frame_t, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate(
            (sign * 26.0, 4.0, 0.0)
        )
        # Rear bezel-lip retention hook clips extending backward (+Z) with 45° self-supporting lip!
        hook_stem = Box(3.0, 4.4, 9.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate(
            (sign * 30.0, 4.0, frame_t - 0.5)
        )
        hook_lip = (
            Box(2.8, 4.4, 2.8, align=(Align.CENTER, Align.CENTER, Align.CENTER))
            .rotate(Axis.Y, sign * 45.0)
            .translate((sign * 28.6, 4.0, frame_t + 7.2))
        )
        part += hook_stem + hook_lip

    # 4. Subtract crisp open lens cutouts (so glowing AMOLED eyes shine straight through!)
    for sign in (-1.0, 1.0):
        cut = _rounded_rect(lens_w - 5.2, lens_h - 4.8, 2.4, frame_t + 2.0, z0=-1.0).translate(
            (sign * eye_sep, -0.3, 0.0)
        )
        part -= cut

    return _ground_to_z0(part)


def build_acc_headphones_band() -> Part:
    """
    Detachable Over-Ear Headphones band with twin circular acoustic earcups.
    Clips snugly onto the outer Core / Shell perimeter (Ø74.5mm inner arch).
    Print orientation: laid flat on back face (Z = 0) — 100% support-free!
    """
    arch_r_in = P.SHELL_OUTER_D / 2.0 + P.SNAP_CLEARANCE  # 37.25 mm
    arch_r_out = arch_r_in + 4.8                          # 42.05 mm
    band_w = 13.0                                         # Z height on print bed

    # 1. Main arched headband spanning top 210 degrees (-15 deg to +195 deg)
    with BuildPart() as bp:
        with BuildSketch(Plane.XY):
            Circle(radius=arch_r_out)
            Circle(radius=arch_r_in, mode=Mode.SUBTRACT)
        extrude(amount=band_w)
    part = bp.part

    # Trim lower half below Y = -10 mm so the headphones clip cleanly over the sides
    part -= Box(140.0, 80.0, 30.0, align=(Align.CENTER, Align.MAX, Align.MIN)).translate((0.0, -8.0, -5.0))

    # 2. Cushioned top headband pad accent at 12 o'clock (+Y)
    part += _rounded_rect(28.0, 6.2, 2.5, band_w).translate((0.0, arch_r_out + 0.5, 0.0))

    # 3. Twin circular over-ear headphone cups on left (-X) and right (+X), ALL seated flat on Z=0!
    for sign in (-1.0, 1.0):
        cup_outer = _rounded_rect(12.0, 26.0, 5.2, band_w, z0=0.0).translate((sign * (arch_r_out + 3.2), 1.5, 0.0))
        cushion = _rounded_rect(5.5, 22.0, 2.4, band_w - 0.8, z0=0.0).translate((sign * (arch_r_in + 1.5), 1.5, 0.0))
        detail = _rounded_rect(3.0, 14.0, 1.2, band_w - 1.6, z0=0.0).translate((sign * (arch_r_out + 9.2), 1.5, 0.0))
        part += cup_outer + cushion + detail

    # Keep top and bottom flat & clean
    part -= Box(160.0, 160.0, 20.0, align=(Align.CENTER, Align.CENTER, Align.MAX)).translate((0, 0, 0.0))
    part -= Box(160.0, 160.0, 20.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((0, 0, band_w))

    return _ground_to_z0(part)


def build_acc_mini_top_hat() -> Part:
    """
    Dapper Mini Top Hat with flat brim, subtle waisted crown, raised hatband,
    and embedded N52 10x3mm magnet pocket in the base.
    Print orientation: flat brim on Z = 0 (100% support-free!).
    """
    # 1. Wide flat brim disc
    part = _loft_circles([
        (0, 0, 0.0, 22.5),
        (0, 0, 2.8, 23.2),
        (0, 0, 4.2, 22.0),
    ])

    # 2. Raised decorative hatband collar
    part += Cylinder(radius=15.4, height=5.5, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((0, 0, 3.8))

    # 3. Classic subtly flaring top-hat crown (slightly wider at top!)
    part += _loft_circles([
        (0, 0,  8.5, 14.0),
        (0, 0, 18.0, 14.8),
        (0, 0, 27.5, 16.4),
        (0, 0, 29.0, 15.6),
    ])

    # 4. Recessed top crown dish (classic silhouette detail)
    part -= Cylinder(radius=12.6, height=1.6, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate((0, 0, 27.8))

    # 5. Embedded N52 10x3mm magnet pocket with 45° self-supporting conical dome ceiling (0 supports!)
    part -= Cylinder(
        radius=P.MAG_POCKET_D / 2.0,
        height=P.MAG_POCKET_H + 0.2,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, 0.0, -0.2))
    part -= _loft_circles([
        (0, 0, P.MAG_POCKET_H - 0.05, P.MAG_POCKET_D / 2.0),
        (0, 0, P.MAG_POCKET_H + P.MAG_POCKET_D / 2.0, 0.4),
    ])

    return _ground_to_z0(part)


def build_acc_party_hat() -> Part:
    """
    Festive fluted Party Hat cone with scalloped rim, top pom bobble,
    and embedded N52 10x3mm magnet pocket (45° self-supporting cone ceiling!).
    Print orientation: flat base on Z = 0 (100% support-free!).
    """
    # 1. Crisp tall festive cone
    part = _loft_circles([
        (0, 0,  0.0, 17.5),
        (0, 0,  4.0, 16.2),
        (0, 0, 22.0,  8.2),
        (0, 0, 33.5,  3.2),
    ])

    # 2. Scalloped festive base collar (10 overlapping rounded beads around bottom)
    for i in range(10):
        ang = math.radians(i * 36.0)
        part += Cylinder(radius=3.2, height=4.4, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate(
            (16.6 * math.cos(ang), 16.6 * math.sin(ang), 0.0)
        )

    # 3. Top festive bobble (strict <=44° self-supporting flare — zero droop!)
    part += _loft_circles([
        (0, 0, 32.5, 3.0),
        (0, 0, 35.5, 5.4),
        (0, 0, 38.2, 5.4),
        (0, 0, 40.8, 3.2),
        (0, 0, 41.8, 1.0),
    ])

    # 4. Embedded N52 10x3mm magnet pocket with 45° self-supporting conical dome ceiling (0 supports!)
    part -= Cylinder(
        radius=P.MAG_POCKET_D / 2.0,
        height=P.MAG_POCKET_H + 0.2,
        align=(Align.CENTER, Align.CENTER, Align.MIN),
    ).translate((0.0, 0.0, -0.2))
    part -= _loft_circles([
        (0, 0, P.MAG_POCKET_H - 0.05, P.MAG_POCKET_D / 2.0),
        (0, 0, P.MAG_POCKET_H + P.MAG_POCKET_D / 2.0, 0.4),
    ])

    return _ground_to_z0(part)


def build_acc_halo_diffuser_ring() -> Part:
    """
    Thin snap-in Translucent Halo Diffuser Ring for printing in translucent white/green PLA.
    Snaps cleanly over the Universal Core front bezel with micro-faceted outer glow bevel.
    Print orientation: flat front face on Z = 0 (100% support-free!).
    """
    inner_r = P.BEZEL_APERTURE_D / 2.0 + 0.1      # 22.30 mm (clears active 43.76mm AMOLED)
    snap_r  = P.CORE_OD / 2.0 + P.SNAP_CLEARANCE  # 29.25 mm (snaps over Core OD 58.0mm)
    outer_r = snap_r + 2.4                        # 31.65 mm sleek glowing halo ring
    total_h = 6.8

    # 1. Chamfered glowing halo front bevel + snap sleeve
    part = _loft_circles([
        (0, 0, 0.0, outer_r - 1.8),
        (0, 0, 2.0, outer_r),
        (0, 0, total_h, outer_r),
    ])

    # 2. Inner bore clearing AMOLED aperture (front) and snapping over Core (rear)
    part -= Cylinder(radius=inner_r, height=total_h + 4.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate(
        (0, 0, -2.0)
    )
    part -= Cylinder(radius=snap_r, height=total_h, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate(
        (0, 0, 2.2)
    )

    # 3. 16 subtle decorative light-diffracting flutes around the outer halo rim
    for i in range(16):
        ang = math.radians(i * 22.5)
        part -= Cylinder(radius=0.9, height=total_h + 2.0, align=(Align.CENTER, Align.CENTER, Align.MIN)).translate(
            ((outer_r + 0.25) * math.cos(ang), (outer_r + 0.25) * math.sin(ang), -1.0)
        )

    return _ground_to_z0(part)
