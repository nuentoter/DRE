# GFX-018 · Labyrinth frame-time tail

The hypothesis is that some views repeatedly miss the 60 FPS CPU render budget and that stage timings can identify where those views spend the extra time. Frame-time profiling is established practice. The control is uninstrumented full redraw with both [camera-ray reuse](STONE_RAYS.md) and [packed reciprocal depth](PACKED_DEPTH.md). The diagnostic enables the existing `RasterProfile` on the same renderer. Both paths render all 1,820 ticks of the standard 640 × 480, 16 × 16 Labyrinth route with seed 12345 and TC-007.

The probe runs uninstrumented, profiled, profiled, then uninstrumented, with ten warmup frames per pass. Stage timers count clear, geometry, covered-span rasterization including depth, deferred stone resolve, and diagnostic work. State sampling, checksum calculation, CSV output and SDL presentation are outside render timing. Per-triangle clock reads add overhead to the profiled passes. Use the uninstrumented passes for frame-budget comparisons.

A tick counts as a repeatable miss if it exceeds the 60 Hz budget in both uninstrumented passes. Rank those ticks by the lower of their two measured render times to limit the influence of isolated spikes. A repeatable hit is within budget in both uninstrumented passes. Compare the median of each profiled stage between these groups. Frame percentiles use nearest rank for p95 and p99 and average the middle values for the median.

## Reproduction

```sh
build=/tmp/dre-span-release
cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON \
  -DDRE_CHAMBER_RASTER_CONTROL=OFF -DDRE_CHAMBER_STONE_RAYS=ON \
  -DDRE_CHAMBER_PACKED_DEPTH=ON
cmake --build "$build" -j 3
c++ -O3 -DNDEBUG -std=c++20 -Wall -Wextra -Wpedantic -ffp-contract=off \
  -Iinclude -Isrc/chamber research/experiments/labyrinth_profile.cpp -L"$build" \
  -ldre_chamber_reference -ldre_chamber_scene -ldre_backdrop_kernel -o /tmp/dre-gfx018-profile
taskset -c 1 perf stat -x, -e cycles:u,instructions:u -o /tmp/dre-gfx018.perf -- \
  /tmp/dre-gfx018-profile > /tmp/dre-gfx018.csv
```

## Results

The runs used logical CPU 1 on a Core i5 M 520 with 7.6 GiB RAM, turbo enabled and the `schedutil` governor. The existing Release libraries used GCC 16.2.1 and C++20 with `-O3 -DNDEBUG` and `-ffp-contract=off`. The probe reserved 305,760 bytes for its 1,820 sample records. The renderer and scene used the same 2,737,424-byte persistent payload as GFX-017. [Per-tick data](results/GFX-018-M520.csv)

| Pass | Median, ms | p95, ms | p99, ms | Ticks over budget |
|---|---:|---:|---:|---:|
| 0, uninstrumented | 15.70 | 19.18 | 22.66 | 670 |
| 1, profiled | 15.88 | 19.81 | 22.76 | 699 |
| 2, profiled | 15.78 | 19.20 | 22.48 | 661 |
| 3, uninstrumented | 15.86 | 19.46 | 22.52 | 685 |

A total of 487 ticks missed the budget in both uninstrumented runs, 952 met it in both, and 381 changed classification. Of the repeatable misses, 423 occurred between ticks 65 and 699, spanning the gate approach and the outbound aisle. The strongest repeated misses by the lower-of-two ranking were ticks 1221 (20.12 and 21.91 ms), 725 (19.87 and 22.19 ms), and 230 (19.60 and 19.22 ms). The median and tail describe different parts of the route.

| Tick group | Profile pass | Geometry median, ms | Coverage and depth median, ms | Material median, ms |
|---|---:|---:|---:|---:|
| Repeatable hits | 1 | 1.57 | 5.42 | 7.45 |
| Repeatable hits | 2 | 1.56 | 5.38 | 7.43 |
| Repeatable misses | 1 | 2.71 | 7.17 | 7.72 |
| Repeatable misses | 2 | 2.65 | 7.15 | 7.70 |
| 91 worst repeatable misses | 1 | 2.84 | 7.41 | 7.71 |
| 91 worst repeatable misses | 2 | 2.70 | 7.17 | 7.70 |

Coverage and depth accounted for the largest median stage increase in both comparisons, about 1.75–1.77 ms. Geometry added about 1.10–1.14 ms. Material resolve was the largest individual stage by median on the misses and rose by only about 0.27–0.28 ms. At the median, repeatable misses had 3,078 rasterized triangles and 1,312,795 covered samples, versus 1,041 triangles and 1,102,639 samples on repeatable hits. Depth writes were lower on the misses (728,416 versus 791,701). Those counts support investigating triangle setup, row-span work, and the cost of samples that fail depth. They cannot isolate those costs by themselves.

Stage totals agreed with externally timed profiled draws within 0.073 ms across the captured frames. Color and reciprocal-depth checksums, rasterized triangles, covered samples and depth writes matched at every tick across all four passes. This probe starts its depth hash at the FNV offset basis for each frame. The standard benchmark carries a single depth hash across all pixels and frames. The color sequence hash matched GFX-017. Process counters recorded 342,041,049,864 user cycles and 481,753,598,889 user instructions across the four passes, including setup, warmup, checksums and output.

The CPU frame-budget target remains open. Timer overhead and host scheduling limit stage attribution for individual spikes, and interactive frame intervals were outside the study. The next isolated measurement should separate row-span construction from covered-sample depth work in the repeated slow windows before choosing an exact raster change.

## Validation

The probe ran to completion against the existing Release build. CTest passed 39/39 in Release, including the SDL dummy-driver software smoke tests, and 33/33 in each headless build. The probe itself was exercised in Release.

```sh
ctest --test-dir /tmp/dre-span-release --output-on-failure
ctest --test-dir /tmp/dre-gfx011-debug --output-on-failure
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 \
  ctest --test-dir /tmp/dre-gfx011-san --output-on-failure
```
