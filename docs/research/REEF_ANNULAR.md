# ALT-017 · Subtract torus holes from ray intervals

The hypothesis is that cutting the central hole out of each torus interval saves enough march steps to pay for the extra quadratic test. The control is ALT-013's sphere-and-slab Interval mode. Annular preserves both outer bounds and subtracts a conservative inner cylinder. It uses the same Polynomial distance kernel, march budget, and contact fallback. The numerical reference for coverage and first-hit depth is ALT-005's quartic solver. [ALT-013 ray intervals](REEF_INTERVALS.md), [ALT-005 contact audit](REEF_CONTACTS.md)

For ring radius `R` and padded tube radius `u`, points within radial distance `R-u` of the axis cannot reach the expanded tube. The candidate solves the ray interval inside that cylinder, moving its computed endpoints inward before removing it. For nearly axis-parallel rays, it removes the whole clipped interval only when both endpoints lie inside the cylinder. Convexity then covers the segment between them. Each torus contributes at most two surviving intervals. The existing ordered union merges the survivors before marching.

The tighter bounds can change the sampled positions along a ray, so depth is compared against the quartic reference. It is possible to save march steps while taking longer overall.

In Torus Reef, press **Y** for Annular, **U** for the original Interval mode, or **J** for the Quartic reference. Stage the portal with `./build/dre_chamber --portal-experiment 56`.

## Reproduction

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build --target dre_chamber dre_geometry_lab_bench
taskset -c 1 perf stat -x, -e cycles:u,instructions:u -- ./build/dre_geometry_lab_bench --reef-annular
```

The benchmark repeats the five deterministic Torus Reef routes at 320×180. Each run renders 24 measured frames after five warmups, with three pairs per route and reversed order in the middle pair. Render timing includes bounds construction, marching, contact refinement, and both output planes. It excludes camera sampling, comparisons, checksums and presentation. Both variants are compared with quartic coverage, view-space Z error, and coverage transitions. Total march steps are derived from performed and pruned distance evaluation opportunities, with four opportunities per step.

The renderer uses the existing 352-byte primitive table and 460,800-byte color and depth payload. At most eight local intervals replace the control's four, with no heap scratch. Validation storage remains outside the timer.


## Results on the Core i5 M 520

GCC 16.2.1 compiled C++20 Release with `-O3 -DNDEBUG -ffp-contract=off`. The capture used logical CPU 1, Linux 7.2.14-arch1-1, 7.55 GiB RAM, turbo enabled and the `schedutil` governor. Aggregate process counters recorded 226.00 billion user cycles and 192.16 billion user instructions, including both tested modes, reference renders, warmups and validation. [Raw paired results](results/ALT-017-M520.csv)

| Workload | Traversal | Median ms | p95 ms | p99 ms |
|---|---|---:|---:|---:|
| Fixed | interval | 8.57–8.66 | 9.33–11.10 | 9.43–11.28 |
| Fixed | annular | 8.41–9.69 | 9.23–11.09 | 10.88–12.27 |
| Moving | interval | 8.61–8.69 | 9.08–10.55 | 9.96–11.49 |
| Moving | annular | 8.53–9.08 | 9.84–14.43 | 10.74–19.33 |
| Interior | interval | 34.30–34.71 | 38.67–44.42 | 41.53–44.87 |
| Interior | annular | 40.83–41.75 | 49.41–50.86 | 50.88–55.34 |
| Interior-Offset | interval | 35.35–35.63 | 38.86–44.45 | 39.02–50.32 |
| Interior-Offset | annular | 42.40–43.70 | 54.93–60.74 | 56.55–64.73 |
| Crossing | interval | 24.39–28.45 | 76.22–76.35 | 77.98–93.94 |
| Crossing | annular | 22.64–24.84 | 53.76–56.35 | 57.84–58.69 |

Annular removed 27.5% of march steps on the exterior routes and 32.4% on the crossing route relative to Interval. Exterior timings were mixed. Crossing p95 improved 26.1–29.5% in all three pairs. Frame 9 fell from 77.98–93.94 ms to 49.62–51.10 ms. Frame 15 fell from 76.22–76.35 ms to 49.81–50.22 ms. Frame 16 fell from 65.89–66.34 ms to 57.84–58.69 ms. Both interior sweeps saved zero march steps and median rose 18.1–23.6%.

Both methods matched the quartic coverage and coverage transitions everywhere on the sampled routes. Annular changed the approximate depth sequence outside the reef and on the crossing route. Both methods had a crossing maximum shared-contact Z error of about 0.00808 units. Interior hashes matched the control. The crossing fallback count fell from 14,649 to 14,306. Depth hashes and work counts repeated across passes.

The test supports hole subtraction for the crossing tail on this fixture. Crossing p95 stayed above the 16.67 ms target, and the much slower interior sweeps make the mode a selective option. The fixture covers one layout, five routes, one resolution and one CPU. It measures coverage transitions and first-contact depth and leaves color flicker unmeasured.

## Validation

Release passed 50/50. Headless Debug and ASan/UBSan each passed 40/40, with leak detection disabled. Focused checks cover grazing contact and miss rays, the overlapping-tube exit, and reduced marching work at spawn. The quality benchmark compared the five routes against Quartic. An X11 walkthrough verified **Y** changed the traversal mode and the Work heat map.

```sh
ctest --test-dir /tmp/dre-gfx020-candidate --output-on-failure -j 1
ctest --test-dir /tmp/dre-gfx020-debug --output-on-failure -j 1
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx020-san --output-on-failure -j 1
```
