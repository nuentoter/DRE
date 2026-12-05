# ALT-012 · Root-free rejection of losing torus distances

ALT-011 reduced median crossing latency by skipping the second square root for losing distance candidates. This experiment tests whether a polynomial predicate can reject those candidates before either square root. Squared is the control. Polynomial uses the same Guarded march, candidate order and quartic fallback. The predicate follows from the established implicit equation of a torus. [ALT-011 squared comparison](REEF_SQUARED.md), [ALT-005 torus equation](REEF_CONTACTS.md)

Let `s` be squared radial distance from the torus axis, `a` the axial coordinate and `R` the ring radius. The squared distance from the centerline circle is `(sqrt(s) − R)² + a²`. For an expanded tube radius `u = max(d+r,0) + 1e-9`, with current best signed distance `d` and tube radius `r`, rejection requires

```text
side = s + a² + R² − u²
side > 0 and side² > 4R²s
```

Checking the sign before squaring preserves the inequality. The code adds a second margin of `1e-10` to the squared comparison because near ties can cancel in the expanded expression. A candidate that survives uses the same two square roots and signed comparison as the direct renderer. The Work view still counts complete distance evaluations. Each Squared rejection saves one root, and each Polynomial rejection saves two.

Run `./build/dre_chamber --portal-experiment 56`, cross the wall, and press **T** for Polynomial or **N** for Squared.

## Reproduction

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build --target dre_chamber dre_geometry_lab_bench
taskset -c 1 perf stat -x, -e cycles:u,instructions:u -- ./build/dre_geometry_lab_bench --reef-polynomial
```

The test repeats ALT-011's five 320×180 camera routes and the same slow crossing samples at frames 9, 15 and 16. Each workload runs three pairs of 24 measured frames after five warmups. The middle pair reverses order. Timing includes shaded color and depth rendering and excludes camera setup, reference capture, comparisons, checksum work and presentation. It compares every measured frame with Squared, checking color, depth, coverage, fallback count, and performed plus skipped distance evaluations. Exact comparison across the moving samples checks for frame-dependent changes introduced by the new predicate.

Both kernels use the 352-byte primitive table and 460,800 bytes of image output. Polynomial adds no heap allocation. The benchmark stores 11,059,200 bytes of reference images and 960 bytes of per-frame counters outside the timed renderer.


## Results on the Core i5 M 520

GCC 16.2.1 compiled C++20 Release with `-O3 -DNDEBUG -ffp-contract=off`. The capture used logical CPU 1, Linux 7.2.14-arch1-1, 7.55 GiB RAM, turbo enabled and the `schedutil` governor. Whole-process counters recorded 69.67 billion user cycles and 64.20 billion user instructions across both modes, setup, warmups and validation. [Raw paired results](results/ALT-012-M520.csv)

| Workload | Traversal | Median ms | p95 ms | p99 ms |
|---|---|---:|---:|---:|
| Fixed | squared | 15.56–17.69 | 15.99–20.39 | 16.22–21.33 |
| Fixed | polynomial | 14.91–16.87 | 15.41–20.53 | 16.95–21.69 |
| Moving | squared | 15.47–15.65 | 15.92–18.77 | 15.98–18.78 |
| Moving | polynomial | 14.86–15.12 | 15.47–18.19 | 15.54–18.82 |
| Interior | squared | 24.78–25.99 | 27.84–33.70 | 29.68–34.73 |
| Interior | polynomial | 23.14–25.60 | 24.64–27.86 | 26.25–28.95 |
| Interior-Offset | squared | 25.72–27.15 | 29.36–35.18 | 29.36–40.78 |
| Interior-Offset | polynomial | 24.47–25.87 | 27.49–28.54 | 27.86–29.64 |
| Crossing | squared | 32.30–35.24 | 94.01–95.19 | 97.28–107.97 |
| Crossing | polynomial | 30.22–30.44 | 86.67–89.40 | 88.91–92.91 |

Polynomial and Squared matched every measured color and depth frame and all coverage and fallback counts. They rejected the same number of candidates on each route. From those counts, Polynomial performed 34.4–34.5% fewer torus distance square roots over the exterior routes, 59.7–59.9% fewer over the interior sweeps, and 32.6% fewer through the crossing. These counts describe the two square roots in the torus distance calculation and exclude camera, shading and fallback work.

Median improved in all 15 pairs. On the crossing route, Polynomial reduced median by 5.8–14.2% and p95 by 4.9–8.8%. Each of the three preselected slow crossing ticks improved in all three pairs.

| Crossing frame | Squared range ms | Polynomial range ms |
|---|---:|---:|
| 9 | 90.83–93.22 | 84.41–92.91 |
| 15 | 94.01–97.28 | 86.67–87.48 |
| 16 | 92.59–99.72 | 85.45–86.02 |

The results support the hypothesis on this fixture and machine. The crossing p95 of 86.67–89.40 ms still exceeds the 16.67 ms CPU frame budget. The comparison covers one reef, one resolution and a finite set of camera poses. It leaves the cost of finding additional ways to skip march steps unmeasured. Polynomial remains opt-in.

## Validation

Release passed 49/49. Headless Debug and ASan/UBSan each passed 40/40, with leak detection disabled. The focused geometry check compares both exterior and interior views. The paired benchmark compares all five routes, and an X11 walkthrough verified that **T** changed the traversal HUD while preserving the shaded scene.

```sh
ctest --test-dir /tmp/dre-gfx020-candidate --output-on-failure -j 1
ctest --test-dir /tmp/dre-gfx020-debug --output-on-failure -j 1
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx020-san --output-on-failure -j 1
```
