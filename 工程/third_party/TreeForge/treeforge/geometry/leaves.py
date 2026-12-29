"""Parametric leaf-shape library — spline-outline botanical silhouettes.

Each leaf morphology is defined by a handful of anatomically placed control
points for the right-hand margin (base → widest point → tip). Those points are
smoothed with a Catmull-Rom spline, mirrored to the left, and triangulated by
ear clipping, so the silhouette is a smooth natural curve rather than a
piecewise width profile. Margins can carry rounded serrations or lobes.

The result is a small mesh in canonical orientation (base at the origin,
pointing +Y, front face +Z) with a raised midrib crease and lengthwise curl
for 3D volume, UVs, and vein/midrib vertex-color darkening. Templates are
built once and instanced by :mod:`treeforge.geometry.foliage`.
"""

from __future__ import annotations

from dataclasses import dataclass

import numpy as np

from treeforge.core.registry import Registry

#: registry of margin builders: name -> f() -> right-half control points (M,2)
LEAF_SHAPES: Registry = Registry("leaf_shape")


@dataclass(frozen=True)
class LeafTemplate:
    vertices: np.ndarray  # (V, 3) float64
    faces: np.ndarray  # (F, 3) int64
    uvs: np.ndarray  # (V, 2) float64
    colors: np.ndarray  # (V, 3) float64 midrib/vein darkening


# --------------------------------------------------------------------------- curves
def _catmull_rom(points: np.ndarray, samples_per_span: int = 10, closed: bool = True) -> np.ndarray:
    """Smooth a control polygon with a centripetal Catmull-Rom spline."""
    p = np.asarray(points, dtype=np.float64)
    n = len(p)
    if n < 3:
        return p
    out = []
    idx = range(n) if closed else range(n - 1)
    for i in idx:
        p0 = p[(i - 1) % n]
        p1 = p[i]
        p2 = p[(i + 1) % n]
        p3 = p[(i + 2) % n]
        for t in np.linspace(0.0, 1.0, samples_per_span, endpoint=False):
            t2, t3 = t * t, t * t * t
            out.append(
                0.5
                * (
                    (2 * p1)
                    + (-p0 + p2) * t
                    + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2
                    + (-p0 + 3 * p1 - 3 * p2 + p3) * t3
                )
            )
    return np.array(out)


def _from_width(width_fn, n: int = 60, tip_extra: float = 0.0) -> np.ndarray:
    """Full closed boundary from a symmetric half-width profile w(t), t∈[0,1]."""
    ts = np.linspace(0.0, 1.0, n)
    w = np.clip(width_fn(ts), 0.0, None)
    w[0] = 0.0
    w[-1] = 0.0
    right = np.stack([w, ts], axis=1)
    right[-1, 1] += tip_extra
    left = right[1:-1][::-1].copy()
    left[:, 0] *= -1.0
    boundary = np.vstack([right, left])
    if _signed_area(boundary) < 0:
        boundary = boundary[::-1]
    return boundary


def _serrate(margin: np.ndarray, teeth: int, depth: float) -> np.ndarray:
    """Add rounded teeth pointing toward the tip along a right-hand margin."""
    n = len(margin)
    result = margin.copy()
    tang = np.gradient(margin, axis=0)
    nrm = np.stack([tang[:, 1], -tang[:, 0]], axis=1)
    nrm /= np.linalg.norm(nrm, axis=1, keepdims=True) + 1e-9
    phase = np.linspace(0.0, np.pi * teeth, n)
    wave = np.clip(np.sin(phase), 0.0, 1.0) ** 0.7
    taper = np.sin(np.linspace(0.0, np.pi, n))
    result += nrm * (wave * taper * depth)[:, None]
    return result


def _build(right_half: np.ndarray, spline: int = 12) -> np.ndarray:
    """Right-half control points → full closed smooth boundary (CCW)."""
    right = _catmull_rom(right_half, spline, closed=False)
    # mirror for the left margin, excluding the shared base/tip points
    left = right[1:-1][::-1].copy()
    left[:, 0] *= -1.0
    boundary = np.vstack([right, left])
    if _signed_area(boundary) < 0:
        boundary = boundary[::-1]
    return boundary


def _signed_area(poly: np.ndarray) -> float:
    x, y = poly[:, 0], poly[:, 1]
    return 0.5 * float(np.sum(x * np.roll(y, -1) - np.roll(x, -1) * y))


