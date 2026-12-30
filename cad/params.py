"""
EYES Desk Companion — Single Source of Truth Parametric CAD Dimensions (mm)

Hardware target:
  Waveshare ESP32-S3-Touch-AMOLED-1.75 (Bare Board, SKU 31261)
  - 466x466 round QSPI AMOLED (CO5300), active area Ø43.76mm, outer assembly Ø48.96mm
  - 803040 1000mAh LiPo cell (40 x 30 x 8 mm)
  - 8Ω 2W mini speaker (Ø28mm max x 5mm)
  - N52 10x3mm axial disc magnets
  - Bambu Lab P1S build volume: 256 x 256 x 256 mm, 0.4mm nozzle
"""

# ---------------------------------------------------------------------------
# Printer & Tolerance Rules (Bambu Lab P1S, 0.4mm nozzle)
# ---------------------------------------------------------------------------
P1S_BUILD_X = 256.0
P1S_BUILD_Y = 256.0
P1S_BUILD_Z = 256.0

MIN_WALL = 1.6              # >= 1.6 mm everywhere (4 perimeters @ 0.4mm)
SNAP_CLEARANCE = 0.25       # 0.20 - 0.30 mm spec for snap fits
SLIP_CLEARANCE = 0.32       # Radial slip clearance for PCB seating
MAG_NOMINAL_D = 10.0        # N52 10x3mm magnet nominal diameter
MAG_NOMINAL_H = 3.0         # N52 10x3mm magnet nominal thickness
MAG_PRESS_FIT_CLR = 0.18    # 0.15 - 0.20 mm press-fit clearance
MAG_POCKET_D = MAG_NOMINAL_D + MAG_PRESS_FIT_CLR   # 10.18 mm
MAG_POCKET_H = MAG_NOMINAL_H + 0.15                # 3.15 mm

# ---------------------------------------------------------------------------
# Waveshare ESP32-S3-Touch-AMOLED-1.75 (SKU 31261) Envelope
# ---------------------------------------------------------------------------
PCB_OD = 48.96
PCB_BAY_D = PCB_OD + 2 * SLIP_CLEARANCE            # 49.60 mm
DISPLAY_ACTIVE_D = 43.76
BEZEL_APERTURE_D = 44.40                           # Clean reveal around active AMOLED
PCB_STACK_H = 10.40
PCB_BAY_DEPTH = 11.00                              # Seated flush behind front bezel lip
FRONT_LIP_THICK = 1.80                             # Sturdy front retaining flange

# Cutouts on Core perimeter
USBC_SLOT_W = 12.6                                 # Accommodates bulky USB-C plug boots
USBC_SLOT_H = 7.6
BTN_HOLE_D = 4.2                                   # BOOT (right) & PWR (left) access
MIC_HOLE_D = 1.8                                   # Dual mic pinholes at ±22 deg top
MIC_ANGLE_DEG = 22.0
SD_SLOT_W = 14.5                                   # MicroSD (TF) push-push access
SD_SLOT_H = 3.4

# ---------------------------------------------------------------------------
# Internal Components: 803040 LiPo & 8Ω 2W Speaker
# ---------------------------------------------------------------------------
BAT_W = 42.4                                       # 40mm cell + 2.4mm lead/margin
BAT_H = 31.6                                       # 30mm cell + 1.6mm margin
BAT_D = 9.0                                        # 8mm cell + 1.0mm foam tape margin
BULKHEAD_THICK = 1.8                               # Anti-puncture wall between PCB & LiPo

SPK_CHAMBER_D = 29.0                               # Fits Ø20-28mm 8Ω 2W speaker
SPK_CHAMBER_DEPTH = 6.4

# ---------------------------------------------------------------------------
# Universal Magnetic Core Geometry
# ---------------------------------------------------------------------------
CORE_OD = 58.0                                     # >= 4.2mm wall around PCB bay
CORE_BODY_H = (
    FRONT_LIP_THICK + PCB_BAY_DEPTH + BULKHEAD_THICK + BAT_D
)                                                  # 23.60 mm
CORE_FLANGE_OD = 74.0                              # Rear magnetic ring flange
CORE_FLANGE_H = 5.4                                # Strong rear flange thickness
CORE_MAG_RING_R = 30.2                             # 4x shell magnets @ 45/135/225/315 deg
CORE_MAG_ANGLES = (45.0, 135.0, 225.0, 315.0)
CORE_BACKPLATE_H = 10.2                            # Rear cap + speaker acoustic chamber
CORE_TOTAL_H = CORE_BODY_H + CORE_BACKPLATE_H      # 33.80 mm

# Anti-rotation index key at 6 o'clock (bottom)
INDEX_KEY_W = 3.2
INDEX_KEY_H = 2.0

# ---------------------------------------------------------------------------
# Character Shell Interface
# ---------------------------------------------------------------------------
SHELL_INNER_D = CORE_OD + 2 * SNAP_CLEARANCE       # 58.50 mm slip over Core body
SHELL_OUTER_D = CORE_FLANGE_OD                     # 74.00 mm base outer diameter
SHELL_FRONT_THICK = 2.6                            # Front faceplate bezel thickness
SHELL_DEPTH = CORE_BODY_H - CORE_FLANGE_H + SHELL_FRONT_THICK  # 20.80 mm

# ---------------------------------------------------------------------------
# Universal Charging Dock
# ---------------------------------------------------------------------------
DOCK_TILT_DEG = 15.0                               # Ergonomic upward viewing tilt
DOCK_BASE_D = 88.0                                 # Stable weighted footprint
DOCK_HEIGHT = 28.0
DOCK_BALLAST_D = 48.0                              # Cavity for washers / M12 nuts
DOCK_BALLAST_H = 9.0
DOCK_USBC_CHANNEL_W = 13.0
DOCK_CABLE_GROOVE_W = 5.4
