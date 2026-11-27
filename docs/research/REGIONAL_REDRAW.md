# GFX-004 · Region-limited chamber redraw

**Hypothesis.** The projected damage region from GFX-003 can reduce actual raster work, with a residual cost for scene traversal, clipping and triangle setup. A full-screen fallback should behave like the conventional control when camera or light changes invalidate the entire image.

Scissor rectangles, dirty-region rendering and retained framebuffers are established techniques. The [GFX-003 predictor](PROJECTED_DAMAGE.md) supplies the damage rectangle. This test isolates region-limited redraw before any object-level culling.

## Method and contracts

Both paths use the CPU reference renderer against the same frozen Throne Room scene and simulation ticks. The control clears and redraws all color and reciprocal-depth pixels. The candidate preserves its previous output. For an empty damage region, it returns without clearing, traversing, or rasterizing. Otherwise it clears both buffers only within that region, then submits the same primitives in the same order. Frustum clipping, projection and shading remain in full-image coordinates. After projection, each triangle's raster bounds are intersected with the damage rectangle. The rasterizer evaluates the original edge equations and depth interpolation at the first pixel center inside the intersection. No new geometric clipping edges are introduced by the rectangle. All geometry that overlaps the region can restore previously occluded surfaces. The region is converted from tiles to a half-open pixel rectangle, including partial right and bottom tiles.

The region API initializes the full image on first use and redraws it on a diagnostic-view change. The predictor uses full damage for camera and light changes. A caller supplying its own region must invalidate all affected color and depth samples when changing dependencies, dimensions, scene data or render semantics. Current diagnostics support shaded, wireframe and depth output. The unit test checks all three over static, cube, camera and light motion, and exercises first-use initialization, view changes and out-of-range regions.

Each measured transition follows a seeded full initial image at `--tick`. The first transition targets `--tick + 1`. The benchmark rewinds after warmup and alternates full and regional path order. Both generate complete output images. Every color pixel and every bit of the reciprocal-depth buffer must agree after every transition, including warmup. There is no copy or presentation phase because both render paths write their final buffers directly. Checksum calculation, equality checks, simulation sampling and CSV output are outside the timing brackets.

The main replay measures full-render latency, prediction, regional-render latency, and prediction plus regional-render latency per transition. A separate replay accounts for buffer clearing, geometry and triangle setup, raster evaluation, and diagnostic output processing. Per-triangle clock reads add overhead to the phase replay, so phase measurements are approximate and independent of the primary timing percentiles. Work counts are actual bounding-box sample tests. Both paths own one full-resolution color buffer and one full-resolution depth buffer each; the CSV payload counts both renderers and the shared scene, excluding sample arrays. The only added candidate state is a damage rectangle, plus retention of the existing buffers between transitions.

```sh
./build/dre_chamber_bench --mode TC-002 --size 640x480 --damage 16 --raster-damage \
  --frames 240 --warmup 10 --damage-trace /tmp/region-trace.csv
```

CSV summary timings are in nanoseconds. The optional trace contains per-transition work counts and timings from both replays. See the [reference-machine results](results/GFX-004-M520.md).
