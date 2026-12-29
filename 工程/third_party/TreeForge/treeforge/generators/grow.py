"""Iterative self-organizing growth generator.

Instead of one-shot recursion, the tree is *grown* step by step (each step ≈ a
season). Buds at the shoot tips compete for space/light markers scattered in a
crown envelope (Runions/Palubicki space-colonization with apical control), add
internodes toward available space, spawn lateral buds, and — crucially — buds
that stop finding space go dormant and their unproductive lower/interior
branches are shed. Realistic ramification, an irregular natural crown, and a
self-pruned clear bole all *emerge* rather than being dialled in.

References: Runions et al. 2007 (space colonization); Palubicki et al. 2009
(self-organizing tree models); Borchert & Honda (vigour/apical control).
"""

from __future__ import annotations

import numpy as np

from treeforge.core.interfaces import GeneratorContext, TreeGenerator
from treeforge.core.parameters import ParamSpec
from treeforge.core.rng import RandomSource
from treeforge.generators import GENERATORS
from treeforge.geometry.skeleton import TreeSkeleton
from treeforge.utils.math3d import any_perpendicular, normalize, rotate_about


@GENERATORS.register("grow")
class GrowthGenerator(TreeGenerator):
    name = "grow"
    label = "Iterative Growth (self-organizing)"
    description = (
        "Grows the tree year by year: buds compete for light/space, branch, "
        "and shed — emergent ramification, natural crown, self-pruned bole."
    )

    @classmethod
    def extra_specs(cls) -> list[ParamSpec]:
        return [
            ParamSpec("iterations", "int", 24, 2, 120,
                      description="Growth steps (≈ seasons); more = larger, more ramified",
                      category="Growth"),
            ParamSpec("markers", "int", 1500, 50, 20000,
                      description="Light/space markers filling the crown envelope",
                      category="Growth"),
            ParamSpec("internode", "float", 0.35, 0.02, 3.0,
                      description="Length grown per bud per step (m)", category="Growth"),
            ParamSpec("perception_radius", "float", 2.2, 0.1, 20.0,
                      description="How far a bud senses markers (m)", category="Growth"),
            ParamSpec("perception_angle", "float", 75.0, 20.0, 170.0,
                      description="Half-angle of a bud's sensing cone (deg)", category="Growth"),
            ParamSpec("kill_distance", "float", 0.55, 0.05, 10.0,
                      description="Markers within this of any node are consumed (m)",
                      category="Growth"),
            ParamSpec("branch_chance", "float", 0.28, 0.0, 1.0,
                      description="Chance a grown node spawns a lateral bud", category="Growth"),
            ParamSpec("apical_control", "float", 0.6, 0.0, 1.0,
                      description="Leader dominance: main axis grows straighter/further than laterals",
                      category="Growth"),
            ParamSpec("tropism", "float", 0.25, -1.0, 1.0,
                      description="Upward light bias on growth (phototropism)", category="Growth"),
            ParamSpec("shed_after", "int", 6, 1, 40,
                      description="Steps a bud may go without space before it dies", category="Growth"),
            ParamSpec("self_prune", "float", 0.6, 0.0, 1.0,
                      description="Strength of lower/interior branch shedding (clears the bole)",
                      category="Growth"),
            ParamSpec("crown_width", "float", 6.0, 0.5, 60.0,
                      description="Crown envelope width (m)", category="Crown"),
            ParamSpec("crown_height", "float", 7.0, 0.5, 80.0,
                      description="Crown envelope height (m)", category="Crown"),
            ParamSpec("crown_base", "float", 0.35, 0.0, 0.9,
                      description="Fraction of height below the crown (clear stem)", category="Crown"),
            ParamSpec("crown_shape", "str", "ellipsoid",
                      choices=("ellipsoid", "cone", "cylinder", "spherical"),
                      description="Crown envelope shape", category="Crown"),
            ParamSpec("pipe_exponent", "float", 2.3, 1.8, 3.0,
                      description="Pipe-model exponent for radius/biomass", category="Trunk"),
        ]

    # ------------------------------------------------------------------ envelope
    @staticmethod
    def _sample_markers(p, rng: RandomSource) -> np.ndarray:
        n = int(p["markers"])
        h = float(p["height"])
        base = float(p["crown_base"]) * h
        cw = float(p["crown_width"]) * 0.5
        ch = float(p["crown_height"])
        top = base + ch
        shape = str(p["crown_shape"])
        pts = []
        # rejection-sample inside the envelope
        while len(pts) < n:
            batch = rng.uniform(-1.0, 1.0, (n, 3))
            y01 = rng.random(n)  # 0 base .. 1 top of crown
            for q, yy in zip(batch, y01):
                rx, rz = q[0], q[2]
                if shape == "cone":
                    rmax = 1.0 - yy
                elif shape == "cylinder":
                    rmax = 1.0
                elif shape == "spherical":
                    rmax = np.sin(np.pi * yy) ** 0.5
                else:  # ellipsoid
                    rmax = np.sqrt(max(0.0, 1.0 - (2 * yy - 1) ** 2))
                if rx * rx + rz * rz <= rmax * rmax:
                    pts.append([rx * cw, base + yy * ch, rz * cw])
                    if len(pts) >= n:
                        break
        return np.array(pts)

    # ------------------------------------------------------------------ growth
    def build_skeleton(self, ctx: GeneratorContext) -> TreeSkeleton:
        p = ctx.params
        rng = ctx.rng.fork("skeleton")
        skeleton = TreeSkeleton()

        markers = self._sample_markers(p, rng)
        alive = np.ones(len(markers), dtype=bool)

        internode = float(p["internode"])
        radius_r = float(p["perception_radius"])
        cos_cone = np.cos(np.radians(float(p["perception_angle"])))
        kill = max(float(p["kill_distance"]), internode * 0.6)
        branch_chance = float(p["branch_chance"])
        apical = float(p["apical_control"])
        tropism = float(p["tropism"])
        shed_after = int(p["shed_after"])
        base_radius = float(p["base_radius"])
        crown_base_y = float(p["crown_base"]) * float(p["height"])
        gnarl = float(p["gnarliness"]) * float(p["randomness"])

        # seed: a short stem rising to the crown base
        node = skeleton.add_node(np.zeros(3), base_radius, 0)
        y = 0.0
        while y < crown_base_y - internode:
            y += internode
            node = skeleton.add_node(np.array([0.0, y, 0.0]), base_radius, 0, node)

        # buds: (node_index, direction, order, starving_steps, is_leader)
        buds = [{"node": node, "dir": np.array([0.0, 1.0, 0.0]),
                 "order": 0, "starve": 0, "leader": True}]
        node_pos = [n.position.copy() for n in skeleton.nodes]

        iterations = int(p["iterations"])
        for step in range(iterations):
            ctx.report("growing", step / max(1, iterations) * 0.85)
            if not alive.any() or not buds:
                break

            bud_pos = np.array([node_pos[b["node"]] for b in buds])
            bud_dir = np.array([b["dir"] for b in buds])
            live_idx = np.flatnonzero(alive)
            live = markers[live_idx]

            # marker → bud association within the perception cone
            deltas = live[:, None, :] - bud_pos[None, :, :]      # (M, B, 3)
            dist = np.linalg.norm(deltas, axis=2)
            dist_safe = np.where(dist < 1e-9, 1e-9, dist)
            dirs = deltas / dist_safe[:, :, None]
            cosang = np.einsum("mbi,bi->mb", dirs, bud_dir)
            ok = (dist < radius_r) & (cosang > cos_cone)
            # each marker picks its single nearest eligible bud
            masked = np.where(ok, dist, np.inf)
            nearest = masked.argmin(axis=1)
            has = np.isfinite(masked[np.arange(len(live)), nearest])

            new_buds = []
            grew = np.zeros(len(buds), dtype=bool)
            cos_fwd = np.cos(np.radians(28.0))  # "roughly ahead" cone
            for bi, bud in enumerate(buds):
                sel = has & (nearest == bi)
                if not sel.any():
                    bud["starve"] += 1
                    if bud["starve"] < shed_after:
                        new_buds.append(bud)  # dormant, may resume
                    continue
                mdirs = dirs[sel, bi]                       # unit dirs to markers
                fwd_cos = mdirs @ bud["dir"]
                forward = fwd_cos > cos_fwd

                # LEADER extends nearly straight: momentum dominates, only a
                # slight bias toward space that lies ahead → stiff woody segment
                pull_fwd = normalize(mdirs[forward].sum(axis=0)) if forward.any() else bud["dir"]
                grow_dir = normalize(
                    bud["dir"] * (1.3 + 0.8 * apical)
                    + pull_fwd * 0.35
                    + np.array([0.0, tropism * 0.4, 0.0])
                    + (rng.normal(0, gnarl * 0.06, 3) if gnarl > 0 else 0.0)
                )
                step_len = internode * (1.0 + 0.4 * apical if bud["leader"] else 1.0)
                new_pos = node_pos[bud["node"]] + grow_dir * step_len
                new_idx = skeleton.add_node(new_pos, base_radius * 0.1,
                                            bud["order"], bud["node"])
                node_pos.append(new_pos)
                bud.update(node=new_idx, dir=grow_dir, starve=0)
                new_buds.append(bud)
                grew[bi] = True

                # BRANCH toward off-axis space: a fork at the node, not a curve.
                # This is what makes the branching angular and tree-like.
                lateral = ~forward
                if lateral.any() and rng.random() < branch_chance:
                    lat_pull = normalize(mdirs[lateral].sum(axis=0))
                    lat = normalize(lat_pull * 0.7 + grow_dir * 0.4
                                    + np.array([0.0, tropism * 0.3, 0.0]))
                    new_buds.append({"node": new_idx, "dir": lat,
                                     "order": bud["order"] + 1, "starve": 0,
                                     "leader": False})

            # consume markers near any freshly grown node
            if grew.any():
                grown_pos = bud_pos[grew]
                d2 = np.linalg.norm(live[:, None, :] - grown_pos[None, :, :], axis=2)
                consumed = (d2 < kill).any(axis=1)
                alive[live_idx[consumed]] = False

            buds = new_buds

        ctx.report("shaping", 0.9)
        self._self_prune(skeleton, float(p["self_prune"]), crown_base_y)
        self._pipe_radii(skeleton, base_radius, float(p["pipe_exponent"]),
                         float(p["taper"]))
        ctx.report("skeleton", 1.0)
        return skeleton

    # ------------------------------------------------------------------ shedding
    @staticmethod
    def _self_prune(skeleton: TreeSkeleton, strength: float, crown_base_y: float) -> None:
        """Remove shaded lower/interior branches → a clear bole (self-pruning)."""
        if strength <= 0 or len(skeleton) == 0:
            return
        children = skeleton.children_map()
        # tip count per subtree = proxy for how much light a branch captures
        tips = np.zeros(len(skeleton.nodes), dtype=np.int64)
        for i in range(len(skeleton.nodes) - 1, -1, -1):
            kids = children[i]
            tips[i] = 1 if not kids else sum(tips[k] for k in kids)

        keep = np.ones(len(skeleton.nodes), dtype=bool)
        min_tips = 1 + int(strength * 6)
        for node in skeleton.nodes:
            if node.level == 0:
                continue
            # branch springs from a level-0/low node below the crown, and
            # carries little foliage → shed it (and its subtree)
            parent = skeleton.nodes[node.parent]
            starts_low = node.position[1] < crown_base_y * (0.6 + 0.6 * strength)
            weak = tips[node.index] < min_tips
            if node.parent >= 0 and parent.level < node.level and (starts_low or weak):
                # mark subtree for removal
                stack = [node.index]
                while stack:
                    cur = stack.pop()
                    keep[cur] = False
                    stack.extend(children[cur])

        if keep.all():
            return
        # rebuild skeleton keeping only surviving nodes (preserve order)
        remap: dict[int, int] = {}
        new = TreeSkeleton()
        for n in skeleton.nodes:
            if not keep[n.index]:
                continue
            parent = remap.get(n.parent, -1) if n.parent >= 0 else -1
            remap[n.index] = new.add_node(n.position, n.radius, n.level, parent)
        skeleton.nodes = new.nodes
        skeleton._children = None

    # ------------------------------------------------------------------ radii
    @staticmethod
    def _pipe_radii(skeleton: TreeSkeleton, base_radius: float,
                    exponent: float, taper: float) -> None:
        from treeforge.analysis.pipe_model import apply_pipe_model

        # normalize the root radius first, then apply pipe model
        if skeleton.roots():
            skeleton.nodes[skeleton.roots()[0]].radius = base_radius
        apply_pipe_model(skeleton, exponent=exponent,
                         tip_fraction=0.02 + 0.03 * (1 - taper))
