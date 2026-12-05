# ALT-009 · Camera-based pruning admission in Torus Reef

The hypothesis is that one test per camera frame can retain the exterior speedup from primitive pruning and avoid its cost inside the reef. Guarded is the direct control. Bound+Guard is the always-prune comparison. Auto Guard dispatches to Bound+Guard when the camera origin is outside the reef's existing radius-3.8 enclosing sphere, and to Guarded when it is on or inside the sphere. It uses squared distance to the sphere center once per frame. Ray traversal, scene data, and quartic fallback use the two existing kernels. [ALT-008 paired results](REEF_COMBINED.md)

The sphere is a classification heuristic for work. Being inside it does not imply being inside a torus. Likewise an exterior camera can still see rays that offer few opportunities to prune. Geometry stays exact relative to Guarded for either branch. The estimated benefit is workload-specific.

Run `./build/dre_chamber --portal-experiment 56` and walk through the wall. Press **L** for Auto Guard. The HUD shows **Auto Bounds** or **Auto Direct** as the camera moves. **I** still selects Guarded and **K** selects Bound+Guard directly.

## Reproduction

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build --target dre_chamber dre_geometry_lab_bench
taskset -c 1 perf stat -x, -e cycles:u,instructions:u -- ./build/dre_geometry_lab_bench --reef-adaptive
```

Each traversal renders 24 measured frames at 320×180 after five warmups, repeated three times with reverse order on the middle pass. The four established routes are joined by a crossing route that moves from Z=0 to Z=8 and back at fixed X=0.55 and Y=0.17, with a yaw excursion of 0.14 radians. The time interval covers shaded color and depth rendering. Camera sampling, validation, checksums, and presentation are outside the timer. Each measured frame is compared with Guarded for color, depth, coverage, fallback count, and total distance evaluation opportunities. The CSV reports how many frames used the bounds.

The renderer uses the same 352-byte primitive table and 460,800-byte pair of frame buffers. Admission adds a few scalar operations and reports the active branch in the frame counters. It requires no extra scene or image storage. The benchmark allocates 11,059,200 bytes of validation images and 960 bytes of per-frame counters outside the timed renderer.


## Results on the Core i5 M 520

The capture used logical CPU 1, Linux 7.2.14-arch1-1, 7.55 GiB RAM, turbo enabled and the `schedutil` governor. GCC 16.2.1 compiled C++20 Release with `-O3 -DNDEBUG -ffp-contract=off`. Whole-process counters recorded 124.42 billion user cycles and 89.05 billion user instructions across all variants, warmups and output validation. [Raw paired results](results/ALT-009-M520.csv)

| Workload | Traversal | Median ms | p95 ms | p99 ms |
|---|---|---:|---:|---:|
| Fixed | guarded | 18.34–20.92 | 21.08–21.67 | 21.21–23.00 |
| Fixed | bounded-guard | 16.44–16.65 | 16.98–19.85 | 17.21–20.52 |
| Fixed | adaptive | 16.54–16.71 | 16.95–19.71 | 16.99–19.86 |
| Moving | guarded | 18.43–20.92 | 21.25–22.94 | 21.27–27.98 |
| Moving | bounded-guard | 16.37–16.62 | 16.67–19.50 | 16.88–20.21 |
| Moving | adaptive | 16.38–16.72 | 17.09–19.36 | 17.09–20.36 |
| Interior | guarded | 32.70–32.87 | 34.42–35.73 | 34.74–38.73 |
| Interior | bounded-guard | 32.96–36.98 | 35.61–44.08 | 38.22–46.70 |
| Interior | adaptive | 32.53–39.87 | 34.37–42.82 | 37.34–42.99 |
| Interior-Offset | guarded | 33.96–34.16 | 37.97–39.77 | 38.59–41.93 |
| Interior-Offset | bounded-guard | 33.75–43.88 | 38.19–50.21 | 38.72–51.36 |
| Interior-Offset | adaptive | 33.76–37.70 | 37.61–43.35 | 38.58–43.69 |
| Crossing | guarded | 40.67–43.61 | 104.98–106.90 | 108.71–109.85 |
| Crossing | bounded-guard | 38.84–39.93 | 102.40–118.21 | 107.49–132.40 |
| Crossing | adaptive | 38.71–43.03 | 104.82–119.05 | 108.91–124.93 |

The automatic mode selected bounds on all 24 samples of each exterior run, zero samples on both interior sweeps, and 13 of 24 samples on the crossing route. All modes reproduced Guarded's color and depth for each tested frame and matched coverage and quartic fallback counts. Automatic mode skipped 4,492,599 distance evaluations on the crossing route compared with 8,393,915 with bounds always enabled. Some views inside the enclosing sphere can still reject primitives.

Exterior median improved relative to Guarded in all six pairs. Moving median ranged from 16.38–16.72 ms and p95 from 17.09–19.36 ms. Interior timing varied even with the same direct branch and work counts. Relative to always-on pruning, automatic interior median improved in three of six pairs. It avoided all interior pruning checks on those sweeps by construction. The capture leaves the cause of the interior timing variation unresolved.

On the crossing route, automatic median improved by 1.3–6.0% against Guarded, but p95 was 104.82–119.05 ms. All three modes invoked the quartic solver on 15,794 crossing rays per run. The measurements leave the distribution of that fallback work across frames unresolved. The classifier remains opt-in. Results cover one reef, one resolution and one machine.

## Validation

Release passed 49/49. Headless Debug and ASan/UBSan each passed 40/40 and the focused checks passed again after the final dispatch edit. Leak detection was disabled. Headless boundary checks compare the automatic Work view against the explicitly chosen branch on both sides. An X11 walkthrough confirmed that the **L** toggle selected Auto Guard, entering the sphere switched the HUD to direct traversal, and resetting the camera restored the original exterior frame.

```sh
ctest --test-dir /tmp/dre-gfx020-candidate --output-on-failure -j 1
ctest --test-dir /tmp/dre-gfx020-debug --output-on-failure -j 1
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx020-san --output-on-failure -j 1
```
