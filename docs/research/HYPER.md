# DRE-HYPER

HYP-001 adds a bounded, scalar higher-dimensional geometry subsystem. HYP-SCENE-001 is a small enclosed room with a pedestal, inspected using the existing World Lab camera and SDL software viewport. The headless benchmark uses the same scene and CPU renderer. The old floating objects have been removed from ordinary rooms.

## Entry and controls

From World Lab, click the physical red **4D** button, select **H HYPER** in the graphics panel, or press **H**. In the chamber, **E** releases or captures the mouse and opens or closes the control grid. Click either half of a tile to step backward or forward. **H** returns to World Lab.

| Keys | Action |
| --- | --- |
| J / I | Choose hypersphere, tesseract or 5-cell / choose section, orthographic projection or perspective projection |
| [ / ] | Change W in the slicing frame |
| O / comma or period | Select one of six rotation planes / change the angle |
| L / equals | Change projection eye distance / radius or scale |
| F11 / F12 | Toggle rotation / change speed |
| F8 / N | Hold or resume time / advance one tick |
| T / Backspace | Change sphere tessellation / reset geometry and rotation |
| C | Switch between full generation and exact mesh caching |
| F10 / U | Cycle shaded, depth and triangulated wireframe / change internal render scale |

Use **Shift** for reverse steps on single-key numeric controls. The closed chamber and colored 3D reference blocks remain as the geometry changes.

## Design and numerical conventions

- `include/dre/hyper/math.hpp` provides fixed-size scalar vectors and matrices with a floating-point type parameter. Tests instantiate dimensions 2–8 and use long double for the generic path. The geometry providers use the fixed-size double path for 3D and 4D.
- `geometry.hpp` and `hyper_geometry.cpp` own provider metadata, convex incidence, transformations, intersections, mesh extraction and cache dependencies. The convex providers have explicit vertices, edges, faces and cells. The hypersphere is an implicit Euclidean primitive. The adapter in `hyper_chamber.cpp` converts generated triangles to existing chamber surfaces.
- Coordinates are column vectors. Matrix storage is row-major. Apply active rotations in the order XY, XZ, YZ, XW, YW, ZW. Positive angles rotate the first axis toward the second. Rotating the object relative to the fixed W hyperplane controls the section orientation.
- Section mode intersects 4D edges with the plane and builds the 3D convex boundary. For a sphere, `sqrt(r² − w²)` gives the slice radius. Outside slices are empty. A tangent sphere section is a point and emits no triangles.
- Orthographic projection drops W. Perspective clips polytope edges at a positive distance from the 4D eye before dividing. The sphere projection uses its analytic silhouette when the eye is outside and clear of the near plane. It emits an empty mesh for closer eye positions. Convex hull tolerances use double precision and an absolute epsilon in the bounded experiment units.
- `sphere_distance` evaluates `length(x,y,z,w) − r`. On a slicing plane, its restriction is generally not the exact three-dimensional signed distance. The spherical slice can use the analytic slice radius for an exact 3D distance. General restrictions need conservative distance bounds or a different root finder. This slice ships a CPU triangle adapter and a numerical distance evaluator. Implicit raymarching, normal and bounds overlays, and a standalone 4D renderer are future work. No D4Stamp or SDF renderer entry point was present in the inspected local checkout.
- Retention keys on geometry and visual method parameters. Camera changes do not invalidate the mesh. Irrelevant inputs are canonicalized, including W for projections, eye distance for orthographic and sections, sphere rotations, and sphere-only tessellation for polytopes. A forced full rebuild follows the same mathematical path. Geometry is visual and non-solid.

