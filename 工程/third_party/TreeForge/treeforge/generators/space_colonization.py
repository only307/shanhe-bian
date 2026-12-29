"""Space colonization (attraction-point) generator.

Runciman/Palubicki-style: attraction points fill a crown envelope; growth
nodes extend toward the mean direction of nearby points; points are consumed
when a node comes close. Produces naturally irregular, competition-shaped
crowns. Branch radii follow the pipe model (child radii aggregate up).
"""

from __future__ import annotations

import numpy as np

from treeforge.core.interfaces import GeneratorContext, TreeGenerator
from treeforge.core.parameters import ParamSpec
from treeforge.generators import GENERATORS
from treeforge.geometry.skeleton import TreeSkeleton
from treeforge.utils.math3d import normalize


@GENERATORS.register("space_colonization")
class SpaceColonizationGenerator(TreeGenerator):
    name = "space_colonization"
    label = "Space Colonization"
    description = "Attraction-point crown growth producing natural irregular branching."

    @classmethod
    def extra_specs(cls) -> list[ParamSpec]:
        return [
            ParamSpec("attraction_points", "int", 400, 20, 20000,
                      description="Number of crown attraction points", category="Space Colonization"),
            ParamSpec("influence_radius", "float", 2.5, 0.1, 50.0,
                      description="Distance within which points attract nodes (m)", category="Space Colonization"),
            ParamSpec("kill_distance", "float", 0.6, 0.05, 20.0,
                      description="Distance at which points are consumed (m)", category="Space Colonization"),
            ParamSpec("step_size", "float", 0.35, 0.01, 5.0,
                      description="Growth step length per iteration (m)", category="Space Colonization"),
            ParamSpec("crown_width", "float", 5.0, 0.2, 100.0,
                      description="Crown ellipsoid width (m)", category="Crown"),
            ParamSpec("crown_height", "float", 5.0, 0.2, 100.0,
                      description="Crown ellipsoid height (m)", category="Crown"),
            ParamSpec("crown_offset", "float", 0.45, 0.0, 1.0,
                      description="Crown center height as fraction of tree height", category="Crown"),
            ParamSpec("max_iterations", "int", 200, 10, 2000,
                      description="Growth iteration cap", category="Space Colonization"),
            ParamSpec("pipe_exponent", "float", 2.3, 1.5, 3.0,
                      description="Pipe-model exponent for radius aggregation", category="Trunk"),
        ]

    def build_skeleton(self, ctx: GeneratorContext) -> TreeSkeleton:
        p = ctx.params
        rng = ctx.rng.fork("skeleton")

        height = float(p["height"])
        crown_center = np.array([0.0, height * (float(p["crown_offset"]) + 0.55), 0.0])
        crown_half = np.array(
            [float(p["crown_width"]) / 2.0, float(p["crown_height"]) / 2.0,
             float(p["crown_width"]) / 2.0]
        )

        # attraction points inside crown ellipsoid (rejection sampling, seeded)
        n_points = int(p["attraction_points"])
        points: list[np.ndarray] = []
        while len(points) < n_points:
            batch = rng.uniform(-1.0, 1.0, (n_points * 2, 3))
            inside = (batch**2).sum(axis=1) <= 1.0
            for q in batch[inside]:
                points.append(crown_center + q * crown_half)
                if len(points) >= n_points:
                    break
        attractors = np.stack(points)
        alive = np.ones(len(attractors), dtype=bool)

        skeleton = TreeSkeleton()
        base_radius = float(p["base_radius"])
        step = float(p["step_size"])
        influence = float(p["influence_radius"])
        kill = max(float(p["kill_distance"]), step * 0.5)
        gnarl = float(p["gnarliness"]) * float(p["randomness"])

        # seed trunk column up to the crown
        node = skeleton.add_node(np.zeros(3), base_radius, 0)
        trunk_top = crown_center[1] - crown_half[1] * 0.7
        y = 0.0
        while y + step < trunk_top:
            y += step
            node = skeleton.add_node(np.array([0.0, y, 0.0]), base_radius, 0, node)

        max_iter = int(p["max_iterations"])
        # growing arrays over ALL skeleton nodes — classic space colonization
        # attracts against every existing node, so branches can split anywhere
        node_positions = skeleton.positions()
        child_counts = np.zeros(len(skeleton.nodes), dtype=np.int32)
        for n in skeleton.nodes:
            if n.parent >= 0:
                child_counts[n.parent] += 1

        for iteration in range(max_iter):
            ctx.report("colonizing", 0.05 + 0.75 * iteration / max_iter)
            if not alive.any():
                break

            live_idx = np.flatnonzero(alive)
            live_points = attractors[live_idx]

            # nearest skeleton node per live attractor
            deltas = live_points[:, None, :] - node_positions[None, :, :]
            dists = np.linalg.norm(deltas, axis=2)
            nearest = dists.argmin(axis=1)
            nearest_dist = dists[np.arange(len(live_points)), nearest]

            # consume close points
            consumed = nearest_dist < kill
            if consumed.any():
                alive[live_idx[consumed]] = False

            influencing = (~consumed) & (nearest_dist < influence)
            if not influencing.any():
                if consumed.any():
                    continue
                break  # stalled: remaining points unreachable

            grown = False
            for parent_id in np.unique(nearest[influencing]):
                mask = influencing & (nearest == parent_id)
                vecs = deltas[mask, parent_id]
                norms = np.linalg.norm(vecs, axis=1, keepdims=True)
                norms[norms < 1e-12] = 1.0
                direction = normalize((vecs / norms).sum(axis=0))
                if gnarl > 0.0:
                    direction = normalize(direction + rng.normal(0.0, gnarl * 0.2, 3))
                new_pos = node_positions[parent_id] + direction * step
                # skip degenerate duplicates (attractor ping-pong)
                if np.linalg.norm(new_pos - node_positions[parent_id]) < step * 0.25:
                    continue
                parent_level = skeleton.nodes[parent_id].level
                level = min(parent_level + (1 if child_counts[parent_id] > 0 else 0), 8)
                child = skeleton.add_node(new_pos, base_radius * 0.1, level, int(parent_id))
                child_counts = np.append(child_counts, 0)
                child_counts[parent_id] += 1
                node_positions = np.vstack([node_positions, new_pos[None, :]])
                grown = True
            if not grown and not consumed.any():
                break

        self._apply_pipe_model(skeleton, base_radius, float(p["pipe_exponent"]),
                               float(p["taper"]))
        ctx.report("skeleton", 1.0)
        return skeleton

    @staticmethod
    def _apply_pipe_model(
        skeleton: TreeSkeleton, base_radius: float, exponent: float, taper: float
    ) -> None:
        """Set radii so parent^n = sum(child^n), normalized to base_radius."""
        children = skeleton.children_map()
        tip_radius = base_radius * 0.04 * (1.0 + (1.0 - taper))
        radii = np.zeros(len(skeleton.nodes))

        # process nodes children-first (indices are topologically ordered by
        # construction: parents are always created before children)
        for index in range(len(skeleton.nodes) - 1, -1, -1):
            kids = children[index]
            if not kids:
                radii[index] = tip_radius
            else:
                radii[index] = (sum(radii[k] ** exponent for k in kids)) ** (1.0 / exponent)

        # normalize so the root has base_radius
        root = skeleton.roots()[0]
        scale = base_radius / max(radii[root], 1e-9)
        radii = radii * scale

        # Enforce a strict taper root→tips so a lateral branch is always clearly
        # thinner than the limb it springs from. Without this the pipe model can
        # leave a short side branch nearly as thick as the trunk — a fat bark
        # "blob" in the crown. Parents are created before children, so ascending
        # index order is a valid top-down traversal.
        for node in skeleton.nodes:
            if node.parent < 0:
                continue
            parent_r = radii[node.parent]
            kids = children[node.parent]
            # the thickest child continues the limb; the rest are laterals
            is_main = node.index == max(kids, key=lambda k: radii[k])
            cap = parent_r * (0.9 if is_main else 0.55)
            radii[node.index] = min(radii[node.index], cap)

        for node in skeleton.nodes:
            node.radius = float(max(radii[node.index], base_radius * 0.02))
