# ALT-011 · Squared comparison in the Torus Reef marcher

ALT-010 found that the slow crossing frames spent 7–8% of their render time in quartic fallback and performed over 3.2 million marching distance evaluations. This experiment tests whether avoiding a square root for losing torus candidates reduces the march cost. Guarded is the control. Squared uses the same primitive order, march steps and fallback. Comparing nonnegative squared distances is standard practice. [ALT-010 crossing profile](REEF_TAIL.md)

The control computes each torus distance as `sqrt(q) - r`, where `q` is squared distance from the torus centerline circle and `r` is the tube radius. If the best signed distance so far is `d`, the candidate rejects the torus when `q > (max(d+r,0) + 1e-9)²`. That candidate cannot improve the minimum. The positive margin keeps near ties on the original arithmetic path. Clamping the limit at zero handles negative winning distances. Every surviving candidate evaluates the same square root and subtraction as Guarded.

Both variants still compute the first square root for cylindrical radius. Squared only skips the second square root and the corresponding signed-distance comparison. The HUD counts these skips and the Work map reflects complete distance evaluations. Both modes use the same quartic contact solver and report the same fallback decisions.

Launch `./build/dre_chamber --portal-experiment 56`, cross the wall, and press **N** for Squared or **I** for Guarded.

## Reproduction

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build --target dre_chamber dre_geometry_lab_bench
taskset -c 1 perf stat -x, -e cycles:u,instructions:u -- ./build/dre_geometry_lab_bench --reef-squared
```

The benchmark uses the same fixed, moving, interior, offset-interior and crossing routes as ALT-009. Each timed run renders 24 frames at 320×180 after five warmups. Each workload has three pairs, with reversed order in the middle pair. Timing includes shaded color and depth rendering and excludes camera setup, reference-frame generation, exact comparisons, checksums and presentation. The worst three repeatable crossing ticks identified in ALT-010, frames 9, 15 and 16, are captured separately to see whether the same slow views improve. Every timed frame is compared pixel by pixel with Guarded, including the crossing between frames, and validates coverage, fallback counts, and candidate accounting.

The renderers use the same 352-byte primitive table and 460,800 bytes of frame output. Squared requires no additional heap storage. The benchmark stores 11,059,200 bytes of reference images and 960 bytes of per-frame counters outside renderer timing.


## Results on the Core i5 M 520

GCC 16.2.1 compiled C++20 Release with `-O3 -DNDEBUG -ffp-contract=off`. The capture ran on logical CPU 1 with Linux 7.2.14-arch1-1, 7.55 GiB RAM, turbo enabled and the `schedutil` governor. Whole-process counters recorded 81.00 billion user cycles and 61.05 billion user instructions, including both paths, pre-capture, warmups and validation. [Raw paired timings](results/ALT-011-M520.csv)

| Workload | Traversal | Median ms | p95 ms | p99 ms |
|---|---|---:|---:|---:|
| Fixed | guarded | 18.36–21.20 | 18.76–23.42 | 18.80–23.56 |
| Fixed | squared | 15.55–16.22 | 16.12–18.83 | 16.35–19.89 |
| Moving | guarded | 18.28–18.51 | 18.65–21.09 | 18.93–22.17 |
| Moving | squared | 15.55–15.64 | 16.02–18.99 | 16.23–19.30 |
| Interior | guarded | 32.67–32.95 | 34.27–40.34 | 34.45–40.96 |
| Interior | squared | 24.52–28.54 | 27.33–31.25 | 30.45–34.21 |
| Interior-Offset | guarded | 34.43–37.23 | 38.80–42.83 | 41.45–43.74 |
| Interior-Offset | squared | 25.61–25.96 | 28.67–29.88 | 29.49–32.23 |
| Crossing | guarded | 40.71–42.50 | 105.26–106.56 | 109.21–112.35 |
| Crossing | squared | 32.86–35.58 | 94.20–111.18 | 97.52–130.03 |

The candidate skipped 51.1–51.3% of second square roots in the exterior views, 74.8–74.9% on the interior sweeps, and 49.2% on the crossing route. Every timed frame matched Guarded in shaded color, reciprocal depth, coverage and fallback decisions. Completed distances plus skipped square roots matched the original candidate count.

Median improved in all 15 pairs. Crossing median fell by 15.0–19.6%, and interior median fell by 12.6–30.6% across both interior routes. The crossing p95 improved in one pair and regressed in two. At the three preselected slow ticks, Squared reduced frame 15 in all three pairs. Frames 9 and 16 had mixed effects. The timing spread at frame 9 was substantial despite identical output and work counts across its three runs.

| Crossing frame | Guarded range ms | Squared range ms |
|---|---:|---:|
| 9 | 105.22–105.55 | 92.49–130.03 |
| 15 | 109.21–112.35 | 93.88–110.17 |
| 16 | 100.69–106.56 | 92.27–105.09 |

The hypothesis is supported for median latency on this machine and scene. The crossing tail still exceeds the 16.67 ms frame budget. These measurements pool process counters across the variants and leave the cause of the slower tail samples unresolved. Squared remains opt-in.

## Validation

Release passed 49/49. Headless Debug and ASan/UBSan each passed 40/40, with leak detection disabled. The geometry checks compare exterior and interior frames, and the paired benchmark extends those checks to all five routes. An X11 walkthrough confirmed that **N** preserved the shaded image and changed the Work heat map relative to **I**.

```sh
ctest --test-dir /tmp/dre-gfx020-candidate --output-on-failure -j 1
ctest --test-dir /tmp/dre-gfx020-debug --output-on-failure -j 1
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx020-san --output-on-failure -j 1
```
