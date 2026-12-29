"""Hierarchical tree skeleton — the graph representation all generators emit.

The skeleton is the single source of truth. Mesh, statistics, and metadata
views are derived from it, keeping the data views synchronized by
construction.
"""

from __future__ import annotations

from dataclasses import dataclass
from typing import Any, Iterator

import numpy as np


@dataclass(slots=True)
class SkeletonNode:
    index: int
    parent: int  # -1 for root
    position: np.ndarray  # (3,) float64
    radius: float
    level: int  # branching depth (0 = trunk)


class TreeSkeleton:
    """Node-linked skeleton graph with chain extraction for meshing."""

    def __init__(self) -> None:
        self.nodes: list[SkeletonNode] = []
        self._children: dict[int, list[int]] | None = None

    # -- construction ------------------------------------------------------
    def add_node(
        self,
        position: np.ndarray | tuple[float, float, float],
        radius: float,
        level: int = 0,
        parent: int = -1,
    ) -> int:
        if parent >= len(self.nodes):
            raise IndexError(f"parent {parent} does not exist")
        index = len(self.nodes)
        self.nodes.append(
            SkeletonNode(
                index=index,
                parent=parent,
                position=np.asarray(position, dtype=np.float64).copy(),
                radius=float(radius),
                level=int(level),
            )
        )
        self._children = None
        return index

    # -- topology ----------------------------------------------------------
    def children_map(self) -> dict[int, list[int]]:
        if self._children is None:
            mapping: dict[int, list[int]] = {i: [] for i in range(len(self.nodes))}
            for node in self.nodes:
                if node.parent >= 0:
                    mapping[node.parent].append(node.index)
            self._children = mapping
        return self._children

    def roots(self) -> list[int]:
        return [n.index for n in self.nodes if n.parent < 0]

    def leaf_nodes(self) -> list[int]:
        children = self.children_map()
        return [i for i, kids in children.items() if not kids]

    def chains(self) -> list[list[int]]:
        """Split the graph into polyline chains for tube meshing.

        At each junction the first child continues the current chain; every
        other child starts a new chain anchored at the junction node, so
        child tubes visually merge into their parent.
        """
        children = self.children_map()
        result: list[list[int]] = []
        # stack of (start_node, prefix_node or None)
        stack: list[tuple[int, int | None]] = [(r, None) for r in reversed(self.roots())]
        while stack:
            start, prefix = stack.pop()
            chain: list[int] = [prefix] if prefix is not None else []
            current = start
            while True:
                chain.append(current)
                kids = children[current]
                if not kids:
                    break
                for extra in reversed(kids[1:]):
                    stack.append((extra, current))
                current = kids[0]
            if len(chain) >= 2:
                result.append(chain)
        return result

    # -- derived views -----------------------------------------------------
    def __len__(self) -> int:
        return len(self.nodes)

    def __iter__(self) -> Iterator[SkeletonNode]:
        return iter(self.nodes)

    def positions(self) -> np.ndarray:
        if not self.nodes:
            return np.zeros((0, 3))
        return np.stack([n.position for n in self.nodes])

    def bounding_box(self) -> tuple[np.ndarray, np.ndarray]:
        pos = self.positions()
        if len(pos) == 0:
            return np.zeros(3), np.zeros(3)
        return pos.min(axis=0), pos.max(axis=0)

    def max_level(self) -> int:
        return max((n.level for n in self.nodes), default=0)

    def total_length(self) -> float:
        total = 0.0
        for node in self.nodes:
            if node.parent >= 0:
                total += float(
                    np.linalg.norm(node.position - self.nodes[node.parent].position)
                )
        return total

    def stats(self) -> dict[str, Any]:
        lo, hi = self.bounding_box()
        return {
            "node_count": len(self.nodes),
            "branch_count": len(self.chains()),
            "max_level": self.max_level(),
            "total_length": round(self.total_length(), 4),
            "height": round(float(hi[1] - lo[1]), 4),
            "spread": round(float(max(hi[0] - lo[0], hi[2] - lo[2])), 4),
        }

    def to_dict(self) -> dict[str, Any]:
        """JSON-serializable full skeleton (metadata export / project files)."""
        return {
            "nodes": [
                {
                    "index": n.index,
                    "parent": n.parent,
                    "position": [round(float(c), 6) for c in n.position],
                    "radius": round(float(n.radius), 6),
                    "level": n.level,
                }
                for n in self.nodes
            ],
            "stats": self.stats(),
        }

    @classmethod
    def from_dict(cls, data: dict[str, Any]) -> "TreeSkeleton":
        skeleton = cls()
        for entry in data["nodes"]:
            skeleton.add_node(
                entry["position"], entry["radius"], entry["level"], entry["parent"]
            )
        return skeleton
