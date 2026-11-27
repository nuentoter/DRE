# Next research milestone

DRE-001B and DRE-002 are complete on the M 520 reference machine. The [microscope](MICROSCOPE.md) provides kernel experiments, and [The Throne Room v1](chamber/README.md) provides the CPU reference renderer and fixed visual fixtures.

[GFX-001](TILE_REPLAY.md) measured persistent 2D tile updates with deterministic descriptor changes. [GFX-002](CHAMBER_DAMAGE.md) measured exact image damage over the chamber's static, cube-only and camera-only scripts. At 640×480, cube rotation changed just 1.42% of tiles at the median, but exact discovery plus copying cost more than a full copy. The measured trace is the correctness oracle for geometry-derived invalidation. [GFX-002 results](results/GFX-002-M520.md)

For GFX-003, start with a conservative union of the cube's previous and current screen-space bounds. Measure tile prediction and copying separately, and check every predicted frame against the GFX-002 oracle. Count extra tiles and require zero missed tiles. Cover near-plane clipping, off-screen motion, and screen boundaries. Use full damage for camera or lighting changes until those dependencies have their own verified invalidation rules. Hold changes to the rendering path until the predicted tile set is validated.

Repeat key measurements with additional compiler settings. Keep Fold and runtime code generation deferred until workload results justify them.
