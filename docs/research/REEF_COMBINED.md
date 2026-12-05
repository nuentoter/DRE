# ALT-008 · Combining primitive pruning and guarded contacts

The hypothesis is that ALT-004's conservative primitive rejection reduces the cost of ALT-007's guarded marcher while keeping its contact decisions. The control is Guarded with every primitive checked at each march step. The candidate uses the same grazing and exit tests and the same quartic fallback, and applies ALT-004's bounding-sphere test to each march step. Bounding-volume rejection and numerical fallback are established techniques. This experiment measures their interaction on the existing fixture. [ALT-004 primitive bounds](REEF_BOUNDING.md), [ALT-007 guarded contacts](REEF_EXITS.md)

The pruning test preserves the selected torus and signed distance at each step, including when the distance is negative. Early fallback returns now preserve the performed and skipped distance evaluation counts. Those counts cover the marching evaluations. The fallback counter separately records rays sent to the quartic solver. Color, depth, coverage and the number of fallbacks must match the Guarded control. The Work view intentionally changes with the number of evaluations.

Open `./build/dre_chamber --portal-experiment 56`, cross the wall, and press **K** for Bound+Guard, **I** for Guarded, or **J** for the quartic inspection mode.

## Reproduction

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build --target dre_chamber dre_geometry_lab_bench
taskset -c 1 perf stat -x, -e cycles:u,instructions:u -- ./build/dre_geometry_lab_bench --reef-combined
```

The deterministic workloads are ALT-007's fixed exterior view, moving exterior loop, stationary interior yaw sweep and offset interior sweep. Each run renders 24 measured frames at 320×180 after five warmups. Each workload runs three pairs, reversing the order in the middle pair. The timer includes shaded color and depth rendering and excludes camera setup, captured reference frames, pixel comparisons, checksums and presentation. Each measured frame is compared pixel by pixel with the precomputed Guarded output. The Guarded-to-quartic depth error measured in ALT-007 therefore applies to the candidate on the same camera samples, and repeating exact comparisons across those samples detects frame-dependent changes introduced by pruning.

The renderer uses the existing 352-byte torus table and 460,800 bytes of color and depth storage at this resolution. The combined path adds no heap allocation. The harness keeps 11,059,200 bytes of reference color and depth plus 768 bytes for per-frame reference counters outside the timed renderer.


## Results on the Core i5 M 520

The capture used logical CPU 1 of the Core i5 M 520 at 2.40 GHz with turbo enabled, the `schedutil` governor, 7.55 GiB RAM and Linux 7.2.14-arch1-1. GCC 16.2.1 compiled the C++20 Release renderer with `-O3 -DNDEBUG -ffp-contract=off`. Whole-process counters recorded 59.90 billion user cycles and 43.95 billion user instructions across both modes, captured references, warmups and validation. [Raw paired results](results/ALT-008-M520.csv)

| Workload | Traversal | Median ms | p95 ms | p99 ms |
|---|---|---:|---:|---:|
| Fixed | guarded | 18.33–18.38 | 18.68–20.76 | 19.03–21.50 |
| Fixed | bounded-guard | 16.54–16.64 | 17.14–20.18 | 17.21–20.69 |
| Moving | guarded | 18.26–18.65 | 18.75–22.23 | 19.09–22.60 |
| Moving | bounded-guard | 16.49–16.76 | 17.10–19.54 | 17.16–19.95 |
| Interior | guarded | 32.60–33.08 | 34.97–48.31 | 39.20–50.62 |
| Interior | bounded-guard | 34.19–38.94 | 37.72–46.88 | 42.94–47.21 |
| Interior-Offset | guarded | 33.84–38.54 | 37.81–43.49 | 38.58–44.67 |
| Interior-Offset | bounded-guard | 35.37–36.15 | 39.46–45.93 | 40.00–47.46 |

Pruning removed 32.22% of distance evaluations in the fixed view and 32.05% on the moving route. Fixed median fell by 9.4–10.0%, and moving median fell by 8.2–11.6%. Exterior p95 changed in both directions. Moving p95 was 17.10–19.54 ms against the 16.67 ms target.

Neither interior workload rejected a primitive. The original sweep median rose in every pair, and the offset sweep median rose in two of three pairs. These results show that an enclosing sphere can be too loose to remove any work near overlapping tori. Each sampled frame matched Guarded in color and reciprocal depth, and the performed plus skipped evaluations matched the control. Coverage and fallback counts also matched. The candidate therefore reproduces ALT-007's contact quality on these routes.

The measurements support pruning for these exterior views. They cover one machine, one resolution, and a four-torus fixture. Whole-process counts pool both modes. The combined mode remains opt-in. A separate admission experiment can test whether a camera or ray predicate captures the exterior gain and avoids the interior overhead.

## Validation

Release passed 49/49. Headless Debug and ASan/UBSan each passed 40/40, with leak detection disabled. The exactness checks cover the shaded view, all geometry diagnostics, and the overlapping-tube exit regression. The Work view check verifies that measured work can change while depth stays exact. An X11 walkthrough compared **I** and **K** through the Torus Reef portal. The shaded scene matched and the HUD and Work view changed.

```sh
ctest --test-dir /tmp/dre-gfx020-candidate --output-on-failure -j 1
ctest --test-dir /tmp/dre-gfx020-debug --output-on-failure -j 1
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx020-san --output-on-failure -j 1
```
