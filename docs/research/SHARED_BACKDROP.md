# GFX-010 · Shared projection for backdrop tile misses

**Hypothesis.** Clipping, shading and projecting static geometry once per sparse redraw request should reduce cold latency and the cost of repeated tile misses. If a request exceeds the tile budget, drawing the damaged region directly may cost less than building, copying and immediately evicting tiles.

Ordered spatial selection and reusing projected commands are established techniques. The control is the per-miss static projection from [GFX-009](LAZY_BACKDROP.md). The ordinary regional renderer supplies the capacity fallback. The full reference supplies the correctness oracle for all policies.

The candidate captures a bounded stream on the first miss of a multi-tile request. It uses the existing 32-pixel [ordered projection index](SPATIAL_PROJECTION.md) to replay only commands whose bounds touch each missed tile. Commands carry the original box or surface submission rank for equal-depth ties. The stream and index live for one redraw request. A single-tile request projects directly. If capture exceeds 32,768 commands or allocation fails, each missing tile projects directly. Cache keys, tile layout and eviction order follow GFX-009.

The optional capacity bypass runs before allocating or changing tile residency. It redraws the damage rectangle when the number of requested tiles exceeds the slot budget. The existing broad-damage and key-change fallbacks still apply.

The replay checks every pixel and reciprocal-depth value against a full redraw on every tick and cold trial. Each run reports requested tiles, hits, misses, evictions, capacity bypasses and static geometry passes and faces. Static pass and face counts measure cache fill work and exclude ordinary redraw on bypass. The transient payload counts command and index capacities separately from retained backdrop memory. Fresh-cache trials measure new coverage, while warmed fixed-view runs with too few slots isolate repeated misses over the same footprint.

```sh
./build/dre_chamber_bench --mode TC-002 --size 640x480 --damage 16 --raster-damage \
  --backdrop-tiles 8 --backdrop-policy shared-bypass --frames 64 --warmup 10
```

Use `--backdrop-policy per-tile` for the control and `--backdrop-policy shared` to isolate shared projection.

See the [reference-machine results](results/GFX-010-M520.md) for measured latency, work and memory.
