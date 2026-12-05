# GFX-019 · Labyrinth row-span timing

The hypothesis is that the extra coverage and depth time in slow Labyrinth views comes from drawing the covered spans. The [GFX-018 route trace](LABYRINTH_TAIL.md) grouped span preparation and drawing under one raster timer. This experiment splits those timings on the same renderer with [camera-ray reuse](STONE_RAYS.md) and [packed depth](PACKED_DEPTH.md). Stage instrumentation is established profiling practice.

The control is a full redraw with profiling disabled. The diagnostic adds row-boundary clock reads through the opt-in `DRE_CHAMBER_PROFILE_ROWS` build and the existing `RasterProfile` argument. Row setup measures span intersection, initial edge values and output indexing. Row draw measures the packed and scalar work, including depth calculation, testing, and winning color/depth writes. Rows with empty spans contribute to the timings and row count. Triangle setup, row advance, work accounting and instrumentation bookkeeping remain in the residual of the coarse raster stage. The renderer uses the same scene and framebuffer storage. The split adds three 64-bit counters to the caller's profile record and no per-row buffer.

Use the [standard route](chamber/WORLD_LAB.md#reference-and-measurement) at 640 × 480, seed 12345, 1,820 ticks and ten warmups per pass. Passes 0 and 3 measure total render latency with timers disabled. Passes 1 and 2 collect the stage timings. Select repeatable hits and misses from the two uninstrumented **GFX-018** passes using the 60 Hz budget. Freeze those cohorts before examining the split data. Select the 91 worst repeatable misses by the lower of their two GFX-018 render times. Also inspect the established gate approach and chamber reveal samples and the intervening outbound window.

## Reproduction

```sh
build=/tmp/dre-span-release
cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON \
  -DDRE_CHAMBER_RASTER_CONTROL=OFF -DDRE_CHAMBER_STONE_RAYS=ON \
  -DDRE_CHAMBER_PACKED_DEPTH=ON -DDRE_CHAMBER_PROFILE_ROWS=ON
cmake --build "$build" -j 3
c++ -O3 -DNDEBUG -std=c++20 -Wall -Wextra -Wpedantic -ffp-contract=off \
  -Iinclude -Isrc/chamber research/experiments/labyrinth_profile.cpp -L"$build" \
  -ldre_chamber_reference -ldre_chamber_scene -ldre_backdrop_kernel -o /tmp/dre-gfx019-profile-fixed
taskset -c 1 perf stat -x, -e cycles:u,instructions:u -o /tmp/dre-gfx019-fixed.perf -- \
  /tmp/dre-gfx019-profile-fixed > /tmp/dre-gfx019-fixed.csv
```

Render timing excludes state sampling, checksums, output, allocation and SDL presentation. The median averages the middle samples. p95 and p99 use nearest rank. Treat profiled pass latency as an overhead check. Clock reads and changed instruction scheduling perturb the measured stages, especially for short rows. Row-normalized values help distinguish the effect of timing more rows from the per-row cost of doing work.


## Results

GCC 16.2.1 compiled the probe and renderer as C++20 with `-O3 -DNDEBUG -ffp-contract=off`. The runs used logical CPU 1 on the Core i5 M 520 with 7.6 GiB RAM, turbo enabled and the `schedutil` governor. The persistent renderer and scene payload was 2,737,424 bytes. The probe reserved 349,440 bytes for 1,820 records. Aggregate process counters across four passes recorded 392,904,264,917 user cycles and 544,424,194,421 user instructions. Those counters include setup, warmup, checksums and output. [Per-tick measurements](results/GFX-019-M520.csv)

| Pass | Median, ms | p95, ms | p99, ms |
|---|---:|---:|---:|
| 0, uninstrumented | 16.13 | 38.85 | 49.15 |
| 1, profiled | 20.64 | 26.31 | 30.40 |
| 2, profiled | 20.70 | 26.27 | 30.68 |
| 3, uninstrumented | 15.86 | 19.05 | 22.18 |

The uninstrumented tails differed substantially. Both exceeded 16.67 ms. The first pass's high tail had no isolated cause in the capture. The profiled medians were roughly 4.5–4.8 ms above the uninstrumented medians, including instrumentation and between-pass variability. Use the split to compare stage behavior. Use the uninstrumented runs to assess frame latency.

| GFX-018 cohort or route window | Median raster rows | Setup median across passes, ms | Draw median across passes, ms |
|---|---:|---:|---:|
| 952 repeatable hits | 38,340 | 2.10–2.12 | 5.44–5.45 |
| 487 repeatable misses | 71,452 | 3.935–3.943 | 7.10–7.15 |
| 91 worst repeatable misses | 74,005 | 4.039–4.042 | 7.15–7.24 |
| Gate approach, ticks 65–124 | 77,695 | 4.22–4.28 | 7.78–7.79 |
| Outbound aisle, ticks 125–699 | 63,678 | 3.53–3.59 | 6.81–6.82 |
| Chamber reveal, ticks 700–789 | 40,239 | 2.16–2.29 | 6.06–6.21 |

Compared with hits, repeatable misses took about 1.83 ms more in setup and 1.67–1.70 ms more in drawing under instrumentation. They visited 86% more triangle rows. The median of each frame's setup time per raster row stayed near 54–55 ns, while draw time per raster row fell from about 138 ns to 102 ns. Those per-row values include timer costs. The unassigned raster residual also grew, from about 1.38 ms to 2.65 ms. The hypothesis that covered-span drawing alone accounts for the excess was unsupported. Draw was the larger timed portion, and span setup showed a comparable increase on the slow ticks.

Color and depth checksums and the three recorded work counts matched GFX-018 at every tick in all four passes. Both row timings and counts were positive on every profiled tick, and setup plus draw always fit inside the coarse raster interval. The initial capture used an object built before the row counter was added. It was discarded and the published capture used rebuilt objects.

The next kernel study should test exact scanline edge stepping for span bounds, with the existing integer intersection as the control. A running quotient and remainder could replace recurring division for shallow scanline-to-scanline bound changes. Measure total uninstrumented latency and preserve the same coverage, color and depth across the gate, reveal and full route. The instrumented setup times do not establish the speedup available from that change.

## Validation commands

```sh
ctest --test-dir /tmp/dre-span-release --output-on-failure
cmake -S . -B /tmp/dre-gfx011-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DDRE_DISPLAY=OFF -DDRE_CHAMBER_STONE_RAYS=ON -DDRE_CHAMBER_PACKED_DEPTH=ON \
  -DDRE_CHAMBER_PROFILE_ROWS=OFF
cmake --build /tmp/dre-gfx011-debug -j 2
ctest --test-dir /tmp/dre-gfx011-debug --output-on-failure
cmake -S . -B /tmp/dre-gfx011-san -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DDRE_DISPLAY=OFF -DDRE_CHAMBER_STONE_RAYS=ON -DDRE_CHAMBER_PACKED_DEPTH=ON \
  -DDRE_CHAMBER_PROFILE_ROWS=ON \
  '-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie' \
  -DCMAKE_EXE_LINKER_FLAGS=-no-pie
cmake --build /tmp/dre-gfx011-san -j 2
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 \
  ctest --test-dir /tmp/dre-gfx011-san --output-on-failure
```

Release passed 39/39, including SDL software smoke tests with the dummy driver. Headless Debug with the split compiled out and ASan/UBSan with it enabled each passed 33/33. Leak detection was disabled for the sanitizer run. Ninja recovered from a truncated dependency log during the Release rebuild.
