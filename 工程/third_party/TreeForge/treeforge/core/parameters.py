"""Parameter specification and validation.

Generators declare their controllable parameters as :class:`ParamSpec`
entries collected in a :class:`ParameterSpace`. The space validates raw
dictionaries (from presets, CLI ``--set`` flags, or GUI widgets), fills
defaults, coerces types, and clamps to bounds. Canonical hashing of a
validated parameter dict is the cache key for generated models.
"""

from __future__ import annotations

import hashlib
import json
from dataclasses import dataclass, field
from typing import Any

from treeforge.core.errors import ValidationError

_TYPES = {"float", "int", "bool", "str", "dict", "list"}


@dataclass(frozen=True)
class ParamSpec:
    """Declaration of a single controllable parameter."""

    name: str
    type: str = "float"
    default: Any = 0.0
    minimum: float | None = None
    maximum: float | None = None
    step: float | None = None
    choices: tuple[str, ...] | None = None
    description: str = ""
    category: str = "General"

    def __post_init__(self) -> None:
        if self.type not in _TYPES:
            raise ValueError(f"ParamSpec '{self.name}': unknown type '{self.type}'")

    def coerce(self, value: Any) -> Any:
        """Coerce *value* to this spec's type and clamp to bounds."""
        try:
            if self.type == "float":
                value = float(value)
            elif self.type == "int":
                value = int(round(float(value)))
            elif self.type == "bool":
                if isinstance(value, str):
                    value = value.strip().lower() in ("1", "true", "yes", "on")
                else:
                    value = bool(value)
            elif self.type == "str":
                value = str(value)
            elif self.type == "dict":
                if not isinstance(value, dict):
                    raise TypeError("expected mapping")
            elif self.type == "list":
                if isinstance(value, tuple):
                    value = list(value)
                if not isinstance(value, list):
                    raise TypeError("expected list")
        except (TypeError, ValueError) as exc:
            raise ValidationError(
                f"Parameter '{self.name}': cannot coerce {value!r} to {self.type}"
            ) from exc

        if self.type in ("float", "int"):
            if self.minimum is not None and value < self.minimum:
                value = type(value)(self.minimum)
            if self.maximum is not None and value > self.maximum:
                value = type(value)(self.maximum)
        if self.choices is not None and value not in self.choices:
            raise ValidationError(
                f"Parameter '{self.name}': {value!r} not in {self.choices}"
            )
        return value


class ParameterSpace:
    """Ordered collection of :class:`ParamSpec` with validation utilities."""

    def __init__(self, specs: list[ParamSpec] | None = None) -> None:
        self._specs: dict[str, ParamSpec] = {}
        for spec in specs or []:
            self.add(spec)

    def add(self, spec: ParamSpec) -> None:
        self._specs[spec.name] = spec

    def extend(self, specs: list[ParamSpec]) -> "ParameterSpace":
        for spec in specs:
            self.add(spec)
        return self

    def copy(self) -> "ParameterSpace":
        return ParameterSpace(list(self._specs.values()))

    def __contains__(self, name: str) -> bool:
        return name in self._specs

    def __iter__(self):
        return iter(self._specs.values())

    def __len__(self) -> int:
        return len(self._specs)

    def get(self, name: str) -> ParamSpec:
        try:
            return self._specs[name]
        except KeyError:
            raise KeyError(f"Unknown parameter '{name}'") from None

    def names(self) -> list[str]:
        return list(self._specs)

    def defaults(self) -> dict[str, Any]:
        return {s.name: s.default for s in self._specs.values()}

    def validate(self, params: dict[str, Any], strict: bool = True) -> dict[str, Any]:
        """Return a complete, coerced, clamped parameter dict.

        Unknown keys raise :class:`ValidationError` when *strict*, otherwise
        they are silently dropped.
        """
        result = self.defaults()
        for key, value in (params or {}).items():
            spec = self._specs.get(key)
            if spec is None:
                if strict:
                    raise ValidationError(
                        f"Unknown parameter '{key}'. Known: {', '.join(self._specs)}"
                    )
                continue
            result[key] = spec.coerce(value)
        return result

    @staticmethod
    def canonical(params: dict[str, Any]) -> str:
        """Deterministic JSON serialization used for hashing/caching."""
        return json.dumps(params, sort_keys=True, separators=(",", ":"), default=str)

    @staticmethod
    def digest(params: dict[str, Any], *extra: Any) -> str:
        payload = ParameterSpace.canonical(params) + "|" + "|".join(map(str, extra))
        return hashlib.sha256(payload.encode()).hexdigest()


