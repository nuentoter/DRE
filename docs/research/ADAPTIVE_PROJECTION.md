# GFX-007 · Adaptive projection-cache admission

**Hypothesis.** Waiting for demonstrated reuse and using ordinary redraw for broad damage can avoid needless projection and index builds, while retaining the sparse-region advantage on a stable view.

Admission heuristics and reuse-aware caches are established techniques. The control is [GFX-006](SPATIAL_PROJECTION.md), which eagerly builds the projection index on key changes and uses linear cached replay for full-screen redraws.

The candidate defers the cache on regions larger than one quarter of the image and on the first nonempty sparse redraw for a new key. It admits on the second sparse opportunity under the same observed key. Empty frames leave the current streak alone and do no raster work. Broad damage or changing keys resets the streak. A previously built cache stays resident with its own key while the ordinary renderer handles other states. If that valid key returns, the first transition redraws the full output and later sparse frames can immediately reuse the retained cache. This policy uses one retained key and does not predict motion. The quarter-screen threshold and two-use gate are fixed experimental choices.

The benchmark samples the pure static, cube, camera and light scripts. A mixed workload keeps TC-002's cube rotating but uses TC-007's camera and light during the final quarter of each 32-tick cycle. This tests repeated movement and return to the original fixed key. Both policies consume the same immutable scene and state sequence. The full reference checks color and depth on every transition. The cold trial reports the first request, which can be deferred under this policy. Cache counters and per-frame traces distinguish deferrals, reuse, skips and actual construction from phase latency.

```sh
./build/dre_chamber_bench --mode TC-002 --size 640x480 --damage 16 --raster-damage \
  --adaptive-projection --cache-cycle 32 --frames 128 --warmup 10
```

Use the same command with `--index-projection` to measure the eager control. The policy can miss profitable isolated updates or pay for a cache on the last frame of a short burst. Broad coverage alone does not predict cost for every scene or processor. Timing excludes display and permits no frame-rate inference for the interactive viewer. See the [results](results/GFX-006-007-M520.md).
