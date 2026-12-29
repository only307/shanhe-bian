"""Skeleton → triangle mesh conversion (tube sweeping with LOD).

Each skeleton chain becomes a swept tube using twist-minimizing
parallel-transport frames. Rings share a duplicated seam vertex so UVs wrap
cleanly. Branch tubes start at their parent's node, giving smooth visual
transitions. Tips are capped with an apex fan; the trunk base gets a disc
cap, so isolated trunks are watertight.
"""

from __future__ import annotations

from dataclasses import dataclass
from typing import TYPE_CHECKING

import numpy as np

from treeforge.geometry.mesh import Mesh

if TYPE_CHECKING:
    from treeforge.core.interfaces import CancelToken, ProgressFn
from treeforge.geometry.skeleton import TreeSkeleton
from treeforge.utils.math3d import parallel_transport_frames
from treeforge.utils.noise import fbm

#: LOD name → (radial multiplier, bark displacement on/off, axial subdivisions)
LOD_LEVELS: dict[str, tuple[float, bool, int]] = {
    "low": (0.5, False, 1),
    "medium": (1.0, True, 2),
    "high": (1.5, True, 3),
    "ultra": (2.0, True, 5),
}


@dataclass
class MeshingOptions:
    radial_segments: int = 8
    lod: str = "medium"
    bark_roughness: float = 0.35
    bark_scale: float = 3.0
    bark_stretch: float = 4.0
    bark_detail: float = 0.5
    bark_micro: float = 0.15
    bark_tile: float = 4.0
    noise_seed: int = 0
    cap_base: bool = True

    def effective_radial(self) -> int:
        mult, _, _ = LOD_LEVELS.get(self.lod, (1.0, True, 2))
        return max(3, int(round(self.radial_segments * mult)))

    def displacement_enabled(self) -> bool:
        _, enabled, _ = LOD_LEVELS.get(self.lod, (1.0, True, 2))
        return enabled and (self.bark_roughness > 1e-6 or self.bark_micro > 1e-6)

    def axial_subdivisions(self) -> int:
        _, _, sub = LOD_LEVELS.get(self.lod, (1.0, True, 2))
        return max(1, sub)