def common_specs() -> list[ParamSpec]:
    """Parameters shared by every tree generator."""
    return [
        ParamSpec("height", "float", 8.0, 0.1, 200.0, description="Total tree height (m)", category="Trunk"),
        ParamSpec("base_radius", "float", 0.25, 0.005, 10.0, description="Trunk radius at ground (m)", category="Trunk"),
        ParamSpec("taper", "float", 0.85, 0.0, 1.0, description="Radius reduction toward tips (0=cylinder, 1=needle)", category="Trunk"),
        ParamSpec("flare", "float", 0.15, 0.0, 2.0, description="Buttressed root flare strength at trunk base", category="Trunk"),
        ParamSpec("trunk_sweep", "float", 0.3, 0.0, 2.0, description="Gentle trunk lean/sweep (0=plumb pole, higher=more character)", category="Trunk"),
        ParamSpec("branch_collar", "float", 0.15, 0.0, 1.0, description="Swelling at branch junctions (collar) — realism + QSM fidelity", category="Trunk"),
        ParamSpec("levels", "int", 3, 0, 8, description="Branching recursion depth", category="Branching"),
        ParamSpec("branches", "int", 4, 0, 30, description="Child branches per parent branch", category="Branching"),
        ParamSpec("branch_angle", "float", 40.0, 0.0, 120.0, description="Split angle from parent axis (deg)", category="Branching"),
        ParamSpec("angle_variation", "float", 10.0, 0.0, 90.0, description="Random split-angle jitter (deg)", category="Branching"),
        ParamSpec("length_ratio", "float", 0.62, 0.05, 0.95, description="Child length / parent length", category="Branching"),
        ParamSpec("radius_ratio", "float", 0.6, 0.05, 0.95, description="Child radius / parent radius", category="Branching"),
        ParamSpec("split_variation", "float", 0.6, 0.0, 1.0, description="How much branch split heights scatter (0=regular, 1=any height)", category="Branching"),
        ParamSpec("branch_count_variation", "float", 0.3, 0.0, 1.0, description="Random variation in child branch count per parent", category="Branching"),
        ParamSpec("fork", "float", 0.0, 0.0, 1.0, description="Forking: split into equal leaders (dichotomous) vs one axis + side branches", category="Branching"),
        ParamSpec("apical_dominance", "float", 0.5, 0.0, 1.0, description="Leader vigour: laterals near the tip stay short (0=lollipop, 1=conical)", category="Branching"),
        ParamSpec("branch_decay", "float", 0.7, 0.3, 1.0, description="Child-count reduction per branch order (lower=fewer deep branches, faster)", category="Branching"),
        ParamSpec("curve_variation", "float", 0.4, 0.0, 1.5, description="Random per-branch curvature + S-bends (0=uniform arcs, higher=wander)", category="Shape"),
        ParamSpec("twig_upturn", "float", 0.35, 0.0, 1.5, description="Upward curl of shoot tips (negative gravitropism)", category="Shape"),
        ParamSpec("gravity", "float", 0.0, 0.0, 1.0, description="Downward branch droop (0=off, natural upward growth)", category="Shape"),
        ParamSpec("habit", "str", "normal",
                  choices=("normal", "weeping", "fastigiate", "layered"),
                  description="Growth habit: normal, weeping (willow), fastigiate (columnar/poplar), layered (spruce tiers)",
                  category="Shape"),
        ParamSpec("curvature", "float", 8.0, -90.0, 90.0, description="Bend per segment (deg)", category="Shape"),
        ParamSpec("twist", "float", 25.0, -360.0, 360.0, description="Phyllotactic twist between siblings (deg)", category="Shape"),
        ParamSpec("gnarliness", "float", 0.15, 0.0, 2.0, description="Random directional wobble strength", category="Shape"),
        ParamSpec("segments", "int", 8, 1, 256, description="Curve segments per branch", category="Resolution"),
        ParamSpec("radial_segments", "int", 8, 3, 64, description="Vertices around each branch ring", category="Resolution"),
        ParamSpec("foliage_enabled", "bool", True, description="Generate leaf geometry", category="Foliage"),
        ParamSpec("foliage_density", "float", 2.8, 0.0, 8.0, description="Leaf count multiplier", category="Foliage"),
        ParamSpec("leaves_per_node", "int", 5, 1, 20, description="Leaves grown at each branch node", category="Foliage"),
        ParamSpec("leaf_size", "float", 0.22, 0.01, 2.0, description="Leaf length (m)", category="Foliage"),
        ParamSpec("leaf_shape", "str", "ovate",
                  choices=("elliptic", "ovate", "ovate_serrate", "lanceolate",
                           "cordate", "oak", "palmate", "needle", "leaflet"),
                  description="Botanical leaf silhouette", category="Foliage"),
        ParamSpec("leaf_arrangement", "str", "scatter",
                  choices=("scatter", "pinnate"),
                  description="Leaf placement: scatter (broadleaf) or pinnate (palm/fern fronds)",
                  category="Foliage"),
        ParamSpec("leaflet_angle", "float", 55.0, 0.0, 90.0,
                  description="Pinnate leaflet angle from the rachis (deg)", category="Foliage"),
        ParamSpec("leaf_width", "float", 1.0, 0.2, 3.0, description="Leaf width multiplier", category="Foliage"),
        ParamSpec("leaf_droop", "float", 25.0, -80.0, 80.0, description="Leaf hang angle below branch (deg)", category="Foliage"),
        ParamSpec("leaf_curl", "float", 0.12, -0.5, 0.5, description="Lengthwise leaf cupping", category="Foliage"),
        ParamSpec("needle_fascicle", "bool", False, description="Bundle leaves as conifer needle clusters", category="Foliage"),
        ParamSpec("needle_count", "int", 3, 1, 7, description="Needles per fascicle", category="Foliage"),
        ParamSpec("foliage_start", "float", 0.5, 0.0, 1.0, description="Fraction of levels below which no leaves grow", category="Foliage"),
        ParamSpec("bark_roughness", "float", 0.35, 0.0, 2.0, description="Bark displacement amplitude (× radius)", category="Surface"),
        ParamSpec("bark_scale", "float", 3.0, 0.1, 50.0, description="Bark noise spatial frequency", category="Surface"),
        ParamSpec("bark_stretch", "float", 4.0, 0.5, 20.0, description="Axial elongation of bark ridges (higher = long vertical furrows)", category="Surface"),
        ParamSpec("bark_detail", "float", 0.5, 0.0, 1.0, description="Fine-grain bark noise amount", category="Surface"),
        ParamSpec("bark_micro", "float", 0.15, 0.0, 1.0, description="Micro-relief geometric bump amplitude (× radius) — real surface roughness for point-cloud sampling", category="Surface"),
        ParamSpec("bark_style", "str", "furrowed",
                  choices=("furrowed", "plated", "papery", "smooth"),
                  description="Bark texture style (furrowed=oak, plated=pine, papery=birch)",
                  category="Surface"),
        ParamSpec("bark_tile", "float", 4.0, 0.5, 30.0, description="Bark texture repeats along trunk height", category="Surface"),
        ParamSpec("leaf_color_variation", "float", 0.35, 0.0, 1.0, description="Per-leaf brightness/hue jitter", category="Foliage"),
        ParamSpec("randomness", "float", 1.0, 0.0, 2.0, description="Global multiplier on all random variation", category="Randomness"),
        ParamSpec("seed", "int", 0, 0, 2**31 - 1, description="Random seed (same seed = same tree)", category="Randomness"),
        # -- physical structure (biomass / QSM realism) ---------------------
        ParamSpec("pipe_model", "bool", False,
                  description="Enforce Da Vinci pipe model on branch radii (parent²=Σchild²) for physically consistent volume/biomass",
                  category="Structure"),
        ParamSpec("wood_density", "float", 600.0, 100.0, 1300.0,
                  description="Wood basic density (kg/m³) for biomass = volume × density",
                  category="Structure"),
        # -- seasonal appearance -------------------------------------------
        ParamSpec("season", "str", "summer",
                  choices=("spring", "summer", "autumn", "winter"),
                  description="Season: tints leaves, thins canopy, bares in winter",
                  category="Season & Growth"),
        # -- biological growth (age 0=seedling .. 1=mature) ----------------
        ParamSpec("age", "float", 1.0, 0.02, 1.0,
                  description="Growth stage: 0=seedling, 1=mature (scales height, girth, branch orders, canopy)",
                  category="Season & Growth"),
        # -- sun / lighting -------------------------------------------------
        ParamSpec("sun_azimuth", "float", 135.0, 0.0, 360.0,
                  description="Sun compass direction (deg) for preview lighting",
                  category="Lighting"),
        ParamSpec("sun_elevation", "float", 45.0, 1.0, 89.0,
                  description="Sun height above horizon (deg)", category="Lighting"),
        # -- ground / terrain ----------------------------------------------
        ParamSpec("terrain", "bool", False,
                  description="Generate a ground terrain patch under the tree",
                  category="Terrain"),
        ParamSpec("terrain_size", "float", 12.0, 1.0, 200.0,
                  description="Terrain patch width (m)", category="Terrain"),
        ParamSpec("terrain_amplitude", "float", 0.6, 0.0, 20.0,
                  description="Terrain height variation (m)", category="Terrain"),
        ParamSpec("terrain_resolution", "int", 64, 4, 400,
                  description="Terrain grid resolution", category="Terrain"),
    ]
