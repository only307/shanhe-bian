"""TreeModel — the synchronized result bundle of one generation run.

Holds the skeleton (graph), bark and leaf meshes, materials, the exact
validated parameters and seed that produced it (full reproducibility), and
derived statistics. All views describe the same tree by construction.
"""

from __future__ import annotations

from dataclasses import dataclass, field
from datetime import datetime, timezone
from typing import Any

from treeforge.geometry.mesh import Mesh
from treeforge.geometry.skeleton import TreeSkeleton
from treeforge.materials import Material


@dataclass
class TreeModel:
    skeleton: TreeSkeleton
    bark_mesh: Mesh
    leaf_mesh: Mesh
    params: dict[str, Any]
    seed: int
    generator: str
    lod: str = "medium"
    materials: dict[str, Material] = field(default_factory=dict)
    preset_name: str | None = None
    terrain_mesh: Mesh | None = None
    sun: tuple[float, float] = (135.0, 45.0)  # (azimuth, elevation) degrees
    season: str = "summer"
    created: str = field(
        default_factory=lambda: datetime.now(timezone.utc).isoformat(timespec="seconds")
    )

    def combined_mesh(self) -> Mesh:
        return Mesh.merged([self.bark_mesh, self.leaf_mesh])

    @property
    def triangle_count(self) -> int:
        return self.bark_mesh.triangle_count + self.leaf_mesh.triangle_count

    @property
    def vertex_count(self) -> int:
        return self.bark_mesh.vertex_count + self.leaf_mesh.vertex_count

    def stats(self) -> dict[str, Any]:
        return {
            "generator": self.generator,
            "seed": self.seed,
            "lod": self.lod,
            "skeleton": self.skeleton.stats(),
            "bark_mesh": self.bark_mesh.stats(),
            "leaf_mesh": self.leaf_mesh.stats(),
            "triangles_total": self.triangle_count,
            "vertices_total": self.vertex_count,
        }

    def metadata(self, include_skeleton: bool = False) -> dict[str, Any]:
        """JSON-serializable metadata (exported alongside geometry)."""
        data: dict[str, Any] = {
            "treeforge_version": _version(),
            "created": self.created,
            "generator": self.generator,
            "seed": self.seed,
            "lod": self.lod,
            "preset": self.preset_name,
            "parameters": self.params,
            "stats": self.stats(),
        }
        if include_skeleton:
            data["skeleton"] = self.skeleton.to_dict()
        return data

    def to_qsm(self):
        """Extract a cylinder QSM with volume/biomass labels for this tree.

        Uses the model's ``wood_density`` parameter. See
        :func:`treeforge.analysis.qsm.build_qsm`.
        """
        from treeforge.analysis.qsm import build_qsm

        density = float(self.params.get("wood_density", 600.0))
        return build_qsm(self.skeleton, wood_density=density)

    def to_primitive_mesh(self, sides: int = 8, crown: str = "spheres"):
        """Rebuild the tree from mathematical primitives (cylinders + crown).

        Returns ``(mesh, primitives)`` — a triangle mesh of the shapes and the
        list of :class:`~treeforge.analysis.primitives.Primitive` parameters.
        ``crown`` ∈ {"spheres", "ellipsoid", "none"}.
        """
        from treeforge.analysis.primitives import build_primitive_tree

        return build_primitive_tree(self, sides=sides, crown=crown)

    def sample_point_cloud(
        self, count: int = 100_000, seed: int | None = None, include_leaves: bool = True
    ):
        """Area-weighted surface point cloud (points, normals, colors, labels).

        Captures the bark's real geometric relief. Deterministic for a given
        (model seed, *seed*, *count*). See
        :func:`treeforge.geometry.pointcloud.sample_model`.
        """
        from treeforge.geometry.pointcloud import sample_model

        return sample_model(self, count, seed=seed, include_leaves=include_leaves)

    def export(self, path: str, fmt: str | None = None, **options: Any) -> str:
        """Convenience wrapper around :func:`treeforge.io.export_model`."""
        from treeforge.io import export_model

        return export_model(self, path, fmt, **options)


def _version() -> str:
    from treeforge import __version__

    return __version__
