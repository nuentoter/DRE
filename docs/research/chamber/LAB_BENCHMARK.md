# LAB-001 World Lab frame time

The detailed starting lab is the benchmark fixture. Its relief geometry, authored stone texture, emissive displays and tubes, moving sparks, and gate lighting are part of the workload.

## Hypothesis and controls

A repeated camera can retain the static color, reciprocal depth, and submission order and redraw only the moving objects. When the camera moves, parallel raster layers can spread the work across CPU cores while retaining the original winner for equal-depth samples. These are standard static-backdrop and sort-last rendering techniques. DRE already has a regional backdrop control in [GFX-008](../STATIC_BACKDROP.md).

The control is `dre_chamber_bench --room lab` with full serial redraw. The optimized serial renderer also uses clip outcodes, conservative relief bounds, pixel-center raster bounds, and camera-ray reuse. The moving candidate retains camera-independent diffuse lighting, rasterizes three contiguous submission ranges, and merges color and reciprocal depth with the original order as the tiebreaker. It runs two persistent workers plus the calling thread. The interactive renderer uses the full-frame backdrop for repeat views and the layered renderer for changed views on supported CPUs. Non-full shading rates keep their existing renderer.

## Repeat the benchmark

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build

./build/dre_chamber_bench --room lab --size 640x480 --frames 120 --warmup 30
./build/dre_chamber_bench --room lab --size 640x480 --frames 120 --warmup 30 --lab-retain
./build/dre_chamber_bench --room lab --size 640x480 --frames 360 --warmup 30 --lab-route --lab-open
./build/dre_chamber_bench --room lab --size 640x480 --frames 360 --warmup 30 --lab-route --lab-open --lab-layered
```

The fixed view starts at spawn with the gate closed. The six-second route changes position, yaw, and pitch over ticks 0 through 359 while rendering the open gate and a populated selection screen. Both animate the tube sparks. Run the commands again in reverse order to reduce ordering bias. The timing surrounds CPU rendering only. Scene setup, warmup, checksums, keyboard input, walking collision, and SDL presentation are outside the timed interval. Reported memory is allocated scene and renderer payload, including retained buffers where selected. It excludes OS and thread stack memory. The timing runs use the monotonic clock.

## Core i5 M 520 results

Intel Core i5 M 520 at 2.40 GHz, two physical cores and four logical CPUs, about 7.55 GiB reported RAM, Linux 7.2.14-arch1-1, GCC 16.2.1. CMake Release used `-O3 -DNDEBUG` and `-ffp-contract=off` for the chamber renderer. The optional packed-depth, row-profiling, and raster-control build switches were off. All runs used tick 0, seed 12345, authored materials, full-rate shading, and the shaded view. The fixed fixture has 92,494 source triangles. The open-gate fixture with populated readout has 92,784.

| Workload | Method | Median (ms) | p95 (ms) | p99 (ms) | Payload |
|---|---|---:|---:|---:|---:|
| 640×480 fixed | Serial full redraw | 26.67–31.56 | 31.10–33.64 | 34.91–39.11 | 10.87 MiB |
| 640×480 fixed | Retained backdrop | 1.31–1.40 | 1.60–1.84 | 1.83–1.91 | 15.56 MiB |
| 640×480 open route | Serial full redraw | 19.87–19.95 | 27.58–28.77 | 31.97–35.20 | 10.87 MiB |
| 640×480 open route | Three layers | 14.29–14.58 | 17.91–18.11 | 19.29–21.07 | 15.88 MiB |
| 1366×768 fixed | Retained backdrop, one run | 4.66 | 5.50 | 5.96 | 32.54 MiB |
| 1366×768 open route | Three layers, one run | 43.74 | 54.92 | 56.58 | 32.86 MiB |

The original lab executable recorded 59.67 ms median, 67.80 ms p95, and 74.14 ms p99 in a separate 640×480 spawn run with 10 warmup and 60 measured frames. The first optimized serial implementation produced the same 60-frame color checksum. For the paired results above, both retained runs match the fixed control's color and reciprocal-depth hashes. Both layered runs match the open route control's color and reciprocal-depth hashes. A trial that replaced projection rounding and combined the layer merges was slower in the measured pair and was discarded. The [CSV](../results/LAB-001-M520.csv) records each final run.

A separate `perf stat -e cycles,instructions,cache-misses,branch-misses` run on the 640×480 layered route counted 32.60 billion user cycles, 33.88 billion user instructions, 39.28 million cache misses, and 73.38 million branch misses across the process and its workers, including warmup and checksum work. These are whole-process counts.

The moving candidate reached a 68.6–70.0 FPS median CPU render rate at 640×480. Its p95 remains above the 16.67 ms target, and the 1366×768 moving route still needs significant work. These renderer timings measure the default authored effects with the portal open and animated sparks. The optional shine and NPC settings have separate exactness checks.
