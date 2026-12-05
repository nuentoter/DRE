# World Lab research categories

The start menu and portal console use F11/F12 to step through seven research tabs in process order. Click a tab to open it directly. F2–F8 adjust the same live settings shown in the room HUD. Arrow keys move through the open column in ranked order. Browsing categories keeps the current launch selection. GEN-001–008, MEM-001 and GFX-001 run local previews. HD-001 and FX-001 expose live controls. The other menu entries open summaries of recorded research on the Core i5 M 520.

The stages below follow the work from a room definition to the software window. CPU data and kernels support every stage. Retained state spans several stages and has its own column for experiments whose main question is what can survive into another frame.

| Menu | Process and scaling pressure | Ranked research directions |
| --- | --- | --- |
| Scene workload | Room builders create static and moving inputs, set detail and update state. Density, active objects and movement are independent workload axes. | **1. Moving World Lab (LAB-001).** Compare the same camera path across output resolutions and detail levels with active sparks. **2. Scene density.** Sweep room detail and active actors separately to locate the crossover between source count and pixel cost. **3. Fixed World Lab.** Keep this as the stable-view control for retained work. |
| CPU data and kernels | Data layout, access patterns and scalar/SSE2 kernels determine CPU throughput on the older target. Working-set size and access locality can change the result. | **1. Scalar vs SSE2 (GEN-005).** Compare equivalent hot loops and keep a scalar control. **2. AoS vs SoA (GEN-006).** Test layout where multiple passes consume the same fields. **3. Memory access (GEN-003).** Measure as the working set grows. **4. Branching (GEN-004).** Target hot branches after profiling. **5. Scalar math (GEN-001).** Use as a control. **6. Float vs fixed (GEN-002).** Revisit only where a measured workload gives fixed point an advantage. |
| View submission | Camera transforms, clipping and ordered submission turn scene inputs into projected work. Camera motion limits cache validity. Dense or clustered input increases the cost of submitting faces. | **1. Static projection reuse (GFX-005) and adaptive indexing (GFX-006/007).** Compare sparse and dense queries with cache setup and invalidation accounted for. **2. Conservative object rejection (GFX-014/015).** Measure where the avoided submission repays the depth queries. The reported reduction in submitted work had mixed timing. |
| Coverage and depth | Projected triangles generate rows and covered samples. Depth tests select visible samples. Projected footprint, triangle count and overdraw can all raise cost. | **1. Reduce row work (GFX-018/019, building on the GFX-012 span path).** Compare exact candidates on the same slow ticks and check uninstrumented p95/p99. **2. Packed depth (GFX-017).** Retest its moderate median gain and mixed tail against the scalar path. **3. Row-block rejection (GFX-013).** Count the work avoided and the cost of rejection together. The tested query raised p95. |
| Surface resolve | Visible samples receive color, procedural materials and lighting. Native pixel count, material cost and edge complexity govern scaling. | **1. Camera-ray reuse (GFX-016).** Exact image and depth on the tested route, with a median gain and mixed p95. **2. Adaptive shading (HD-001).** Test a promising kernel result on complete scenes, including classifying blocks, edges, temporal stability and memory. **3. Roughness shine (FX-001).** Use scalar evaluation as the baseline for effects work. The tested table increased kernel time. |
| Retained state | Invalidation and cache admission decide which projected work, tile planes and derived values survive. Camera churn, dirty coverage and memory budget determine reuse. | **1. Cache residency and admission (GFX-008–011), with projected invalidation and regional redraw (GFX-003/004) as controls.** Measure cold, warm and over-budget transitions. **2. Tile replay (GFX-001).** Sweep dirty fraction and tile size against exact redraw. **3. Incremental update (GEN-007).** Sweep changed inputs. **4. Memoization (GEN-008).** Sweep hit rates and working-set cardinality. |
| Frame delivery | Image damage, plane moves and software presentation carry completed pixels to the window. Bytes moved scale with resolution and changed area. | **1. Exact output damage (GFX-002).** Time blitting and window updates separately from rendering under low and high damage. **2. Backdrop copy (MEM-001).** Use the three-plane copy as a bandwidth control. It measures internal restore traffic, so measure SDL delivery separately. |

