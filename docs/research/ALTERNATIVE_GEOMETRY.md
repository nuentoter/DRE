# Beyond polygonal worlds

The World Lab now has three CPU engines whose native scene data consists of geometric primitives or continuous density. Each supplies its own first-person fixture, ray evaluator, color and reciprocal-depth output. The portal display samples these engines at low resolution and places a preview on the far wall. The chamber rasterizer draws that display as part of the hub.

| Experiment | Native representation | Rendering process | What to look for |
|---|---|---|---|
| ALT-001 Sphere Orchard | Colored spheres with centers and radii | Solve the quadratic for each ray-sphere interval and shade the nearest valid root | Intersections and silhouettes remain round at every viewing angle |
| ALT-002 Torus Reef | Four oriented torus signed-distance functions | Stride through a bounding sphere with conservative distance steps, then shade the closest torus | The wire view wraps bands around the curved surface. The Work view shows expensive grazing rays |
| ALT-003 Polynomial Nebula | Compact spherical density kernels with colored emission | Integrate the quadratic-in-squared-radius density along each clipped chord, then map total density to optical depth | Overlaps mix into a luminous volume and the support fades at the edges |
| ALT-015 Apollonius Vault | Multiplicatively weighted point sites | Solve the first ownership change on the ray as a quadratic crossing | Curved walls meet at bright cell junctions. **C** compares with sampled contacts. |

