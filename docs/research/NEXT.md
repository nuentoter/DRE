# Next research milestone

The [microscope](MICROSCOPE.md) provides kernel experiments, and [The Throne Room v1](chamber/README.md) provides the CPU reference renderer and fixed visual fixtures. The interactive [outdoor rooms](chamber/OUTDOOR_ROOMS.md) have separate scene IDs and seeds.

[GFX-001](TILE_REPLAY.md) measured persistent 2D tile updates with deterministic descriptor changes. [GFX-002](CHAMBER_DAMAGE.md) established exact chamber image damage as an oracle. [GFX-003](PROJECTED_DAMAGE.md) validated conservative projected bounds for animated boxes and full-image fallback for camera and lighting changes. It measures output updates after a complete reference render.

GFX-004 should compare region-limited rasterization against a full redraw. Start by clearing color and depth only inside the verified damage rectangle and limiting raster coverage to that rectangle. Traverse the same scene and preserve clipping, full-image projection, edge rules and draw order so occluded surfaces can be reconstructed correctly. Use the full reference image to check every frame; measure projection, clearing, rasterization and output handling separately. Start with static and cube-only scripts, then verify full-frame fallback for camera and light changes. Keep the reference path available for snapshots.

Repeat key measurements with additional compiler settings. Keep Fold and runtime code generation deferred until workload results justify them.
