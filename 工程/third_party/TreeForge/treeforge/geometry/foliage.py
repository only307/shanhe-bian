"""Foliage generation using real species leaf shapes.

Places instances of a botanical leaf template (see
:mod:`treeforge.geometry.leaves`) along the tree's higher-order branches and
tips, the way SpeedTree / Blender-Sapling distribute leaf cards. Each leaf is
oriented outward from its branch with phyllotactic spacing, a downward droop,
and per-leaf size / angle / color jitter so no two read alike. A dedicated RNG
fork keeps foliage randomness from perturbing skeleton reproducibility.
"""

from __future__ import annotations

from dataclasses import dataclass, field

import numpy as np

from treeforge.core.rng import RandomSource
from treeforge.geometry.leaves import (
    LeafTemplate,
    build_leaf_template,
    build_needle_fascicle,
)
from treeforge.geometry.mesh import Mesh
from treeforge.geometry.skeleton import TreeSkeleton
from treeforge.utils.math3d import any_perpendicular, normalize, rotate_about


@dataclass
class FoliageOptions:
    shape: str = "ovate"
    density: float = 1.0
    leaf_size: float = 0.22
    leaf_width: float = 1.0  # width multiplier on the template
    start_fraction: float = 0.5
    leaves_per_node: int = 2
    tip_multiplier: int = 3
    color_variation: float = 0.35
    droop: float = 25.0  # degrees leaves hang below their branch
    curl: float = 0.12
    fascicle: bool = False  # bundle needles (conifers)
    fascicle_count: int = 3
    samples: int = 18  # leaf-outline tessellation (LOD-driven)
    arrangement: str = "scatter"  # "scatter" (broadleaf) | "pinnate" (fronds)
    leaflet_angle: float = 55.0  # pinnate leaflet angle from rachis (deg)


def _leaf_tint(rng: RandomSource, variation: float) -> np.ndarray:
    """Material-color multiplier: brightness jitter + warm/cool hue drift."""
    brightness = 1.0 - variation * 0.55 * rng.random()
    warm = (rng.random() - 0.5) * variation
    tint = np.array(
        [
            brightness * (1.0 + max(0.0, warm) * 0.55),
            brightness,
            brightness * (1.0 - abs(warm) * 0.45),
        ]
    )
    return np.clip(tint, 0.0, 1.0)


def _build_template(options: FoliageOptions) -> LeafTemplate:
    if options.fascicle:
        return build_needle_fascicle(
            count=max(1, options.fascicle_count), width_scale=options.leaf_width
        )
    return build_leaf_template(
        options.shape,
        width_scale=options.leaf_width,
        curl=options.curl,
        samples=options.samples,
    )


def _place_scatter(candidates, tip_set, skeleton, options, rng, emit, droop) -> None:
    """Broadleaf/conifer scatter.

    Leaves are scattered *along* each branch segment (not pinned to node
    points), pushed off the branch axis, and clumped toward the thin distal
    twigs and tips — which breaks the rigid fishbone rows that node-centred
    placement produces and reads as a natural, bushy canopy.
    """
    max_level = skeleton.max_level()
    up = np.array([0.0, 1.0, 0.0])

    for node in candidates:
        if node.parent >= 0:
            parent_pos = skeleton.nodes[node.parent].position
            seg = node.position - parent_pos
            seg_len = float(np.linalg.norm(seg))
            branch_dir = normalize(seg)
        else:
            parent_pos = node.position
            seg_len = 0.0
            branch_dir = up

        # leaves concentrate on thin, high-order, distal wood; thick low limbs
        # carry fewer. Never drop to zero on leaf-bearing wood, and always
        # foliate the branch tips so no bare twig pokes out of the canopy.
        thinness = 1.0 - min(0.7, node.radius / (options.leaf_size * 1.5))
        level_weight = 0.5 + 0.5 * (node.level / max(1, max_level))
        base_count = options.leaves_per_node * (0.5 + 0.8 * thinness) * level_weight
        is_tip = node.index in tip_set
        if is_tip:
            base_count += options.leaves_per_node * options.tip_multiplier
        expected = base_count * options.density
        n_leaves = int(expected) + (1 if rng.random() < (expected % 1.0) else 0)
        if is_tip:
            n_leaves = max(n_leaves, 2)  # guarantee tips are never bare

        for _ in range(n_leaves):
            # random point ALONG the segment, not on the node
            f = rng.random()
            base_pos = parent_pos + branch_dir * (seg_len * f) if seg_len > 0 else node.position
            radius_here = node.radius * (0.6 + 0.4 * f) + 1e-4

            # random outward direction around the branch, with position offset
            azimuth = rng.uniform(0.0, 2.0 * np.pi)
            radial = rotate_about(any_perpendicular(branch_dir), branch_dir, azimuth)
            petiole = 0.15 + 0.4 * rng.random()
            attach = (
                base_pos
                + radial * (radius_here + options.leaf_size * petiole)
                + rng.unit_vector() * options.leaf_size * 0.12
            )

            size = options.leaf_size * (0.55 + 0.85 * rng.random())
            if node.index in tip_set:
                size *= 0.85  # smaller young leaves at the very tips

            # leaf points outward + a little along the twig, with varied droop
            long_axis = normalize(
                radial * (0.85 + 0.4 * rng.random())
                + branch_dir * (0.25 + 0.4 * rng.random()) * rng.choice([1.0, -1.0])
            )
            horiz = np.cross(long_axis, up)
            if np.linalg.norm(horiz) > 1e-6:
                horiz = normalize(horiz)
                long_axis = normalize(
                    rotate_about(long_axis, horiz, droop * (0.2 + 1.3 * rng.random()))
                )
            # random blade roll so each leaf presents a different face
            base_normal = rotate_about(
                any_perpendicular(long_axis), long_axis, rng.uniform(0.0, 2.0 * np.pi)
            )
            normal = base_normal + up * 0.3 + rng.unit_vector() * 0.3
            emit(long_axis, normal, size, attach)


