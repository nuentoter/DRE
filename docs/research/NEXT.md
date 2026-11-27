# Next research milestone

The [microscope](MICROSCOPE.md) provides kernel experiments. [The Throne Room v1](chamber/README.md) provides the full-redraw control and frozen scenes. The interactive [outdoor rooms](chamber/OUTDOOR_ROOMS.md) remain available for stress testing.

[GFX-001](TILE_REPLAY.md) measured persistent tile updates. [GFX-002](CHAMBER_DAMAGE.md) established exact image damage. [GFX-003](PROJECTED_DAMAGE.md) validated projected damage, and [GFX-004](REGIONAL_REDRAW.md) used it to limit rasterization. [GFX-005](PROJECTION_CACHE.md) tested reusing projected static primitives during fixed-camera regional redraw. [GFX-005 measurements](results/GFX-005-M520.md)

GFX-006 should test indexing cached static triangles by their screen-space bounds. Compare the existing linear cache replay against an ordered index that visits only candidates intersecting the damage rectangle. Preserve submission order and visit each selected triangle once, including when it overlaps multiple tiles. Measure construction, lookup, ordering, retained bytes and frame latency separately. Use static, cube-only, and cache-invalidating camera and light transitions to test when this extra index pays for itself. Use ordinary regional rendering when fast-changing keys make index rebuilding uneconomical. Validate the whole color and depth image on every frame.

Repeat key measurements with additional compiler settings. Keep Fold and runtime code generation deferred until workload results justify them.
