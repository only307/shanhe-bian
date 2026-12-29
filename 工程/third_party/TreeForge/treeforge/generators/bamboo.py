"""Bamboo generator.

Bamboo is a woody grass: a clump of tall, thin, hollow-looking culms divided
into internodes by swollen nodes (rings). Culms are near-straight with a
slight lean and taper, branch only near the top into short leafy twigs.
"""

from __future__ import annotations

import numpy as np

from treeforge.core.interfaces import GeneratorContext, TreeGenerator
from treeforge.core.parameters import ParamSpec
from treeforge.generators import GENERATORS
from treeforge.geometry.skeleton import TreeSkeleton
from treeforge.utils.math3d import any_perpendicular, normalize, rotate_about


@GENERATORS.register("bamboo")
class BambooGenerator(TreeGenerator):
    name = "bamboo"
    label = "Bamboo (culm clump)"
    description = "Clump of segmented culms with node rings and leafy tops."

    @classmethod
    def extra_specs(cls) -> list[ParamSpec]:
        return [
            ParamSpec("culm_count", "int", 5, 1, 40,
                      description="Number of culms in the clump", category="Culms"),
            ParamSpec("clump_radius", "float", 0.5, 0.0, 5.0,
                      description="Spread of culm bases (m)", category="Culms"),
            ParamSpec("internodes", "int", 12, 3, 40,
                      description="Segments (internodes) per culm", category="Culms"),
            ParamSpec("node_bulge", "float", 0.28, 0.0, 1.0,
                      description="Node ring swelling (× radius)", category="Culms"),
            ParamSpec("lean", "float", 8.0, 0.0, 45.0,
                      description="Max culm lean from vertical (deg)", category="Culms"),
            ParamSpec("top_branches", "int", 4, 0, 20,
                      description="Short leafy twigs near each culm top", category="Culms"),
            ParamSpec("branch_start", "float", 0.6, 0.0, 1.0,
                      description="Height fraction where leafy twigs begin", category="Culms"),
        ]

    def build_skeleton(self, ctx: GeneratorContext) -> TreeSkeleton:
        p = ctx.params
        rng = ctx.rng.fork("skeleton")
        skeleton = TreeSkeleton()

        culm_count = int(p["culm_count"])
        clump_radius = float(p["clump_radius"])
        for c in range(culm_count):
            ctx.cancel.check()
            if clump_radius > 0 and culm_count > 1:
                a = rng.uniform(0.0, 2.0 * np.pi)
                rr = clump_radius * np.sqrt(rng.random())
                base = np.array([np.cos(a) * rr, 0.0, np.sin(a) * rr])
            else:
                base = np.zeros(3)
            self._grow_culm(skeleton, ctx, rng.fork(f"culm{c}"), base)
            ctx.report("culms", (c + 1) / culm_count)
        return skeleton

    def _grow_culm(self, skeleton, ctx, rng, base) -> None:
        p = ctx.params
        height = float(p["height"]) * (0.8 + 0.4 * rng.random())
        base_radius = float(p["base_radius"]) * (0.8 + 0.4 * rng.random())
        taper = float(p["taper"])
        internodes = max(3, int(p["internodes"]))
        node_bulge = float(p["node_bulge"])
        lean = np.radians(float(p["lean"]) * rng.random())
        gnarl = float(p["gnarliness"]) * float(p["randomness"])

        lean_az = rng.uniform(0.0, 2.0 * np.pi)
        lean_dir = np.array([np.cos(lean_az), 0.0, np.sin(lean_az)])
        # two skeleton nodes per internode (mid + node ring) for the bulge
        steps = internodes * 2
        pos = base.copy()
        heading = np.array([0.0, 1.0, 0.0])
        node = skeleton.add_node(pos, base_radius, 0)
        culm_nodes = [node]
        for i in range(1, steps + 1):
            t = i / steps
            heading = normalize(
                np.array([0.0, 1.0, 0.0])
                + lean_dir * np.sin(lean) * t
                + (rng.normal(0.0, gnarl * 0.02, 3) if gnarl > 0 else 0.0)
            )
            pos = pos + heading * (height / steps)
            r = base_radius * (1.0 - taper * 0.6 * t)
            # swell at node rings (odd steps = node positions)
            if i % 2 == 0:
                r *= 1.0 + node_bulge
            node = skeleton.add_node(pos, max(r, base_radius * 0.15), 0, node)
            culm_nodes.append(node)

        # leafy twigs near the top
        top_branches = int(p["top_branches"])
        if top_branches <= 0:
            return
        start = float(p["branch_start"])
        first = int(start * len(culm_nodes))
        candidates = culm_nodes[first:]
        if not candidates:
            return
        twig_len = height * 0.12
        for b in range(top_branches):
            attach = candidates[rng.integers(0, len(candidates))]
            a_node = skeleton.nodes[attach]
            azimuth = rng.uniform(0.0, 2.0 * np.pi)
            outward = np.array([np.cos(azimuth), 0.0, np.sin(azimuth)])
            direction = normalize(np.array([0.0, 1.0, 0.0]) * 0.7 + outward)
            self._grow_twig(skeleton, ctx, rng, attach, direction, twig_len,
                            a_node.radius * 0.4)

    def _grow_twig(self, skeleton, ctx, rng, parent, direction, length, radius) -> None:
        segs = max(2, int(ctx.params["segments"]) // 2)
        pos = skeleton.nodes[parent].position.copy()
        heading = normalize(direction)
        node = parent
        for i in range(1, segs + 1):
            t = i / segs
            heading = normalize(heading + rng.normal(0.0, 0.05, 3) + np.array([0.0, 0.02, 0.0]))
            pos = pos + heading * (length / segs)
            node = skeleton.add_node(pos, max(radius * (1 - t), radius * 0.1), 1, node)