Cross-section and projection of tesseracts are established techniques. [Higher Dimensional Graphics](https://diglib.eg.org/bitstream/handle/10.1111/cgf142614/v40i2pp051-063.pdf)

## HYP-001 benchmark protocol

Hypothesis. Exact dependency caching can save generation time for unchanged shapes. Moving slice parameters may make the lookup and retention overhead unproductive.

The scalar full-generation control and cache candidate render the same 32 measured frames after six warmup frames. Cases use 1 or 8 objects, a held pose or a deterministic W and XW sweep, each of the three visualization modes, and a 320×240 viewport. An optional object count from 1 through 16 overrides the default. The headless benchmark reports generation plus adapter time, CPU rendering time, total frame time, median/p95/p99, retained payload, cache hits/misses, invalidations, edge tests and final triangle count. Counters include warmup. Color and reciprocal-depth sequence checksums are validated outside timing. The output error column records zero on a passing exact checksum comparison. CSV and SDL presentation are outside the timed intervals. Hardware counters were not collected. The fixed-size scalar path needs no AVX.

```sh
cmake -S . -B /tmp/dre-hyper-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build /tmp/dre-hyper-release -j 2
ctest --test-dir /tmp/dre-hyper-release --output-on-failure
/tmp/dre-hyper-release/dre_hyper_bench > hyp-001.csv
```

## HYP-001 measurements

Two Release passes ran on the Intel Core i5 M 520 (four logical processors, 7.55 GiB RAM, GCC 16.2.1). The build used `-O3 -DNDEBUG`, with `-ffp-contract=off` for the geometry and renderer. Each pass contains 48 workload rows. The table shows ranges across the two passes for selected 8-object section workloads, in milliseconds.

| Shape and motion | Policy | Geometry median | Frame median | Frame p95 | Frame p99 |
| --- | --- | ---: | ---: | ---: | ---: |
| Tesseract, held | Full | 0.080–0.080 | 0.978–1.006 | 1.080–1.448 | 1.410–1.741 |
| Tesseract, held | Cache | 0.003–0.004 | 0.892–1.111 | 1.049–1.617 | 1.078–1.645 |
| Tesseract, moving | Full | 0.081–0.081 | 0.981–0.988 | 1.079–1.134 | 1.135–1.362 |
| Tesseract, moving | Cache | 0.081–0.081 | 0.989–1.006 | 1.146–1.282 | 1.179–1.765 |
| Hypersphere, held | Full | 0.430–0.453 | 1.820–1.862 | 2.052–2.390 | 2.060–2.455 |
| Hypersphere, held | Cache | 0.098–0.098 | 1.466–1.477 | 1.698–1.777 | 1.835–2.018 |

All paired color and depth sequences matched. The held 8-object tesseract cached 296 requests out of 304 including warmup. The moving section had no mesh hits in the measured sequence. The adapter still appends CPU surfaces every frame, so the geometry timing includes work after cache lookup. Payload tracks the peak of allocator capacities for the scene, renderer and mesh cache. It excludes allocator bookkeeping and transient generation scratch. Workload order was held constant across the two independent passes. Results describe this machine and the bounded chamber. [Raw CSV](results/HYP-001-M520.csv)

## Research queue

| Candidate | Hypothesis | Control and acceptance measure |
| --- | --- | --- |
| Dimensional Passage and traversal | A W interval can expose passages through real slices | Authored 3D room, sweep W and verify connected openings plus continuous clearance |
| Sliced collision | Bounds per slice can reject irrelevant hazards | Full analytic or mesh queries, compare missed contacts, latency and memory |
| Higher-dimensional indexing | Joint spatial and parameter bounds can prune searches | Repeated 3D queries, count false positives and measure query time and index size |
| E8 encoding | Lattice quantization can improve error per byte | Scalar and product quantizers, compare reconstruction error, bytes and decode time |
| Hyperbolic architecture | Intrinsic geometry can represent a larger navigable layout per descriptor | Euclidean procedural layout, compare descriptor size, coverage and path validity |
| Quaternionic terrain | Iterative 4D fields can produce compact organic geometry | Seeded 3D procedural terrain, compare bytes and generation time at matched image quality |
| Hopf flow fields | A compact field can preserve structured trajectories | Ordinary vector field, compare integration error and time per particle |
| Higher-dimensional world definitions | Slice-shared descriptors can reuse authored structure | Independent 3D rooms, compare storage and validated geometry across slices |
| Implicit spatial structures | Conservative field bounds can reduce evaluation | Exhaustive scalar evaluation, compare misses, queries and render time |
| Compression | Shared topology between slice events can cut storage and rebuild work | Baked meshes and full slices, compare error, bytes and replay throughput |
| Hybrid Euclidean/non-Euclidean environment | Local charts can preserve conventional rendering between specialized regions | Ordinary connected rooms, compare transition continuity, draw time and collision validity |
| Differential stress scene | Dirty-object tracking can scale beyond one mesh per cache | Deterministic object populations and full recomputation, compare exact color and depth, counters and peak memory |

The remaining registry families, SIMD, general implicit surface extraction, raymarch controls, incremental transforms and full topology-event caching are open research. The benchmark's bounded 1/8-object workload is the first stress fixture. [HYP-SCENE-002 Dimensional Passage](HYPER_PASSAGE.md) is playable with **B** from the pedestal chamber. A broader HYP-SCENE-003 remains a roadmap entry.

## Validation and repository scope

Genesis was already checked off in the local roadmap and had recorded GEN-001 through GEN-008 results. The current checkout passed a fresh short run of all eight experiments. Release passed 43 tests. Headless Debug and ASan/UBSan passed 36 tests each. The final geometry build also passed the focused Hypergeometry checks in all three configurations. The X11 walkthrough opened Hypergeometry through the lab graphics panel, switched the provider and projection modes, changed W, and returned to the lab without floating shapes.

```sh
/tmp/dre-menu-layers-release/dre_microscope --iterations 2 --warmup 1 --size 1024
ctest --test-dir /tmp/dre-menu-layers-release --output-on-failure
ctest --test-dir /tmp/dre-menu-layers-debug --output-on-failure
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 ctest --test-dir /tmp/dre-menu-layers-san --output-on-failure
```

The core targets were also built against the committed baseline in an archive checkout with SDL disabled. The local UI changes in `interactive.cpp`, `menu.cpp` and the chamber headers use the extensive existing World Lab modifications already present in the worktree. The focused commit contains the independently buildable core, CPU adapter, benchmark, tests and research record.