def _place_pinnate(skeleton, options, rng, emit, droop) -> None:
    """Frond leaflets (pinnae) marching down each rachis in two rows.

    Used for palms and ferns: each branch chain of level ≥ 1 is treated as a
    rachis; leaflets emerge on both sides in the frond plane, angled toward the
    tip and tapering in length toward the end.
    """
    angle = np.radians(options.leaflet_angle)
    for chain in skeleton.chains():
        # rachis nodes only (level ≥ 1); a chain may start on the level-0
        # trunk before entering a frond, so filter per node rather than by
        # the whole chain
        rachis = [i for i in chain if skeleton.nodes[i].level >= 1]
        n = len(rachis)
        if n < 2:
            continue
        for i in range(1, n):
            here = skeleton.nodes[rachis[i]].position
            prev = skeleton.nodes[rachis[i - 1]].position
            tangent = normalize(here - prev)
            frac = i / (n - 1)
            # frond plane: horizontal spread axis perpendicular to the rachis
            side = np.cross(tangent, np.array([0.0, 1.0, 0.0]))
            if np.linalg.norm(side) < 1e-6:
                side = any_perpendicular(tangent)
            side = normalize(side)
            plane_normal = normalize(np.cross(tangent, side))

            # leaflets longest mid-frond, short at the tip
            size = options.leaf_size * (0.4 + 0.8 * np.sin(np.pi * min(frac * 1.1, 1.0)))
            if size < 1e-3:
                continue
            pairs = max(1, int(round(options.density)))
            for _ in range(pairs):
                for sign in (+1.0, -1.0):
                    leaflet = normalize(
                        tangent * np.cos(angle) + side * (sign * np.sin(angle))
                    )
                    # droop the leaflet below the frond plane
                    leaflet = normalize(rotate_about(leaflet, side * sign, droop))
                    s = size * (0.85 + 0.3 * rng.random())
                    emit(leaflet, plane_normal, s, here)


def build_foliage(
    skeleton: TreeSkeleton, options: FoliageOptions, rng: RandomSource
) -> Mesh:
    if options.density <= 0.0 or len(skeleton) == 0:
        return Mesh()

    template = _build_template(options)
    t_verts = template.vertices
    t_faces = template.faces
    t_uvs = template.uvs
    t_cols = template.colors
    t_vcount = len(t_verts)

    max_level = skeleton.max_level()
    min_level = int(np.floor(max_level * options.start_fraction))
    tip_set = set(skeleton.leaf_nodes())
    candidates = [
        n for n in skeleton.nodes if n.level >= max(1, min_level) or n.index in tip_set
    ]
    if not candidates:
        candidates = [skeleton.nodes[i] for i in tip_set]
    if not candidates:
        return Mesh()

    droop = np.radians(options.droop)
    vert_blocks: list[np.ndarray] = []
    face_blocks: list[np.ndarray] = []
    uv_blocks: list[np.ndarray] = []
    color_blocks: list[np.ndarray] = []
    state = {"offset": 0}

    def emit(long_axis: np.ndarray, normal: np.ndarray, size: float, attach: np.ndarray) -> None:
        side = normalize(np.cross(long_axis, normal))
        n = normalize(np.cross(side, long_axis))
        rot = np.stack([side, long_axis, n], axis=1)  # local x,y,z → world
        world = (t_verts * size) @ rot.T + attach
        tint = _leaf_tint(rng, options.color_variation)
        vert_blocks.append(world)
        face_blocks.append(t_faces + state["offset"])
        uv_blocks.append(t_uvs)
        color_blocks.append(t_cols * tint)
        state["offset"] += t_vcount

    if options.arrangement == "pinnate":
        _place_pinnate(skeleton, options, rng, emit, droop)
    else:
        _place_scatter(candidates, tip_set, skeleton, options, rng, emit, droop)

    if not vert_blocks:
        return Mesh()

    mesh = Mesh(
        vertices=np.vstack(vert_blocks),
        faces=np.vstack(face_blocks),
        uvs=np.vstack(uv_blocks),
        colors=np.vstack(color_blocks),
    )
    mesh.compute_normals()
    # faces-per-leaf, so renderers can decimate by whole leaves (never split a
    # leaf into slivers)
    mesh.group_faces = int(len(t_faces))
    return mesh
