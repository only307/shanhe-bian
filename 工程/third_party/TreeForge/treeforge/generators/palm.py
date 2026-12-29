"""Palm generator (coconut / areca style).

Palms are monocots: a single unbranched stem (stipe) topped by a crown of
large arching compound fronds — no recursive branching. The trunk carries
periodic leaf-scar rings; fronds radiate from the crown, arch outward and
down, and (via the *pinnate* foliage arrangement) bear rows of leaflets.
"""

from __future__ import annotations

import numpy as np

from treeforge.core.interfaces import GeneratorContext, TreeGenerator
from treeforge.core.parameters import ParamSpec
from treeforge.generators import GENERATORS
from treeforge.geometry.skeleton import TreeSkeleton
from treeforge.utils.math3d import any_perpendicular, normalize, rotate_about


@GENERATORS.register("palm")
class PalmGenerator(TreeGenerator):
    name = "palm"
    label = "Palm (monocot)"
    description = "Unbranched stipe with a crown of arching compound fronds (coconut, areca)."

    @classmethod
    def extra_specs(cls) -> list[ParamSpec]:
        return [
            ParamSpec("frond_count", "int", 14, 3, 60,
                      description="Number of crown fronds", category="Crown"),
            ParamSpec("frond_length", "float", 3.5, 0.5, 12.0,
                      description="Frond (rachis) length (m)", category="Crown"),
            ParamSpec("frond_arch", "float", 70.0, 0.0, 160.0,
                      description="Total downward arch of a frond (deg)", category="Crown"),
            ParamSpec("frond_rise", "float", 35.0, -20.0, 89.0,
                      description="Initial upward pitch of fronds from horizontal (deg)",
                      category="Crown"),
            ParamSpec("frond_segments", "int", 14, 3, 60,
                      description="Rachis segments (leaflet rows) per frond", category="Crown"),
            ParamSpec("lean", "float", 6.0, 0.0, 45.0,
                      description="Trunk lean from vertical (deg)", category="Trunk"),
            ParamSpec("crown_droop_spread", "float", 0.6, 0.0, 1.0,
                      description="How much lower fronds droop vs upper ones", category="Crown"),
        ]

    def build_skeleton(self, ctx: GeneratorContext) -> TreeSkeleton:
        p = ctx.params
        rng = ctx.rng.fork("skeleton")
        skeleton = TreeSkeleton()

        height = float(p["height"])
        base_radius = float(p["base_radius"])
        taper = float(p["taper"])
        flare = float(p["flare"])
        trunk_segments = max(6, int(p["segments"]) * 2)
        lean = np.radians(float(p["lean"]))
        gnarl = float(p["gnarliness"]) * float(p["randomness"])

        # -- trunk (stipe): gentle single curve toward the lean direction ----
        lean_azimuth = rng.uniform(0.0, 2.0 * np.pi)
        lean_dir = np.array([np.cos(lean_azimuth), 0.0, np.sin(lean_azimuth)])
        pos = np.zeros(3)
        node = skeleton.add_node(pos, base_radius * (1.0 + flare), 0)
        trunk_nodes = [node]
        for i in range(1, trunk_segments + 1):
            t = i / trunk_segments
            # slight S-curve toward lean, more pronounced up high
            heading = normalize(
                np.array([0.0, 1.0, 0.0])
                + lean_dir * np.sin(lean) * (0.4 + 0.6 * t)
            )
            if gnarl > 0.0:
                heading = normalize(heading + rng.normal(0.0, gnarl * 0.03, 3))
            pos = pos + heading * (height / trunk_segments)
            # coconut stipe: near-uniform radius, slight taper + leaf-scar rings
            r = base_radius * (1.0 - taper * 0.5 * t)
            ring = 1.0 + 0.06 * np.sin(t * trunk_segments * np.pi / 2.0)
            if flare > 0.0:
                r *= 1.0 + flare * max(0.0, 1.0 - t * 6.0)
            node = skeleton.add_node(pos, max(r * ring, base_radius * 0.1), 0, node)
            trunk_nodes.append(node)
        ctx.report("trunk", 0.35)

        crown = skeleton.nodes[trunk_nodes[-1]].position
        crown_radius = skeleton.nodes[trunk_nodes[-1]].radius

        # -- crown of fronds -------------------------------------------------
        frond_count = int(p["frond_count"])
        frond_len = float(p["frond_length"])
        arch = np.radians(float(p["frond_arch"]))
        rise = np.radians(float(p["frond_rise"]))
        frond_segs = max(3, int(p["frond_segments"]))
        droop_spread = float(p["crown_droop_spread"])
        rachis_radius = max(crown_radius * 0.28, base_radius * 0.08)

        for f in range(frond_count):
            ctx.cancel.check()
            azimuth = 2.0 * np.pi * f / frond_count + rng.uniform(-0.12, 0.12)
            outward = np.array([np.cos(azimuth), 0.0, np.sin(azimuth)])
            # older (lower) fronds start lower and arch more
            age = f / max(1, frond_count - 1)
            start_pitch = rise - droop_spread * age * np.radians(60.0)
            heading = normalize(
                outward * np.cos(start_pitch) + np.array([0.0, np.sin(start_pitch), 0.0])
            )
            # rotation axis for arching: horizontal, perpendicular to outward
            arch_axis = normalize(np.cross(heading, np.array([0.0, 1.0, 0.0])))

            self._grow_frond(
                skeleton, crown, heading, arch_axis, frond_len, frond_segs,
                arch, rachis_radius, rng,
            )
            ctx.report("fronds", 0.35 + 0.65 * (f + 1) / frond_count)

        return skeleton

    def _grow_frond(
        self, skeleton, origin, heading, arch_axis, length, segments, arch,
        radius, rng,
    ) -> None:
        pos = origin.copy()
        node = skeleton.add_node(pos, radius, 1, self._nearest_crown(skeleton, origin))
        step = length / segments
        head = heading.copy()
        for i in range(1, segments + 1):
            t = i / segments
            # progressive downward arch along the rachis
            head = normalize(rotate_about(head, arch_axis, arch / segments))
            head = normalize(head + rng.normal(0.0, 0.02, 3))
            pos = pos + head * step
            r = max(radius * (1.0 - 0.9 * t), radius * 0.05)
            node = skeleton.add_node(pos, r, 1, node)

    @staticmethod
    def _nearest_crown(skeleton: TreeSkeleton, point: np.ndarray) -> int:
        # fronds attach at the trunk apex (last level-0 node)
        for n in reversed(skeleton.nodes):
            if n.level == 0:
                return n.index
        return len(skeleton.nodes) - 1
