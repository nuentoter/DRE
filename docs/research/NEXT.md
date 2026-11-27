# Next research milestone

The [microscope](MICROSCOPE.md) provides kernel experiments. [The Throne Room v1](chamber/README.md) provides the full-redraw control and frozen scenes. The interactive [outdoor rooms](chamber/OUTDOOR_ROOMS.md) remain available for stress testing.

[GFX-001](TILE_REPLAY.md) measured persistent tile updates. [GFX-002](CHAMBER_DAMAGE.md) established an exact image-damage oracle. [GFX-003](PROJECTED_DAMAGE.md) validated conservative bounds for animated boxes. [GFX-004](REGIONAL_REDRAW.md) retained both color and depth and redrew only the predicted rectangle. [GFX-004 results](results/GFX-004-M520.md)

GFX-005 should test reusing projected static primitives during fixed-camera regional redraw. Preserve original submission order for equal-depth fragments. Include cache construction in a cold measurement and amortize it separately over warm frames. Compare projecting static geometry every frame against replaying a bounded projection cache. Invalidate it for changes to camera, viewport, scene, light dependencies or diagnostic mode. Check the entire color and depth images against the full redraw before reporting performance. Start with the cube-only script and exercise camera and light invalidation with the same fixtures.

Repeat key measurements with additional compiler settings. Keep Fold and runtime code generation deferred until workload results justify them.
