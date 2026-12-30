#!/usr/bin/env python3
"""
Fast offline multi-angle shaded 3D preview renderer for visual CAD QA.
Renders Front, Front 3/4, Side Profile, and Back 3/4 views using trimesh + matplotlib.
"""
import argparse
import math
import os
import sys
import numpy as np
import trimesh
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d.art3d import Poly3DCollection


def rot_matrix(rx, ry, rz):
    """Euler XYZ rotation (radians) matching Three.js default 'XYZ' order."""
    cx, sx = math.cos(rx), math.sin(rx)
    cy, sy = math.cos(ry), math.sin(ry)
    cz, sz = math.cos(rz), math.sin(rz)
    Rx = np.array([[1, 0, 0], [0, cx, -sx], [0, sx, cx]])
    Ry = np.array([[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]])
    Rz = np.array([[cz, -sz, 0], [sz, cz, 0], [0, 0, 1]])
    return Rx @ Ry @ Rz


def load_transformed(stl_path, pos=(0, 0, 0), rot=(0, 0, 0)):
    m = trimesh.load(stl_path, force="mesh")
    faces = m.faces
    verts = m.vertices
    R = rot_matrix(*rot)
    v = (verts @ R.T) + np.array(pos, dtype=float)
    # Three.js Y-up -> matplotlib Z-up mapping: (x, y_up, z_fwd) -> (x, -z_fwd, y_up)
    v_mpl = np.stack([v[:, 0], -v[:, 2], v[:, 1]], axis=1)
    return v_mpl, faces