class SkeletonMesher:
    """Builds bark geometry from a :class:`TreeSkeleton`."""

    def build(
        self,
        skeleton: TreeSkeleton,
        options: MeshingOptions | None = None,
        progress: ProgressFn | None = None,
        cancel: CancelToken | None = None,
    ) -> Mesh:
        options = options or MeshingOptions()
        chains = skeleton.chains()
        if not chains:
            return Mesh()

        radial = options.effective_radial()
        ring_width = radial + 1  # duplicated seam vertex
        lo, hi = skeleton.bounding_box()
        tree_height = max(1e-6, float(hi[1] - lo[1]))

        vertex_blocks: list[np.ndarray] = []
        uv_blocks: list[np.ndarray] = []
        face_blocks: list[np.ndarray] = []
        color_blocks: list[np.ndarray] = []
        seam_pairs: list[np.ndarray] = []  # (N, 2) duplicated seam vertex indices
        vertex_offset = 0

        # precomputed ring template
        theta = np.linspace(0.0, 2.0 * np.pi, ring_width, endpoint=True)
        cos_t, sin_t = np.cos(theta), np.sin(theta)
        u_coords = np.linspace(0.0, 1.0, ring_width, endpoint=True)

        for chain_idx, chain in enumerate(chains):
            if cancel is not None:
                cancel.check()
            if progress is not None and chain_idx % 16 == 0:
                progress("meshing", chain_idx / len(chains))

            points = np.stack([skeleton.nodes[i].position for i in chain])
            radii = np.array([skeleton.nodes[i].radius for i in chain])
            is_root_chain = skeleton.nodes[chain[0]].parent < 0

            # axial subdivision: insert interpolated rings so bark noise has
            # enough vertices to show up between skeleton nodes
            sub = options.axial_subdivisions()
            if sub > 1 and len(points) >= 2:
                seg_t = np.arange(1, sub + 1) / sub  # (sub,)
                new_points = [points[0]]
                new_radii = [radii[0]]
                for i in range(len(points) - 1):
                    interp_p = points[i] + (points[i + 1] - points[i]) * seg_t[:, None]
                    interp_r = radii[i] + (radii[i + 1] - radii[i]) * seg_t
                    new_points.append(interp_p)
                    new_radii.append(interp_r)
                points = np.vstack([new_points[0][None, :], *new_points[1:]])
                radii = np.concatenate([[new_radii[0]], *new_radii[1:]])

            _, normals, binormals = parallel_transport_frames(points)

            seg_len = np.linalg.norm(points[1:] - points[:-1], axis=1)
            cum_len = np.concatenate([[0.0], np.cumsum(seg_len)])
            # tile the bark texture along the trunk; u wraps 0..1 around
            v_coords = cum_len / tree_height * options.bark_tile

            n_rings = len(points)
            # rings: (n_rings, ring_width, 3)
            rings = (
                points[:, None, :]
                + radii[:, None, None]
                * (
                    normals[:, None, :] * cos_t[None, :, None]
                    + binormals[:, None, :] * sin_t[None, :, None]
                )
            )

            chain_colors: np.ndarray | None = None
            if options.displacement_enabled():
                # Anisotropic bark ridges: sample noise in cylindrical space
                # (unit circle × compressed axial coordinate) so features run
                # as long furrows along the branch instead of isotropic blobs.
                # Using the unit circle keeps the seam (θ=0 vs 2π) continuous.
                flat = rings.reshape(-1, 3)

                # low-frequency warp makes furrows wander instead of running
                # dead straight (bark plates twist and interlock)
                warp = fbm(flat, seed=options.noise_seed + 53, scale=0.7, octaves=2)
                warp = warp.reshape(n_rings, ring_width)
                warp[:, -1] = warp[:, 0]  # seam-safe

                theta_grid = np.broadcast_to(theta, (n_rings, ring_width))
                theta_eff = theta_grid + (warp - 0.5) * 1.1
                s_grid = np.broadcast_to(cum_len[:, None], (n_rings, ring_width))
                # circumferential feature count ≈ 2π × circle radius; cap it
                # below vertex density to avoid aliasing (shredded tubes)
                circ_radius = min(options.bark_scale * 0.5, radial / 8.0)
                ridge_pts = np.stack(
                    [
                        np.cos(theta_eff) * circ_radius,
                        s_grid * options.bark_scale / max(options.bark_stretch, 0.5),
                        np.sin(theta_eff) * circ_radius,
                    ],
                    axis=-1,
                ).reshape(-1, 3)
                ridge = fbm(ridge_pts, seed=options.noise_seed, scale=1.0, octaves=4)
                # sharpen into ridge/crevice profile
                ridge = 1.0 - np.abs(2.0 * ridge - 1.0) ** 0.75

                # mid-frequency plates break the furrows into bark chunks
                plate = fbm(
                    flat, seed=options.noise_seed + 31,
                    scale=options.bark_scale * 0.7, octaves=3,
                )
                detail = fbm(
                    flat, seed=options.noise_seed + 101,
                    scale=options.bark_scale * 5.0, octaves=2,
                )
                d = np.clip(options.bark_detail, 0.0, 1.0)
                crevice = (
                    ridge * (0.50 - 0.20 * d)
                    + plate * 0.30
                    + detail * (0.20 + 0.20 * d)
                )
                # gentle contrast boost around the mixture's natural center
                # (~0.6); smoothstep keeps mid-grays instead of binary stripes
                crevice = np.clip((crevice - 0.6) * 1.4 + 0.5, 0.0, 1.0)
                crevice = crevice * crevice * (3.0 - 2.0 * crevice)
                crevice = crevice.reshape(n_rings, ring_width)
                # keep seam displacement identical on both duplicated vertices
                crevice[:, -1] = crevice[:, 0]

                radial_dir = rings - points[:, None, :]
                lengths = np.linalg.norm(radial_dir, axis=2, keepdims=True)
                lengths[lengths < 1e-12] = 1.0
                radial_unit = radial_dir / lengths

                # (1) macro furrow/plate relief — real geometric displacement
                amplitude = (
                    (crevice - 0.5) * options.bark_roughness * 0.6 * radii[:, None]
                )

                # (2) fine micro-grain relief: high-frequency per-vertex bumps
                # so a point cloud sampled off the surface carries real
                # small-scale roughness, not a smooth tube. Computed on the
                # pre-displacement ring positions → seam-consistent.
                micro_amp = 0.0
                if options.bark_micro > 1e-6:
                    micro = fbm(
                        flat, seed=options.noise_seed + 211,
                        scale=options.bark_scale * 6.0, octaves=3,
                    ).reshape(n_rings, ring_width)
                    micro[:, -1] = micro[:, 0]
                    # fbm concentrates near 0.5; expand contrast so the bumps
                    # register as real geometric roughness for point sampling
                    micro = np.clip((micro - 0.5) * 2.4, -1.0, 1.0)
                    micro_amp = micro * options.bark_micro * 0.5 * radii[:, None]

                rings = rings + radial_unit * (amplitude + micro_amp)[:, :, None]

                # vertex-color multiplier: crevices dark, ridge crests light
                tint = np.clip(0.32 + 0.78 * crevice, 0.0, 1.0)
                chain_colors = np.repeat(tint.reshape(-1, 1), 3, axis=1)

            uvs = np.stack(
                [
                    np.broadcast_to(u_coords, (n_rings, ring_width)),
                    np.broadcast_to(v_coords[:, None], (n_rings, ring_width)),
                ],
                axis=-1,
            )

            chain_vertices = [rings.reshape(-1, 3)]
            chain_uvs = [uvs.reshape(-1, 2)]
            extra = 0

            # side quads
            ring_i = np.arange(n_rings - 1)[:, None] * ring_width
            col_j = np.arange(radial)[None, :]
            a = (ring_i + col_j).ravel()
            b = (ring_i + col_j + 1).ravel()
            c = (ring_i + ring_width + col_j).ravel()
            d = (ring_i + ring_width + col_j + 1).ravel()
            faces = np.concatenate(
                [np.stack([a, c, b], axis=1), np.stack([b, c, d], axis=1)]
            )

            # tip cap: apex vertex + fan from last ring
            apex_index = n_rings * ring_width + extra
            tip_dir = points[-1] - points[-2]
            tip_len = np.linalg.norm(tip_dir)
            apex = points[-1] + (
                tip_dir / tip_len * radii[-1] * 0.5 if tip_len > 1e-12 else 0.0
            )
            chain_vertices.append(apex.reshape(1, 3))
            chain_uvs.append(np.array([[0.5, 1.0]], np.float64))
            extra += 1
            last_ring = (n_rings - 1) * ring_width
            fan = np.stack(
                [
                    last_ring + np.arange(radial),
                    last_ring + np.arange(radial) + 1,
                    np.full(radial, apex_index),
                ],
                axis=1,
            )
            faces = np.concatenate([faces, fan])

            # base cap on root chain (watertight trunk bottom)
            if is_root_chain and options.cap_base:
                center_index = n_rings * ring_width + extra
                chain_vertices.append(points[0].reshape(1, 3))
                chain_uvs.append(np.array([[0.5, 0.0]], np.float64))
                extra += 1
                base_fan = np.stack(
                    [
                        np.arange(radial) + 1,
                        np.arange(radial),
                        np.full(radial, center_index),
                    ],
                    axis=1,
                )
                faces = np.concatenate([faces, base_fan])

            vertex_blocks.append(np.vstack(chain_vertices))
            uv_blocks.append(np.vstack(chain_uvs))
            face_blocks.append(faces + vertex_offset)
            ring_starts = vertex_offset + np.arange(n_rings) * ring_width
            seam_pairs.append(
                np.stack([ring_starts, ring_starts + radial], axis=1)
            )
            total_chain_verts = n_rings * ring_width + extra
            if chain_colors is None:
                colors = np.ones((total_chain_verts, 3))
            else:
                colors = np.vstack(
                    [chain_colors, np.ones((extra, 3))]
                )
            color_blocks.append(colors)
            vertex_offset += total_chain_verts

        mesh = Mesh(
            vertices=np.vstack(vertex_blocks),
            faces=np.vstack(face_blocks),
            uvs=np.vstack(uv_blocks),
            colors=np.vstack(color_blocks),
        )
        mesh.compute_normals()

        # weld seam normals: the duplicated UV-seam vertex pair each saw only
        # half of the surrounding faces, leaving a visible vertical stripe
        pairs = np.vstack(seam_pairs)
        summed = mesh.normals[pairs[:, 0]] + mesh.normals[pairs[:, 1]]
        lengths = np.linalg.norm(summed, axis=1, keepdims=True)
        lengths[lengths < 1e-12] = 1.0
        welded = (summed / lengths).astype(np.float32)
        mesh.normals[pairs[:, 0]] = welded
        mesh.normals[pairs[:, 1]] = welded

        if progress is not None:
            progress("meshing", 1.0)
        return mesh
