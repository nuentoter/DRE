# GFX-001 · Persistent 2D tile replay

**Hypothesis.** Preserving a framebuffer and discovering invalidated tiles by comparing consecutive input snapshots pays off at sparse change rates. Larger tiles reduce descriptor scanning but increase the pixel footprint of a tile edit. Scattered changes can disrupt writes relative to a contiguous cluster, even at identical coverage.

Tile damage tracking and incremental redraw are established techniques. This experiment provides a measured control for DRE's future invalidation work.

## Fixture and contracts

The fixed framebuffer is 1366×768 in opaque ARGB8888. Tiles are independent rectangles with clipped right and bottom edges. The default tile edges are 8, 16 and 32 pixels. Each tile depends on a 24-bit material descriptor and the global palette. The shared shading kernel uses their XOR plus a four-pixel checker modulation. The complete repaint traverses all tiles in row-major order. The persistent variant compares every descriptor with its saved value and redraws only changed tiles in the same traversal order. It invalidates the entire image when the palette changes or the image is uninitialized.

For each edge, the driver alternates two precomputed snapshots from the configured seed. It sweeps 0%, 1%, 10%, 50% and 100% selected tiles, using floor(tile count × percent / 100). The selected set is a contiguous block centered in row-major order or a seeded sample without replacement. Both layouts are tested at the interior percentages. Zero and full coverage have just one locality case. Scene replacement alternates independently generated descriptors and palettes, requiring global invalidation.

The timed region includes scanning, invalidation, saving changed descriptors and painting. Both paths read equivalent immutable snapshots. Snapshot production, allocations, pixel comparisons, checksum folding and reporting are outside timing. All pixels and the exact dirty-tile count are checked on every warmup and measured pass, including transitions back to an earlier snapshot. The regression test independently checks partial-tile geometry, initial draw, no change, sparse edits, global invalidation and rejection of a truncated frame.

The image uses 4,196,352 bytes. Both paths retain two descriptor snapshots. The persistent variant adds four bytes per tile for its previous descriptor. CSV `bytes` records the per-variant buffer payload, excluding allocator metadata and discarded setup-only shuffle indices. `work_items` is the total pixel count. For `T` tiles, `P` pixels and `D` dirty pixels, complete repaint is O(T + P), persistent discovery and redraw are O(T + D), and replacement adds a full descriptor copy. Dirty percentages describe tiles, so partial right-edge tiles can have fewer pixels.

The fixture assumes opaque independent tiles with one local descriptor and one global dependency. Any new cross-tile dependency or mutation that bypasses the snapshots requires an explicit invalidation rule. The benchmark has no blending, moving geometry, buffer presentation or window-system copies. Fixed alternating snapshots also allow a branch predictor to learn repeat patterns. Treat the data as evidence about scan and update costs for this workload.

## Run

```sh
./build/dre_tile_replay --iterations 101 --warmup 10 --seed 12345
./build/dre_tile_replay --iterations 101 --warmup 10 --seed 12345 --size 16
```

`--size` selects one tile edge in pixels. Omit it for all three tile sizes. CSV uses the microscope's format, with steady-clock median/p95/p99 in nanoseconds, validation, checksums, compiler/build metadata and setup time. See the [reference-machine report](results/GFX-001-M520.md) for results and recommendations.