## Where the gains look largest

1. **Stable camera and local changes.** Retained World Lab backdrop rendering at 640×480 measured **1.31–1.40 ms median**, versus **26.67–31.56 ms** for serial full redraw, with matching color and depth hashes. This is the strongest measured opportunity for scenes that admit reuse. At native resolution the fixed retained fixture used **32.54 MiB** of reported payload, so reuse economics include bytes retained as well as milliseconds saved. [LAB-001](LAB_BENCHMARK.md)
2. **Moving camera and slow-frame latency.** Coverage and depth increased by about **1.75–1.77 ms** on repeatably slow Labyrinth frames in the GFX-018 stage profile, compared with about **1.10–1.14 ms** for geometry. GFX-019 observed **86% more triangle rows** in the slow cohort, with both span setup and drawing costs rising under instrumentation. Packed depth cut route median **5.3–5.9%**, with candidate p95 still **19.04–20.25 ms** at 640×480. Reducing the amount of row work is the first priority for the moving Labyrinth tail. [Stage profile](../LABYRINTH_TAIL.md) · [Row timing](../ROW_TIMING.md) · [Packed depth](../PACKED_DEPTH.md)
3. **Native resolution under motion.** The layered moving World Lab fixture measured **17.91–18.11 ms p95** at 640×480 and **54.92 ms p95** in one 1366×768 run. At higher resolution, surface resolve and bandwidth deserve independent timing. Camera-ray reuse saved **12.7–16.0%** on the tested Labyrinth route median, with mixed tail results. HD-001's approximate kernel result suggests room for fewer material evaluations, with scene-wide benefit and quality still open. [LAB-001](LAB_BENCHMARK.md) · [Stone rays](../STONE_RAYS.md) · [HD-001 and FX-001](../NEXT.md#hd-001-and-fx-001-microscope-runs)

The most distinctive research question is where reuse pays as views, dirty coverage and working-set size change together. GFX-010 reduced cold fill medians by **5.1–6.0×** under the measured 32-slot configuration. GFX-011 reduced revisit medians by **3.4–3.8×** at 24 slots by bypassing over-budget requests, with similar overall medians on the tested trace. These are different workloads and baselines. Compare equivalent color and depth for exact candidates, record image and temporal error for approximate candidates, and report p95/p99 and peak memory alongside median. [Shared fills](../results/GFX-010-M520.md) · [Tile residency](../results/GFX-011-M520.md)

## Menu validation

```sh
cmake -S . -B /tmp/dre-menu-layers-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build /tmp/dre-menu-layers-release -j 2
ctest --test-dir /tmp/dre-menu-layers-release --output-on-failure

cmake -S . -B /tmp/dre-menu-layers-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DDRE_DISPLAY=OFF
cmake --build /tmp/dre-menu-layers-debug -j 2
ctest --test-dir /tmp/dre-menu-layers-debug --output-on-failure

cmake -S . -B /tmp/dre-menu-layers-san -G Ninja -DCMAKE_BUILD_TYPE=Debug -DDRE_DISPLAY=OFF \
  '-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie' \
  -DCMAKE_EXE_LINKER_FLAGS=-no-pie
cmake --build /tmp/dre-menu-layers-san -j 2
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 \
  ctest --test-dir /tmp/dre-menu-layers-san --output-on-failure
```

An SDL X11 walkthrough under Xvfb at 640×480 selected the Neon District with 6, changed all seven live settings in the menu, moved between research tabs with F11/F12, and used Play without a research selection. The room HUD showed the configured NPC, geometry, shading, texture, shine, and tick settings. F7 then moved to the next shine mode and F10 switched to the depth view. The portal console uses the same menu handlers and was covered by selection tests.
