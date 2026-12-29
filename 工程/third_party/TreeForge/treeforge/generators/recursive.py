"""Classic recursive branching generator.

Grows a trunk, then recursively spawns child branches at decreasing scale.
Direction combines split angle, phyllotactic twist, per-segment curvature,
and seeded gnarliness wobble.
"""

from __future__ import annotations

import numpy as np

from treeforge.core.interfaces import GeneratorContext, TreeGenerator
from treeforge.core.parameters import ParamSpec
from treeforge.core.rng import RandomSource
from treeforge.generators import GENERATORS
from treeforge.geometry.skeleton import TreeSkeleton
from treeforge.utils.math3d import any_perpendicular, normalize, rotate_about


@GENERATORS.register("recursive")
class RecursiveGenerator(TreeGenerator):
    name = "recursive"
    label = "Recursive Branching"
    description = "Classic self-similar recursive branching with curvature and twist."

    @classmethod
    def extra_specs(cls) -> list[ParamSpec]:
        return [
            ParamSpec("trunk_split_height", "float", 0.6, 0.1, 1.0,
                      description="Fraction of trunk height where branching begins",
                      category="Branching"),
            ParamSpec("upward_attraction", "float", 0.2, -1.0, 1.0,
                      description="Bias of branch growth toward vertical (phototropism)",
                      category="Shape"),
        ]

    def build_skeleton(self, ctx: GeneratorContext) -> TreeSkeleton:
        p = ctx.params
        skeleton = TreeSkeleton()
        rng = ctx.rng.fork("skeleton")

        self._grow_branch(
            skeleton=skeleton,
            ctx=ctx,
            rng=rng,
            origin=np.zeros(3),
            direction=np.array([0.0, 1.0, 0.0]),
            length=float(p["height"]),
            radius=float(p["base_radius"]),
            level=0,
            parent=-1,
        )
        ctx.report("skeleton", 1.0)
        return skeleton

    def _grow_branch(
        self,
        skeleton: TreeSkeleton,
        ctx: GeneratorContext,
        rng: RandomSource,
        origin: np.ndarray,
        direction: np.ndarray,
        length: float,
        radius: float,
        level: int,
        parent: int,
    ) -> None:
        p = ctx.params
        ctx.cancel.check()
        # higher branch orders use fewer segments — cheap deep ramification so
        # the twig network can reach 6-8 orders without exploding vertex count
        base_segments = max(1, int(p["segments"]))
        segments = base_segments if level == 0 else max(2, int(base_segments * (0.7 ** level)))
        randomness = float(p["randomness"])
        curvature = np.radians(float(p["curvature"]))
        gnarl = float(p["gnarliness"]) * randomness
        upward = float(p["upward_attraction"])
        taper = float(p["taper"])
        flare = float(p["flare"])
        is_trunk = level == 0

        if parent < 0:
            parent = skeleton.add_node(origin, radius * (1.0 + flare), level)

        pos = origin.copy()
        heading = normalize(direction)
        bend_axis = any_perpendicular(heading)
        seg_len = length / segments
        node = parent
        seg_nodes: list[int] = [node]

        # Weber-Penn style curvature: per-branch total curve with variance, and
        # a bend axis that drifts along the branch so it wanders in 3D and can
        # S-bend (curve back) instead of tracing one uniform planar arc.
        curve_var = float(p.get("curve_variation", 0.4))
        upturn = float(p.get("twig_upturn", 0.35))
        habit = str(p.get("habit", "normal"))
        branch_curve = curvature * (1.0 + rng.uniform(-1, 1) * curve_var)
        back_curve = rng.uniform(-1, 1) * curve_var  # >0 → S-shape reversal
        # trunk sweep: a gentle lean in a fixed random compass direction so the
        # bole is a living stem, not a plumb pole (real trees always sweep)
        sweep = float(p.get("trunk_sweep", 0.3)) if is_trunk else 0.0
        if sweep > 0.0:
            sweep_az = rng.uniform(0.0, 2.0 * np.pi)
            sweep_dir = np.array([np.cos(sweep_az), 0.0, np.sin(sweep_az)])
            sweep_reverse = rng.random() < 0.5  # sometimes an S-sweep
        gravity = 0.0 if is_trunk else float(p.get("gravity", 0.0)) * 0.5 * level
        for i in range(1, segments + 1):
            t = i / segments
            # curve one way over the first half, optionally reverse (S) later
            seg_curve = branch_curve / segments
            if t > 0.5:
                seg_curve *= (1.0 - 2.0 * back_curve)
            # slowly rotate the bend axis → the branch curls through 3D
            if curve_var > 0:
                bend_axis = normalize(
                    rotate_about(bend_axis, heading, rng.uniform(-0.3, 0.3) * curve_var))
            heading = rotate_about(heading, bend_axis, seg_curve)
            if gnarl > 0.0:
                heading = normalize(heading + rng.normal(0.0, gnarl * 0.15, 3))
            if upward != 0.0 and is_trunk:
                heading = normalize(heading + np.array([0.0, upward * 0.1, 0.0]))
            if sweep > 0.0:
                s = -sweep if (sweep_reverse and t > 0.5) else sweep
                heading = normalize(heading + sweep_dir * s * 0.04)
            if gravity > 0.0:
                heading = normalize(heading - np.array([0.0, gravity, 0.0]) * t)
            # growth habit: bias the shoot vertically by species architecture
            if not is_trunk:
                if habit == "weeping":
                    # arch then hang: outer part droops progressively (willow)
                    heading = normalize(
                        heading - np.array([0.0, 1.0, 0.0]) * (0.15 + 0.7 * t) * (0.5 + 0.3 * level))
                elif habit == "fastigiate":
                    heading = normalize(heading + np.array([0.0, 1.0, 0.0]) * 0.5)
                elif habit == "layered":
                    # pull toward horizontal → flat tiers (spruce/dogwood)
                    heading = normalize(heading - np.array([0.0, heading[1] * 0.4, 0.0]))
                elif upturn > 0.0 and t > 0.45:
                    # normal: outer shoot curls up to the light (gravitropism)
                    heading = normalize(
                        heading + np.array([0.0, 1.0, 0.0]) * upturn * (t - 0.45) * (1.0 + 0.3 * level))
            pos = pos + heading * seg_len
            seg_radius = radius * (1.0 - taper * t)
            if is_trunk and flare > 0.0:
                # buttressed root flare: strong swell right at the ground that
                # falls off fast, so DBH (1.3 m ≈ t~0.12) stays unaffected
                seg_radius *= 1.0 + flare * max(0.0, 1.0 - t * 9.0) ** 2.2
            seg_radius = max(seg_radius, radius * 0.02, 1e-4)
            node = skeleton.add_node(pos, seg_radius, level, node)
            seg_nodes.append(node)

        if level >= int(p["levels"]):
            return

        base_branches = int(p["branches"])
        if base_branches <= 0:
            return
        # fewer children at deeper orders (like real trees) — keeps the fine
        # twig network dense without an N^levels branch explosion
        decay = float(p.get("branch_decay", 0.7))
        order_branches = max(2, int(round(base_branches * (decay ** level))))
        # vary the child count per parent for structural diversity across seeds
        cv = float(p.get("branch_count_variation", 0.0))
        if cv > 0.0:
            delta = int(round(rng.uniform(-1, 1) * cv * max(1, order_branches) * 0.5))
            branches = max(1, order_branches + delta)
        else:
            branches = order_branches

        # randomize where branching begins so the first split height varies
        base_start = float(p["trunk_split_height"]) if is_trunk else 0.25
        start_frac = base_start * (0.7 + 0.6 * rng.random())
        first_child = max(1, int(round(start_frac * segments)))
        candidate_nodes = seg_nodes[first_child:]
        if not candidate_nodes:
            candidate_nodes = seg_nodes[-1:]

        angle = np.radians(float(p["branch_angle"]))
        angle_jitter = np.radians(float(p["angle_variation"])) * float(p["randomness"])
        twist = np.radians(float(p["twist"]))
        phase = rng.uniform(0.0, 2.0 * np.pi)
        randomness = float(p["randomness"])
        split_var = float(p.get("split_variation", 0.6))
        fork = float(p.get("fork", 0.0))
        apical = float(p.get("apical_dominance", 0.5))
        n_attach = len(candidate_nodes)

        # fork mode: with probability `fork`, all children split from ONE point
        # (dichotomous — trunk divides into equal leaders) instead of spreading
        forking = fork > 0.0 and rng.random() < fork
        fork_pick = min(int(rng.uniform(0.2, 0.9) * n_attach), n_attach - 1) if forking else 0

        for b in range(branches):
            if forking:
                pick = fork_pick  # every child leaves the same node
            else:
                # blend between regular bands (split_var=0) and free scatter
                # (split_var=1) so branches can separate at any height
                band = (b + 0.5) / branches
                free = rng.random()
                frac = band * (1.0 - split_var) + free * split_var
                frac = min(max(frac, 0.0), 0.999)
                pick = min(int(frac * n_attach), n_attach - 1)
            attach = candidate_nodes[pick]
            attach_node = skeleton.nodes[attach]
            parent_dir = normalize(
                attach_node.position - skeleton.nodes[attach_node.parent].position
                if attach_node.parent >= 0
                else np.array([0.0, 1.0, 0.0])
            )
            # spread children EVENLY around the parent (radially symmetric
            # crown) plus a phyllotactic twist offset and small jitter — this
            # avoids the one-sided crowns that pure twist-accumulation causes
            azimuth = (
                phase
                + 2.0 * np.pi * b / max(1, branches)
                + b * twist * 0.15
                + rng.uniform(-0.35, 0.35) * float(p["randomness"])
            )
            split = angle + rng.uniform(-angle_jitter, angle_jitter)
            side = any_perpendicular(parent_dir)
            child_dir = rotate_about(parent_dir, side, split)
            child_dir = rotate_about(child_dir, parent_dir, azimuth)

            parent_len = float(np.linalg.norm(
                skeleton.nodes[seg_nodes[-1]].position - skeleton.nodes[seg_nodes[0]].position
            ))
            # apical dominance: laterals near the parent's TIP are suppressed
            # (the leader keeps the vigour); lower/older laterals run longer.
            # This builds the excurrent taper of a real crown instead of a
            # uniform lollipop.
            attach_frac = pick / max(1, n_attach - 1)
            vigour = 1.0 - apical * attach_frac
            child_length = (
                parent_len * float(p["length_ratio"]) * vigour * (0.8 + 0.35 * rng.random())
            )
            child_radius = attach_node.radius * float(p["radius_ratio"])
            if child_length < 0.008 or child_radius < 1e-4:
                continue

            self._grow_branch(
                skeleton, ctx, rng,
                origin=attach_node.position,
                direction=child_dir,
                length=child_length,
                radius=child_radius,
                level=level + 1,
                parent=attach,
            )
