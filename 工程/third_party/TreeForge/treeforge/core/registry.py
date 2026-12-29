"""Generic plugin registry.

Every extensible subsystem (generators, exporters) registers into a
:class:`Registry`. Third-party code extends TreeForge by importing the
relevant registry and calling :meth:`Registry.register` — no core code needs
modification.
"""

from __future__ import annotations

from typing import Callable, Generic, Iterator, TypeVar

T = TypeVar("T")


class Registry(Generic[T]):
    """Name → object registry with decorator support."""

    def __init__(self, kind: str) -> None:
        self.kind = kind
        self._items: dict[str, T] = {}

    def register(self, name: str, obj: T | None = None) -> Callable[[T], T] | T:
        """Register *obj* under *name*. Usable directly or as a decorator."""
        key = name.strip().lower()

        def _add(item: T) -> T:
            if key in self._items:
                raise KeyError(f"{self.kind} '{key}' is already registered")
            self._items[key] = item
            return item

        if obj is None:
            return _add
        return _add(obj)

    def unregister(self, name: str) -> None:
        self._items.pop(name.strip().lower(), None)

    def get(self, name: str) -> T:
        key = name.strip().lower()
        try:
            return self._items[key]
        except KeyError:
            available = ", ".join(sorted(self._items)) or "<none>"
            raise KeyError(
                f"Unknown {self.kind} '{name}'. Available: {available}"
            ) from None

    def __contains__(self, name: str) -> bool:
        return name.strip().lower() in self._items

    def names(self) -> list[str]:
        return sorted(self._items)

    def items(self) -> Iterator[tuple[str, T]]:
        return iter(sorted(self._items.items()))

    def __len__(self) -> int:
        return len(self._items)
