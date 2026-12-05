# GFX-012 · Covered spans and deferred stone texturing

On the standard 16 × 16 Labyrinth route, the hypothesis is that skipping uncovered samples and avoiding texture lookup for overwritten samples will reduce CPU render time at identical image quality. The control evaluates three edge inequalities at each pixel of a triangle’s clipped bounding box and textures every depth-winning stone sample immediately. The candidate solves the same integer inequalities once per row and rasterizes their intersection. It retains the top-left convention, triangle order and the arithmetic used to compute reciprocal depth.

For regular and projection-cached redraw, the candidate packs the winning texture axis into the high byte of the color plane. After rasterization, it textures the surviving stone samples and restores opaque alpha. The pass covers the redraw region and is skipped when that region receives no stone triangles. The backdrop path uses the span walker and continues to texture samples during rasterization, so retained tiles contain final color. The change uses existing color and depth planes and allocates no additional buffers.

Linear edge equations and postprocessing over visible-surface attributes have established precedents. [Pineda, 1988](https://people.csail.mit.edu/ericchan/bib/pdf/p17-pineda.pdf) [Saito and Takahashi, 1990](https://www.cs.princeton.edu/courses/archive/fall00/cs597b/papers/saito90.pdf)

## Reproduction

```sh
cmake -S . -B /tmp/dre-span-release -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DDRE_DISPLAY=ON -DDRE_CHAMBER_RASTER_CONTROL=OFF
cmake -S . -B /tmp/dre-span-control -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DDRE_DISPLAY=ON -DDRE_CHAMBER_RASTER_CONTROL=ON
cmake --build /tmp/dre-span-release -j 2
cmake --build /tmp/dre-span-control -j 2 --target dre_chamber_bench
ctest --test-dir /tmp/dre-span-release --output-on-failure

mkdir -p /tmp/dre-gfx012-runs
run_case() {
  taskset -c 1 "/tmp/dre-span-$1/dre_chamber_bench" --room labyrinth \
    --mode TC-007 --view shaded --maze-size 16 --seed 12345 --size 640x480 \
    --warmup 10 --frames 1820 > "/tmp/dre-gfx012-runs/$1-$2.csv"
}
run_case release 1
run_case control 1
run_case control 2
run_case release 2
```

Each run warms up on the first ten states, then measures ticks 0 through 1819, including the approach, gate crossings, turns and chamber reveal. The timed section includes clearing, geometry processing, rasterization and the material resolve. It excludes state sampling, both output checksums and SDL presentation. The median averages the middle two observations, and p95 and p99 use nearest rank.

The Core i5 M 520 has two cores, four logical CPUs and 7.6 GiB RAM. Measurements used logical CPU 1 with the `schedutil` governor and turbo enabled. Both Release builds used GCC 16.2.1, C++20, `-O3 -DNDEBUG`, and `-ffp-contract=off` for the scene and renderer. The run data contains software counters. Hardware performance counters were not collected.

## Results

| Kernel | Run | Median, ms | p95, ms | p99, ms |
|---|---:|---:|---:|---:|
| Original | 1 | 47.50 | 59.14 | 65.54 |
| Covered spans and deferred stone texturing | 1 | 30.55 | 38.08 | 41.07 |
| Original | 2 | 38.27 | 48.66 | 55.66 |
| Covered spans and deferred stone texturing | 2 | 21.27 | 25.99 | 29.74 |

All four runs matched in color sequence checksum (`12602441519705390341`), reciprocal-depth sequence checksum (`12877506019699006974`), raster counters and scene plus renderer payload (2,737,400 bytes). The candidate reduced p95 by 35.6% and 46.6% in the paired runs. The spread across runs is substantial, and the comparison measures the joint effect of the two changes. [Raw measurements](results/GFX-012-M520.csv)

Both candidate runs exceeded the 16.67 ms headless p95 budget. Interactive frame intervals remain unmeasured. The route still covers an average of 1.21 million raster samples per frame at 640 × 480. Coverage includes overdraw, so conservative occlusion is a candidate for reducing the work before depth interpolation.

## Validation

```sh
cmake -S . -B /tmp/dre-gfx011-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DDRE_DISPLAY=OFF
cmake --build /tmp/dre-gfx011-debug -j 2
ctest --test-dir /tmp/dre-gfx011-debug --output-on-failure

cmake -S . -B /tmp/dre-gfx011-san -G Ninja -DCMAKE_BUILD_TYPE=Debug -DDRE_DISPLAY=OFF \
  '-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie' \
  -DCMAKE_EXE_LINKER_FLAGS=-no-pie
cmake --build /tmp/dre-gfx011-san -j 2
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 ctest --test-dir /tmp/dre-gfx011-san --output-on-failure
```

Release passed 37/37, including the four frozen snapshots and SDL dummy software display. Debug headless and ASan/UBSan headless each passed 31/31. The sanitizer invocation disabled leak detection. Ninja repeatedly reported truncated dependency logs when reopening the Release build directories. The build commands recovered and completed before measurement.

The builds also produced byte-identical shaded, depth and wireframe PPMs at 1 × 1 on tick 65 and 319 × 241 on tick 720. These checks used the same Labyrinth scenario and seed as the timed run, with `--size SIZE --tick TICK --view VIEW --snapshot FILE` and compared the output files using `cmp`.
