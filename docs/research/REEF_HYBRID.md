# ALT-006 · Selective quartic fallback in Torus Reef

The hypothesis is that quartic contact resolution can recover most sphere-marching coverage disagreements at significantly less cost than solving for contacts on every ray. The full marcher is the performance control. The quartic mode from ALT-005 is the numerical reference for coverage and first-hit depth. Recovering uncertain intersections after sphere tracing is established practice. This experiment uses the same torus solver as the reference for a selected subset of rays. [ALT-005 contact audit](REEF_CONTACTS.md), [Enhanced Sphere Tracing](https://diglib.eg.org/items/8ea5fa60-fe2f-4fef-8fd0-3783cb3200f0)

The hybrid calls the quartic solver when the 72-step marcher exhausts its budget inside the scene interval or accepts a hit with `abs(normal · ray) < 0.20`. The cosine cutoff was chosen before measuring. The solver restarts from the ray origin so an earlier crossing can replace the tentative hit. It can also discard the hit if no exposed root is found. Rays outside these triggers keep their original sphere-marched result.

Enter Torus Reef with `./build/dre_chamber --portal-experiment 56` and press **G** to toggle Hybrid. The HUD shows how many rays needed fallback. **B** selects bounded marching and **J** selects the quartic inspection mode. In Hybrid, Work and the Queries field count marching distance evaluations. The Fallback field counts rays sent to the quartic solver.

## Reproduction

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build --target dre_chamber dre_geometry_lab_bench
taskset -c 1 perf stat -x, -e cycles:u,instructions:u -- ./build/dre_geometry_lab_bench --reef-hybrid
```

The workload uses ALT-005's 320×180 fixed camera, moving exterior loop and interior yaw sweep. Each timed run has 24 measured frames after five warmups, with three passes per workload. The middle pass reverses the marcher/hybrid order and puts the quartic run first in each comparison. Shaded color and reciprocal depth are written in the timed renderer. Camera setup, hashes, image comparison and presentation are outside the timer. In addition to frame coverage discrepancies and shared view-space Z differences, the benchmark counts pixels where the renderer and reference disagree on whether coverage changed since the previous frame. That screen-space metric includes motion of objects through pixel centers.

The renderer uses the same 352-byte primitive table and 460,800 bytes of color and depth output at this resolution. The hybrid uses fixed-size local root arrays only on fallback rays. The benchmark allocates one extra 57,600-byte coverage-disagreement mask outside the timed interval, in addition to ALT-005's comparison storage.

## Results on the Core i5 M 520

GCC 16.2.1 compiled Release C++20 with `-O3 -DNDEBUG -ffp-contract=off`. The capture ran on logical CPU 1 with turbo enabled, `schedutil`, 7.55 GiB RAM, and Linux 7.2.14-arch1-1. Whole-process counters recorded 103.84 billion user cycles and 80.24 billion user instructions, including all renderers, warmups and validation. The quartic ranges cover the reference runs accompanying both variants. [Raw runs](results/ALT-006-M520.csv)

| Workload | Renderer | Median ms | p95 ms | p99 ms |
|---|---|---:|---:|---:|
| Fixed | Full | 17.73–17.84 | 18.19–20.55 | 20.75–21.26 |
| Fixed | Hybrid | 18.40–18.43 | 19.20–22.62 | 19.93–24.48 |
| Fixed | Quartic | 20.06–20.49 | 20.40–25.84 | 21.75–27.02 |
| Moving | Full | 17.61–17.78 | 19.35–20.32 | 20.18–21.40 |
| Moving | Hybrid | 18.37–20.80 | 19.94–23.22 | 20.76–23.92 |
| Moving | Quartic | 20.00–22.70 | 20.55–25.68 | 23.45–27.23 |
| Interior | Full | 31.26–31.41 | 34.46–36.63 | 35.03–37.07 |
| Interior | Hybrid | 31.86–32.09 | 33.42–35.94 | 35.83–38.93 |
| Interior | Quartic | 76.68–87.94 | 132.90–153.82 | 134.02–155.60 |

Hybrid matched the quartic coverage mask at every pixel in all three workloads. At the fixed camera it removed 384 extra hits over 24 frames. On the moving route it recovered all 82 missed contacts and removed all 394 extra hits. Coverage-transition disagreements fell from 900 to zero on that route. The 144 moving samples with shared-contact Z error above 0.1 fell to zero. Moving maximum Z error fell from 4.97805 to 0.00791 units. Depth is still approximate for rays that accept the marcher.

Hybrid invoked the solver on 2,880 fixed-view rays and 3,131 moving-view rays out of 1,382,400 per workload, or 0.21% and 0.23% respectively. The interior sweep invoked zero fallbacks and reproduced the full marcher's depth, including its 536 samples with Z error above 0.1. The trigger therefore leaves a distinct interior-contact failure mode. The benchmark covers one cutoff, one machine and one set of cameras. The coverage-transition metric does not measure color or depth flicker.

Hybrid median stayed below the paired quartic median in every run. Its median exceeded full marching in every pair, and moving p95 remained above 16.67 ms. Hybrid remains opt-in.

## Validation

Release passed 49/49. Headless Debug and ASan/UBSan each passed 40/40, with leak detection disabled. The geometry check verifies that Hybrid invokes the fallback on an outer tangency and rejects the nearby ray outside the surface. An X11 walkthrough verified **G** switches the Torus Reef image and HUD and restores the original frame on return.

```sh
ctest --test-dir /tmp/dre-gfx020-candidate --output-on-failure -j 1
ctest --test-dir /tmp/dre-gfx020-debug --output-on-failure -j 1
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx020-san --output-on-failure -j 1
```
