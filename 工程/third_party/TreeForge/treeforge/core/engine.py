"""TreeEngine — the orchestrating façade.

Resolves presets, validates parameters against the chosen generator's
parameter space, runs the pipeline (skeleton → bark mesh → foliage), caches
results, and offers threaded async generation with progress + cancellation.
"""

from __future__ import annotations

import logging
from concurrent.futures import Future, ThreadPoolExecutor
from typing import Any

import numpy as np

from treeforge.core.errors import ValidationError
from treeforge.core.interfaces import CancelToken, GeneratorContext, ProgressFn
from treeforge.core.model import TreeModel
from treeforge.core.parameters import ParameterSpace
from treeforge.core.rng import RandomSource
from treeforge.geometry.foliage import FoliageOptions, build_foliage
from treeforge.geometry.mesher import MeshingOptions, SkeletonMesher
from treeforge.materials import materials_from_preset

logger = logging.getLogger("treeforge.engine")


class TreeEngine:
    """Main entry point. Thread-safe for concurrent generate() calls."""

    def __init__(
        self,
        preset_dirs: list[str] | None = None,
        cache_size: int = 8,
        max_workers: int = 2,
    ) -> None:
        from treeforge.presets.manager import PresetManager
        from treeforge.utils.cache import LRUCache

        self.presets = PresetManager(extra_dirs=preset_dirs)
        self._cache: "LRUCache[TreeModel]" = LRUCache(cache_size)
        self._executor = ThreadPoolExecutor(
            max_workers=max_workers, thread_name_prefix="treeforge"
        )

    # -- introspection -------------------------------------------------------
    @staticmethod
    def generator_names() -> list[str]:
        from treeforge.generators import GENERATORS

        return GENERATORS.names()

    @staticmethod
    def parameter_space(algorithm: str) -> ParameterSpace:
        from treeforge.generators import GENERATORS

        return GENERATORS.get(algorithm).parameter_space()

    # -- generation ------------------------------------------------------------
    def generate(
        self,
        params: dict[str, Any] | None = None,
        *,
        preset: str | None = None,
        algorithm: str | None = None,
        overrides: dict[str, Any] | None = None,
        seed: int | None = None,
        lod: str = "medium",
        progress: ProgressFn | None = None,
        cancel: CancelToken | None = None,
        use_cache: bool = True,
    ) -> TreeModel:
        """Generate one tree.

        Either give a *preset* name (optionally with parameter *overrides*),
        or raw *params* plus an *algorithm* name. ``seed`` overrides the
        preset/param seed. Identical inputs always produce identical output.
        """
        from treeforge.generators import GENERATORS

        materials_block: dict[str, Any] | None = None
        preset_name: str | None = None
        raw: dict[str, Any] = dict(params or {})

        if preset is not None:
            data = self.presets.load(preset)
            preset_name = data.get("name", preset)
            algorithm = algorithm or data.get("algorithm", "recursive")
            materials_block = data.get("materials")
            merged = dict(data.get("parameters", {}))
            merged.update(raw)
            merged.update(overrides or {})
            raw = merged
        else:
            raw.update(overrides or {})

        if algorithm is None:
            raise ValidationError("Either 'preset' or 'algorithm' must be given")

        generator_cls = GENERATORS.get(algorithm)
        space = generator_cls.parameter_space()
        validated = space.validate(raw, strict=True)
        if seed is not None:
            validated["seed"] = int(seed)
        effective_seed = int(validated["seed"])

        # apply growth (age) + season BEFORE hashing so they are cached and
        # reproducible; this mutates height/girth/levels/canopy/color in place
        from treeforge.core.lifecycle import apply_lifecycle

        season_info = apply_lifecycle(validated)

        cache_key = ParameterSpace.digest(validated, algorithm, lod)
        if use_cache:
            cached = self._cache.get(cache_key)
            if cached is not None:
                logger.debug("cache hit %s", cache_key[:12])
                if progress is not None:
                    progress("cached", 1.0)
                return cached

        cancel = cancel or CancelToken()

        def stage_progress(base: float, span: float) -> ProgressFn:
            def fn(stage: str, fraction: float) -> None:
                if progress is not None:
                    progress(stage, base + span * fraction)

            return fn

        # 1. skeleton -----------------------------------------------------------
        rng = RandomSource(effective_seed)
        ctx = GeneratorContext(
            params=validated,
            rng=rng,
            progress=stage_progress(0.0, 0.55),
            cancel=cancel,
        )
        generator = generator_cls()
        logger.info("generating skeleton via '%s' (seed=%d)", algorithm, effective_seed)
        skeleton = generator.build_skeleton(ctx)

        # normalize to the requested height so the height label is exact
        # (branch growth can otherwise overshoot the target). Scales node
        # positions about the base; radii stay as set so DBH is preserved.
        target_h = float(validated.get("height", 0.0))
        if target_h > 0 and len(skeleton) > 1:
            lo, hi = skeleton.bounding_box()
            actual_h = float(hi[1] - lo[1])
            if actual_h > 1e-6 and abs(actual_h - target_h) / target_h > 0.02:
                s = target_h / actual_h
                base_y = lo[1]
                for n in skeleton.nodes:
                    n.position = (n.position - np.array([0.0, base_y, 0.0])) * s + \
                        np.array([0.0, base_y, 0.0])

        # optional physical radius correction (biomass / QSM realism)
        if bool(validated.get("pipe_model")):
            from treeforge.analysis.pipe_model import apply_pipe_model

            apply_pipe_model(skeleton)

        # branch-collar swelling at forks (all generators) — last radius pass
        collar = float(validated.get("branch_collar", 0.0))
        if collar > 0.0:
            from treeforge.analysis.pipe_model import apply_branch_collars

            apply_branch_collars(skeleton, collar)

        # 2. bark mesh ---------------------------------------------------------
        mesher = SkeletonMesher()
        meshing = MeshingOptions(
            radial_segments=int(validated["radial_segments"]),
            lod=lod,
            bark_roughness=float(validated["bark_roughness"]),
            bark_scale=float(validated["bark_scale"]),
            bark_stretch=float(validated["bark_stretch"]),
            bark_detail=float(validated["bark_detail"]),
            bark_micro=float(validated["bark_micro"]),
            bark_tile=float(validated["bark_tile"]),
            noise_seed=effective_seed,
        )
        bark = mesher.build(
            skeleton, meshing, progress=stage_progress(0.55, 0.3), cancel=cancel
        )

        # 3. foliage --------------------------------------------------------------
        from treeforge.geometry.mesh import Mesh

        leaf_samples = {"low": 4, "medium": 6, "high": 10, "ultra": 16}.get(lod, 6)
        if validated["foliage_enabled"] and float(validated["foliage_density"]) > 0:
            foliage = build_foliage(
                skeleton,
                FoliageOptions(
                    shape=str(validated["leaf_shape"]),
                    samples=leaf_samples,
                    density=float(validated["foliage_density"]),
                    leaves_per_node=int(validated["leaves_per_node"]),
                    leaf_size=float(validated["leaf_size"]),
                    leaf_width=float(validated["leaf_width"]),
                    start_fraction=float(validated["foliage_start"]),
                    color_variation=float(validated["leaf_color_variation"]),
                    droop=float(validated["leaf_droop"]),
                    curl=float(validated["leaf_curl"]),
                    fascicle=bool(validated["needle_fascicle"]),
                    fascicle_count=int(validated["needle_count"]),
                    arrangement=str(validated["leaf_arrangement"]),
                    leaflet_angle=float(validated["leaflet_angle"]),
                ),
                rng.fork("foliage"),
            )
        else:
            foliage = Mesh()
        if progress is not None:
            progress("foliage", 0.9)

        # 4. optional ground terrain -----------------------------------------
        terrain_mesh = None
        if bool(validated["terrain"]):
            from treeforge.geometry.terrain import TerrainOptions, build_terrain

            terrain_mesh = build_terrain(
                TerrainOptions(
                    size=float(validated["terrain_size"]),
                    resolution=int(validated["terrain_resolution"]),
                    amplitude=float(validated["terrain_amplitude"]),
                    seed=effective_seed,
                )
            )
        if progress is not None:
            progress("terrain", 0.96)

        model = TreeModel(
            skeleton=skeleton,
            bark_mesh=bark,
            leaf_mesh=foliage,
            params=validated,
            seed=effective_seed,
            generator=algorithm,
            lod=lod,
            materials=materials_from_preset(
                materials_block, str(validated["bark_style"]), season_info.leaf_color
            ),
            preset_name=preset_name,
            terrain_mesh=terrain_mesh,
            sun=(float(validated["sun_azimuth"]), float(validated["sun_elevation"])),
            season=str(validated["season"]),
        )
        if use_cache:
            self._cache.put(cache_key, model)
        if progress is not None:
            progress("done", 1.0)
        logger.info(
            "generated tree: %d nodes, %d triangles",
            len(skeleton),
            model.triangle_count,
        )
        return model

    def generate_async(self, **kwargs: Any) -> tuple[Future, CancelToken]:
        """Submit generation to the background pool.

        Returns ``(future, cancel_token)``; call ``cancel_token.cancel()`` to
        abort cooperatively.
        """
        token = kwargs.pop("cancel", None) or CancelToken()
        future = self._executor.submit(self.generate, cancel=token, **kwargs)
        return future, token

    def clear_cache(self) -> None:
        self._cache.clear()

    def shutdown(self) -> None:
        self._executor.shutdown(wait=False, cancel_futures=True)

    def __enter__(self) -> "TreeEngine":
        return self

    def __exit__(self, *exc: object) -> None:
        self.shutdown()