The nebula uses an order-independent weighted mixture followed by a single exponential opacity. Its depth diagnostic reports the nearest contributing support boundary. This is a deliberately simplified volume model. A front-to-back emission/absorption integrator can serve as a quality control. The torus kernel stops at 72 steps, so grazing rays can exhaust the budget. Sphere tracing and direct primitive intersection are established methods. [Hart's sphere tracing paper](https://3dvar.com/Hart1996Sphere.pdf), [Enhanced Sphere Tracing](https://diglib.eg.org/items/8ea5fa60-fe2f-4fef-8fd0-3783cb3200f0)

In Torus Reef, **B** toggles ALT-004's bounded traversal. Conservative sphere bounds skip roughly a third of the torus evaluations on the measured fixtures and preserve the shaded color and depth. The Work view shows the difference in evaluations. [Paired performance and exactness results](REEF_BOUNDING.md)

**J** toggles ALT-005's quartic intersection mode. The independent contact audit found coverage disagreements and occasional large first-hit depth differences during motion. [Contact audit and timings](REEF_CONTACTS.md)

**G** toggles ALT-006's hybrid mode. The fallback matched quartic coverage on the fixed, moving, and interior routes. It corrected the large exterior depth errors with fewer than 0.23% of moving rays sent to the quartic solver. Interior depth errors persisted. [Hybrid comparison](REEF_HYBRID.md)

**I** toggles ALT-007's exit guard. It eliminated depth errors above 0.1 units in both interior sweeps while invoking the quartic solver on 0.30–0.34% of rays. [Interior contact audit](REEF_EXITS.md)

**K** toggles ALT-008's Bound+Guard mode. It preserved Guarded's color, depth and fallback decisions at every tested frame. Exterior medians improved, while the bounds rejected zero work on either interior route. [Combined mode measurements](REEF_COMBINED.md)

**L** toggles ALT-009's Auto Guard. It chooses direct guarded traversal inside the reef's enclosing sphere and applies bounds outside. The crossing benchmark matched Guarded on every frame and exposed a long latency tail with both paths. [Admission experiment](REEF_ADMISSION.md)

ALT-010 broke down the crossing tail. The slowest repeatable frames spent about 7–8% of their profiled time in quartic fallback while performing over 3.2 million marching distance evaluations each. [Crossing latency profile](REEF_TAIL.md)

**N** toggles ALT-011's Squared mode. It skips the second square root for losing torus distance candidates, preserving Guarded's output. It lowered median crossing latency in all three pairs, with mixed p95 results. [Squared comparison benchmark](REEF_SQUARED.md)

**T** toggles ALT-012's Polynomial mode. It rejects losing distance candidates before either square root. On the crossing route it preserved Squared's output while reducing median and p95 latency in all three pairs. [Polynomial comparison benchmark](REEF_POLYNOMIAL.md)

**U** toggles ALT-013's Interval mode. It confines the march to merged torus bounds, reducing crossing steps by 51.4% with quartic reference coverage. The extra setup slowed both interior sweeps. [Ray interval benchmark](REEF_INTERVALS.md)

**O** toggles ALT-014's Auto Interval. A camera inside a torus tube uses Polynomial, and a camera in free space uses Interval. The occupancy test recovered interior render time, while the slow crossing frames still used intervals. [Admission results and next optimization experiments](REEF_INTERVAL_ADMISSION.md)

**Y** toggles ALT-017's Annular mode. It removes the central holes from the march intervals and lowered crossing p95 while matching quartic coverage. Interior sweeps remained slower. [Annular benchmark](REEF_ANNULAR.md)

**P** toggles ALT-018’s Auto Annular. It uses Annular in free space and Polynomial inside a torus tube. [Annular admission benchmark](REEF_ANNULAR_ADMISSION.md)

**H** toggles ALT-019’s Banded traversal. It clips the torus caps with tighter cylinders. Crossing steps fell 6.0%, while the added clipping increased frame time. [Banded benchmark](REEF_BANDS.md)

## Research directions

| Method | DRE experiment | Correctness and cost control |
|---|---|---|
| Local Lipschitz bounds | Replace globally conservative stepping in Torus Reef with a provable bound over a candidate segment. Track segments that can be skipped and fall back near uncertain contacts. | Compare signed crossings and first-hit depth against an interval or dense bracket oracle. Time bound construction and traversal together. [Segment Tracing](https://doi.org/10.1111/cgf.13951) |
| SDF tree pruning | Build region-local trees for repeated corridors. Retain each pruned tree until an edit changes its region dependencies. | Compare field values and first hits against the full expression tree. Measure pruning rebuild time and memory during repeated gate motion. [Lipschitz Pruning, Eurographics 2025](https://doi.org/10.1111/cgf.70057) |
| Sparse volumes and hierarchical Gaussians | Index compact kernels in a sparse brick lattice, then test hierarchical ellipsoids and analytic chord bounds. Include a fuller emission/absorption control before changing compositing. | Record missed contribution at brick edges, linear color error during a camera move, and the cost of updating active bricks. [Neural Sparse Voxel Fields](https://papers.neurips.cc/paper_files/paper/2020/hash/b4b758962f17808746e9bb832a6fa4b8-Abstract.html), [3D Gaussian Splatting](https://arxiv.org/abs/2308.04079), [Hierarchical Gaussian Representation](https://arxiv.org/abs/2406.12080) |
| Thurston geometries and quotients | Replace straight world-space rays with geodesics in a single quotient-space room. Fold ray state across identified boundaries and retain invariant geometry. | Match the Euclidean limit to a straight-ray control. Compare boundary crossings and near-hit distances to independent geodesic evaluations before measuring traversal. [Ray-Marching Thurston Geometries](https://arxiv.org/abs/2010.15801) |

Each prototype uses a different fixture. Comparing representation costs directly would require matching the geometry, lighting, and output quality.

## Running the lab

From World Lab, use the console's **Experiment** arrows or open the **Destination** page. Scroll or press the arrow keys to browse longer experiment lists. Select the engine under **Scene** and walk through the far wall. An experiment can also be staged from the command line.

```sh
./build/dre_chamber --portal-experiment 55 --size 640x480
./build/dre_chamber --portal-experiment 56 --size 640x480
./build/dre_chamber --portal-experiment 57 --size 640x480
./build/dre_chamber --portal-experiment 58 --size 640x480
```

Inside an engine, move with WASD and Q/E and look with the mouse or arrow keys. **1–4** switch engines, **R** resets the camera, **F10** cycles the six views, and **Esc** returns to the lab. **M** releases the mouse for the clickable view controls. The engine renders at up to 320 pixels wide before presentation scaling and reuses its last frame when engine, camera, view and tracing mode are identical. **Work** shows primitive, site or distance-field queries per ray. The reference rooms also offer **Contour** and **Edges** views, calculated from reciprocal depth. [Apollonius Vault controls and benchmark](APOLLONIUS_VAULT.md)

Recorded CPU and renderer studies are listed in the portal catalog. **G** or **F9** opens the selected experiment's results in the hub or its reference room. Genesis kernels run their live microscope previews. CMR fixture entries open the matching CMR workspace, and the Hypergeometry entries open the chamber or Dimensional Passage. Renderer-study entries preserve the recorded method and results as catalog notes. Build-time kernel switches can be selected when configuring CMake.

## CPU prototype measurements

The measurement asks how much work each prototype requires along a deterministic moving camera and whether the Depth view preserves the Shaded view's geometry. Shaded is the geometry control. Depth changes only pixel coloring. Each kernel rendered 36 measured frames after five warmups at 320×180. Each timed pass writes both output planes to preallocated buffers. Camera setup, checksums, output and SDL presentation were outside the frame timer. The probe ran three passes and reversed engine order on the middle pass.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build --target dre_chamber dre_geometry_lab_bench
taskset -c 1 perf stat -x, -e cycles:u,instructions:u -- ./build/dre_geometry_lab_bench
```

Core i5 M 520 at 2.40 GHz, logical CPU 1, turbo enabled, `schedutil`, Linux 7.2.14-arch1-1, 7.55 GiB RAM, GCC 16.2.1, C++20 `-O3 -DNDEBUG -ffp-contract=off`. Each frame had 460,800 bytes of pixel and depth payload. Primitive tables use 560 bytes for the shared Orchard/Nebula parameters and 352 bytes for Reef. The geometry kernels require no heap scratch. Total process counters across the capture were 21.33 billion user cycles and 21.37 billion user instructions, including warmup and hash work. [Raw moving-camera trials](results/ALT-001-003-M520.csv)

| Fixture | View | Median, ms | p95, ms | p99, ms |
|---|---|---:|---:|---:|
| Sphere Orchard | Shaded | 5.89–5.95 | 6.79–7.84 | 7.93–8.39 |
| Sphere Orchard | Depth | 5.59–5.62 | 6.12–6.31 | 6.13–6.40 |
| Torus Reef | Shaded | 16.86–16.94 | 17.55–19.13 | 18.37–19.19 |
| Torus Reef | Depth | 16.22–16.27 | 16.72–18.47 | 16.81–18.87 |
| Polynomial Nebula | Shaded | 7.23–8.37 | 8.05–9.60 | 8.06–9.97 |
| Polynomial Nebula | Depth | 7.08–8.47 | 7.89–11.29 | 8.07–11.51 |

Each view reproduced its color and depth hashes across all three passes. Shaded and Depth agreed on reciprocal-depth hashes, covered-ray counts and geometry queries for each engine. The headless check also covers fixed-pose replay, changed-camera depth, distinct diagnostic images and the analytic first hit at distance 7.12 for the orchard center ray. The torus budget and simplified blend make independent grazing and volume quality controls important for follow-up. The current trials characterize these fixtures at the interactive engine's rendering width.

## Validation

```sh
ctest --test-dir /tmp/dre-gfx020-candidate --output-on-failure -j 1
ctest --test-dir /tmp/dre-gfx020-debug --output-on-failure -j 1
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx020-san --output-on-failure -j 1
```

Release passed 49/49, including the SDL2 portal-preview smoke test. Headless Debug and ASan/UBSan each passed 40/40. Leak detection was disabled. The Release test tree kept the preceding GFX-021 build settings, including camera-ray reuse, packed depth, and the 16-row cutoff. The independent engine benchmark uses none of those raster kernels.

The X11 walk-through used `dre_chamber --portal-experiment 56 --size 640x360` and repeated with experiment 45. Virtual keyboard input switched to free flight for the crossing, selected the other two geometry engines, changed the view, and returned to the hub. Image checks confirmed backend entry, the reference HUD on return and distinct geometry and depth diagnostic frames.

The workspace Release build also passed `SDL_VIDEODRIVER=dummy ./build/dre_chamber --portal-experiment 56 --size 640x360 --smoke` and `./build/dre_geometry_lab_bench --check`. Ninja recovered the existing build log during the rebuild.
