# Next research milestone

Use the detailed [World Lab fixture](chamber/LAB_BENCHMARK.md) for current renderer performance work. Report fixed-view and moving-route timings separately at the same resolution and image quality. The moving route opens the gate and keeps the stone, tube lighting, sparks, and selection display active. The 60 FPS frame budget is 16.67 ms.

The [microscope](MICROSCOPE.md) provides kernel experiments. [The Throne Room v1](chamber/README.md) supplies the full-redraw control and frozen scenes. The interactive [outdoor rooms](chamber/OUTDOOR_ROOMS.md) remain available for stress testing.

[GFX-001](TILE_REPLAY.md) through [GFX-004](REGIONAL_REDRAW.md) established exact persistent redraw. [GFX-005](PROJECTION_CACHE.md) through [GFX-007](ADAPTIVE_PROJECTION.md) tested projection reuse, indexing and admission. [GFX-008](STATIC_BACKDROP.md) measured full static backdrop restore, and [MEM-001](BACKDROP_COPY.md) isolated the copy kernel. [GFX-009](LAZY_BACKDROP.md) measured a bounded lazy backdrop tile cache and exposed the cost of fitting fewer tiles than one request needs. [GFX-009 results](results/GFX-009-M520.md)

[GFX-010](SHARED_BACKDROP.md) measured shared projection for cold backdrop fills and direct redraw for requests exceeding the tile budget. Shared projection reduced static geometry passes from 16 to one per cold request. Capacity bypass eliminated churn in the fixed undersized-cache workload, while its latency relative to shared fill varied between repetitions. [GFX-010 results](results/GFX-010-M520.md)

[GFX-011](VARYING_BACKDROP.md) varied coverage under a stable projection key. At 24 slots, bypassing 40-tile requests preserved all 16 tiles on immediate revisits and reduced revisit median time by 3.4–3.8× in the measured sequence. At 48 slots both policies retained the expanded coverage. [GFX-011 results](results/GFX-011-M520.md)

The next backdrop study should vary the frequency and location of expanded coverage to measure the tradeoff between retaining recurring coverage and preserving the ordinary working set.

The [World Laboratory](chamber/WORLD_LAB.md) adds versioned Throne Room v2 and Labyrinth workloads to the same CPU reference. The Labyrinth exposes its cell topology and reports geometry submission and clipping work for fixed views, a cycling gate and repeatable chamber entry.

