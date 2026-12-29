"""Procedural generation algorithms.

All generators conform to :class:`treeforge.core.interfaces.TreeGenerator`
and self-register in :data:`GENERATORS`. Add a new algorithm by decorating
your class with ``@GENERATORS.register("name")`` — no core changes needed.
"""

from treeforge.core.interfaces import TreeGenerator
from treeforge.core.registry import Registry

GENERATORS: Registry[type[TreeGenerator]] = Registry("generator")

# Built-in algorithms register on import.
from treeforge.generators import (  # noqa: E402,F401
    bamboo,
    grow,
    lsystem,
    palm,
    parametric,
    recursive,
    space_colonization,
)

__all__ = ["GENERATORS", "TreeGenerator"]
