# ALT-010 · Torus Reef crossing latency profile

The hypothesis is that quartic fallback explains the highest frame times on ALT-009's crossing route. The control is an ordinary Auto Guard render. The diagnostic times only calls to the quartic fallback, classifies each call by its trigger, and leaves normal rendering untouched when the profile is absent. Separating cost centers with monotonic-clock instrumentation is established profiling practice. [ALT-009 crossing benchmark](REEF_ADMISSION.md)

The three triggers are grazing contact, suspected buried exit, and march-budget exhaustion. The profiler also counts primitive quartic solves for each trigger. One retried ray can send multiple primitives to the root solver. Stage time includes interval setup, root isolation, union testing and returned contact construction within the quartic call. The remaining frame interval includes ray preparation, marching, output and bookkeeping. Timer reads around fallback calls perturb the measured work, so pair the diagnostic runs with unprofiled renders.

## Reproduction

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build --target dre_chamber dre_geometry_lab_bench
taskset -c 1 perf stat -x, -e cycles:u,instructions:u -- ./build/dre_geometry_lab_bench --reef-tail
```

The fixture is the 24-frame 320×180 crossing route at X=0.55, Y=0.17 and Z=4(1−cos phase), with a yaw excursion of 0.14 radians. Each mode uses five warmups. Three pairs reverse order in the middle pair. Each timed render writes shaded color and depth. The capture excludes camera setup, reference-frame generation, validation, checksums and presentation. All timed frames must exactly match an earlier unprofiled frame at the same camera pose. Profile trigger totals must match the renderer's fallback count.

Auto Guard still uses the 352-byte primitive table and 460,800 bytes of frame buffers. Profiling adds a 72-byte caller-owned counter record with no per-ray heap allocation. The benchmark stores 11,059,200 bytes of expected frame output plus 3,264 bytes of frame records, outside the timed renderer. Work and time are recorded per frame so repeatable slow frames can be distinguished from isolated latency spikes.


## Results on the Core i5 M 520

The capture used logical CPU 1, Linux 7.2.14-arch1-1, 7.55 GiB of RAM, turbo enabled, and the `schedutil` governor. GCC 16.2.1 compiled C++20 Release with `-O3 -DNDEBUG -ffp-contract=off`. Aggregate process counters recorded 27.79 billion user cycles and 18.08 billion user instructions. They include the reference renders, warmups, checksums and both timed modes. [Per-frame measurements](results/ALT-010-M520.csv)

| Pair | Mode | Median ms | p95 ms | p99 ms |
|---|---|---:|---:|---:|
| 1 | Control | 39.67 | 108.49 | 111.14 |
| 1 | Profiled | 42.97 | 121.26 | 123.93 |
| 2 | Profiled | 39.36 | 106.59 | 110.30 |
| 2 | Control | 39.05 | 106.09 | 114.06 |
| 3 | Control | 39.99 | 115.90 | 123.47 |
| 3 | Profiled | 42.22 | 106.41 | 112.41 |

Median profiled frames took 0.31–3.30 ms longer in the three paired passes. p95 shifted in both directions. Treat those differences as timing variability plus instrumentation overhead. The render used the same path, work counts, color and depth in all six passes.

The slow frames below are the three largest frame medians in the unprofiled repeats. Frame 0 is the exterior spawn-side comparison. The stage columns are medians of independently computed quantities from the three profiled passes and may differ slightly from a sum of separately rounded medians.

| Frame | Unprofiled ms | Profiled ms | Fallback ms | Rest of frame ms | March distances | Fallback rays |
|---|---:|---:|---:|---:|---:|---:|
| 15 | 114.06 | 110.83 | 8.88 | 102.07 | 3,532,244 | 1,582 |
| 16 | 108.49 | 101.42 | 7.34 | 94.08 | 3,272,408 | 1,749 |
| 9 | 106.26 | 106.59 | 7.51 | 99.11 | 3,486,716 | 1,640 |
| 0 | 16.62 | 16.99 | 0.45 | 16.54 | 364,635 | 141 |

Grazing accounted for 13,877 of 15,794 fallback rays per crossing run and 40,933 primitive quartics. Exhaustion accounted for 1,917 rays and 5,849 primitive quartics. The buried-exit trigger did not fire on this route. Grazing consumed 53.80–59.15 ms across an entire profiled pass, and exhaustion consumed 7.86–8.58 ms. Timed fallback was about 7–8% of the profiled interval on the three slowest repeatable frames. The hypothesis that quartic fallback dominates the crossing latency tail was unsupported. Those frames instead performed roughly nine to ten times as many marched distance evaluations as frame 0. The residual still includes several costs, so the capture leaves the cost per march iteration and the reason for the extra iterations unresolved.

The study covers one machine and camera path. A follow-up can count march iterations by ray outcome and compare more selective ray intervals against the same exactness control.

## Validation

Release passed 49/49, including SDL2 dummy-driver coverage. Headless Debug and ASan/UBSan each passed 40/40, with leak detection disabled. The focused geometry check covers exit-trigger recording and profile resets. The route audit compared all 144 timed frames with the unprofiled pre-capture and verified that the profiled trigger totals matched each frame's fallback count.

```sh
ctest --test-dir /tmp/dre-gfx020-candidate --output-on-failure -j 1
ctest --test-dir /tmp/dre-gfx020-debug --output-on-failure -j 1
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx020-san --output-on-failure -j 1
```
