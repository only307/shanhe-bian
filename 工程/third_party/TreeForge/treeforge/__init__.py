"""TreeForge — modular procedural 3D tree modeling framework.

Public API::

    from treeforge import TreeEngine

    engine = TreeEngine()
    model = engine.generate(preset="oak", seed=42)
    model.export("oak.glb")
"""

from treeforge.core.engine import TreeEngine
from treeforge.core.errors import (
    ExportError,
    GenerationCancelled,
    PresetError,
    TreeForgeError,
    ValidationError,
)
from treeforge.core.interfaces import CancelToken, TreeGenerator
from treeforge.core.model import TreeModel
from treeforge.core.parameters import ParameterSpace, ParamSpec

__version__ = "0.1.0"

__all__ = [
    "TreeEngine",
    "TreeModel",
    "TreeGenerator",
    "CancelToken",
    "ParameterSpace",
    "ParamSpec",
    "TreeForgeError",
    "ValidationError",
    "PresetError",
    "ExportError",
    "GenerationCancelled",
    "__version__",
]
