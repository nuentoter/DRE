# Next research milestone

DRE-001B and DRE-002 are complete on the M 520 reference machine. The [microscope](MICROSCOPE.md) provides kernel experiments, and [The Throne Room v1](chamber/README.md) provides the CPU reference renderer and fixed visual fixtures.

[GFX-001](TILE_REPLAY.md) established a measured baseline for tile discovery and persistent updates at 1366×768. The [M 520 results](results/GFX-001-M520.md) show that both dirty coverage and spatial locality matter. Full coverage erased the advantage in this fixture.

For GFX-002, start with an exact image-damage oracle over the frozen chamber's static, cube-only and camera-only scripts. Record dirty tile coverage and temporal stability across a longer sequence. Compare full output writes with persistent output updates, and account separately for reference rendering, damage discovery and copying. Use this oracle to validate a later geometry-derived invalidation candidate against the same images. Keep the headless results separate from live viewer frame rates.

Repeat key measurements with independent seeds and additional compiler settings. Explore per-kernel counters before attributing timing differences to branch or cache events. Keep Fold and runtime code generation deferred until workload results justify them.
