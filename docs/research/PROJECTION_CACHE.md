# GFX-005 · Cached static projection

**Hypothesis.** A fixed camera and lighting allow reuse of projected static triangles during regional redraw. Replaying the cache should save some of the traversal and setup seen in GFX-004, at a cost in storage and cold construction.

Caching transformed or clipped primitives is established practice. This experiment measures one bounded version on the frozen chamber. The default renderer still projects every primitive.

## Method

The benchmark compares full reference redraw, the uncached regional control from [GFX-004](REGIONAL_REDRAW.md), and a cached regional candidate. All use the same color and depth rasterization rules and the same predicted damage rectangle. The candidate caches pre-raster, post-frustum triangle vertices in full-image subpixel coordinates, their reciprocal depths, and flat color. It projects animated boxes live. Animated slots record where to interleave the static runs with animated boxes. This preserves the original submission order and depth-tie behavior. Both static and animated fragments use the same scissor and depth test.

The cache key includes scene identity and caller-provided revision, the entire camera and moving-light state, viewport dimensions and diagnostic mode. The scene must remain alive and immutable while its revision is in use. Increment the revision on edits or call `invalidate()`, which forces a full redraw and rebuild on the next use. Camera, light and diagnostic changes also cause full redraw and rebuild. The benchmark deliberately measures these rebuilds to expose the cost of using the cache during unsuitable motion. Empty damage under a matching key skips the frame entirely.

The cache retains at most 32,768 projected triangle records and 8,192 animated slots. If either bound is exceeded or buffer allocation fails during capture, it bypasses caching for that key and uses ordinary drawing. Its warm path makes no cache allocations. CSV reports actual capacity bytes and build, hit, bypass and skip counts. The harness owns three independent renderer outputs. The candidate itself needs one color buffer, one depth buffer and the projection cache.

Measurements rotate path order. Prediction and drawing have separate timing brackets. The warm replay seeds the cache at the start of each sequence. Camera and light rebuilds in the measured sequence are included. For a nonempty first transition, up to 31 independent cold trials create and populate a new cache inside the timed bracket and redraw the same region. Full seeding of the initial output, allocation of the persistent renderer, state sampling, validation and reporting stay outside the bracket. The existing GFX-004 phase columns still describe the uncached control and full renderer, measured in a separate instrumented replay.

All output colors and depth bits must agree after every measured and warmup transition, and after each cold trial. Tests exercise equal-depth ordering, camera, light, scene revision, scene identity, viewport and mode invalidation, explicit invalidation, and capacity bypass. The cache contains full-image projected primitives, so a changing damage rectangle does not invalidate it.

```sh
./build/dre_chamber_bench --mode TC-002 --size 640x480 --damage 16 --raster-damage \
  --cache-projection --frames 240 --warmup 10 --damage-trace /tmp/cached-cube.csv
```

See the [reference-machine results](results/GFX-005-M520.md) for warm and cold timings, memory costs and limits.
