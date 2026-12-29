"""Parameter-driven shaping generator (Weber–Penn inspired, simplified).

The trunk follows an explicit vertical profile; branch whorls are placed
along it according to a crown-shape envelope, giving direct artistic control
over silhouette without recursion-driven emergence.
"""

from __future__ import annotations

import numpy as np

from treeforge.core.interfaces import GeneratorContext, TreeGenerator
from treeforge.core.parameters import ParamSpec
from treeforge.core.rng import RandomSource
from treeforge.generators import GENERATORS
from treeforge.geometry.skeleton import TreeSkeleton
from treeforge.utils.math3d import any_perpendicular, normalize, rotate_about

#: crown envelope: name -> f(t in [0,1]) -> relative branch length
_SHAPES = {
    "conical": lambda t: 1.0 - 0.85 * t,
    "spherical": lambda t: np.sin(np.pi * np.clip(t, 0.0, 1.0)) * 0.9 + 0.1,
    "cylindrical": lambda t: 1.0 - 0.15 * t,
    "flame": lambda t: (1.0 - t) * (0.4 + 0.6 * np.sin(np.pi * min(t * 1.4, 1.0))),
    "umbrella": lambda t: 0.15 + 0.85 * t**1.5,
}


@GENERATORS.register("parametric")
class ParametricGenerator(TreeGenerator):
    name = "parametric"
    label = "Parametric Shaping"
    description = "Direct silhouette control via crown envelope and branch whorls."

    @classmethod
    def extra_specs(cls) -> list[ParamSpec]:
        return [
            ParamSpec("crown_shape", "str", "spherical",
                      choices=tuple(sorted(_SHAPES)),
                      description="Silhouette envelope", category="Crown"),
            ParamSpec("crown_start", "float", 0.35, 0.0, 0.95,
                      description="Fraction of height where the crown begins", category="Crown"),
            ParamSpec("whorls", "int", 10, 1, 60,
                      description="Branch rings along the crown", category="Crown"),
            ParamSpec("branch_droop", "float", 0.0, -80.0, 80.0,
                      description="Downward pitch added toward branch tips (deg)", category="Shape"),
        ]

    def build_skeleton(self, ctx: GeneratorContext) -> TreeSkeleton:
        p = ctx.params
        rng = ctx.rng.fork("skeleton")
        skeleton = TreeSkeleton()

        height = float(p["height"])
        base_radius = float(p["base_radius"])
        taper = float(p["taper"])
        flare = float(p["flare"])
        segments = max(2, int(p["segments"]))
        gnarl = float(p["gnarliness"]) * float(p["randomness"])
        curvature = np.radians(float(p["curvature"]))

        # -- trunk ----------------------------------------------------------
        trunk_nodes: list[int] = []
        pos = np.zeros(3)
        heading = np.array([0.0, 1.0, 0.0])
        bend_axis = any_perpendicular(heading)
        node = skeleton.add_node(pos, base_radius * (1.0 + flare), 0)
        trunk_nodes.append(node)
        trunk_segments = segments * 2
        for i in range(1, trunk_segments + 1):
            t = i / trunk_segments
            heading = rotate_about(heading, bend_axis, curvature / trunk_segments)
            if gnarl > 0.0:
                heading = normalize(heading + rng.normal(0.0, gnarl * 0.05, 3))
            pos = pos + heading * (height / trunk_segments)
            r = base_radius * (1.0 - taper * t)
            if flare > 0.0:
                r *= 1.0 + flare * max(0.0, 1.0 - t * 5.0)
            node = skeleton.add_node(pos, max(r, base_radius * 0.02), 0, node)
            trunk_nodes.append(node)
        ctx.report("trunk", 0.3)

        if int(p["levels"]) == 0:
            return skeleton

        # -- branch whorls ----------------------------------------------------
        shape_fn = _SHAPES[str(p["crown_shape"])]
        crown_start = float(p["crown_start"])
        whorls = int(p["whorls"])
        per_whorl = max(1, int(p["branches"]))
        twist = np.radians(float(p["twist"]))
        base_angle = np.radians(float(p["branch_angle"]))
        jitter = np.radians(float(p["angle_variation"])) * float(p["randomness"])
        droop = np.radians(float(p["branch_droop"]))
        max_branch_len = height * float(p["length_ratio"])

        for w in range(whorls):
            ctx.cancel.check()
            t_crown = w / max(1, whorls - 1)
            t_trunk = crown_start + (1.0 - crown_start) * t_crown * 0.98
            trunk_idx = trunk_nodes[min(int(t_trunk * trunk_segments), trunk_segments)]
            attach = skeleton.nodes[trunk_idx]
            envelope = float(shape_fn(t_crown))
            branch_len = max_branch_len * envelope * (0.9 + 0.2 * rng.random())
            if branch_len < height * 0.01:
                continue
            branch_radius = attach.radius * float(p["radius_ratio"])
            azimuth0 = w * twist + rng.uniform(0.0, 2.0 * np.pi) * min(1.0, float(p["randomness"]) * 0.2)

            for b in range(per_whorl):
                azimuth = azimuth0 + 2.0 * np.pi * b / per_whorl
                pitch = base_angle + rng.uniform(-jitter, jitter)
                out_dir = rotate_about(np.array([0.0, 1.0, 0.0]),
                                       np.array([1.0, 0.0, 0.0]), pitch)
                out_dir = rotate_about(out_dir, np.array([0.0, 1.0, 0.0]), azimuth)
                self._grow_branch(
                    skeleton, ctx, rng, attach.index, out_dir, branch_len,
                    branch_radius, level=1, droop=droop,
                )
            ctx.report("whorls", 0.3 + 0.7 * (w + 1) / whorls)

        return skeleton

    def _grow_branch(
        self,
        skeleton: TreeSkeleton,
        ctx: GeneratorContext,
        rng: RandomSource,
        parent: int,
        direction: np.ndarray,
        length: float,
        radius: float,
        level: int,
        droop: float,
    ) -> None:
        p = ctx.params
        segments = max(1, int(p["segments"]))
        gnarl = float(p["gnarliness"]) * float(p["randomness"])
        taper = float(p["taper"])
        # shared realism knobs: curvature wander/S-bend, twig up-turn, habit
        curve_var = float(p.get("curve_variation", 0.4))
        upturn = float(p.get("twig_upturn", 0.35))
        habit = str(p.get("habit", "normal"))
        curvature = np.radians(float(p.get("curvature", 8.0)))
        branch_curve = curvature * (1.0 + rng.uniform(-1, 1) * curve_var)
        pos = skeleton.nodes[parent].position.copy()
        heading = normalize(direction)
        bend_axis = any_perpendicular(heading)
        node = parent
        nodes = [node]
        for i in range(1, segments + 1):
            t = i / segments
            if droop != 0.0:
                axis = normalize(np.cross(heading, np.array([0.0, 1.0, 0.0])))
                if np.linalg.norm(axis) > 1e-9:
                    heading = normalize(rotate_about(heading, axis, droop / segments))
            # per-branch curvature with a drifting bend axis → natural wander
            if curve_var > 0.0:
                bend_axis = normalize(
                    rotate_about(bend_axis, heading, rng.uniform(-0.3, 0.3) * curve_var))
                heading = rotate_about(heading, bend_axis, branch_curve / segments)
            if gnarl > 0.0:
                heading = normalize(heading + rng.normal(0.0, gnarl * 0.1, 3))
            # growth habit / twig up-turn on the outer shoot
            if habit == "weeping":
                heading = normalize(heading - np.array([0.0, 1.0, 0.0]) * (0.1 + 0.6 * t) * (0.5 + 0.3 * level))
            elif habit == "fastigiate":
                heading = normalize(heading + np.array([0.0, 1.0, 0.0]) * 0.4)
            elif habit == "layered":
                heading = normalize(heading - np.array([0.0, heading[1] * 0.4, 0.0]))
            elif upturn > 0.0 and t > 0.45:
                heading = normalize(heading + np.array([0.0, 1.0, 0.0]) * upturn * (t - 0.45) * (1.0 + 0.3 * level))
            pos = pos + heading * (length / segments)
            r = max(radius * (1.0 - taper * t), radius * 0.05, 1e-4)
            node = skeleton.add_node(pos, r, level, node)
            nodes.append(node)

        if level < int(p["levels"]):
            sub = max(0, int(p["branches"]) // 2)
            twist = np.radians(float(p["twist"]))
            angle = np.radians(float(p["branch_angle"])) * 0.8
            for s in range(sub):
                attach = nodes[len(nodes) // 2 + s % (max(1, len(nodes) // 2))]
                a_node = skeleton.nodes[attach]
                pd = normalize(a_node.position - skeleton.nodes[a_node.parent].position)
                side = any_perpendicular(pd)
                d = rotate_about(pd, side, angle + rng.uniform(-0.2, 0.2))
                d = rotate_about(d, pd, s * twist + rng.uniform(0, 2 * np.pi))
                self._grow_branch(
                    skeleton, ctx, rng, attach, d,
                    length * float(p["length_ratio"]),
                    a_node.radius * float(p["radius_ratio"]),
                    level + 1, droop,
                )
