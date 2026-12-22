"""Check printed geometry and optionally estimate balance from Orca extrusion paths."""

import sys
from math import cos, degrees, pi, sin
from pathlib import Path

import manifold3d as md
import numpy as np
import trimesh as tr
from scipy.spatial import ConvexHull

from build import HERE, envelope
from dimensions import CASES, CENTER, LEAN


def check_clearance(mesh, model):
    assert mesh.is_volume and mesh.body_count == 1 and mesh.bounds[0, 2] == 0
    figure = md.Manifold(md.Mesh(mesh.vertices.astype("f"), mesh.faces.astype("uint32")))
    r, d, edge = CASES[model]
    case = envelope(r, d, edge)
    up = np.array([0, sin(LEAN), cos(LEAN)])
    # Slide in parallel to the screen. Include the entire insertion path.
    path = md.Manifold.batch_hull([case, case.translate(up * 90)])
    # Approximate a small straight plug body: 13 wide x 8 thick x 20 long.
    if model == "1.75C":
        plug = md.Manifold.cube([13, 8, 20], True).translate((0, 0, -r - 10))
    else:
        plug = md.Manifold.cube([20, 8, 13], True).translate((-r - 10, 0, 0))
    plug = plug.rotate((-degrees(LEAN), 0, 0)).translate(CENTER)
    assert plug.bounding_box()[2] > 0
    for name, solid in [("case", case), ("entry", path), ("plug", plug)]:
        overlap = figure ^ solid
        assert overlap.status() == md.Error.NoError and overlap.is_empty(), (
            name,
            overlap.volume(),
            overlap.bounding_box(),
        )
    x, y, z = (mesh.vertices - CENTER).T
    radial = np.hypot(x, y * sin(LEAN) + z * cos(LEAN))
    axial = y * cos(LEAN) - z * sin(LEAN)
    rim = radial[axial < -d].min() - 21.88
    gap = axial[(z > 0) & (radial < r)].min() - d
    assert rim > 0 and gap > 0
    print(f"{model}  {mesh.extents.round(2)} mm  active area margin {rim:.2f} mm  hood gap {gap:.2f} mm")


def extrusion_center(path):
    # OrcaSlicer relative E, absolute XY. Treat small arcs as chords.
    x = y = 0
    lines = []
    printing = False
    with path.open() as stream:
        for line in stream:
            if line.startswith(";TYPE:"):
                printing = not line.startswith((";TYPE:Support", ";TYPE:Custom", ";TYPE:Brim", ";TYPE:Skirt"))
            elif line.startswith(("G1 ", "G2 ", "G3 ")):
                v = {q[0]: float(q[1:]) for q in line.split(";")[0].split()[1:] if q[0] in "XYE"}
                a, b = v.get("X", x), v.get("Y", y)
                if printing and (a, b) != (x, y) and v.get("E", 0) > 0:
                    lines.append(((x + a) / 2, (y + b) / 2, v["E"]))
                x, y = a, b
    xy, weights = np.split(np.array(lines), [2], axis=1)
    middle = (xy.max(axis=0) + xy.min(axis=0)) / 2
    mass = weights.sum() * pi * (1.75 / 2) ** 2 * 1.25e-3
    return np.average(xy, weights=weights[:, 0], axis=0) - middle, mass


def check_balance(mesh, path):
    offset, mass = extrusion_center(path)
    center = offset + mesh.bounds[:, :2].mean(axis=0)
    eq = ConvexHull(mesh.vertices[mesh.vertices[:, 2] == 0, :2]).equations
    print(f"PLA {mass:.2f} g  XY {center.round(2)} mm")
    for grams in (40, 60, 80, 100):
        combined = (center * mass + np.array(CENTER[:2]) * grams) / (mass + grams)
        margin = -(eq[:, :2] @ combined + eq[:, 2]).max()
        assert margin > 0
        print(f"{grams} g  static margin {margin:.2f} mm")


if __name__ == "__main__":
    for model in CASES:
        mesh = tr.load(HERE / f"Kage-{model}.stl")
        check_clearance(mesh, model)
        if len(sys.argv) > 1:
            check_balance(mesh, Path(sys.argv[1]) / model / "plate_1.gcode")
