"""Deterministic, seedable 3D value noise (no external dependencies).

Used for bark surface displacement. All operations are vectorized numpy;
identical seed + points always yields identical output on any platform.
"""

from __future__ import annotations

import numpy as np


def _hash_lattice(ix: np.ndarray, iy: np.ndarray, iz: np.ndarray, seed: int) -> np.ndarray:
    """Hash integer lattice coordinates to floats in [0, 1)."""
    seed_mix = np.uint32((seed * 2654435761) & 0xFFFFFFFF)
    with np.errstate(over="ignore"):  # uint32 wraparound is the point of the hash
        h = (
            ix.astype(np.uint32) * np.uint32(73856093)
            ^ iy.astype(np.uint32) * np.uint32(19349663)
            ^ iz.astype(np.uint32) * np.uint32(83492791)
            ^ seed_mix
        )
        h ^= h >> np.uint32(13)
        h *= np.uint32(0x85EBCA6B)
        h ^= h >> np.uint32(16)
    return h.astype(np.float64) / 4294967296.0


def _smoothstep(t: np.ndarray) -> np.ndarray:
    return t * t * (3.0 - 2.0 * t)


def value_noise(points: np.ndarray, seed: int = 0, scale: float = 1.0) -> np.ndarray:
    """Trilinear value noise in [0, 1) sampled at *points* (N, 3)."""
    p = np.asarray(points, dtype=np.float64) * scale
    p0 = np.floor(p)
    frac = _smoothstep(p - p0)
    ix, iy, iz = (p0[:, 0].astype(np.int64), p0[:, 1].astype(np.int64), p0[:, 2].astype(np.int64))

    def corner(dx: int, dy: int, dz: int) -> np.ndarray:
        return _hash_lattice(ix + dx, iy + dy, iz + dz, seed)

    fx, fy, fz = frac[:, 0], frac[:, 1], frac[:, 2]
    c000, c100 = corner(0, 0, 0), corner(1, 0, 0)
    c010, c110 = corner(0, 1, 0), corner(1, 1, 0)
    c001, c101 = corner(0, 0, 1), corner(1, 0, 1)
    c011, c111 = corner(0, 1, 1), corner(1, 1, 1)

    x00 = c000 + (c100 - c000) * fx
    x10 = c010 + (c110 - c010) * fx
    x01 = c001 + (c101 - c001) * fx
    x11 = c011 + (c111 - c011) * fx
    y0 = x00 + (x10 - x00) * fy
    y1 = x01 + (x11 - x01) * fy
    return y0 + (y1 - y0) * fz


def _smoothstep2(t: np.ndarray) -> np.ndarray:
    return t * t * (3.0 - 2.0 * t)


def periodic_noise2d(
    height: int, width: int, period_y: int, period_x: int, rng
) -> np.ndarray:
    """Bilinear value noise on a grid that tiles seamlessly.

    The lattice wraps modulo (period_y, period_x), so the returned image can be
    repeated edge-to-edge without visible seams — required for tileable bark
    textures. *rng* is a :class:`~treeforge.core.rng.RandomSource`.
    """
    period_y = max(1, period_y)
    period_x = max(1, period_x)
    lattice = rng.random((period_y, period_x))

    ys = np.linspace(0.0, period_y, height, endpoint=False)
    xs = np.linspace(0.0, period_x, width, endpoint=False)
    y0 = np.floor(ys).astype(int) % period_y
    x0 = np.floor(xs).astype(int) % period_x
    y1 = (y0 + 1) % period_y
    x1 = (x0 + 1) % period_x
    fy = _smoothstep2(ys - np.floor(ys))[:, None]
    fx = _smoothstep2(xs - np.floor(xs))[None, :]

    v00 = lattice[np.ix_(y0, x0)]
    v01 = lattice[np.ix_(y0, x1)]
    v10 = lattice[np.ix_(y1, x0)]
    v11 = lattice[np.ix_(y1, x1)]
    top = v00 * (1.0 - fx) + v01 * fx
    bot = v10 * (1.0 - fx) + v11 * fx
    return top * (1.0 - fy) + bot * fy


def periodic_fbm2d(
    height: int,
    width: int,
    period_y: int,
    period_x: int,
    rng,
    octaves: int = 4,
    gain: float = 0.5,
) -> np.ndarray:
    """Tileable fractal noise: octaves of :func:`periodic_noise2d`."""
    total = np.zeros((height, width))
    amplitude, norm = 1.0, 0.0
    for octave in range(max(1, octaves)):
        py = period_y * (2 ** octave)
        px = period_x * (2 ** octave)
        total += amplitude * periodic_noise2d(height, width, py, px, rng.fork(f"oct{octave}"))
        norm += amplitude
        amplitude *= gain
    return total / norm


def fbm(
    points: np.ndarray,
    seed: int = 0,
    scale: float = 1.0,
    octaves: int = 3,
    lacunarity: float = 2.0,
    gain: float = 0.5,
) -> np.ndarray:
    """Fractal Brownian motion in [0, 1), *octaves* layers of value noise."""
    total = np.zeros(len(points))
    amplitude, frequency, norm = 1.0, scale, 0.0
    for octave in range(max(1, octaves)):
        total += amplitude * value_noise(points, seed + octave * 7919, frequency)
        norm += amplitude
        amplitude *= gain
        frequency *= lacunarity
    return total / norm
