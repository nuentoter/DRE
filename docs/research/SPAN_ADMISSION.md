# GFX-021 · Incremental scanline bounds by triangle height

The hypothesis is that requiring a minimum triangle height recovers the setup cost of incremental bounds over more rows and avoids some of the overhead seen in World Lab. GFX-020 found lower Labyrinth process cycles and higher World Lab frame times with incremental stepping on every triangle. Linear edge functions and incremental raster traversal are established practice. This experiment tests when to use the existing exact kernel. [GFX-020](INCREMENTAL_SPANS.md), [Pineda's polygon rasterization paper](https://doi.org/10.1145/54852.378457)

The control computes span intersections directly. The always-step comparison uses GFX-020's incremental kernel on every rasterized triangle. The candidate admits triangles that visit at least 16 rows after clipping to the active render region. The cutoff was chosen before timing as a simple amortization test. All three kernels use the same top-left rule, depth interpolation and shading. The candidate adds a triangle-height comparison and uses GFX-020's 120 bytes of explicit local edge state. Persistent scene and renderer buffers are identical by construction.

`DRE_CHAMBER_INCREMENTAL_MIN_ROWS` accepts values from 1 to 4096. It defaults to 1 and applies when `DRE_CHAMBER_INCREMENTAL_SPANS` is enabled.

## Reproduction

Build all configurations with GCC 16.2.1 in CMake Release, with row profiling disabled and both camera-ray reuse and packed depth enabled. The capture reused the GFX-020 always-step executable. Building the current source with `DRE_CHAMBER_INCREMENTAL_MIN_ROWS=1` selects the same unconditional stepping path.

```sh
for variant in control always threshold; do
  incremental=ON
  rows=1
  if [ "$variant" = control ]; then incremental=OFF; fi
  if [ "$variant" = threshold ]; then rows=16; fi
  cmake -S . -B "/tmp/dre-gfx021-$variant" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DDRE_DISPLAY=ON -DDRE_CHAMBER_STONE_RAYS=ON -DDRE_CHAMBER_PACKED_DEPTH=ON \
    -DDRE_CHAMBER_INCREMENTAL_SPANS="$incremental" -DDRE_CHAMBER_INCREMENTAL_MIN_ROWS="$rows"
  cmake --build "/tmp/dre-gfx021-$variant" -j 1
done

run() {
  variant=$1
  shift
  taskset -c 1 perf stat -x, -e cycles:u,instructions:u -- \
    "/tmp/dre-gfx021-$variant/dre_chamber_bench" --seed 12345 --size 640x480 --view shaded "$@"
}

route() {
  run "$1" --room labyrinth --mode TC-007 --maze-size 16 --warmup 10 --tick "$2" --frames "$3"
}

for variant in control always threshold threshold always control; do
  route "$variant" 0 1820
done
route control 65 60
route threshold 65 60
route threshold 700 90
route control 700 90
for variant in control always threshold threshold always control; do
  run "$variant" --room lab --warmup 30 --frames 120
done
for variant in control always threshold threshold always control; do
  run "$variant" --room lab --warmup 30 --frames 360 --lab-route --lab-open
done
```

The [standard Labyrinth route](chamber/WORLD_LAB.md#reference-and-measurement) includes the gate and reveal, which also have dedicated captures. The [World Lab](chamber/LAB_BENCHMARK.md) fixed view holds the spawn camera and the moving view opens the gate with a populated readout. Both animate sparks, use authored materials and use full serial redraw. Report frame median, p95 and p99 from the renderer only, excluding setup, checksums and presentation. Process counters include setup, warmup and checksums. The renderer hashes both output planes and accumulates render work for each run.

## Results on the Core i5 M 520

The runs used logical CPU 1 on the Core i5 M 520 at 2.40 GHz with turbo enabled, the `schedutil` governor, 7.55 GiB RAM and Linux 7.2.14-arch1-1. GCC 16.2.1 compiled the renderer and scene as C++20 with `-O3 -DNDEBUG -ffp-contract=off`. The table follows capture order. [Raw benchmark and counter data](results/GFX-021-M520.csv)

| Run | Median, ms | p95, ms | p99, ms | User cycles, billions | User instructions, billions |
|---|---:|---:|---:|---:|---:|
| full-control-1 | 21.37 | 49.73 | 79.34 | 92.19 | 100.12 |
| full-always-1 | 19.70 | 32.76 | 53.57 | 81.68 | 102.75 |
| full-threshold-1 | 21.27 | 27.63 | 34.87 | 78.56 | 103.00 |
| full-threshold-2 | 22.22 | 28.89 | 36.81 | 78.80 | 103.00 |
| full-always-2 | 22.49 | 31.39 | 41.66 | 79.45 | 102.75 |
| full-control-2 | 23.72 | 34.68 | 43.97 | 83.92 | 100.12 |
| gate-control | 24.33 | 35.10 | 39.81 | 3.50 | 4.27 |
| gate-threshold | 22.43 | 24.93 | 29.93 | 3.28 | 4.43 |
| reveal-threshold | 19.61 | 23.22 | 28.15 | 3.98 | 5.57 |
| reveal-control | 20.79 | 28.25 | 36.72 | 4.33 | 5.44 |
| fixed-control-1 | 44.14 | 52.18 | 58.43 | 13.40 | 16.60 |
| fixed-always-1 | 46.34 | 55.66 | 67.83 | 14.19 | 17.81 |
| fixed-threshold-1 | 42.51 | 50.09 | 55.41 | 13.28 | 17.12 |
| fixed-threshold-2 | 41.23 | 49.41 | 61.03 | 13.32 | 17.12 |
| fixed-always-2 | 43.27 | 58.25 | 71.08 | 14.44 | 17.81 |
| fixed-control-2 | 41.78 | 48.93 | 54.25 | 13.53 | 16.60 |
| moving-control-1 | 27.83 | 43.51 | 65.40 | 25.83 | 30.89 |
| moving-always-1 | 28.60 | 44.27 | 54.50 | 26.74 | 32.97 |
| moving-threshold-1 | 27.06 | 39.28 | 47.24 | 25.12 | 31.82 |
| moving-threshold-2 | 25.79 | 40.76 | 57.62 | 25.10 | 31.82 |
| moving-always-2 | 27.29 | 47.61 | 66.46 | 26.28 | 32.97 |
| moving-control-2 | 26.76 | 39.51 | 45.50 | 25.50 | 30.89 |

Color and reciprocal-depth sequence hashes and the recorded work counts matched within each workload. Full-route hashes also matched GFX-020. All three kernels used 2,737,672 bytes of persistent scene and renderer payload for Labyrinth and 20,236,808 bytes for World Lab.

The 16-row cutoff lowered Labyrinth full-route p95 in both orders relative to direct intersection and always stepping. Its p95 was 27.63–28.89 ms against the 16.67 ms target. The cutoff used 6.1–14.8% fewer process cycles than direct intersection and 0.8–3.8% fewer than always stepping. It retired about 2.9% more instructions than direct intersection in both runs. Median was faster than direct intersection in both pairs and mixed relative to always stepping. Gate and reveal p95 also fell in the single comparisons with direct intersection.

In World Lab, the cutoff lowered median and p95 relative to always stepping in both fixed and moving pairs. Relative to direct intersection, median fell in all four pairs and p95 improved in the first pair and regressed in the reverse-order pair for each view. The process used fewer cycles than both comparisons in every World Lab pair.

The two direct Labyrinth p95 values differed by 15.05 ms. The cause of that spread is unresolved. Whole-process counters show lower cycle counts for the cutoff but cannot isolate the cost of span setup. This experiment covers a single cutoff, one machine and 640×480 CPU render times. Per-triangle admission counts and interactive presentation times were unmeasured. The cutoff remains opt-in.

## Validation

Use the Release builds above for the control and threshold CTest runs. The validation below was run with the GFX-020 build directories reconfigured in place.

```sh
ctest --test-dir /tmp/dre-gfx021-control --output-on-failure -j 1
ctest --test-dir /tmp/dre-gfx021-threshold --output-on-failure -j 1

cmake -S . -B /tmp/dre-gfx021-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DDRE_DISPLAY=OFF -DDRE_CHAMBER_STONE_RAYS=ON -DDRE_CHAMBER_PACKED_DEPTH=ON \
  -DDRE_CHAMBER_INCREMENTAL_SPANS=ON -DDRE_CHAMBER_INCREMENTAL_MIN_ROWS=16
cmake --build /tmp/dre-gfx021-debug -j 1
ctest --test-dir /tmp/dre-gfx021-debug --output-on-failure -j 1

cmake -S . -B /tmp/dre-gfx021-san -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DDRE_DISPLAY=OFF -DDRE_CHAMBER_STONE_RAYS=ON -DDRE_CHAMBER_PACKED_DEPTH=ON \
  -DDRE_CHAMBER_INCREMENTAL_SPANS=ON -DDRE_CHAMBER_INCREMENTAL_MIN_ROWS=16 \
  '-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie'
cmake --build /tmp/dre-gfx021-san -j 1
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx021-san --output-on-failure -j 1

cmake -S . -B /tmp/dre-gfx021-invalid -G Ninja -DDRE_DISPLAY=OFF \
  -DDRE_CHAMBER_INCREMENTAL_SPANS=ON -DDRE_CHAMBER_INCREMENTAL_MIN_ROWS=4097
```

Both Release builds passed 47/47 tests, including the SDL2 dummy-driver smoke tests. Headless Debug and ASan/UBSan each passed 39/39. Leak detection was disabled for ASan. The last command failed with the expected cutoff validation error.
