"""Deterministic random number sourcing.

Every generator receives a :class:`RandomSource`. Substreams are derived by
name (:meth:`RandomSource.fork`) so that e.g. foliage randomness never
perturbs skeleton randomness — a guarantee required for reproducibility when
individual stages are toggled on/off.
"""

from __future__ import annotations

import hashlib

import numpy as np

_MASK64 = (1 << 64) - 1


def _derive_seed(seed: int, label: str) -> int:
    digest = hashlib.sha256(f"{seed}:{label}".encode()).digest()
    return int.from_bytes(digest[:8], "little") & _MASK64


class RandomSource:
    """Seeded wrapper around :class:`numpy.random.Generator` with named forks."""

    __slots__ = ("seed", "_gen")

    def __init__(self, seed: int) -> None:
        self.seed = int(seed) & _MASK64
        self._gen = np.random.Generator(np.random.PCG64(self.seed))

    def fork(self, label: str) -> "RandomSource":
        """Return an independent, deterministic substream identified by *label*."""
        return RandomSource(_derive_seed(self.seed, label))

    # -- delegation -------------------------------------------------------
    def uniform(self, low: float = 0.0, high: float = 1.0, size=None):
        return self._gen.uniform(low, high, size)

    def normal(self, loc: float = 0.0, scale: float = 1.0, size=None):
        return self._gen.normal(loc, scale, size)

    def integers(self, low: int, high: int | None = None, size=None):
        return self._gen.integers(low, high, size)

    def choice(self, seq, size=None, replace: bool = True, p=None):
        return self._gen.choice(seq, size=size, replace=replace, p=p)

    def random(self, size=None):
        return self._gen.random(size)

    def shuffle(self, arr) -> None:
        self._gen.shuffle(arr)

    def unit_vector(self) -> np.ndarray:
        """Random point on the unit sphere."""
        v = self._gen.normal(size=3)
        n = float(np.linalg.norm(v))
        if n < 1e-12:
            return np.array([0.0, 1.0, 0.0])
        return v / n

    def __repr__(self) -> str:  # pragma: no cover
        return f"RandomSource(seed={self.seed})"
