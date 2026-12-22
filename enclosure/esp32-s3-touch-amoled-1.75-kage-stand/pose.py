"""Kage-III figure adapted for the round ZenGadget cases."""

import pickle
import sys

import numpy as np
from numpy import cos, pi, sin
from scipy.interpolate import CubicSpline, PchipInterpolator

from dimensions import AXIAL, CASES, CENTER, GRIP, LEAN

# Kage-III body scale. The grip and wrist are defined in actual device mm.
SCALE = 1.18
radius, depth, _ = CASES[sys.argv[1]]
A = np.array


def unit(x):
    return x / np.linalg.norm(x)


verts = []
faces = []


def loft(rings):
    m, n, _ = rings.shape
    k = len(verts)
    verts.extend(rings.reshape(-1, 3))
    faces.extend(
        [
            (k + i, k + (i + 1) % n + (i // n) * n, k + n + (i + 1) % n + (i // n) * n, k + i + n)
            for i in range((m - 1) * n)
        ]
    )
    faces.extend([tuple(range(k + n - 1, k - 1, -1)), tuple(range(k + (m - 1) * n, k + m * n))])


def sweep(path, rs, ref=(1, 0, 0), fold=0, power=1, tilt=0, N=48):
    p = A(path, float)
    t = np.arange(N) * 2 * pi / N
    out = []
    for j, (c, r) in enumerate(zip(p, rs)):
        w = unit(p[min(len(p) - 1, j + 1)] - p[max(0, j - 1)])
        v = unit(np.cross(w, ref))
        u = np.cross(v, w)
        a, b = (r, r) if np.isscalar(r) else r
        s = j / (len(p) - 1)
        f = 1 + fold * (0.052 * sin(7 * t + 3 * s) + 0.034 * cos(4 * t - 4 * s) + 0.028 * sin(11 * t + 6 * s))

        def powr(x):
            return np.sign(x) * abs(x) ** power

        out.append(
            c
            + np.outer(a * powr(cos(t)) * f, u)
            + np.outer(b * powr(sin(t)) * f, v)
            + np.outer((tilt + fold * 0.7 * sin(3 * t + 2 * s)) * sin(t), w)
        )
    if fold and len(p) > 5:
        out = CubicSpline(np.arange(len(p)), out)(np.linspace(0, len(p) - 1, 4 * len(p)))
    loft(A(out))


def axis(a, b, rows, **kw):
    a, b = A(a), A(b)
    sweep([a + t * (b - a) for t, *_ in rows], [r[0] if len(r) == 1 else r for t, *r in rows], **kw)


def ball(c, r, end=None, **kw):
    a, b, h = r
    d = unit(A(end) - c) if end is not None else A([0, 0, 1])
    t = np.linspace(-1.54, 1.54, 25)
    sweep(c + np.outer(h * sin(t), d), [(a * cos(x), b * cos(x)) for x in t], **kw)


def band(a, b, t, h, r, **kw):
    d = h / np.linalg.norm(A(a) - b) / 2
    axis(a, b, [(t + d * i, r + j) for i, j in [(-1, -0.55), (-0.64, 0), (0.64, 0), (1, -0.55)]], **kw)


def cord(points, r, **kw):
    sweep(points, [r] * len(points), **kw)


# Draped fabric. Localized folds curve around each joint and taper at the ends.
def cloth(a, b, profile, wrinkles, ref=(1, 0, 0), amp=0.5, phase=0, trouser=False):
    a, b = A(a), A(b)
    w = unit(b - a)
    v = unit(np.cross(w, ref))
    u = np.cross(v, w)
    t = np.arange(104) * pi / 52
    p = A(profile)
    x = np.linspace(p[0, 0], p[-1, 0], 100)[:, None]
    radii = PchipInterpolator(p[:, 0], p[:, 1:], axis=0)(x[:, 0])
    dx = amp * (0.52 * sin(5 * t + 3 * x + phase) + 0.33 * cos(8 * t - 4 * x) + 0.2 * cos(13 * t + 4 * x + phase))
    for pos, angle, span, slope, curve, width, h in wrinkles:
        diff = np.angle(np.exp(1j * (t - angle)))
        d = (x - pos - slope * diff - curve * diff**2) / width
        dx += (
            (0.2 if trouser and phase == 1 else 1)
            * h
            * np.exp(-((diff / span) ** 4))
            * (np.exp(-d * d) - 0.56 * np.exp(-(((d - 1.48) * 0.94) ** 2)))
        )
    if trouser and phase == 1:
        for angle, depth in [(1.36, 0.97), (2.28, 1.16), (0.26, 1.14), (3.12, 0.86)]:
            q = np.angle(np.exp(1j * (t - angle - 0.55 * x - 0.24 * sin(x * 4))))
            dx += (
                depth
                * (np.exp(-((q / 0.155) ** 2)) - 0.64 * np.exp(-(((q - 0.29) / 0.25) ** 2)))
                * np.sin(pi * np.clip(x, 0, 1)) ** 0.58
            )
    dx *= np.minimum(1, radii[:, 0:1] / 5)
    X = (radii[:, 0:1] + dx) * cos(t)
    Y = (radii[:, 1:2] + dx) * sin(t)
    loft(a + (b - a) * x[:, :, None] + X[:, :, None] * u + Y[:, :, None] * v)


def front_tabi():
    x, y, dx, dy = -27, -40, -0.29, -0.957
    a = A([x, y, 3.35])
    b = a + A([dx, dy, 0]) * 14.8
    axis(
        a,
        b,
        [
            (-0.42, 1, 1.7),
            (-0.36, 3.6, 3.3),
            (-0.16, 4.6, 4.15),
            (0.25, 4.85, 4.3),
            (0.59, 5.28, 3.65),
            (0.82, 5.09, 3.24),
            (1.03, 4.1, 2.82),
            (1.24, 2.63, 2.4),
            (1.344, 1.66, 1.94),
            (1.388, 0.6, 1.26),
        ],
        power=0.88,
        fold=0.09,
    )
    axis(
        a - [0, 0, 2.83],
        b - [0, 0, 2.83],
        [
            (-0.40, 2, 1),
            (-0.31, 4.3, 1.4),
            (0.18, 4.8, 1.25),
            (0.61, 5.53, 1.27),
            (0.83, 5.28, 1.3),
            (1.04, 4.29, 1.31),
            (1.24, 2.79, 1.36),
            (1.35, 1.74, 1.43),
            (1.39, 0.67, 1.49),
        ],
        power=0.62,
    )
    ball((x, y, 6), (4.65, 5.1, 5.3))
    for j in range(3):
        q = a + (b - a) * (0.22 + j * 0.142)
        axis(
            q,
            q + b - a,
            [(-0.08, 5.05 + j * 0.17, 4.75 - j * 0.33), (0.07, 5.02 + j * 0.17, 4.57 - j * 0.33)],
            tilt=(-1) ** j * 1.24,
        )
    # The two seams of the front tabi meet along the instep.
    for sign in [-1, 1]:
        side = sign * A([-dy, dx, 0])
        cord(
            [
                a + (b - a) * i + side * r + [0, 0, z]
                for i, r, z in [(0.32, 4.77, 1.35), (0.41, 3.68, 2.99), (0.52, 1.95, 3.7), (0.62, 0, 3.67)]
            ],
            0.53,
            ref=(0, 0, 1),
        )
    cord(
        [
            a + (b - a) * i + [0, 0, z]
            for i, z in [(0.29, 4.5), (0.61, 3.73), (0.93, 3.12), (1.21, 2.54), (1.34, 1.96)]
        ],
        0.52,
    )


# The trailing leg bears on the knee and a tucked forefoot. Sections run
# from the raised heel down the arch and around the bend to the toe.
rear_ankle = (11, 13.9, 14.8)


def tucked_tabi():
    backward = unit(A([-0.53, 0.85, 0]))
    across = A([-backward[1], backward[0], 0])
    up = A([0, 0, 1])
    origin = A([*rear_ankle[:2], 0])
    # Each row gives the sole edge, instep edge and half width in the foot plane.
    sections = [
        (2.2, 20.6, 0.1, 20.6, 1.2),
        (4.3, 20.0, -2.5, 19.6, 3.4),
        (5.3, 18.4, -4.5, 17.2, 4.45),
        (5.4, 15.5, -5.4, 14.3, 4.7),
        (5.05, 12.4, -4.8, 11.9, 4.56),
        (5.0, 9.2, -3.9, 9.5, 4.8),
        (5.6, 6.4, -3.2, 7.9, 5.16),
        (5.7, 4.3, -3.0, 6.85, 5.35),
        (5.1, 2.55, -3.15, 6.2, 5.45),
        (3.7, 1.18, -3.75, 5.8, 5.48),
        (1.5, 0.64, -4.45, 5.51, 5.37),
        (-1.4, 0.58, -5.25, 5.15, 5.1),
        (-4.85, 0.61, -6.4, 4.79, 4.47),
        (-7.4, 0.7, -7.83, 4.22, 3.25),
        (-8.97, 0.96, -9.0, 3.32, 1.67),
        (-9.4, 1.36, -9.37, 2.65, 0.7),
    ]
    t = np.linspace(0, len(sections) - 1, 101)
    back, low, front, high, width = PchipInterpolator(np.arange(len(sections)), sections)(t).T
    sole = origin + np.outer(back, backward) + np.outer(low, up)
    instep = origin + np.outer(front, backward) + np.outer(high, up)
    # The toes bend towards the knee as the heel lifts.
    sole -= np.outer(np.maximum(0, rear_ankle[2] - low) * 0.23, backward)
    instep -= np.outer(np.maximum(0, rear_ankle[2] - high) * 0.23, backward)
    normal = np.gradient(sole, axis=0)
    normal = np.cross(normal, across)
    normal /= np.linalg.norm(normal, axis=1)[:, None]
    sideways = np.outer(width, across)
    angle = np.linspace(0, 2 * pi, 64, endpoint=False)
    lateral = np.sign(cos(angle)) * abs(cos(angle)) ** 0.82
    vertical = np.sign(sin(angle)) * abs(sin(angle)) ** 0.73
    mid = (sole + instep) / 2
    loft(
        mid[:, None]
        + sideways[:, None] * lateral[None, :, None]
        + (sole - mid)[:, None] * vertical[None, :, None]
    )
    # A separate rubber sole turns around the ball of the foot.
    trim = np.clip((t - 0.4) * 1.2, 0.2, 1)
    rim = [
        (0.91, -0.86),
        (1, -0.24),
        (0.96, 0.49),
        (0.73, 1.04),
        (0, 1.15),
        (-0.73, 1.04),
        (-0.96, 0.49),
        (-1, -0.24),
        (-0.91, -0.86),
        (0, -1.1),
    ]
    loft(A([sole + sideways * x + normal * (h * trim)[:, None] for x, h in rim]).transpose(1, 0, 2))
    for offset in (4.1, 5.0, 5.9):
        u = np.clip(1 - abs(t - offset) / 0.43, 0, 1)
        idx = np.flatnonzero(abs(t - offset) < 0.65)
        loft(
            mid[idx, None]
            + (1 + 0.11 * u[idx, None, None])
            * (sideways[idx, None] * lateral[None, :, None] + (sole - mid)[idx, None] * vertical[None, :, None])
        )
    cord(instep[t >= 5.8], 0.5, ref=across)
    # Three low chevrons on the heel and two on the forefoot.
    surface = PchipInterpolator(t, sole + 1.01 * normal)
    strip = np.linspace(-0.7, 0.7, 25)
    for station in (2.0, 2.65, 3.3, 5.98, 6.78):
        u = station + 0.29 * (1 - abs(strip))
        line = surface(u) + np.outer(strip * np.interp(u, t, width), across)
        cord(line, 0.5, ref=backward)


front_tabi()
tucked_tabi()

# rear knee lowered to give a full contact patch
for s, hip, knee, ank in [
    (-1, (-6, 4, 29.5), (-21, -20.5, 25.4), (-27, -40, 7)),
    (1, (6, 4, 29.5), (31, -12, 6.35), rear_ankle),
]:
    a, b = ank, knee
    axis(a, b, [(-0.06, 4.2), (0.1, 4.3), (0.34, 5.1), (0.55, 6.1), (0.68, 6.2), (0.95, 5.5)], fold=0.24)
    for i in range(4):
        band(a, b, 0.085 + i * 0.155, 4.36, [5.02, 5.48, 6.17, 6.87][i], tilt=[1.13, 0.65, -0.25, -0.94][i])
    cloth(
        a,
        b,
        [
            (0.57, 5.9, 5.5),
            (0.65, 7, 7),
            (0.8, 8, 8),
            (0.99, 8.1, 8.3),
            (1.18, 6.45, 6.3),
            (1.28, 3, 2.8),
            (1.3, 0.6, 0.6),
        ],
        [
            (0.68, -1.6, 1.6, 0.036, -0.02, 0.037, 1.15),
            (0.8, -1.92, 1.35, -0.107, 0.042, 0.043, 1.39),
            (0.88, -0.86, 1.1, 0.14, 0.04, 0.046, 1.45),
            (0.76, 1.65, 1.6, -0.03, 0.04, 0.045, 1.1),
            (0.98, -1.2, 1.1, -0.17, -0.11, 0.057, 0.93),
        ],
        amp=0.39,
    )
    cloth(
        hip,
        knee,
        [
            (-0.25, 2, 1),
            (-0.1, 7.8, 8),
            (0.12, 9.2, 9.7),
            (0.38, 8.45, 8.85),
            (0.74, 8.55, 8.56),
            (0.91, 8.5, 8.1),
            (1, 8.2, 8.3),
            (1.17, 6.2, 6.2),
            (1.24, 2.8, 2.7),
            (1.252, 0.4, 0.5),
        ],
        [
            (0.23, 1.45, 1.5, 0.115, -0.03, 0.05, 1.24),
            (0.41, 2.6, 1.43, -0.26, 0.04, 0.06, 1.04),
            (0.48, 0.35, 1.1, 0.31, -0.04, 0.071, 1.14),
            (0.64, 1.4, 1.1, 0.17, 0.05, 0.054, 1.19),
            (0.805, 2.4, 1.28, 0.09, -0.02, 0.048, 1.4),
            (0.93, -0.38, 1.42, -0.12, -0.076, 0.056, 1.13),
            (0.72, -1.67, 1.46, -0.065, 0.11, 0.062, 1.34),
        ],
        amp=0.46 if s > 0 else 0.68,
        phase=s,
        trouser=True,
    )
    ball(knee, (8.25, 8.5, 8.45))
ball((0, 4, 29.5), (12, 9.8, 9))


# Bring the upper body into a forward bow from the hip.
def bow(start):
    t = 0.054
    v = A(verts[start:]) - [0, 4, 31]
    v[:, 0] *= 1 - 0.085 * np.clip(v[:, 2] / 26, 0, 1)
    verts[start:] = v @ A([[1, 0, 0], [0, cos(t), sin(t)], [0, -sin(t), cos(t)]]) + [0, 4, 29.5]


torso = len(verts)
# jacket and wrap-around sash
a = (0, 4, 31)
b = (0, -6, 63)
cloth(
    a,
    b,
    [
        (-0.12, 14.7, 10.9),
        (-0.05, 15.2, 11.2),
        (0.07, 14, 10.35),
        (0.26, 10.1, 8.1),
        (0.37, 10.3, 8.1),
        (0.52, 11.88, 9.1),
        (0.75, 14.8, 10.25),
        (0.89, 16, 10.15),
        (0.97, 15.4, 9.35),
        (1.06, 11, 7.4),
        (1.1, 6, 5),
    ],
    [
        (0.42, -1.73, 1.64, 0.14, -0.015, 0.036, 1.22),
        (0.48, -1.6, 1.58, -0.127, 0.04, 0.037, 0.98),
        (0.71, -2.32, 0.66, -0.38, 0.15, 0.057, 1.5),
        (0.78, -2.22, 0.65, -0.47, 0.25, 0.052, 1.12),
        (0.66, -0.75, 0.68, 0.36, 0.16, 0.064, 1.46),
        (0.82, -0.66, 0.68, 0.45, 0.12, 0.043, 1.35),
        (0.47, 1.65, 1.55, 0.14, 0.064, 0.04, 1.27),
        (0.72, 1.2, 1.44, -0.24, 0.048, 0.046, 1.19),
    ],
    amp=0.78,
)
for i in range(3):
    axis(
        a,
        b,
        [
            (0.122 + i * 0.072, 12.96 - i * 0.58, 10.39 - i * 0.32),
            (0.231 + i * 0.072, 12.72 - i * 0.58, 10.17 - i * 0.32),
        ],
        tilt=(i - 1) * 1.28,
        power=0.89,
    )
ball((4, -8.3, 37.3), (3.2, 2.1, 2.55), power=0.58)
sweep(
    [(4, -8.3, 37.3), (6, -8.25, 34), (9, -9.5, 30), (12, -11, 26), (13, -11.8, 22)],
    [(2.25, 1.2)] * 5,
    power=0.56,
)
sweep([(4, -8, 37), (2, -8, 34), (1, -8, 30), (-2, -8.2, 27)], [(2.08, 1.15)] * 4, power=0.55)
# Raised collar. Outer face of a single curved band following the neck and the crossover.
for side in (-1, 1):
    # Rim and root curves in the unbowed jacket frame
    keys = A(
        [
            ((-1, 4.15, 74.3), (-1, 2.8, 62.2)),
            ((5.2, 2.85, 74.32), (4.35, 1.7, 61.6)),
            ((10.18, -1.35, 73.63), (8.8, -1.5, 61.3)),
            ((12.36, -7.8, 71.95), (10.8, -6.8, 60.6)),
            ((12.14, -13.5, 69.06), (11.7, -11.5, 59.1)),
            ((10.95, -17.69, 64.14), (11.65, -14.2, 56.8)),
            ((8.45, -18.55, 59.25), (10.9, -15.35, 54.15)),
            ((5.36, -17.55, 54.6), (9.04, -15.7, 50.88)),
            ((2.06, -16.04, 50.66), (5.34, -14.56, 47.28)),
            ((-1.2, -14.5, 46.84), (2.2, -13.08, 43.5)),
            ((-5.0, -11.94, 43.34), (-1.74, -10.92, 39.82)),
            ((-8.46, -8.0, 40.5), (-6.65, -7.5, 37.27)),
        ]
    )
    t = np.linspace(0, 11 if side == 1 else 9.36, 125)
    curve = CubicSpline(np.arange(len(keys)), keys)
    rim, root = curve(t).transpose(1, 0, 2)
    if side < 0:
        rim[:, 1] += np.clip(t - 7.4, 0, 1) * 1.32
        root[:, 1] += np.clip(t - 7.4, 0, 1) * 1.32

    # Interpolate the normal across the facing to retain thickness through the twist.
    def norm(q):
        return q / np.linalg.norm(q, axis=1)[:, None]

    across = norm(root - rim)

    def edge(v, h, rim=rim, root=root, across=across, t=t):
        line = (1 - v) * rim + v * root
        normal = norm(np.cross(np.gradient(line, axis=0), across))
        thick = 0.79 + 0.21 * np.clip((t - 4.5) * 0.37, 0, 1)
        # Shallow pressed fold running parallel to the edge of the collar
        relief = (
            0.18 * sin(v * pi)
            + 0.30 * np.exp(-(((v - 0.115) / 0.073) ** 2))
            - 0.27 * np.exp(-(((v - 0.24) / 0.078) ** 2))
        )
        return line + (h * thick + relief)[:, None] * normal

    profile = [
        (0, -0.78),
        (0.012, -1.04),
        (0.05, -1.18),
        (0.92, -1.25),
        (1, -0.92),
        (1, 0.78),
        (0.94, 1.12),
        (0.65, 1.14),
        (0.4, 1.15),
        (0.25, 1.07),
        (0.17, 1.16),
        (0.10, 1.21),
        (0.028, 1.24),
        (0, 0.86),
    ]
    shell = A([edge(v, h) for v, h in profile]).transpose(1, 0, 2)
    shell[:, :, 0] *= side
    loft(shell if side == 1 else shell[:, ::-1])
    # Soft ridge where the lapel folds back into the jacket
    seam = edge(0.86, 1.02)
    seam[:, 0] *= side
    cord(seam[48:], 0.55, ref=(0, 1, 0), N=20)
bow(torso)


def taper(start, a, b, scale):
    direction = unit(A(b) - a)
    v = A(verts[start:]) - a
    proj = np.outer(v @ direction, direction)
    verts[start:] = proj + (v - proj) * scale + a


verts[:] = A(verts) * SCALE
# gathered loose sleeves
for s in [-1, 1]:
    a = A((s * 12.8, -7, 57.6)) * SCALE

    # Local coordinates: across the four fingers, towards the wrist,
    # and inwards towards the centre of the screen. Wrap the palm around the rim.
    def wrap(points, s=s):
        x, y, h = np.asarray(points).T
        angle = GRIP + x / radius
        r = radius - h
        return (
            np.column_stack(
                (
                    s * r * sin(angle),
                    y * cos(LEAN) - r * cos(angle) * sin(LEAN),
                    -y * sin(LEAN) - r * cos(angle) * cos(LEAN),
                )
            )
            + CENTER
        )

    b = A((25.8, -18.5, 39.45) if s > 0 else (-25, -18.8, 41.2)) * SCALE
    w = wrap([[-1.25, depth + 4.8, -1.6]])[0]

    sleeve = len(verts)
    cloth(
        a,
        b,
        [
            (-0.41, 0.42, 0.5),
            (-0.34, 4.5, 4.57),
            (-0.21, 6.65, 6.85),
            (0.07, 7.88, 7.74),
            (0.4, 7.45, 7.03),
            (0.64, 6.81, 6.94),
            (0.96, 6.1, 6.5),
            (1.13, 5.14, 5.11),
            (1.29, 0.4, 0.5),
        ],
        [
            (0.08, 1.54, 0.92, -0.34 * s, 0.18, 0.045, 1.18),
            (0.275, 1.59, 1.19, -0.237 * s, 0.14, 0.052, 1.45),
            (0.49, 1.48, 1.38, -0.119 * s, 0.092, 0.063, 1.32),
            (0.642, 1.85, 1.06, 0.055 * s, 0.095, 0.046, 1.44),
            (0.79, 1.4, 1.62, 0.095 * s, 0.045, 0.051, 1.11),
            (0.935, 1.61, 1.82, 0.025 * s, 0.051, 0.048, 1.14),
            (0.66, -1.53, 1.5, -0.115, 0.072, 0.069, 1.24),
            (0.39, -1.88, 1.72, 0.14, -0.055, 0.059, 1.02),
        ],
        amp=0.49,
        phase=s,
    )
    taper(sleeve, a, b, 0.93)
    bracer = len(verts)
    axis(
        b,
        w,
        [
            (-0.15, 5.3),
            (0.07, 6.45),
            (0.34, 5.92),
            (0.7, 4.8),
            (1, 3.89),
            (1.065, 3.54),
            (1.106, 2.35),
            (1.13, 0.7),
        ],
        power=0.91,
    )
    for i in range(5):
        band(
            b,
            w,
            0.136 + i * 0.186,
            3.37,
            [6.64, 6.28, 5.75, 5.22, 4.65][i],
            tilt=[1.42, 0.82, 0.31, -0.32, -0.71][i] * s,
            power=0.94,
        )
    band(b, w, 0.974, 1.72, 4.63, tilt=-0.69 * s)
    taper(bracer, b, w, 0.93)
    # The finger pads turn over the bezel. The opposing thumb extends up
    # the back of the case. The final fit is cut after voxel remeshing.
    start = len(verts)
    d = depth + AXIAL
    ball((0, 1, -2.05), (5.65, d + 1.7, 3.55))
    ball((-0.25, d + 0.45, -1.45), (4.49, 6.1, 4.05))
    # Blend the thumb base into the palm, below the joint and clear of the cuff.
    ball((3.65, d - 0.52, -1.42), (3.58, 4.33, 3.53))
    # From the little finger on the inside to the index on the outside.
    for i, shortening in enumerate((1.12, 0.4, 0, 0.5)):
        x = (i - 1.5) * 2.66
        top = radius - 23.15 - shortening
        sweep(
            [
                (x, -1, -2.1),
                (x, -d + 2, -2.25),
                (x, -d + 0.2, -1.9),
                (x, -d - 1.15, -0.52),
                (x, -d - 1.36, top * 0.40),
                (x, -d - 1.22, top - 0.55),
                (x, -d - 0.93, top),
            ],
            [1.95, 1.85, 1.79, 1.73, 1.62, 1.36, 0.58],
        )
    verts[start:] = wrap(verts[start:])

    # Positive local angles lead outwards on both hands. Keep the thumb
    # pad round as it curls around the outside of the rear rim.
    # Arch the thumb clear of the lower side button on the shallower B case.
    thumb = wrap(
        [
            (2.6, d - 2.7, -2.25),
            (5.0, d - 1.72, -2.84),
            (7.35, d - 0.45, -3.68),
            (9.45, d + 0.76, -3.39),
            (11.42, d + 1.52, -1.79),
            (13.0, d + 1.62, 1.12),
            (14.65, d + 1.54, 3.87),
            (15.42, d + 1.59, 5.18),
            (15.87, d + 1.62, 5.94),
            (16.07, d + 1.62, 6.16),
        ]
    )
    sweep(thumb, [3.22, 3.26, 2.99, 2.68, 2.49, 2.41, 2.36, 1.97, 1.25, 0.49], ref=(0, 1, 0))
torso = len(verts)
# full cowl with a V opening
ball((0, -7, 64), (9.5, 9.45, 7))
for i in range(2):
    axis(
        (0, -6, 60),
        (0, -9, 68),
        [(0.18 + i * 0.29, 9.6, 10.15), (0.39 + i * 0.29, 10.15, 10.7), (0.64 + i * 0.29, 9.52, 10.05)],
        tilt=3.45,
    )
# seamed hood
start = len(verts)


def veil(rows):
    t = np.arange(112) * pi / 56
    f = np.maximum(0, -sin(t))
    loft(
        A(
            [
                np.column_stack((x * cos(t), y * sin(t) - ridge * f**42, z + offset * f**4 + peak * f**26))
                for z, x, y, offset, peak, ridge in rows
            ]
        )
    )


veil(
    [
        (-11, 4, 5, -1, 0, 0),
        (-8, 7, 8, -1, 0, 0.4),
        (-4, 8.45, 9.23, 0, 0, 0.65),
        (1, 9.07, 9.94, 0, 0, 0.61),
        (4, 9.06, 9.88, 0, 0, 0.66),
        (7, 8.4, 9.2, 0, 0, 0.76),
        (9, 7.52, 8.3, 0, 0, 0.78),
        (11, 6, 6.97, 0, 0, 0.8),
        (12.5, 4.14, 5.06, 0, 0, 0.75),
        (14.6, 1.92, 2.5, 0, 0, 0.5),
        (15.9, 0.34, 0.42, 0, 0, 0.05),
    ]
)
veil(
    [
        (1, 9.41, 10.65, -1.48, -0.16, 0.72),
        (1.4, 9.55, 10.93, -1.4, -0.15, 0.62),
        (5.15, 9.41, 10.45, -1, 0, 0.75),
        (5.62, 8.9, 9.65, -1, 0, 0.74),
    ]
)
veil(
    [
        (-12, 3.6, 6, -0.4, 0, 0.7),
        (-10, 6.55, 9, -1, 0, 0.82),
        (-7, 8.3, 10.9, -0.85, 0, 1),
        (-4.3, 9, 11.27, -0.7, 0.55, 1),
        (-1.55, 9.24, 11.17, -1.52, 1.47, 1.13),
        (-1.28, 8.9, 10.41, -1.38, 1.39, 1.2),
    ]
)
veil(
    [
        (-7, 8.25, 10.92, -1.6, 0, 0.65),
        (-5.6, 9.1, 11.44, -1.85, -0.2, 1.1),
        (-5.25, 8.95, 11.18, -1.85, -0.2, 1.05),
    ]
)
ang = 0.235
verts[start:] = A(verts[start:]) @ A([[1, 0, 0], [0, cos(ang), sin(ang)], [0, -sin(ang), cos(ang)]]) + [
    0,
    -9.30,
    73.4,
]
a = A([-25, 14, 26])
b = A([25, -0.3, 85])
axis(a, b, [(0, 2.14), (0.015, 2.66), (0.72, 2.66), (0.74, 2.1), (0.98, 2.11), (1, 2.03)])
for i in [0.025, 0.65, 0.97]:
    band(a, b, i, 2.45, 2.9)
band(a, b, 0.734, 2.15, 5.25, power=0.68)
for i in range(7):
    band(a, b, 0.76 + i * 0.029, 1.86, 2.5, tilt=0.7)
bow(torso)
verts[torso:] = A(verts[torso:]) * SCALE
with open(sys.argv[2], "wb") as stream:
    pickle.dump((A(verts).tolist(), faces), stream)
