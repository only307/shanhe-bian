"""Rule-based L-system generator with 3D turtle interpretation.

Symbols:
    ``F``  move forward, deposit a skeleton node
    ``+``/``-``  yaw ±angle
    ``&``/``^``  pitch ±angle
    ``\\``/``/``  roll ±angle
    ``[`` push state (starts a child branch)  ``]`` pop state
    ``!``  shrink radius by ``radius_ratio``
    any other symbol is a no-op placeholder usable in rules

Rules are stochastic-friendly: a rule value may be a list of
``{"successor": str, "weight": float}`` choices.
"""

from __future__ import annotations

from dataclasses import dataclass, field

import numpy as np

from treeforge.core.errors import ValidationError
from treeforge.core.interfaces import GeneratorContext, TreeGenerator
from treeforge.core.parameters import ParamSpec
from treeforge.generators import GENERATORS
from treeforge.geometry.skeleton import TreeSkeleton
from treeforge.utils.math3d import normalize, rotate_about

_MAX_SYMBOLS = 2_000_000


@dataclass
class _TurtleState:
    position: np.ndarray
    heading: np.ndarray
    left: np.ndarray
    up: np.ndarray
    radius: float
    node: int
    level: int = 0

    def clone(self) -> "_TurtleState":
        return _TurtleState(
            self.position.copy(), self.heading.copy(), self.left.copy(),
            self.up.copy(), self.radius, self.node, self.level,
        )


@GENERATORS.register("lsystem")
class LSystemGenerator(TreeGenerator):
    name = "lsystem"
    label = "L-System"
    description = "Rule-based rewriting system interpreted by a 3D turtle."

    @classmethod
    def extra_specs(cls) -> list[ParamSpec]:
        return [
            ParamSpec("axiom", "str", "F", description="Starting string", category="L-System"),
            ParamSpec(
                "rules", "dict", {"F": "F[+F][-F][&F]F"},
                description="Rewrite rules: symbol -> successor (or weighted list)",
                category="L-System",
            ),
            ParamSpec("iterations", "int", 4, 0, 10, description="Rewrite passes", category="L-System"),
            ParamSpec("step_ratio", "float", 1.0, 0.05, 3.0,
                      description="Step length multiplier per F", category="L-System"),
        ]

    # -- rewriting ----------------------------------------------------------
    def _expand(self, ctx: GeneratorContext) -> str:
        p = ctx.params
        rng = ctx.rng.fork("rules")
        rules: dict = p["rules"]
        current = str(p["axiom"])
        for iteration in range(int(p["iterations"])):
            ctx.cancel.check()
            out: list[str] = []
            for symbol in current:
                rule = rules.get(symbol)
                if rule is None:
                    out.append(symbol)
                elif isinstance(rule, str):
                    out.append(rule)
                elif isinstance(rule, list):
                    weights = np.array([float(r.get("weight", 1.0)) for r in rule])
                    weights = weights / weights.sum()
                    # weighted pick using cumulative on a single uniform draw
                    u = rng.random()
                    idx = int(np.searchsorted(np.cumsum(weights), u))
                    idx = min(idx, len(rule) - 1)
                    out.append(str(rule[idx].get("successor", "")))
                else:
                    raise ValidationError(f"Bad rule for symbol '{symbol}': {rule!r}")
            current = "".join(out)
            if len(current) > _MAX_SYMBOLS:
                raise ValidationError(
                    f"L-system exploded past {_MAX_SYMBOLS} symbols at iteration {iteration + 1}; "
                    "reduce iterations or rule fan-out"
                )
            ctx.report("rewriting", (iteration + 1) / max(1, int(p["iterations"])) * 0.3)
        return current

    # -- interpretation -----------------------------------------------------
    def build_skeleton(self, ctx: GeneratorContext) -> TreeSkeleton:
        p = ctx.params
        program = self._expand(ctx)
        rng = ctx.rng.fork("turtle")

        # estimate forward steps on the main axis to scale height correctly
        depth, max_depth, trunk_steps = 0, 0, 0
        for ch in program:
            if ch == "[":
                depth += 1
                max_depth = max(max_depth, depth)
            elif ch == "]":
                depth = max(0, depth - 1)
            elif ch == "F" and depth == 0:
                trunk_steps += 1
        step = float(p["height"]) / max(1, trunk_steps) * float(p["step_ratio"])

        angle = np.radians(float(p["branch_angle"]))
        jitter = np.radians(float(p["angle_variation"])) * float(p["randomness"])
        gnarl = float(p["gnarliness"]) * float(p["randomness"])
        taper_per_step = float(p["taper"])

        skeleton = TreeSkeleton()
        state = _TurtleState(
            position=np.zeros(3),
            heading=np.array([0.0, 1.0, 0.0]),
            left=np.array([1.0, 0.0, 0.0]),
            up=np.array([0.0, 0.0, 1.0]),
            radius=float(p["base_radius"]),
            node=skeleton.add_node(np.zeros(3), float(p["base_radius"]), 0),
        )
        stack: list[_TurtleState] = []
        total = len(program)
        min_radius = float(p["base_radius"]) * 0.02

        def turn(axis_name: str, sign: float) -> None:
            a = angle + rng.uniform(-jitter, jitter)
            axis = getattr(state, axis_name)
            state.heading = normalize(rotate_about(state.heading, axis, sign * a))
            for attr in ("left", "up"):
                setattr(state, attr, normalize(rotate_about(getattr(state, attr), axis, sign * a)))

        for i, symbol in enumerate(program):
            if i % 4096 == 0:
                ctx.report("turtle", 0.3 + 0.7 * i / max(1, total))
            if symbol == "F":
                heading = state.heading
                if gnarl > 0.0:
                    heading = normalize(heading + rng.normal(0.0, gnarl * 0.1, 3))
                    state.heading = heading
                state.position = state.position + heading * step * (
                    0.9 + 0.2 * rng.random()
                )
                # gentle taper along every step
                state.radius = max(min_radius, state.radius * (1.0 - taper_per_step * 0.04))
                state.node = skeleton.add_node(
                    state.position, state.radius, state.level, state.node
                )
            elif symbol == "+":
                turn("up", +1.0)
            elif symbol == "-":
                turn("up", -1.0)
            elif symbol == "&":
                turn("left", +1.0)
            elif symbol == "^":
                turn("left", -1.0)
            elif symbol == "\\":
                turn("heading", +1.0)
            elif symbol == "/":
                turn("heading", -1.0)
            elif symbol == "!":
                state.radius = max(min_radius, state.radius * float(p["radius_ratio"]))
            elif symbol == "[":
                stack.append(state.clone())
                state.level += 1
                state.radius = max(min_radius, state.radius * float(p["radius_ratio"]))
            elif symbol == "]":
                if stack:
                    state = stack.pop()
            # other symbols: no-op

        ctx.report("skeleton", 1.0)
        return skeleton
