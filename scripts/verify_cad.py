#!/usr/bin/env python3
"""
EYES CAD Verification Suite

Validates every exported .stl and .3mf build plate:
  - Non-empty geometry & valid triangle count
  - Strictly watertight / manifold (is_watertight & consistent winding)
  - Single connected solid body (no accidental floating islands!)
  - Positive volume & sane millimeter dimensions
  - Seated cleanly on Z = 0 build plate
  - Fits inside Bambu Lab P1S build volume (256 x 256 x 256 mm)
"""

from __future__ import annotations

import json
import sys
import zipfile
from pathlib import Path

import trimesh

REPO_ROOT = Path(__file__).resolve().parent.parent
EXPORTS_DIR = REPO_ROOT / "cad" / "exports"
STL_DIR = EXPORTS_DIR / "stl"
PLATES_DIR = EXPORTS_DIR / "plates"

P1S_LIMIT = (256.0, 256.0, 256.0)

# Deliberate Print-in-Place articulated multi-link assemblies (each link verified individually!)
EXPECTED_PIP_BODIES = {
    "avocado_leg_left.stl": 3,   # Thigh + Shin + Chunky Foot (interlocked PIP hinges)
    "avocado_leg_right.stl": 3,  # Thigh + Shin + Chunky Foot (interlocked PIP hinges)
}


def verify_stl(stl_path: Path) -> tuple[bool, dict]:
    info = {"file": stl_path.name, "errors": []}
    if not stl_path.exists() or stl_path.stat().st_size == 0:
        info["errors"].append("Missing or empty STL file")
        return False, info

    mesh = trimesh.load_mesh(str(stl_path), force="mesh")
    if not isinstance(mesh, trimesh.Trimesh):
        info["errors"].append(f"Loaded object is not Trimesh: {type(mesh)}")
        return False, info

    extents = [round(float(v), 2) for v in mesh.extents]
    z_min = round(float(mesh.bounds[0][2]), 3)
    vol_cm3 = round(float(mesh.volume) / 1000.0, 2)
    split_bodies = mesh.split(only_watertight=False)
    bodies = len(split_bodies)
    expected_bodies = EXPECTED_PIP_BODIES.get(stl_path.name, 1)

    info.update(
        {
            "triangles": int(len(mesh.faces)),
            "watertight": bool(mesh.is_watertight),
            "winding_consistent": bool(mesh.is_winding_consistent),
            "bodies": int(bodies),
            "expected_bodies": int(expected_bodies),
            "extents_mm": extents,
            "z_min_mm": z_min,
            "volume_cm3": vol_cm3,
            "size_kb": round(stl_path.stat().st_size / 1024.0, 1),
        }
    )

    if len(mesh.faces) < 12:
        info["errors"].append("Too few triangles")
    if not mesh.is_watertight:
        info["errors"].append("Mesh is NOT watertight/manifold")
    if not mesh.is_winding_consistent:
        info["errors"].append("Inconsistent face winding")
    if bodies != expected_bodies:
        info["errors"].append(f"Expected {expected_bodies} connected body(ies), found {bodies}")
    elif expected_bodies > 1:
        for idx, b in enumerate(split_bodies):
            if not b.is_watertight:
                info["errors"].append(f"PIP link #{idx} is NOT watertight")
            if b.volume <= 0:
                info["errors"].append(f"PIP link #{idx} has non-positive volume")
            if abs(float(b.bounds[0][2])) > 0.1:
                info["errors"].append(f"PIP link #{idx} floats off Z=0 (z_min={b.bounds[0][2]:.3f}mm)")
    if mesh.volume <= 0:
        info["errors"].append(f"Non-positive volume: {mesh.volume}")
    if abs(z_min) > 0.1:
        info["errors"].append(f"Part not seated on Z=0 (z_min={z_min} mm)")
    for axis_name, ext, lim in zip(("X", "Y", "Z"), extents, P1S_LIMIT):
        if ext > lim:
            info["errors"].append(f"Exceeds P1S {axis_name} limit: {ext} > {lim} mm")

    return len(info["errors"]) == 0, info


def verify_3mf(plate_path: Path) -> tuple[bool, dict]:
    info = {"file": plate_path.name, "errors": []}
    if not plate_path.exists() or plate_path.stat().st_size == 0:
        info["errors"].append("Missing or empty 3MF file")
        return False, info

    try:
        with zipfile.ZipFile(plate_path, "r") as zf:
            names = zf.namelist()
            if not any(n.endswith(".model") for n in names):
                info["errors"].append("3MF archive missing .model XML")
        scene = trimesh.load(str(plate_path), force="scene")
        bounds = scene.bounds
        extents = [round(float(bounds[1][i] - bounds[0][i]), 2) for i in range(3)]
        info.update(
            {
                "objects": len(scene.geometry),
                "extents_mm": extents,
                "min_xyz_mm": [round(float(bounds[0][i]), 2) for i in range(3)],
                "max_xyz_mm": [round(float(bounds[1][i]), 2) for i in range(3)],
                "size_kb": round(plate_path.stat().st_size / 1024.0, 1),
            }
        )
        for axis_name, mn, mx, lim in zip(("X", "Y", "Z"), bounds[0], bounds[1], P1S_LIMIT):
            if mn < -0.5 or mx > lim + 0.5:
                info["errors"].append(
                    f"Plate {axis_name} out of P1S bed [0..{lim}]: [{mn:.1f}, {mx:.1f}]"
                )
    except Exception as exc:
        info["errors"].append(f"3MF load error: {exc}")

    return len(info["errors"]) == 0, info


def main() -> int:
    stl_files = sorted(STL_DIR.glob("*.stl"))
    plate_files = sorted(PLATES_DIR.glob("*.3mf"))

    if not stl_files:
        print("FAIL: No STL files found in", STL_DIR)
        return 1
    if not plate_files:
        print("FAIL: No 3MF plates found in", PLATES_DIR)
        return 1

    all_ok = True
    stl_results = []
    plate_results = []

    print(f"=== Verifying {len(stl_files)} STL Meshes ===")
    for p in stl_files:
        ok, info = verify_stl(p)
        stl_results.append(info)
        status = "PASS" if ok else "FAIL"
        print(
            f"  [{status}] {p.name:28s} | {info.get('triangles', 0):6d} tris | "
            f"{info.get('extents_mm')} mm | {info.get('volume_cm3', 0):5.2f} cm3 | "
            f"watertight={info.get('watertight')} bodies={info.get('bodies')}"
        )
        if not ok:
            all_ok = False
            for err in info["errors"]:
                print(f"         ERROR: {err}")

    print(f"\n=== Verifying {len(plate_files)} Bambu Lab P1S 3MF Plates ===")
    for p in plate_files:
        ok, info = verify_3mf(p)
        plate_results.append(info)
        status = "PASS" if ok else "FAIL"
        print(
            f"  [{status}] {p.name:40s} | objs={info.get('objects', 0)} | "
            f"bounds={info.get('min_xyz_mm')}..{info.get('max_xyz_mm')} mm | {info.get('size_kb')} KB"
        )
        if not ok:
            all_ok = False
            for err in info["errors"]:
                print(f"         ERROR: {err}")

    summary = {
        "passed": all_ok,
        "stl_count": len(stl_files),
        "plate_count": len(plate_files),
        "stls": stl_results,
        "plates": plate_results,
    }
    (EXPORTS_DIR / "cad_verification.json").write_text(json.dumps(summary, indent=2))
    print("\nCAD VERIFICATION:", "ALL PASSED" if all_ok else "FAILED")
    return 0 if all_ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
