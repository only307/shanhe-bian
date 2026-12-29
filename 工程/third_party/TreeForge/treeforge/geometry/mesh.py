"""Triangle mesh container with numpy storage."""

from __future__ import annotations

from typing import Any

import numpy as np


class Mesh:
    """Indexed triangle mesh: float32 vertices, int32 faces, optional
    normals / UVs / vertex colors."""

    def __init__(
        self,
        vertices: np.ndarray | None = None,
        faces: np.ndarray | None = None,
        normals: np.ndarray | None = None,
        uvs: np.ndarray | None = None,
        colors: np.ndarray | None = None,
    ) -> None:
        self.vertices = (
            np.zeros((0, 3), np.float32)
            if vertices is None
            else np.asarray(vertices, np.float32).reshape(-1, 3)
        )
        self.faces = (
            np.zeros((0, 3), np.int32)
            if faces is None
            else np.asarray(faces, np.int32).reshape(-1, 3)
        )
        self.normals = None if normals is None else np.asarray(normals, np.float32).reshape(-1, 3)
        self.uvs = None if uvs is None else np.asarray(uvs, np.float32).reshape(-1, 2)
        self.colors = None if colors is None else np.asarray(colors, np.float32).reshape(-1, 3)

    # -- info ---------------------------------------------------------------
    @property
    def vertex_count(self) -> int:
        return len(self.vertices)

    @property
    def triangle_count(self) -> int:
        return len(self.faces)

    @property
    def is_empty(self) -> bool:
        return self.triangle_count == 0

    def bounds(self) -> tuple[np.ndarray, np.ndarray]:
        if self.vertex_count == 0:
            return np.zeros(3, np.float32), np.zeros(3, np.float32)
        return self.vertices.min(axis=0), self.vertices.max(axis=0)

    def stats(self) -> dict[str, Any]:
        lo, hi = self.bounds()
        return {
            "vertices": self.vertex_count,
            "triangles": self.triangle_count,
            "size": [round(float(v), 4) for v in (hi - lo)],
        }

    # -- operations ----------------------------------------------------------
    def compute_normals(self) -> None:
        """Area-weighted smooth vertex normals."""
        normals = np.zeros_like(self.vertices, dtype=np.float64)
        if self.triangle_count:
            tris = self.vertices[self.faces].astype(np.float64)
            face_n = np.cross(tris[:, 1] - tris[:, 0], tris[:, 2] - tris[:, 0])
            for i in range(3):
                np.add.at(normals, self.faces[:, i], face_n)
        lengths = np.linalg.norm(normals, axis=1, keepdims=True)
        lengths[lengths < 1e-12] = 1.0
        self.normals = (normals / lengths).astype(np.float32)

    def append(self, other: "Mesh") -> None:
        """Append *other* in place (attributes present in both are kept)."""
        offset = self.vertex_count
        self.vertices = np.vstack([self.vertices, other.vertices])
        self.faces = np.vstack([self.faces, other.faces + offset])

        def _merge(a, b, width, fill=0.0):
            if a is None and offset == 0:
                return None if b is None else b.copy()
            if a is None:
                a = np.full((offset, width), fill, np.float32)
            if b is None:
                b = np.full((other.vertex_count, width), fill, np.float32)
            return np.vstack([a, b])

        self.normals = _merge(self.normals, other.normals, 3)
        self.uvs = _merge(self.uvs, other.uvs, 2)
        # colors are material multipliers: neutral is white, not black
        self.colors = _merge(self.colors, other.colors, 3, fill=1.0)

    @classmethod
    def merged(cls, meshes: list["Mesh"]) -> "Mesh":
        result = cls()
        for mesh in meshes:
            if not mesh.is_empty:
                result.append(mesh)
        return result

    def translated(self, offset) -> "Mesh":
        clone = Mesh(
            self.vertices + np.asarray(offset, np.float32),
            self.faces.copy(),
            None if self.normals is None else self.normals.copy(),
            None if self.uvs is None else self.uvs.copy(),
            None if self.colors is None else self.colors.copy(),
        )
        return clone

    def validate(self) -> list[str]:
        """Return list of integrity problems (empty = OK)."""
        problems: list[str] = []
        if self.triangle_count and self.faces.max(initial=-1) >= self.vertex_count:
            problems.append("face index out of range")
        if self.triangle_count and self.faces.min(initial=0) < 0:
            problems.append("negative face index")
        if np.isnan(self.vertices).any():
            problems.append("NaN vertex positions")
        if self.normals is not None and len(self.normals) != self.vertex_count:
            problems.append("normal count mismatch")
        if self.uvs is not None and len(self.uvs) != self.vertex_count:
            problems.append("uv count mismatch")
        if self.colors is not None and len(self.colors) != self.vertex_count:
            problems.append("color count mismatch")
        return problems