# --------------------------------------------------------------------------- shapes
# control points are (x half-width, y along length in [0,1]); base=(0,0) tip=(0,1)
@LEAF_SHAPES.register("elliptic")
def _elliptic():
    return np.array([[0, 0], [0.16, 0.14], [0.28, 0.4], [0.28, 0.6], [0.16, 0.86], [0, 1]])


@LEAF_SHAPES.register("ovate")
def _ovate():
    return np.array([[0, 0], [0.22, 0.10], [0.34, 0.28], [0.33, 0.48], [0.22, 0.72], [0.09, 0.9], [0, 1]])


@LEAF_SHAPES.register("lanceolate")
def _lanceolate():
    return np.array([[0, 0], [0.10, 0.12], [0.15, 0.3], [0.13, 0.5], [0.08, 0.74], [0.03, 0.9], [0, 1]])


@LEAF_SHAPES.register("leaflet")
def _leaflet():
    return np.array([[0, 0], [0.07, 0.1], [0.11, 0.32], [0.10, 0.55], [0.06, 0.8], [0.02, 0.94], [0, 1.08]])


@LEAF_SHAPES.register("needle")
def _needle():
    return np.array([[0, 0], [0.035, 0.2], [0.03, 0.55], [0.018, 0.82], [0, 1.05]])


@LEAF_SHAPES.register("cordate")
def _cordate():
    # heart: broad lobed base with a basal notch, tapering to an acute tip
    return np.array([
        [0, 0.06], [0.14, 0.02], [0.30, 0.06], [0.40, 0.22],
        [0.38, 0.44], [0.27, 0.68], [0.13, 0.88], [0, 1.0],
    ])


# --- serrate / lobed use a smooth base then a margin operator ---------------
@LEAF_SHAPES.register("ovate_serrate")
def _ovate_serrate():
    return _ovate()  # teeth applied in build_leaf_template


@LEAF_SHAPES.register("oak")
def _oak():
    return np.array([[0, 0], [0, 1]])  # built from a width profile


def _oak_boundary(samples: int = 14) -> np.ndarray:
    """Rounded pinnate oak lobes: several shallow, connected lobes down an
    elongated blade (English-oak silhouette)."""
    def w(t):
        env = np.sin(np.pi * t) ** 0.42           # broad, elongated blade
        lobe = 0.80 + 0.20 * np.cos(t * np.pi * 9.5)  # ~5 shallow lobe pairs
        return 0.30 * env * lobe
    n = max(26, 3 * samples)  # enough points to show the lobes, but stay light
    return _smooth_boundary(_from_width(w, n), 2)


@LEAF_SHAPES.register("palmate")
def _palmate():
    return np.array([[0, 0], [0, 1]])  # built from a radial outline


