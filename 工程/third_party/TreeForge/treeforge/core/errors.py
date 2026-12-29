"""Exception hierarchy for TreeForge."""

from __future__ import annotations


class TreeForgeError(Exception):
    """Base class for all TreeForge errors."""


class ValidationError(TreeForgeError):
    """A parameter value or preset failed validation."""


class PresetError(TreeForgeError):
    """A preset could not be found, parsed, or saved."""


class ExportError(TreeForgeError):
    """A model could not be exported."""


class GenerationCancelled(TreeForgeError):
    """Generation was cancelled via a :class:`CancelToken`."""
