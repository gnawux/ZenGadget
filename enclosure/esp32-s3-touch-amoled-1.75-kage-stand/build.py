"""Build both printable figures using a private temporary directory."""

import subprocess
import sys
from math import degrees
from pathlib import Path
from tempfile import TemporaryDirectory

import manifold3d as md
import numpy as np
import trimesh as tr

from dimensions import AXIAL, CASES, CENTER, LEAN, RADIAL

HERE = Path(__file__).resolve().parent


def envelope(r, d, rounding):
    t = np.linspace(0, np.pi / 2, 18)
    side = np.column_stack((r - rounding + rounding * np.cos(t), d - rounding + rounding * np.sin(t)))
    profile = [[0, -d], *(side[::-1] * [1, -1]), *side, [0, d]]
    return md.CrossSection([np.array(profile)]).revolve(360).rotate((-90 - degrees(LEAN), 0, 0)).translate(CENTER)


def finish(model, raw):
    mesh = tr.load(raw)
    volume = md.Manifold(md.Mesh(mesh.vertices.astype("f"), mesh.faces.astype("uint32")))
    assert volume.status() == md.Error.NoError
    # Drop small internal voids left by the cloth folds before trimming the soles.
    body = max(volume.decompose(), key=lambda v: v.volume())
    body = body.simplify(0.025).trim_by_plane((0, 0, 1), 0)
    radius, depth, edge = CASES[model]
    tool = envelope(radius + RADIAL, depth + AXIAL, edge)
    result = (body - tool).to_mesh()
    stand = tr.Trimesh(result.vert_properties[:, :3], result.tri_verts, process=False)
    # Simplification can leave sub-voxel cavities in the remeshed folds.
    if stand.body_count > 1:
        shells = stand.split(only_watertight=False)
        stand = max(shells, key=lambda shell: shell.volume)
        assert all(shell.is_volume or (shell.is_watertight and -0.01 < shell.volume < 0) for shell in shells)
        assert sum(shell.is_volume for shell in shells) == 1
    assert stand.is_volume and stand.body_count == 1
    path = HERE / f"Kage-{model}.stl"
    stand.export(path)
    exported = tr.load(path)
    assert exported.is_volume and exported.body_count == 1
    print(model, exported.bounds, exported.volume, exported.center_mass, len(exported.faces))


if __name__ == "__main__":
    with TemporaryDirectory() as folder:
        pose = Path(folder) / "pose.pkl"
        raw = Path(folder) / "fused.stl"
        for model in CASES:
            subprocess.run([sys.executable, HERE / "pose.py", model, pose], check=True)
            subprocess.run(
                ["Blender", "-b", "--python-exit-code", "1", "-P", HERE / "fuse.py", "--", pose, raw, ".18"],
                check=True,
            )
            finish(model, raw)
