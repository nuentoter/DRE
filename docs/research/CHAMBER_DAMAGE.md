# GFX-002 · Exact chamber image damage

**Hypothesis.** The frozen chamber's static and cube-only scripts should touch substantially fewer output tiles than camera motion. Exact discovery from completed images may cost more than a full copy even when very few pixels need copying.

Tile-based image differencing and partial updates are established techniques. This experiment provides an oracle for later geometry-derived invalidation. See the [M 520 report](results/GFX-002-M520.md) for results.

## Method

The unchanged CPU reference renderer produces one complete shaded ARGB8888 image per transition. The control copies that image into an independent, tightly packed output buffer. The candidate compares it with its previously verified persistent output. It walks tiles in row-major order and compares each tile row byte-for-byte until finding a difference. It records one ID for each tile containing any changed pixel and copies the entire clipped extent of each recorded tile. There are no hash collisions or approximations in discovery. The right and bottom partial tiles use their actual extents. Discovery and copying use the same source image, which stays valid until the next render.

A render at `--tick` seeds the previous output. The first transition targets `--tick + 1`. After warmup the replay resets to the same seed image. Each transition alternates the order of the full-copy and persistent paths, which share the reference image. Rendering, the full copy, discovery and the dirty copy have separate clock brackets. The combined candidate latency is calculated per frame before taking percentiles. Simulation sampling, initial rendering, allocations, exact output comparison, checksum calculation, and file I/O are outside all timing brackets.

Every transition must reproduce all four bytes of every pixel from the full copy, including warmup. The regression test independently determines dirty tiles by mapping each changed pixel to its tile and exercises edge tiles, identical images and full damage. A zero-dirty frame establishes equality with the preceding frame under the same fixture. Sequence checksums verify repeatability, and the optional trace records the per-frame checksum and coverage. `copied_pixels` counts all pixels in dirty tiles, including unchanged neighbors, so it is a measure of copy traffic.

For P pixels and T tiles, exact discovery is O(P + T) in the worst case and can stop comparing a tile after its first mismatch. Full copy moves P pixels and dirty copy moves only the selected tile extents. The persistent path retains one output image and a preallocated list of up to T tile IDs. The benchmark also keeps a full-copy destination for direct validation. Payload columns cover scene, renderer, both output buffers and the list capacity. They exclude timing samples and allocator bookkeeping.

This study compares CPU output updates after full rendering. It excludes SDL presentation and measures no geometry or shading reuse. Camera cuts, changed resolutions, a different renderer, or external writes to the previous output can invalidate assumptions made by future predictive candidates. A prediction can safely include extra tiles, and it must cover every tile identified by the oracle.

## Run

```sh
./build/dre_chamber_bench --mode TC-002 --size 640x480 --damage 16 \
  --frames 480 --warmup 10 --damage-trace /tmp/cube-damage.csv
```

`--damage` selects a tile edge from 1 to 128 pixels and switches stdout to a summary CSV containing coverage, checksum and median/p95/p99 for each stage. The optional trace is written separately after measurement. Omit `--damage` for the existing chamber benchmark.
