"""PBR-style material descriptions.

Kept renderer-agnostic: exporters translate these into MTL / glTF
pbrMetallicRoughness. Presets may override colors via a ``materials`` block.
"""

from __future__ import annotations

from dataclasses import dataclass, replace
from typing import Any


@dataclass(frozen=True)
class Material:
    name: str
    base_color: tuple[float, float, float, float] = (0.8, 0.8, 0.8, 1.0)
    roughness: float = 0.9
    metallic: float = 0.0
    double_sided: bool = False
    #: procedural texture style; None = untextured (e.g. leaves)
    texture_style: str | None = None

    def rgb(self) -> tuple[float, float, float]:
        return self.base_color[:3]


BARK = Material("bark", (0.42, 0.28, 0.17, 1.0), roughness=0.95, texture_style="furrowed")
LEAF = Material("leaf", (0.21, 0.44, 0.14, 1.0), roughness=0.7, double_sided=True)
GROUND = Material("ground", (0.28, 0.42, 0.18, 1.0), roughness=1.0)


def _color(value: Any, fallback: tuple[float, ...]) -> tuple[float, float, float, float]:
    if not isinstance(value, (list, tuple)) or len(value) not in (3, 4):
        return tuple(fallback)  # type: ignore[return-value]
    rgba = [float(max(0.0, min(1.0, c))) for c in value]
    if len(rgba) == 3:
        rgba.append(1.0)
    return tuple(rgba)  # type: ignore[return-value]


def materials_from_preset(
    materials_block: dict[str, Any] | None,
    bark_style: str = "furrowed",
    leaf_color_override: tuple[float, float, float] | None = None,
) -> dict[str, Material]:
    """Build bark/leaf/ground materials, applying preset + seasonal overrides."""
    block = materials_block or {}
    if leaf_color_override is not None:
        leaf_color = (*leaf_color_override, 1.0)
    else:
        leaf_color = _color(block.get("leaf_color"), LEAF.base_color)
    return {
        "bark": replace(
            BARK,
            base_color=_color(block.get("bark_color"), BARK.base_color),
            texture_style=bark_style,
        ),
        "leaf": replace(LEAF, base_color=leaf_color),
        "ground": replace(GROUND, base_color=_color(block.get("ground_color"), GROUND.base_color)),
    }
