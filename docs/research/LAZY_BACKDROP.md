# GFX-009 · Bounded lazy backdrop tiles

**Hypothesis.** Building only the static backdrop tiles touched by predicted damage should reduce cold setup and retained memory, while keeping most warm-frame gains. Budgets below the active footprint may cause enough eviction and repeated setup to lose the advantage.

Demand-filled tile caches and least-recently-used replacement are established techniques. The control is the [full static backdrop](STATIC_BACKDROP.md) from GFX-008. Both experiments also compare exact color and depth with full redraw and measure the [adaptive projection index](ADAPTIVE_PROJECTION.md).

The candidate caches 32×32 static color, reciprocal-depth and draw-order tiles. A cold miss uses the existing static rasterizer with a tile-local output window. Projection stays in full-image coordinates. Boundary tiles clip to the framebuffer. Each cache slot is 12,288 bytes, including padding at partial boundaries. The cache uses a direct tile-to-slot directory, LRU timestamp eviction and a compact rank scratch plane for the current damage rectangle. Budgets are 1–512 slots, limited by the number of tiles in the viewport. Changing the scene revision, camera, light, viewport or diagnostic invalidates the key. A compatible retained key can return after camera or lighting motion. Empty damage skips work, and broader than quarter-screen damage uses the established ordinary-redraw fallback.

Only the intersection of each resident tile and the damage rectangle is restored. The output and rank scratch become available for the existing animated raster pass, which preserves equal-depth draw order. The renderer can evict a tile after copying it into the destination. It does not require all requested tiles to fit in the cache for correctness. The current cold path traverses all static geometry for each missed tile, which gives tiny budgets a real cost even when restoring very little. Eviction scans the bounded resident metadata. No allocation takes place in the hot tile loop. A new key may allocate slots and metadata. The scratch plane can grow with the largest eligible damage rectangle.

The replay preserves the GFX-008 timing and validation protocol. It records hit, miss and eviction counts over measured frames, restore and animated latency, and cold setup including allocation and miss rasterization. Each tick and cold trial must match the full image in both color and depth. Tests include one-slot eviction, exact ties, crossing tile boundaries, a clipped bottom-right tile, and cached wireframe restoration. The fixture uses opaque surfaces and local shading.

```sh
./build/dre_chamber_bench --mode TC-002 --size 640x480 --damage 16 --raster-damage \
  --backdrop-tiles 32 --frames 128 --warmup 10
```

Use `--static-backdrop` in place of `--backdrop-tiles 32` for the full backdrop. See the [measured results](results/GFX-009-M520.md).
