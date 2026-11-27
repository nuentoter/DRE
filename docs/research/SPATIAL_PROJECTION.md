# GFX-006 · Ordered spatial projection lookup

**Hypothesis.** An ordered spatial lookup can skip enough cached triangle submissions to beat GFX-005's linear replay for sparse damage. Warm savings must cover index construction and additional capacity.

Spatial bins and bitset queries are established techniques. This experiment compares a bounded implementation with DRE's [linear projection cache](PROJECTION_CACHE.md). Both use the same projected triangles, predicted damage, draw order and raster rules. Full redraw is the correctness oracle.

The index divides the screen into 32-pixel column and row bands. Each band holds a bitset of static triangle IDs whose integer raster bounds touch that band. A query ORs each requested axis's bitsets, then ANDs the two results. Set bits are enumerated once in ascending submission order. Animated slots still interleave live box submissions with static runs. Bins conservatively overselect near band edges, with exact scissor checks still applied in the rasterizer. Full-image regions replay linearly. Empty regions skip rendering. Losing the cache key rebuilds both projection and the index in this experiment.

With N cached triangles and Bx and By bands, the bitsets use (Bx + By) × ceil(N/64) 64-bit words. The scratch result reserves N IDs. Bounds and cache limits match the renderer, including clipped edge bands. The query has no per-frame allocation. Allocation failure during construction uses the ordinary renderer. The index is conservative for the rasterizer's existing bounding boxes and needs a new proof if the raster footprint expands.

The benchmark reports retained index bytes, index-construction time, ordered lookup time, number of static submissions, and end-to-end prediction plus redraw. Ordering is part of lookup and requires no separate sort. Timing the lookup and construction introduces a pair of clock reads each. The cold trial also includes fresh projection and redraw. Warmup, repeated samples, validation and per-frame traces follow [GFX-005](PROJECTION_CACHE.md). Every frame and cold trial must match the full reference in color and depth.

```sh
./build/dre_chamber_bench --mode TC-002 --size 640x480 --damage 16 --raster-damage \
  --index-projection --frames 128 --warmup 10
```

Use `--cache-projection` in place of `--index-projection` for the linear control. See the [reference-machine results](results/GFX-006-007-M520.md).