def _palmate_boundary(samples: int = 14) -> np.ndarray:
    """Maple: 5 broad pointed lobes radiating from the petiole."""
    lobes = 5
    spread = np.radians(148.0)
    ang = np.linspace(-spread / 2, spread / 2, lobes * max(4, samples // 2))
    phase = (ang + spread / 2) / spread * lobes * np.pi
    lobe_wave = np.abs(np.cos(phase)) ** 0.65
    sinus = 0.5 + 0.5 * lobe_wave                 # connected blade between lobes
    taper = 0.78 + 0.22 * np.cos(ang / (spread / 2) * (np.pi / 2))
    r = sinus * taper
    center = np.array([0.0, 0.44])
    pts = center + np.stack([np.sin(ang) * r, np.cos(ang) * r], axis=1)
    boundary = np.vstack([[0.0, 0.0], pts])       # petiole + lobe sweep
    if _signed_area(boundary) < 0:
        boundary = boundary[::-1]
    return _smooth_boundary(boundary, 1)


def _smooth_boundary(poly: np.ndarray, passes: int = 1) -> np.ndarray:
    """3-tap neighbour averaging that keeps the boundary closed."""
    for _ in range(passes):
        prev = np.roll(poly, 1, axis=0)
        nxt = np.roll(poly, -1, axis=0)
        poly = (prev + 2.0 * poly + nxt) / 4.0
    return poly


# --------------------------------------------------------------------------- triangulation
def _ear_clip(poly: np.ndarray) -> np.ndarray:
    """Ear-clipping triangulation of a simple CCW polygon."""
    n = len(poly)
    idx = list(range(n))

    def area2(a, b, c):
        return (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])

    def inside(p, a, b, c):
        d1 = area2(p, a, b)
        d2 = area2(p, b, c)
        d3 = area2(p, c, a)
        neg = (d1 < 0) or (d2 < 0) or (d3 < 0)
        pos = (d1 > 0) or (d2 > 0) or (d3 > 0)
        return not (neg and pos)

    tris = []
    guard = 0
    while len(idx) > 3 and guard < 20000:
        guard += 1
        clipped = False
        m = len(idx)
        for i in range(m):
            i0, i1, i2 = idx[(i - 1) % m], idx[i], idx[(i + 1) % m]
            a, b, c = poly[i0], poly[i1], poly[i2]
            if area2(a, b, c) <= 1e-12:  # reflex or collinear
                continue
            if any(
                j not in (i0, i1, i2) and inside(poly[j], a, b, c) for j in idx
            ):
                continue
            tris.append((i0, i1, i2))
            del idx[i]
            clipped = True
            break
        if not clipped:
            break
    if len(idx) == 3:
        tris.append((idx[0], idx[1], idx[2]))
    return np.array(tris, dtype=np.int64)


# --------------------------------------------------------------------------- assembly
def build_leaf_template(
    shape: str,
    width_scale: float = 1.0,
    fold: float = 0.16,
    curl: float = 0.12,
    samples: int = 12,
    midrib_darken: float = 0.72,
) -> LeafTemplate:
    """Return a unit :class:`LeafTemplate` for the named *shape*."""
    # keep leaves light: a leaf silhouette reads fine at ~15-40 triangles.
    # 'samples' (LOD-driven) sets the boundary point budget.
    spline = max(2, samples // 4)
    profile_n = max(12, 2 * samples)
    if shape == "palmate":
        boundary = _palmate_boundary(samples)
    elif shape == "oak":
        boundary = _oak_boundary(samples)
    elif shape == "ovate_serrate":
        # smooth ovate blade, then round teeth on each margin
        def w(t):
            return 0.4 * (t ** 0.55) * (1.0 - t) ** 1.1 * 3.0
        base = _from_width(w, max(20, 3 * samples))
        half = len(base) // 2
        right = _serrate(base[: half + 1], teeth=9, depth=0.028)
        left = right[1:-1][::-1].copy()
        left[:, 0] *= -1.0
        boundary = np.vstack([right, left])
    else:
        boundary = _build(LEAF_SHAPES.get(shape)(), spline)

    boundary[:, 0] *= width_scale
    if _signed_area(boundary) < 0:
        boundary = boundary[::-1]

    faces = _ear_clip(boundary)

    x = boundary[:, 0]
    y = boundary[:, 1]
    max_w = max(float(np.abs(x).max()), 1e-6)
    y_lo, y_hi = float(y.min()), float(y.max())
    y_span = max(y_hi - y_lo, 1e-6)

    # dihedral midrib fold + lengthwise curl → 3D volume
    z = -fold * np.abs(x) + curl * ((y - y_lo) / y_span - 0.5) ** 2
    vertices = np.stack([x, y, z], axis=1)
    uvs = np.stack([(x / max_w + 1.0) * 0.5, (y - y_lo) / y_span], axis=1)

    rib = np.clip(np.abs(x) / (max_w * 0.10), 0.0, 1.0)
    shade = midrib_darken + (1.0 - midrib_darken) * rib
    colors = np.repeat(shade[:, None], 3, axis=1)
    return LeafTemplate(vertices=vertices, faces=faces, uvs=uvs, colors=colors)


def build_needle_fascicle(count: int = 3, spread_deg: float = 18.0,
                          width_scale: float = 1.0) -> LeafTemplate:
    """Bundle of thin needles sharing one base — a conifer fascicle."""
    base = build_leaf_template("needle", width_scale=width_scale, fold=0.04,
                               curl=0.02, samples=6)
    spread = np.radians(spread_deg)
    angles = np.linspace(-spread, spread, count) if count > 1 else [0.0]
    v_all, f_all, uv_all, c_all = [], [], [], []
    offset = 0
    for a in angles:
        rot = np.array([[np.cos(a), -np.sin(a)], [np.sin(a), np.cos(a)]])
        v = base.vertices.copy()
        v[:, :2] = v[:, :2] @ rot.T
        v_all.append(v)
        f_all.append(base.faces + offset)
        uv_all.append(base.uvs)
        c_all.append(base.colors)
        offset += len(v)
    return LeafTemplate(
        vertices=np.vstack(v_all), faces=np.vstack(f_all),
        uvs=np.vstack(uv_all), colors=np.vstack(c_all),
    )


def available_shapes() -> list[str]:
    return LEAF_SHAPES.names()