Use the [standard 16×16 Labyrinth run](chamber/WORLD_LAB.md#reference-and-measurement) for the above-60-FPS target. Compare candidates against the full redraw across the entire scripted route, with particular attention to approach, gate crossing and chamber reveal.

[GFX-012](RASTER_SPANS.md) reduced full-route p95 to 25.99–38.08 ms on the M 520 with matching color and depth checksums. Both runs exceed the 16.67 ms CPU render budget. [GFX-013](ROW_OCCLUSION.md) rejected 20% of covered samples through conservative row-block floors and raised p95 in both paired runs. [GFX-014](BOX_OCCLUSION.md) skipped 12.75% of Labyrinth boxes and reduced rasterized triangles by 23.83%. Timing gains varied across runs and between the gate and chamber reveal.

[GFX-015](CELL_OCCLUSION.md) removed another 698,000 floor triangles per route with matching color and depth checksums. Covered samples fell only 1.02%, and p95 improved in one pair and regressed in the other. Box and cell queries remain opt-in.

[GFX-016](STONE_RAYS.md) split the raster profile and reused camera-ray terms in deferred stone resolve. Full-route median fell 12.7–16.0% with matching color and depth checksums. Candidate p95 was 30.18–47.80 ms, with mixed changes against the paired controls. The ray kernel remains opt-in. Coverage and depth took more time than material resolve at four of five candidate probes.

[GFX-017](PACKED_DEPTH.md) added opt-in SSE2 depth interpolation on top of ray reuse. Median fell 5.3–5.9% and full-route color and depth checksums matched. Candidate p95 was 19.04–20.25 ms across the route and 20.96 ms in the gate sample.

[GFX-018](LABYRINTH_TAIL.md) found 487 repeatable frame-budget misses with both kernels enabled. Of those, 423 occurred at ticks 65–699. Coverage and depth showed the largest stage increase between repeatable hits and misses, followed by geometry.

[GFX-019](ROW_TIMING.md) split the raster interval into row setup, draw and residual timing. Repeatable misses visited 86% more triangle rows at nearly the same timed setup cost per row. Setup and draw both rose by about 1.7–1.8 ms under instrumentation.

[GFX-020](INCREMENTAL_SPANS.md) tested exact incremental bounds with row profiling disabled. Both output planes and render work counts matched across the Labyrinth and World Lab runs. Labyrinth full-route process cycles fell 4.7–5.1%, with mixed frame-time changes and candidate p95 of 19.49–20.35 ms. Fixed and moving World Lab medians rose in both pairs. The candidate remains opt-in.

[GFX-021](SPAN_ADMISSION.md) limited incremental bounds to triangles visiting at least 16 raster rows. The cutoff matched both output planes and lowered Labyrinth full-route process cycles and p95 relative to both direct intersection and always stepping in both run orders. Candidate p95 was 27.63–28.89 ms under higher wall-time variability. Fixed and moving World Lab p95 improved relative to always stepping and was mixed relative to direct intersection. The cutoff remains opt-in.

Keep Fold and runtime code generation deferred until workload evidence justifies them.

The [DRE Math prototypes](../../research/dre-math/README.md) provide separate sphere and convex half-space workloads with whole-frame reuse. [DRE-ZERO](ZERO.md) proposes controls and acceptance criteria for measuring interactions among optimization techniques.

## Efficient high-definition rendering

**HD-001 · Adaptive shading at native resolution.** Test whether sharing material evaluation across 2×2 blocks lowers CPU render time while preserving sharp silhouettes and stable texture under motion. Use 1366×768 and 1920×1080 native output. The control evaluates the same material at every winning pixel. The candidate uses one evaluation in blocks owned by a single visible primitive when the material footprint fits the chosen tolerance. Use a full-rate fallback at silhouettes, depth discontinuities, mixed owners and high-frequency materials. Count block classification and fallback as part of the render cost. An unconditional 2×2 mode can quantify the cost and quality of the eligibility test.

Use The Horizon for distant terrain and ridgelines, The Neon District for thin emissive strips, and The Wilderness for foliage edges. Fix seed 12345, detail 2, camera ticks and output dimensions across control and candidates. Require identical coverage and inverse depth. Compare native RGB error overall and in edge and emissive masks. Measure temporal error as the difference between candidate and control frame-to-frame changes on the same camera sequence. Record sample evaluations, accepted blocks, memory traffic estimates and frame-time percentiles. For the material-footprint tolerance, sweep several values and report the cost–error curve.

Variable-rate shading is established prior art. DRE's experiment concerns the cost and quality of doing the classification and shading on its CPU renderer. [Direct3D variable-rate shading specification](https://microsoft.github.io/DirectX-Specs/d3d/VariableRateShading.html)

## Lighting and material effects

**FX-001 · Roughness-controlled highlights.** Test whether a bounded lookup table with interpolation can approximate a scalar specular lobe cheaply enough for the CPU renderer. Begin with a dielectric material, one light and fixed roughness values. Use a scalar microfacet evaluation as the quality and performance control for the lookup path. Render the existing diffuse-only path alongside both to isolate the cost and appearance of adding the effect. Keep geometry, light trajectory, exposure and tone mapping fixed. Start with a deterministic material swatch, then use a Neon District close-up with the same light at fixed and moving camera poses.

Measure peak highlight error, highlight width, location and frame-to-frame changes, along with linear-light RGB error, lookup-table memory and frame-time percentiles. Test grazing angles and very smooth surfaces explicitly. Preserve color for unaffected materials and require matching depth across all variants. Gather shading-only and end-to-end timings separately. Microfacet specular shading and material roughness are established prior art. [Cook and Torrance reflectance model](https://graphics.pixar.com/library/ReflectanceModel/paper.pdf), [Khronos glTF PBR materials](https://www.khronos.org/gltf/pbr/)

**FX-002 · Lighting softening.** Use a full-resolution depth-aware filter over the lighting contribution as the control. Compare with separable and reduced-resolution versions. Measure edge leakage across nearby and distant objects, visible flicker and render cost.

**FX-003 · Texture filtering.** Use the existing procedural stone as an initial texture. Compare the current point sampling with filtered samples against a supersampled reference. Measure texture detail and temporal shimmer during a camera sweep.

For both tracks, record hardware, compiler and flags, deterministic input, warmup and repeats, median/p95/p99, memory, correctness, limitations and conclusion. Exclude setup and validation from timing and report unavailable hardware counters explicitly.

### Initial native-resolution baseline

The current CPU redraw provides a starting cost for HD-001 and a diffuse/emissive reference for FX-001. This run asks how much native output resolution changes render cost before any experimental effects are added. It uses the M 520 at 2.40 GHz, GCC 16.2.1 and the existing Release build with `-O3 -DNDEBUG -std=c++20`. Three runs per scene and resolution used ticks 0–29 after 10 warmup frames. Values are ranges across the three runs.

| Scene | Output | Median ms | p95 ms | p99 ms | Payload MiB |
|---|---|---:|---:|---:|---:|
| The Horizon | 1366×768 | 11.86–12.11 | 12.68–16.65 | 13.11–17.95 | 9.63 |
| The Horizon | 1920×1080 | 19.93–20.04 | 20.96–27.47 | 22.70–28.68 | 17.45 |
| The Neon District | 1366×768 | 18.35–18.73 | 19.02–24.96 | 19.05–25.48 | 8.13 |
| The Neon District | 1920×1080 | 30.96–31.43 | 33.58–40.53 | 40.82–42.25 | 15.95 |

```sh
for room in tc-04 tc-05; do
  for size in 1366x768 1920x1080; do
    for repeat in 1 2 3; do
      ./build/dre_chamber_bench --room "$room" --detail 2 --size "$size" \
        --seed 12345 --tick 0 --frames 30 --warmup 10
    done
  done
done
```

Color and depth checksums matched across repeats of each scene and resolution. Higher resolution raised the median in both introductory views. Payload counts scene and renderer buffers. Timings exclude setup, checksum and SDL presentation. Hardware counters were unavailable in this run. The window covers only the first half-second of each scripted view, so the tail estimates describe this short sample. Candidate effects, quality comparisons and full-route timing are pending. [Raw runs](results/HD-FX-BASELINE-M520.csv)

### HD-001 and FX-001 microscope runs

Build `dre_hd_fx` through CMake. It exercises both candidates on deterministic synthetic fixtures at native output dimensions. The HD fixture combines moving silhouettes, low-frequency surfaces, a high-frequency surface and a thin emissive strip. The input visibility plane records owner and inverse depth before shading and is read-only in every mode. The adaptive path preserves exact output on the two protected materials. The FX fixture uses moving analytic swatches at roughness 0.10, 0.20, 0.40 and 0.70. Scalar and lookup modes share diffuse, visibility, masking and Fresnel terms. The lookup changes only the GGX distribution term, with 2,049 entries per roughness and linear interpolation on a square-root coordinate.

```sh
cmake --build build --target dre_hd_fx
for repeat in 1 2 3; do
  ./build/dre_hd_fx hd 1366 768 12
  ./build/dre_hd_fx hd 1920 1080 12
  ./build/dre_hd_fx fx 1366 768 12
  ./build/dre_hd_fx fx 1920 1080 12
done
```

The kernel timings include block classification and output stores. They exclude fixture generation, control validation, table generation and presentation. Each case uses four warmup frames and 12 measured frames. The M 520 Release build uses GCC 16.2.1 and `-O3 -DNDEBUG -std=c++20`. Payload includes the visibility and output planes and the lookup table where applicable. Validation planes are outside the timed kernel. Hardware counters were unavailable. The output is linear luminance, so error is reported in luminance units rather than RGB. [Raw runs](results/HD-001-FX-001-M520.csv)

At 1920×1080, HD-001's adaptive 0.002 setting evaluated 68.5% fewer samples. Median kernel time was 37.93–38.21 ms versus 89.97–90.94 ms for full-rate shading. Edge MAE was 0.000133, versus 0.165441 with unconditional sharing. A tolerance of 0.001 admitted no blocks and raised median time. This fixture supports keeping the classifier for a scene-level test with measured footprint and ownership bookkeeping costs.

At 1920×1080, FX-001's table (32,784 bytes) produced mean absolute error of 0.00000298 and maximum absolute error of 0.103516 in linear luminance units. It slowed every paired median at both resolutions. At 1920×1080 the scalar median ranged from 85.65 to 96.59 ms and the table from 103.86 to 112.25 ms. Keep scalar evaluation as the control for scene work. Twelve samples make p95 and p99 both select the maximum. The largest FX lookup sample was 235.09 ms.

These results describe synthetic kernels on the M 520. The World Laboratory now exposes live variants through the [F5–F8 controls](chamber/WORLD_LAB.md#live-render-comparisons). Automated scene-level benchmarks, RGB and highlight-shape measurements, softening and texture filtering remain open.

Validation commands

```sh
ctest --test-dir build --output-on-failure -j 2
ctest --test-dir /tmp/dre-detail-debug --output-on-failure -j 2
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 ctest --test-dir /tmp/dre-detail-san \
  -R 'microscope_(hd|fx)_' --output-on-failure
```

The Debug and sanitizer builds used `DRE_DISPLAY=OFF`. Leak detection was disabled in the sandbox for the targeted ASan/UBSan run.
