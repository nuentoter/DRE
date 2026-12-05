# ALT-014 · Admit ray intervals from unoccupied camera positions

The hypothesis is that one occupancy test per frame can retain ALT-013's exterior gains and avoid its setup cost when the camera is inside the reef. The control always builds ray intervals. Auto Interval uses the torus implicit equations already used for the quartic audit to test whether the camera origin lies in any tube. Occupied or on-surface cameras use Polynomial. Unoccupied cameras use Interval, including viewpoints inside holes and gaps within the larger scene sphere. Both branches retain their existing contact tests. [ALT-013](REEF_INTERVALS.md)

This classifier chooses an implementation path. It does not classify individual rays at the near plane. A camera outside the union can send rays into a tube, and an occupied camera can look toward empty space; the performance question is whether the one-time test identifies useful classes of full frames.

Run `./build/dre_chamber --portal-experiment 56`, cross the wall and press **O** for Auto Interval. The HUD displays **Auto Interval** when clipping is active and **Auto Polynomial** when the camera is in the union. **U** and **T** continue to select the explicit paths.

## Reproduction

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build --target dre_chamber dre_geometry_lab_bench
taskset -c 1 perf stat -x, -e cycles:u,instructions:u -- ./build/dre_geometry_lab_bench --reef-auto-intervals
```

Repeat ALT-013's fixed, moving, interior, offset-interior and crossing routes at 320×180. Each run renders 24 frames after five warmups, with three paired passes that reverse the order in the middle. The timer includes render dispatch, ray intervals where selected, marching and writing color and depth. It excludes pose generation, checksums, comparisons and presentation. The trace records interval-selected frames and compares both variants with quartic coverage, coverage transitions and view-space Z. The CSV's `full_*` columns refer to the mode named in `traversal`.

The classifier uses up to four implicit evaluations and a frame flag, with no heap allocation. It reuses the 352-byte torus table and 460,800 bytes of image output. The benchmark reserves the same comparison planes and error storage as ALT-013.

## Results on the Core i5 M 520

GCC 16.2.1 compiled C++20 Release with `-O3 -DNDEBUG -ffp-contract=off`. The capture ran on logical CPU 1, Linux 7.2.14-arch1-1, 7.55 GiB RAM, turbo enabled and the `schedutil` governor. Whole-process counters recorded 218.26 billion user cycles and 184.31 billion user instructions, including both modes, quartic references, warmup and output comparisons. [Raw paired results](results/ALT-014-M520.csv)

| Workload | Traversal | Median ms | p95 ms | p99 ms |
|---|---|---:|---:|---:|
| Fixed | interval | 8.40–9.62 | 9.44–10.54 | 10.34–11.95 |
| Fixed | auto-interval | 8.37–8.75 | 9.05–14.91 | 9.53–15.54 |
| Moving | interval | 8.40–8.55 | 9.75–9.95 | 10.39–11.06 |
| Moving | auto-interval | 8.51–9.68 | 9.29–12.42 | 9.53–12.91 |
| Interior | interval | 33.79–34.13 | 35.76–48.46 | 41.08–49.29 |
| Interior | auto-interval | 24.65–24.90 | 26.14–36.83 | 26.20–37.56 |
| Interior-Offset | interval | 34.98–35.95 | 38.84–46.19 | 40.88–51.22 |
| Interior-Offset | auto-interval | 26.18–26.37 | 32.15–38.73 | 34.35–74.40 |
| Crossing | interval | 23.91–25.94 | 76.12–78.20 | 78.61–86.05 |
| Crossing | auto-interval | 23.74–23.93 | 75.84–78.09 | 77.98–86.00 |

Auto Interval selected intervals on all exterior frames and no interior sweep frames. On the crossing route it used Polynomial on frames 11–13, when the camera was inside a tube, and intervals on the other 21 frames. Both paths matched quartic coverage and coverage transitions on every route. They also produced matching depth sequence hashes and fallback counts for every workload. Skipping interval setup at occupied cameras kept the recorded march work identical.

Interior median fell by 25.2–27.8% across the six pairs. The offset sweep's 74.40 ms automatic p99 was an isolated slow sample in the reverse-order pair. The cause of that spike is unresolved. Exterior latency varied even though both modes used the same interval kernel.

On the crossing route, Auto Interval's p95 was 75.84–78.09 ms. The slow crossing frames 9, 15, and 16 still use intervals, so admission leaves the dominant cost on those views. The mode remains opt-in. These results cover the existing four-torus scene, one machine, and one rendering resolution.

#
## Validation

Release passed 49/49 and headless Debug and ASan/UBSan each passed 40/40. Leak detection was disabled. The geometry checks compare automatic and explicit branches at the exterior spawn, inside a tube, and in the empty torus hole. An X11 walkthrough verified **O** selected Auto Interval and reproduced the explicit Interval shaded and Work views from outside the reef.

```sh
ctest --test-dir /tmp/dre-gfx020-candidate --output-on-failure -j 1
ctest --test-dir /tmp/dre-gfx020-debug --output-on-failure -j 1
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx020-san --output-on-failure -j 1
```
