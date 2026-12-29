"""Core abstractions: generator interface, progress reporting, cancellation."""

from __future__ import annotations

import threading
from abc import ABC, abstractmethod
from dataclasses import dataclass, field
from typing import Any, Callable

from treeforge.core.errors import GenerationCancelled
from treeforge.core.parameters import ParameterSpace, ParamSpec, common_specs
from treeforge.core.rng import RandomSource
from treeforge.geometry.skeleton import TreeSkeleton

ProgressFn = Callable[[str, float], None]


class CancelToken:
    """Thread-safe cooperative cancellation flag."""

    def __init__(self) -> None:
        self._event = threading.Event()

    def cancel(self) -> None:
        self._event.set()

    @property
    def cancelled(self) -> bool:
        return self._event.is_set()

    def check(self) -> None:
        """Raise :class:`GenerationCancelled` if cancellation was requested."""
        if self._event.is_set():
            raise GenerationCancelled("generation cancelled")


@dataclass
class GeneratorContext:
    """Everything a generator needs for one generation run."""

    params: dict[str, Any]
    rng: RandomSource
    progress: ProgressFn | None = None
    cancel: CancelToken = field(default_factory=CancelToken)

    def report(self, stage: str, fraction: float) -> None:
        self.cancel.check()
        if self.progress is not None:
            self.progress(stage, max(0.0, min(1.0, fraction)))


class TreeGenerator(ABC):
    """Interface every procedural algorithm implements.

    Subclasses register themselves::

        from treeforge.generators import GENERATORS

        @GENERATORS.register("mygen")
        class MyGenerator(TreeGenerator):
            name = "mygen"
            ...

    New algorithms require zero changes to core code.
    """

    #: unique registry name
    name: str = ""
    #: human-readable label for GUI/CLI listings
    label: str = ""
    #: one-line description
    description: str = ""

    @classmethod
    def extra_specs(cls) -> list[ParamSpec]:
        """Algorithm-specific parameters appended to the common set."""
        return []

    @classmethod
    def parameter_space(cls) -> ParameterSpace:
        return ParameterSpace(common_specs()).extend(cls.extra_specs())

    @abstractmethod
    def build_skeleton(self, ctx: GeneratorContext) -> TreeSkeleton:
        """Produce the branch skeleton. Must be deterministic w.r.t. ctx.rng."""
        raise NotImplementedError
