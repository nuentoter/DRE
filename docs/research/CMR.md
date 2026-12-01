# CMR — Compactified Metric Rendering

CMR is a CPU backend with its own renderer, field representation, acceleration structure and intersection kernel. It runs inside the existing World Lab viewport and shares its camera basis, movement inputs, SDL software presentation and bitmap UI. The normal room and its renderer remain available when you exit CMR.

## Opening the lab

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build -j2
./build/dre_chamber --cmr --size 1366x768
```

From World Lab, click the green **CMR** button beside **Setup Menu**, press **C**, or choose **C CMR Backend** from Setup Menu. **C** or **Esc** returns to World Lab. **E** hides or shows the CMR controls and releases or captures the mouse. With controls hidden, use the ordinary mouse look and **WASD** to fly. On the panel, click the left or right half of a row, or use **Tab**, the arrow keys and **Enter**. **F8** holds or resumes the animation clock and **F10** cycles diagnostics. The physical rail is part of the 3D scene, so the reciprocal-depth diagnostic replaces its material and label colors. The shaded, depth and wireframe HUD selector uses opaque fills after the scene, preserving a consistent visual reference without changing the diagnostic itself. Press **M** to click its three positions with a free pointer or press **F10** to cycle them.

| Tab | Controls |
| --- | --- |
| Engine | Select a test environment, start or hold time, reset phase and time, restore recommended defaults, save or recall one local preset, change repetitions, set an optional adaptive LOD budget in milliseconds, and control held-frame reuse. |
| Phase | Toggle harmonic geometry. Change phase in 5° steps, compactification radius, angular speed, harmonic count (0–32), amplitude, base frequency, spatial scale and reduction. Toggle material modulation separately. |
| Metric | Set signed anisotropy, coupling strength and the coupling vector’s components. Toggle spatial deformation independently. Enable bounded curved rays, then adjust integration step length and step limit. |
| Render | Choose a diagnostic, compiled world-space, compiled local-space or direct-trig evaluation, plan retention, adaptive harmonics, analytic or numerical normals, traversal limit and tolerance, internal resolution, worker count and optional shadows. Conservative traversal is enforced for harmonic fields. |

The recommended starting scale is 25% at 1366×768 and 50% at 640×480. Use the Render tab to change it. Preset save is explicit. The file is `cmr-preset-v1.txt` under SDL’s `DRE/WorldLab` preference directory, normally `~/.local/share/DRE/WorldLab` on Linux. Load validates the entire record before replacing current parameters. It restores settings, including the phase knob, rather than a moment in the animation clock.

**Reuse Held Frame** starts enabled in the Engine tab. Consecutive frames with the same camera, controls, animation time and render target reuse the ray-traced pixels. The viewport still draws the HUD and presents the image. When the footer says **FRAME REUSED**, it reports zero field evaluations for that frame. Disable reuse for manual renderer timing on a stationary scene. The per-frame reuse check defers to timed LOD and cache-history views. The renderer recompiles or draws normally after camera motion, changes to settings or resolution, and a return from another backend.

The footer reports measured frame interval, CPU pixel rendering time, field evaluations per frame and per primary ray, highest evaluations on one ray, exhausted primitive queries, highest active harmonic count, plan cache hit rate and compilation time. The detail line shows scene and plan payload and curved-ray segments. Curved rays add a summed worker duration for integration and segment traversal. It is aggregate worker time and can exceed the wall-clock frame duration. Field evaluations include normal probes and optional secondary shadow queries. An exhausted query means the configured iteration limit or floating-point progress bound was reached without resolving the candidate. It is not a count of proven missing surfaces.

## Field and metric

Kaluza introduced an extra coordinate in a unification model. CMR borrows the compact periodic coordinate and coupled metric structure as representation choices for graphics. Time is an ordinary input. There are no field equations, gravitational dynamics or relativistic propagation. [Kaluza’s 1921 paper, English translation](https://arxiv.org/abs/1803.08616)

For a primitive centered at `c`, the compiler forms local coordinates `q = S⁻¹ Rot⁻¹(p − c)`. `D(q)` is the exact local Euclidean sphere or box distance. Harmonic displacement uses

```text
F(q,t,θ) = D(q) + a Σ[n=1..N] cos(n f (θ + γt + W·q) + .73 n²) / n²
```

Here `a` includes per-primitive harmonic weight, `f` is the integer frequency multiplier and `W` combines the authored local direction and optional directional coupling. The coupled path uses `W = spatialScale · direction + κA/R`. The positive-definite spatial metric experiment is `|S⁻¹ dx|² + R²(dθ + κA·dx)²`, with positive `R` and positive diagonal scales. The default has identity spatial scaling. Anisotropy changes the local coordinate transform before the field is sampled. Architectural reference primitives have zero harmonic weight and stay fixed. The coupled phase is a graphics parameterization of the connection, independent of the separate conformal curved-ray experiment.

| Reduction | Result |
| --- | --- |
| Fixed | Slice at the phase knob everywhere. Constant-phase spherical slices use a quadratic intersection in the specialized path. |
| Spatial | Add a position-dependent authored phase. |
| Time | Add the animation clock to the global phase. |
| Average | Integrate over a full period. The harmonics integrate to zero, leaving the base field. This averages field values. |
| Truncated | Use spatial phase with the first two terms at most. |
| Coupled | Combine spatial phase, directional coupling and the animation clock. |

The same harmonic contribution can drive displacement, color and highlight exponent. The shader retains explicit primitive albedo and a directional illumination model. The displacement gradient is analytic away from sphere centers and box creases. At a box crease the analytic evaluator chooses one valid one-sided normal. Numerical normal probes are a separate diagnostic control. Object collision against a reduced field is outside this milestone.

## Compilation and traversal

Scene preparation folds user controls into compact field descriptors, shares a table of normalized coefficients across primitives, drops absent harmonics, computes conservative world bounds and builds a median-split BVH. The specialized evaluator uses two transcendental evaluations and a recurrence per nonconstant sample. Direct evaluation uses trigonometry per harmonic. Zero-harmonic ellipsoids and boxes use analytic intersection in the specialized path. Phase, camera, debug modes other than Base, worker count and animation time can change without rebuilding the plan. A rotating cube uses a conservative rotational bound and updates its two orientation scalars once per frame. Scene ID, repetition count or field parameters invalidate the plan.

The renderer intersects a ray with bounding slabs, then advances through each candidate using `.999 |F|/L`. `L` bounds the directional derivative from the transformed base field and the sum of harmonic derivative amplitudes. Both signs of the field are handled, including rays that start inside. Every traversal has a finite iteration limit. Thin features can merge at the requested tolerance, and near tangencies can exhaust the budget. High frequencies and amplitudes are especially costly. Exhausted queries remain visible in telemetry. Adaptive LOD fades the last harmonic continuously according to projected sample pitch and field frequency. The optional budget adjusts that cutoff gradually from measured prior-frame time and is disabled in deterministic experiments.

Curved rays are optional and off by default. They approximate the ray equation for a controlled conformal metric with `log(index) = .12 sin(.55 x)`, using bounded piecewise-linear segments. Each segment uses ordinary conservative field traversal. The sampled path approximates the continuous geodesic. Its accuracy depends on segment length, step limit and local curvature. Preview shadows only test other primitives and use straight rays. Pixel output is split into disjoint horizontal bands across up to four CPU workers. The implementation uses scalar C++20 and has no mandatory SIMD ISA, GPU or SDL dependency in the headless backend.

## Test environments

| ID | Fixture |
| --- | --- |
| K-001 | Compact Sphere on a pedestal. Scrub phase to see continuous displacement. |
| K-002 | Harmonic Cube with a nonzero yaw. The base box remains piecewise sharp. |
| K-003 | Throne Chamber with a brick wall, columns, tiled floor, throne and an independently rotating cube. Start animation to spin it. |
| K-004 | Invariant Corridor with bounded repeating bays. Compare plan retention on and off. |
| K-005 | Living Material with animated geometry and correlated material values. |
| K-006 | Infinite City experiment. A finite 1–32-block street uses deterministic repeated cell generation and BVH bounds. |
| K-007 | Metric Chamber with a reference grid. Compare straight rays, anisotropy and curved paths independently. |
| K-008 | Dimensional LOD Gallery with repeated spheres at increasing depth. Compare the LOD and harmonic diagnostics. |
| K-009 | Material Coupling Gallery with authored stone, wood, brick, metal, fabric and organic palettes and phase directions. These are procedural samples. |
| K-010 | Comparative Benchmark fixture. The chamber reference rasterizer and CMR consume the same axis-aligned primitives, albedos and camera. Their illumination sampling and background differ. |

## Comparative experiment

Run the headless validation and performance suite from a Release build. The benchmark compares direct trigonometry with recurrence, rebuilt versus retained plans, repeated versus shared material sampling, LOD, the metric toggle, curved rays, worker count and the conventional raster fixture. It records timing percentiles, scene and runtime storage, color and reciprocal-depth error, coverage differences, exhausted queries and checksums. Setup, oracle rendering, error comparisons and presentation are excluded from timed regions. Summary fields marked as zero for the control represent a self-comparison. Hardware counters were not collected.

```sh
./build/dre_cmr_bench 160 90 16 4
ctest --test-dir build -R 'cmr_' --output-on-failure
```

### Core i5 M 520 results

Two sequential Release runs used 160×90, 16 measured frames after four warmups per case. The Intel Core i5 M 520 at 2.40 GHz reports four logical processors and 7.55 GiB RAM. Linux 7.2.14-arch1-1, GCC 16.2.1, `-O3 -DNDEBUG`, with floating-point contraction disabled for the renderer and field evaluator. The p95 and p99 of 16 samples both select the maximum. Timing on this machine varied substantially between passes.

| Experiment | Control median ms | Candidate median ms | Candidate p95/p99 ms |
| --- | ---: | ---: | ---: |
| Harmonic evaluation | 37.5–49.6 | 13.3–15.2 | 15.7–27.7 |
| Corridor plan | 20.6–34.4 | 20.9–49.7 | 28.4–104 |
| Material sampling | 9.93–11.7 | 9–9.82 | 11.3–17.8 |
| Harmonic LOD | 19.5–20.7 | 16.3–21.8 | 27.2–75.6 |
| Metric deformation | 19.2–30.6 | 17–18.7 | 30.8–33.2 |
| Ray path | 12.5–20.8 | 498–543 | 676–824 |
| City parallelism | 50.1–51.1 | 30.2–40.6 | 51.1–86.2 |
| Plain boxes | 0.13–0.133 | 9.53–12 | 16–17.4 |

- **Recurrence and analytic primitives.** The specialized path cut the median by about 65–69% in the 16-harmonic sphere scene. This switch also enables exact intersections for the surrounding base shapes, so the result measures both changes. RGB was identical, and mean reciprocal-depth error was below 1×10⁻⁹. Both paths reported 288 exhausted primitive queries over 16 frames.
- **Material reuse.** Sharing the contribution eliminated 123,630 field evaluations over 16 animated frames. RGB and reciprocal depth matched the resampling control. Paired median reductions were about 9–16%.
- **Invariance.** The retained corridor plan skipped about 0.10 ms of measured compilation per frame and matched the rebuilt images. Frame medians did not improve in these two runs. The repeated city scene used 53,248 bytes of source primitives at 32 blocks, plus 163,584 bytes of compiled field, BVH and LOD storage. Four workers reduced both paired medians, with mixed tail behavior.
- **LOD and deformation.** Filtered LOD reduced the active harmonic ceiling. It changed color by 0.607 levels per channel on average, changed coverage on 432 pixel-frames and increased exhausted queries from 736 to 976. It had a mixed impact on frame times. Anisotropy changed coverage as intended. The geometry changed, so the timing difference does not isolate an arithmetic speedup. Curved rays were much more expensive and omit geometry beyond their integration horizon.
- **Conventional control.** K-010 had zero coverage disagreements at this resolution and a mean reciprocal-depth difference of about 2.22×10⁻⁶. The rasterizer was substantially faster. Different lighting and background produced a 17.2-level mean RGB difference. Source payload was 416 bytes for CMR and 464 bytes for the raster scene. Including framebuffer and renderer storage, CMR used 117,152 bytes and the raster path used 115,976 bytes. This case does not establish a memory benefit from compactification. It needs a tessellated, comparable-quality displacement control for that hypothesis.

The comparisons support the local recurrence and shared-sample optimizations on these workloads. They do not establish a general rendering advantage from compactification. [Raw timing, error and memory measurements](results/CMR-M520.csv)

## CMR-PERF-001 Phase folding and local ray sampling

The hypothesis was that a phase uniform in space can be evaluated once per field and frame, and that applying a field's affine transform once to a ray might be cheaper than transforming every sample. Both are standard forms of invariant code motion. The folding control evaluates the phase at each required sample. The local-ray control builds each sample in world space and transforms it. The candidates use the same harmonic recurrence, geometry, worker counts, coverage tests and shading.

Each Release case used 160×90, six warmup frames and 28 measured frames with the hardware and flags above. Two passes ran in the same order. The animated cube and deformed Living Material use deterministic time steps. The sphere alone uses one worker and the Living Material and LOD use two. The benchmark's fixed and animated folding pair also use one worker. Timings include CPU frame preparation and rendering. Oracle rendering, output validation and presentation are outside the timed region. Hardware counters were not used in the comparisons. The observed tails vary between passes.

```sh
./build/dre_cmr_bench 160 90 28 6 --local
./build/dre_cmr_bench 160 90 28 6 --constant
```

| Workload | Control median ms | Candidate median ms | Candidate p95 ms | Candidate p99 ms |
| --- | ---: | ---: | ---: | ---: |
| Fixed sphere, folding | 19.54–20.99 | 11.76–12.21 | 17.65–20.73 | 18.29–23.06 |
| Animated cube, folding | 15.63–16.79 | 12.35–13.41 | 13.72–18.96 | 13.74–32.72 |
| Spatial sphere, local rays | 16.40–16.68 | 16.62–17.32 | 24.86–36.41 | 34.44–43.80 |
| Deformed Living Material, local rays | 20.46–30.12 | 15.97–16.28 | 26.69–30.07 | 35.03–35.89 |
| LOD gallery, local rays | 23.82–25.01 | 22.42–25.12 | 40.11–47.93 | 56.23–69.05 |

Both candidates matched color and reciprocal depth throughout these fixtures, with zero coverage disagreements. Phase folding saved 59,220 field evaluations on the fixed sphere. On the animated cube it replaced the harmonic evaluation inside each sample with one value prepared per frame. The cube's geometry still takes the same traversal steps, so its field evaluation counter increases by 28 for preparation. The two folding pairs used the same storage in both arms, with 416 bytes of source geometry and 116,800 bytes for the compiled plan and output buffers.

Phase folding improved both medians in both passes, so it remains enabled in compiled mode. It applies only when the compiled spatial wave is exactly zero. Local-space sampling had mixed timings and is selectable as **Compiled Local** in the lab. **Compiled World** remains the default. Persistent worker scheduling remains open work. [Raw paired measurements](results/CMR-PERF-001-M520.csv)

## CMR-PERF-002 Detail and traversal comparison

The **Render → Harmonic Detail** control offers four modes. **Full** retains all requested harmonics and is the default. **Adaptive** uses the continuous projected-scale cutoff. **Adaptive Fast** evaluates the same adaptive field and tightens ray steps using only its active terms. **Adaptive Fine** doubles the permitted cutoff before clamping to the authored count. The additional detail raises the highest retained spatial frequency. It still uses the fractional weighting on the last admitted term and may retain frequencies that alias on a given view. The preset reader accepts CMR1 and CMR2 alongside the new CMR3 format.

The derivative bound follows the triangle inequality for the harmonic sum. For a cutoff `c` and harmonic index `n` starting at one, the coefficient weight is `clamp(c − (n − 1), 0, 1)`. The ray-direction derivative adds the sum of the weighted `n × |amplitudeₙ|` terms times the local phase speed to the base field's Lipschitz bound. This is a standard truncation-aware bound. The renderer prepares it once per active field per frame. The BVH keeps the original conservative bounds, so changing the cutoff requires no geometry rebuild. The different step sizes can terminate at different points inside the hit tolerance.

The moving K-008 route uses 24 harmonics, spatial scale 6, two workers, 160 traversal iterations and the default surface epsilon of 0.002. Each size used two passes of 24 measured frames after five warmups on the M 520 with the same compiler and Release flags above. Camera translation, yaw and phase advance deterministically. Full detail is the appearance control for Adaptive and Fine. Fast compares against a separately timed Adaptive case with the same cutoff. CPU timing includes scene preparation and ray tracing. Error, oracle rendering and I/O run outside the timing. Hardware counters were not collected.

```sh
./build/dre_cmr_bench 160 90 24 5 --detail
./build/dre_cmr_bench 320 180 24 5 --detail
```

| Internal size | Full median ms | Adaptive median ms | Fast median ms | Fine median ms |
| --- | ---: | ---: | ---: | ---: |
| 160×90 | 15.53–15.75 | 11.67–13.65 | 9.97–11.48 | 12.73–12.87 |
| 320×180 | 65.51–73.54 | 44.99–48.45 | 41.76–44.32 | 49.66–54.97 |

- **Speed.** At the same cutoff, the tighter bound cut field evaluations from 1,140,467 to 690,248 at 160×90 and from 4,459,712 to 3,167,408 at 320×180. Exhausted queries fell from 41 to zero and from 98 to four. Aggregate comparisons still show scheduling variation. The repeat Adaptive control alone measured 12.55–13.36 ms and 58.20–59.06 ms at the two sizes.
- **Fast-mode fidelity.** Mean color error versus its Adaptive control stayed below 0.005 levels per channel. Coverage changed at seven pixel-frames at 160×90 and twenty at 320×180 across the 24 frames. Maximum color error reached 208 levels in isolated samples. The variant preserves the field definition and changes the sampled hit; exact image comparisons should use the same bound.
- **Fine-mode fidelity.** Against Full detail, Fine reduced mean RGB error from 0.500 to 0.305 levels at 160×90 and from 0.305 to 0.205 at 320×180. Coverage disagreements fell from 253 to 132 and from 488 to 225 pixel-frames. The mean frame-to-frame change in signed RGB error fell from 0.354 to 0.269 and from 0.268 to 0.220. The temporal measure operates in screen space and includes occlusion changes.
- **Limits.** Full detail defines the reference field and uses the same finite tracer. It still reported 17 and 52 exhausted queries. This route does not establish perceptual equivalence over the other scenes, nor does it certify tangent hits. [Raw timing percentiles, memory, and image errors](results/CMR-PERF-002-M520.csv)

## CMR-PERF-003 Bounded grazing retry

**Metric → Silhouette Quality → Retry** extends a straight primary query by up to 96 evaluations after it reaches the regular traversal limit. It continues from the next already computed conservative sample. Analytic intersections, finished marches, shadow rays and curved-ray segments keep their original limits. The footer reports retry and recovered-hit counts on rendered frames. The option is off by default. CMR4 presets save it and previous formats retain their original behavior.

The hypothesis was that difficult silhouettes could approach the output from a 256-step trace with less total field work and a lower per-query cap. Extending a sphere-tracing iteration limit is an established technique. Both arms preserve the same distance bound and epsilon. The unit test checks that resuming produces the same sample sequence as a matching single budget. The 256-step reference is a finite numerical comparison using the same surface epsilon and field. It reported no exhausted queries in these fixtures.

K-002 and K-008 use the same deterministic camera and time sweep as CMR-PERF-002, 24 harmonics, spatial scale 6, two workers, default epsilon 0.002 and full harmonic detail. Each resolution used two passes of 24 measured frames after five warmups. The M 520, compiler, Release flags, timing boundaries and screen-space error calculation match CMR-PERF-002. Hardware counters were not collected. The comparison reuses the same framebuffer and adds no per-ray or per-pixel storage.

```sh
./build/dre_cmr_bench 160 90 24 5 --grazing
./build/dre_cmr_bench 320 180 24 5 --grazing
```

| Scene and internal size | 64-step median ms | 64 + retry median ms | Retry p95 ms | Retry p99 ms | Coverage disagreements vs 256 steps |
| --- | ---: | ---: | ---: | ---: | ---: |
| K-008, 160×90 | 14.49–14.86 | 15.58–21.35 | 21.53–31.34 | 29.41–35.28 | 271 → 6 |
| K-008, 320×180 | 62.53–62.94 | 59.30–61.85 | 67.37–101.72 | 70.35–136.10 | 1027 → 10 |
| K-002, 160×90 | 9.59–10.08 | 9.96–12.51 | 15.34–17.91 | 15.78–25.43 | 329 → 6 |
| K-002, 320×180 | 38.04–38.41 | 39.75–41.45 | 52.57–66.94 | 53.60–84.42 | 1274 → 12 |

At 320×180, exhausted queries fell from 4,674 to 52 in the gallery and from 3,051 to 29 on the cube. The retry recorded 2,298 and 1,861 recovered primitive hits, respectively. Some of those hits overlapped already covered pixels, so recovery counts differ from coverage corrections. Mean RGB error against the reference dropped below 0.002 levels per channel in all four comparisons. Sparse differences remained, with a maximum error of 180 levels across the two resolutions and scenes.

Total evaluations increased by 1.7–2.5% against the 64-step control. The modest work increase did not translate into a stable wall-clock percentage in these runs. The retry is a quality option. It does not certify tangent hits or eliminate differences beyond the extended budget. [Paired timings, memory, and error measurements](results/CMR-PERF-003-M520.csv)

## CMR-PERF-004 Independent contact audit and refinement

**Metric → Silhouette Quality** cycles through **Off**, **Retry** and **Refine**. Off remains the default. Retry preserves the CMR-PERF-003 behavior. Refine adds a slope-aware tolerance after a straight primary ray meets the ordinary hit threshold. If the stricter search terminates without a hit, it reuses the first hit accepted by Retry. The HUD reports those fallback hits as **BACKUP**. CMR5 presets preserve this choice. Earlier presets retain their Off or Retry setting.

The hypothesis was that a small field residual can still give a large depth error when the directional derivative is shallow. Slope-aware root tolerances and bisection are established techniques. Refine evaluates the slope only inside the ordinary hit threshold and uses `epsilon × clamp(abs(∇F · rayDirection), 0.125, 1)` as the local tolerance. This is a first-order estimate. The same conservative steps and retry limit apply. The accepted hit can still be influenced by curvature, nearby crossings and the fallback.

The headless audit brackets sign changes on uniform grids of 512 and 2,048 divisions and bisects each first bracket for 24 steps. This independent root search samples the same signed field. The test excludes disagreements between grid resolutions. Two box rays were flagged at 40×36. Signed crossings support the reference depths. Agreeing empty samples cannot certify tangencies or crossings narrower than both grids. The CSV's `false_hits` column counts hits with no sampled reference crossing. The unit tests separately check an analytic grazing miss inside the bounding box, a shallow crossing and the fallback.

Two passes at each grid size used 24 timed batches after five warmups. Each batch traces the entire grid at two phases on standalone sphere and box fields with 24 harmonics, base frequency 3, spatial scale 6, yaw 0.38 radians and anisotropy 0.38. Compared modes use epsilon 0.002. Retry, slope-only and Refine use the same 64 + 96 limit. Timing excludes the dense reference, checksum and CSV output. The M 520, compiler and Release flags match the preceding experiments. Hardware counters were not collected.

```sh
./build/dre_cmr_bench 32 28 24 5 --contact
./build/dre_cmr_bench 40 36 24 5 --contact
```

| Shape and ray grid | Retry mean depth error | Refine mean depth error | Missed crossings in either mode | Retry / Refine median ms |
| --- | ---: | ---: | ---: | ---: |
| Sphere, 32×28 | 0.003299 | 0.001942 | 0 | 10.06–12.17 / 12.62–15.56 |
| Sphere, 40×36 | 0.003471 | 0.001987 | 1 | 16.07–19.92 / 18.17–22.84 |
| Box, 32×28 | 0.003075 | 0.002908 | 7 | 10.88–11.67 / 11.82–11.98 |
| Box, 40×36 | 0.003297 | 0.002417 | 18 | 17.37–18.06 / 19.16–20.00 |

Compared with Retry, Refine kept the same counts of missed crossings and unconfirmed hits, and improved mean depth error in each case by 41–43% for spheres and 5–27% for boxes. It used 7.5–9.5% more field evaluations, including slope evaluations. Wall-clock timings varied. Maximum depth errors were still large for some retained hits. The slope-only research control had lower maximum errors on this fixture and missed additional reference crossings. Refine remains an opt-in lab profile. [Paired timing percentiles, fixture memory, and ray errors](results/CMR-PERF-004-M520.csv)

The [cross-renderer matrix and CMR-PERF-005 phase table report](DIFFERENTIAL_MATRIX.md) compare where periodic evaluation can be reused and where independent renderer controls remain useful.

## Development checklist

- [x] Opaque view controls, backend switching and a collapsible CMR panel
- [x] Compact field, six reductions, conservative traversal and K-001 through K-010
- [x] Analytic normals, directional coupling, material sharing, bounded curved rays and measured diagnostics
- [x] Retained dimensional plans, adaptive harmonic cutoff, scalar multithreading and comparative CSV benchmarks
- [x] Held-frame reuse, phase folding, and paired local-space traversal measurements
- [ ] Persistent worker scheduling, explicit SIMD kernels and field-only recurrence isolation
- [ ] Extracted-mesh comparison at matched displacement and shading, plus large repeated-structure compression tests
- [ ] Collision against reduced geometry and certified intersection refinement near grazing rays
- [ ] Temporally stabilized LOD validation and curved-ray accuracy against a finer numerical oracle

## Validation

The headless correctness test covers wrapping, zero harmonics, positive metric length, gradient agreement, direct and accumulated evaluation, entry and exit rays, tangent and clipping cases, explicitly exhausted traversal, invalid input, cache invalidation and identical output across worker counts. It renders all ten test environments. The SDL regression draws the view selector over black and white backgrounds and checks all three hit targets. The X11 walkthrough selected all three diagnostics, entered CMR, selected a fixture, saved and reloaded the preset, and returned to the existing renderer. Leak detection was disabled for the sandboxed ASan/UBSan run.

```sh
ctest --test-dir /tmp/dre-menu-layers-release --output-on-failure
ctest --test-dir /tmp/dre-menu-layers-debug --output-on-failure
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 \
    ctest --test-dir /tmp/dre-menu-layers-san --output-on-failure
SDL_VIDEODRIVER=dummy /tmp/dre-menu-layers-release/dre_chamber --cmr --size 1366x768 --smoke
```
