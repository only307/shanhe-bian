"""Small 3D math helpers built on numpy."""

from __future__ import annotations

import numpy as np

UP = np.array([0.0, 1.0, 0.0])
_EPS = 1e-12


def normalize(v: np.ndarray) -> np.ndarray:
    n = float(np.linalg.norm(v))
    if n < _EPS:
        return np.array([0.0, 1.0, 0.0])
    return v / n


def any_perpendicular(v: np.ndarray) -> np.ndarray:
    """Return a unit vector perpendicular to *v*."""
    v = normalize(v)
    ref = np.array([1.0, 0.0, 0.0]) if abs(v[0]) < 0.9 else np.array([0.0, 0.0, 1.0])
    return normalize(np.cross(v, ref))


def rotation_matrix(axis: np.ndarray, angle: float) -> np.ndarray:
    """Rodrigues rotation matrix around unit *axis* by *angle* radians."""
    axis = normalize(axis)
    x, y, z = axis
    c, s = np.cos(angle), np.sin(angle)
    t = 1.0 - c
    return np.array(
        [
            [t * x * x + c, t * x * y - s * z, t * x * z + s * y],
            [t * x * y + s * z, t * y * y + c, t * y * z - s * x],
            [t * x * z - s * y, t * y * z + s * x, t * z * z + c],
        ]
    )


def rotate_about(v: np.ndarray, axis: np.ndarray, angle: float) -> np.ndarray:
    return rotation_matrix(axis, angle) @ v


def rotation_between(a: np.ndarray, b: np.ndarray) -> np.ndarray:
    """Minimal rotation taking unit vector *a* onto unit vector *b*."""
    a, b = normalize(a), normalize(b)
    dot = float(np.clip(np.dot(a, b), -1.0, 1.0))
    if dot > 1.0 - 1e-10:
        return np.eye(3)
    if dot < -1.0 + 1e-10:
        return rotation_matrix(any_perpendicular(a), np.pi)
    axis = np.cross(a, b)
    return rotation_matrix(axis, float(np.arccos(dot)))


def parallel_transport_frames(points: np.ndarray) -> tuple[np.ndarray, np.ndarray, np.ndarray]:
    """Twist-minimizing frames along a polyline.

    Returns (tangents, normals, binormals), each of shape (N, 3).
    """
    n = len(points)
    tangents = np.zeros((n, 3))
    if n >= 2:
        seg = points[1:] - points[:-1]
        tangents[:-1] = seg
        tangents[-1] = seg[-1]
        tangents[1:-1] = seg[:-1] + seg[1:]
    tangents = np.array([normalize(t) for t in tangents])

    normals = np.zeros((n, 3))
    normals[0] = any_perpendicular(tangents[0])
    for i in range(1, n):
        rot = rotation_between(tangents[i - 1], tangents[i])
        normals[i] = normalize(rot @ normals[i - 1])
    binormals = np.cross(tangents, normals)
    return tangents, normals, binormals


def polyline_length(points: np.ndarray) -> float:
    if len(points) < 2:
        return 0.0
    return float(np.linalg.norm(points[1:] - points[:-1], axis=1).sum())
