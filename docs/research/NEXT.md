# Next research milestone

The [microscope](MICROSCOPE.md) provides kernel experiments. [The Throne Room v1](chamber/README.md) supplies the full-redraw control and frozen scenes. The interactive [outdoor rooms](chamber/OUTDOOR_ROOMS.md) remain available for stress testing.

[GFX-001](TILE_REPLAY.md) through [GFX-004](REGIONAL_REDRAW.md) established exact persistent redraw and its chamber oracle. [GFX-005](PROJECTION_CACHE.md) through [GFX-007](ADAPTIVE_PROJECTION.md) tested static projection reuse, indexing and admission. [GFX-008](STATIC_BACKDROP.md) tested reusing static color, depth and draw order, and [MEM-001](BACKDROP_COPY.md) isolated the restore kernel. [Machine-specific results](results/GFX-008-MEM-001-M520.md)

GFX-009 should test a bounded, lazy cache of static framebuffer tiles instead of building a full backdrop on the first sparse redraw. Build tiles with the existing static rasterizer, preserve draw-order ownership, and track warm coverage, cold misses, evictions, bytes restored, and exact color and depth. Compare against the current full backdrop and adaptive projection cache. Add a reuse-sweep microscope workload if cache churn is difficult to distinguish from raster costs in the chamber. Retain the established full-image fallback for incompatible views.

Keep Fold and runtime code generation deferred until workload evidence justifies them.
