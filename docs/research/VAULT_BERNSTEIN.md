# ALT-016 · Bernstein rejection in Apollonius Vault

The hypothesis is that a cheap range test can rule out enough competing cells to reduce first-contact time. The control is ALT-015's analytic ray solver, which calls the descending-root routine for each competitor. Bounded mode uses the same score comparison, site order, and root solver, with an interval rejection before the call. Bernstein coefficient bounds are established. [ALT-015](APOLLONIUS_VAULT.md), [Bernstein polynomial bounds](https://link.springer.com/article/10.1007/s10898-020-00881-4)

The competing score difference is `f(t) = a t² + b t + c`, with `c ≥ 0` because the original site owns the start of the ray. The interval extends from zero to the current earliest valid contact, or to the clip exit when there is no hit. On `[0,h]`, the quadratic's Bernstein coefficients are `c`, `c + bh/2`, and `c + bh + ah²`. If they are nonnegative, the competitor cannot win inside the interval. A monotone case with `a ≥ 0` and `b ≥ 0` rejects directly. The general range test requires the latter two coefficients to exceed a scale-dependent rounding margin. Uncertain cases use the original root routine.

A rejected competitor still incurs the cost of forming its coefficients. The HUD reports rejected competitors separately from query count. The Work view counts site and competitor queries, so pruning the root routine leaves that view unchanged when the contacts match.

In the Vault, press **B** to toggle Bounded. **C** still selects the sampled comparison. Open the portal with `./build/dre_chamber --portal-experiment 58`.

## Reproduction

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build --target dre_chamber dre_geometry_lab_bench
taskset -c 1 perf stat -x, -e cycles:u,instructions:u -- ./build/dre_geometry_lab_bench --vault-bounded
```

The two ALT-015 routes render 24 measured frames at 320×180 after five warmups, repeated three times with reverse order on the middle pass. The timer includes query generation, bounds or root solving, shading, and both output planes. Setup, hashes, output comparison, and presentation are outside the frame timer. The benchmark compares every timed pixel and reciprocal-depth value. That comparison also covers any frame-dependent disagreement on the moving path. Focused checks cover a thin cell with nonnegative endpoint scores, a tangent, and a competitor beyond the clipped horizon.

Both renderers use the same 672-byte site table and 460,800 bytes of output. The candidate adds scalar bookkeeping and no heap scratch. The benchmark uses a separate color and depth buffer for each variant and excludes validation storage from the frame timing.


## Results on the Core i5 M 520

GCC 16.2.1 compiled C++20 Release with `-O3 -DNDEBUG -ffp-contract=off`. The capture used logical CPU 1 on Linux 7.2.14-arch1-1 with 7.55 GiB RAM, turbo enabled and the `schedutil` governor. Aggregate process counters recorded 19.07 billion user cycles and 25.55 billion user instructions, including both variants, warmups and validation. [Raw paired runs](results/ALT-016-M520.csv)

| Workload | Traversal | Median ms | p95 ms | p99 ms |
|---|---:|---:|---:|---:|
| Fixed | Analytic | 14.40–14.59 | 15.41–19.15 | 15.47–19.42 |
| Fixed | Bounded | 12.51–12.61 | 13.57–16.50 | 13.67–17.27 |
| Moving | Analytic | 28.06–28.47 | 30.12–49.93 | 30.14–49.95 |
| Moving | Bounded | 23.66–24.63 | 25.35–40.06 | 25.89–43.05 |

Bounded skipped 6,010,872 of the fixed route's 6,923,136 competitor root calls (86.8%) and 10,506,614 of the moving route's 12,274,394 calls (85.6%) per run. The denominator comes from 11 competitors per ray inside the clip sphere. Some calls would have terminated before evaluating a square root. Query counts were identical because both variants still evaluate each competing site's coefficients.

Median fell in all six pairs. The reduction was 13.1–13.8% for the fixed route and 13.5–16.4% for the moving route. Moving p95 improved by 3.4–19.8% and remained at 25.35–40.06 ms. The last moving pair had a higher p99 despite a lower median and p95. All timed frames matched in color and reciprocal depth, with zero coverage and coverage-transition disagreement. Timing spreads and the unisolated slow frames limit the tail conclusion. The fixture covers a single site table, two camera routes, and one CPU. Bounded remains selectable alongside the analytic and sampled controls.

## Validation

Release passed 50/50. Headless Debug and ASan/UBSan each passed 40/40, with leak detection disabled. The unit tests confirm the bounded kernel retains the analytic thin-cell hit and rejects a competitor outside a clipped ray. An X11 walkthrough verified **B** toggled the HUD mode and preserved the shaded Vault image.

```sh
ctest --test-dir /tmp/dre-gfx020-candidate --output-on-failure -j 1
ctest --test-dir /tmp/dre-gfx020-debug --output-on-failure -j 1
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx020-san --output-on-failure -j 1
```
