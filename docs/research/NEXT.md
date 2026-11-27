# Next research milestone

The [microscope](MICROSCOPE.md) provides kernel experiments. [The Throne Room v1](chamber/README.md) provides the full-redraw control and frozen scenes. The interactive [outdoor rooms](chamber/OUTDOOR_ROOMS.md) remain available for stress testing.

[GFX-001](TILE_REPLAY.md) through [GFX-004](REGIONAL_REDRAW.md) established exact persistent redraw and its chamber oracle. [GFX-005](PROJECTION_CACHE.md) measured projected static geometry reuse. [GFX-006](SPATIAL_PROJECTION.md) added ordered screen-space lookup, and [GFX-007](ADAPTIVE_PROJECTION.md) tested keeping a useful cache through incompatible motion without rebuilding on broad damage. [Machine-specific results](results/GFX-006-007-M520.md)

GFX-008 should test a retained static color-and-depth backdrop as an alternative to replaying static triangles inside every dirty rectangle. Start with fixed-view cube motion. Restore only the predicted area, then draw the animated primitive. Preserve equal-depth submission order explicitly or fall back where it cannot be reconstructed. Measure the backdrop's construction, memory traffic and warm frame latency against the current regional control and projection index. Verify full-frame color and depth, including occluders and depth ties, and invalidate on camera, scene, viewport, light and view changes.

Keep the full renderer and the outdoor interactive rooms available. Repeat promising results with additional compiler settings and continue to defer Fold and runtime code generation until workload evidence justifies them.
