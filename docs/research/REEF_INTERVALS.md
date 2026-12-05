# ALT-013 · Ray intervals for empty space in Torus Reef

The hypothesis is that tighter ray intervals can reduce the number of march steps on the crossing route. The control is ALT-012's Polynomial marcher. Interval uses the same distance evaluator, step size, hit tolerance, and quartic fallback inside its active ray intervals. The independent quartic renderer is the numerical reference for contact quality. Using conservative bounds to accelerate sphere tracing is established practice. This experiment derives the bounds from the torus parameters. [ALT-012](REEF_POLYNOMIAL.md), [Sphere Carving](https://h-schott.github.io/p/spherecarving/)

A torus with ring radius `R` and tube radius `r` fits inside a sphere of radius `R+r` and an axial slab of half-width `r`. The interval path expands the tube by the hit tolerance plus 0.001 units. It clips each ray against both bounds for each torus, intersects the result with the existing scene interval, and merges overlapping ranges. Nearly parallel rays bypass slab clipping unless their axial offset proves they miss the padded slab. Marching can jump to the start of the next active interval when it enters a gap. A ray with no remaining interval terminates. A ray that exhausts its step budget while an active interval remains invokes the original quartic fallback.

The bounds preserve the surface and its hit-tolerance neighborhood, while changing the sampled positions along rays. This can change approximate depth, fallback decisions and coverage. The experiment measures those changes against the quartic reference.

Run `./build/dre_chamber --portal-experiment 56`, cross the wall and press **U** for Interval, **T** for Polynomial, or **J** for Quartic.

## Reproduction

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build --target dre_chamber dre_geometry_lab_bench
taskset -c 1 perf stat -x, -e cycles:u,instructions:u -- ./build/dre_geometry_lab_bench --reef-intervals
```

The benchmark uses the fixed, moving, interior, offset-interior and crossing routes at 320×180. Each run has 24 measured frames after five warmups, with three paired passes that reverse order on the middle pass. Render timing includes building and traversing the intervals and writing shaded color and depth. It excludes camera setup, comparison, checksum work, and presentation. Both marched variants are checked against quartic coverage and first-contact view-space Z. The benchmark also counts screen-space coverage-transition disagreements between successive frames and records frames 9, 15 and 16 on the crossing route.

The candidate adds a fixed four-interval local array plus a size and cursor, with no new heap allocation. Both variants use the same 352-byte primitive table and a 460,800-byte color and depth payload. Validation buffers are outside renderer timing. The CSV uses the `traversal` field to identify the kernel in its `full_*` timing and depth columns.


## Results on the Core i5 M 520

GCC 16.2.1 compiled Release C++20 with `-O3 -DNDEBUG -ffp-contract=off`. The capture used logical CPU 1 on Linux 7.2.14-arch1-1, with 7.55 GiB RAM, turbo enabled and the `schedutil` governor. The aggregate process measured 225.57 billion user cycles and 190.26 billion user instructions, including the two marched variants, quartic references, warmup and validation. [Raw paired runs](results/ALT-013-M520.csv)

| Workload | Traversal | Median ms | p95 ms | p99 ms |
|---|---|---:|---:|---:|
| Fixed | polynomial | 15.59–15.81 | 15.90–19.03 | 18.78–20.08 |
| Fixed | interval | 8.35–9.73 | 9.17–12.17 | 10.71–12.85 |
| Moving | polynomial | 15.43–20.79 | 15.99–22.17 | 18.54–22.67 |
| Moving | interval | 8.41–11.98 | 8.88–12.85 | 9.09–13.35 |
| Interior | polynomial | 25.24–25.69 | 27.20–30.40 | 30.47–31.58 |
| Interior | interval | 33.77–34.34 | 35.91–41.45 | 40.89–44.60 |
| Interior-Offset | polynomial | 26.30–26.60 | 29.36–31.38 | 30.42–36.18 |
| Interior-Offset | interval | 34.87–35.36 | 40.10–47.95 | 44.16–48.60 |
| Crossing | polynomial | 32.78–33.86 | 94.56–102.52 | 104.62–122.20 |
| Crossing | interval | 23.79–28.03 | 76.29–76.83 | 77.99–78.27 |

Interval removed 75.0–75.5% of march steps in the exterior views and 51.4% on the crossing route. Crossing median improved by 17.2–27.4%, and p95 improved by 18.8–25.6% to 76.29–76.83 ms. The three slow frames identified in ALT-010 each improved in every pair. The interior and offset-interior routes saved zero steps, and median rose by 32.1–34.4% across their six pairs.

| Crossing frame | Polynomial range ms | Interval range ms |
|---|---:|---:|
| 9 | 90.53–106.39 | 77.99–78.27 |
| 15 | 93.78–122.20 | 76.29–76.83 |
| 16 | 90.12–104.62 | 66.46–66.60 |

Both variants matched quartic coverage and coverage transitions on all five routes. The candidate changed approximate depths on the exterior and crossing routes, while reproducing Polynomial's depth hashes on both interior sweeps. Crossing maximum shared-contact Z error was 0.00808 units for Interval and 0.00793 for Polynomial. Neither exceeded 0.1 units on any route. The crossing fallback count fell from 15,794 to 14,649 per run. Metrics and depth hashes were repeatable across passes.

The crossing tail improved but still exceeded the frame budget. Interval remains opt-in because the setup cost is substantial inside the reef. These results cover one fixture and resolution. Per-frame changes in color and depth flicker remain unmeasured. A separate admission test can evaluate whether disabling interval setup from occupied viewpoints preserves the crossing benefit.

## Validation

Release passed 49/49 and headless Debug and ASan/UBSan each passed 40/40. Leak detection was disabled. The focused tests cover an outer tangent, the nearby miss, and an overlapping-tube exit. The paired benchmark audits the sampled camera routes against Quartic. An X11 walkthrough confirmed that **U** selected Interval and changed the Work heat map.

```sh
ctest --test-dir /tmp/dre-gfx020-candidate --output-on-failure -j 1
ctest --test-dir /tmp/dre-gfx020-debug --output-on-failure -j 1
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx020-san --output-on-failure -j 1
```