def render_assembly(parts, out_path, title="CAD QA Preview"):
    loaded = []
    all_pts = []
    for stl_path, color, pos, rot in parts:
        if not os.path.exists(stl_path):
            print(f"[warn] missing {stl_path}")
            continue
        v, f = load_transformed(stl_path, pos=pos, rot=rot)
        loaded.append((v, f, color))
        all_pts.append(v)

    if not all_pts:
        print("No parts loaded!")
        return

    pts = np.vstack(all_pts)
    mins = pts.min(axis=0)
    maxs = pts.max(axis=0)
    center = (mins + maxs) / 2.0
    span = max(maxs - mins) * 0.56

    views = [
        ("Front Straight", 6, -90),
        ("Front 3/4", 18, -55),
        ("Side Profile", 8, 0),
        ("Back 3/4", 20, 125),
    ]

    fig = plt.figure(figsize=(12, 9), facecolor="#12161f")
    fig.suptitle(title, color="#e6edf3", fontsize=14, fontweight="bold", y=0.98)

    light = np.array([0.45, -0.65, 0.62])
    light /= np.linalg.norm(light)
    light2 = np.array([-0.55, 0.50, 0.35])
    light2 /= np.linalg.norm(light2)

    # Merge all triangles & colors into ONE unified Poly3DCollection so depth sorting works across parts!
    all_tris = []
    all_fc = []
    for v, f, hex_col in loaded:
        tris = v[f]
        e1 = tris[:, 1] - tris[:, 0]
        e2 = tris[:, 2] - tris[:, 0]
        n = np.cross(e1, e2)
        norms = np.linalg.norm(n, axis=1, keepdims=True)
        norms[norms < 1e-9] = 1.0
        n = n / norms

        ndotl1 = np.clip(n @ light, 0.0, 1.0)
        ndotl2 = np.clip(n @ light2, 0.0, 1.0)
        shade = np.clip(0.32 + 0.56 * ndotl1 + 0.24 * ndotl2, 0.16, 1.0)

        r = int(hex_col[1:3], 16) / 255.0
        g = int(hex_col[3:5], 16) / 255.0
        b = int(hex_col[5:7], 16) / 255.0
        fc = np.stack([r * shade, g * shade, b * shade, np.ones_like(shade)], axis=1)
        all_tris.append(tris)
        all_fc.append(fc)

    merged_tris = np.concatenate(all_tris, axis=0)
    merged_fc = np.concatenate(all_fc, axis=0)

    for idx, (label, elev, azim) in enumerate(views):
        ax = fig.add_subplot(2, 2, idx + 1, projection="3d", facecolor="#171c26")
        poly = Poly3DCollection(merged_tris, facecolors=merged_fc, edgecolors="none", linewidths=0)
        ax.add_collection3d(poly)
        ax.set_xlim(center[0] - span, center[0] + span)
        ax.set_ylim(center[1] - span, center[1] + span)
        ax.set_zlim(center[2] - span, center[2] + span)
        ax.set_box_aspect([1, 1, 1])
        ax.view_init(elev=elev, azim=azim)
        ax.set_title(label, color="#c9d1d9", fontsize=11, pad=4)
        ax.set_axis_off()

    plt.tight_layout(rect=[0, 0, 1, 0.95])
    os.makedirs(os.path.dirname(out_path) or ".", exist_ok=True)
    plt.savefig(out_path, dpi=130, facecolor=fig.get_facecolor())
    plt.close(fig)
    print(f"[ok] rendered {out_path}")


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--preset", default="avocado")
    p.add_argument("--out", default="/tmp/preview.png")
    args = p.parse_args()

    stl_dir = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "cad", "exports", "stl")
    pi = math.pi

    if args.preset == "avocado_old":
        parts = [
            (f"{stl_dir}/core_front.stl", "#2a2f3a", (0, 0, 0), (0, pi, 0)),
            (f"{stl_dir}/core_backplate.stl", "#1d222b", (0, 0, -23.6), (0, pi, 0)),
            (f"{stl_dir}/avocado_shell.stl", "#5a8a28", (0, 0, 2.6), (0, pi, 0)),
            (f"{stl_dir}/avocado_leaf_stem.stl", "#4ca62c", (0, 53.0, -7.8), (0, 0, 0)),
            (f"{stl_dir}/avocado_leg_left.stl", "#6e472b", (-16.5, -63.5, -7.8), (-pi / 2, 0, 0)),
            (f"{stl_dir}/avocado_leg_right.stl", "#6e472b", (16.5, -63.5, -7.8), (-pi / 2, 0, 0)),
        ]
    elif args.preset == "avocado_v2":
        parts = [
            (f"{stl_dir}/core_front.stl", "#2a2f3a", (0, 0, 0), (0, pi, 0)),
            (f"{stl_dir}/core_backplate.stl", "#1d222b", (0, 0, -23.6), (0, pi, 0)),
            (f"{stl_dir}/avocado_shell.stl", "#2c5e1a", (0, 0, 2.6), (0, pi, 0)),
            (f"{stl_dir}/avocado_flesh_insert.stl", "#dce868", (0, 0, 2.9), (0, pi, 0)),
            (f"{stl_dir}/avocado_leaf_stem.stl", "#5bb832", (0, 54.0, -9.5), (0, 0, 0)),
            (f"{stl_dir}/avocado_leg_left.stl", "#6e472b", (-15.5, -39.5, -9.5), (0, 0, 0)),
            (f"{stl_dir}/avocado_leg_right.stl", "#6e472b", (15.5, -39.5, -9.5), (0, 0, 0)),
        ]
    elif args.preset == "grinchy":
        parts = [
            (f"{stl_dir}/core_front.stl", "#2a2f3a", (0, 0, 0), (0, pi, 0)),
            (f"{stl_dir}/core_backplate.stl", "#1d222b", (0, 0, -23.6), (0, pi, 0)),
            (f"{stl_dir}/grinchy_shell.stl", "#63b32e", (0, 0, 2.6), (0, pi, 0)),
            (f"{stl_dir}/grinchy_hat_brim.stl", "#f0f2f5", (0, 38.0, -7.8), (-pi / 2, 0, 0)),
            (f"{stl_dir}/grinchy_hat_cone.stl", "#d92b2b", (0, 44.0, -7.8), (-pi / 2, 0, 0)),
        ]
    else:
        raise SystemExit(f"Unknown preset: {args.preset}")

    render_assembly(parts, args.out, title=f"EYES CAD Visual QA — {args.preset}")
