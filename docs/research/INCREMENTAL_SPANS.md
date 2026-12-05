# GFX-020 · Incremental scanline bounds

The hypothesis is that exact incremental bounds reduce full-route render latency by removing divisions from the covered-span row loop. GFX-019 found that repeatable budget misses visited 86% more triangle rows than repeatable hits. Linear edge functions and incremental raster traversal are established prior art. [GFX-019 row timing](ROW_TIMING.md), [Pineda's polygon rasterization paper](https://doi.org/10.1145/54852.378457)

The control conditionally divides when a biased edge inequality narrows the current span. The candidate computes a floor quotient and nonnegative remainder for each nonhorizontal edge at the first clipped row. For an inequality `value + x*dx >= 0`, the lower bound uses `floor((-value + dx - 1)/dx)` when `dx > 0`, and the upper bound uses `floor(value/(-dx))` when `dx < 0`. The row increment has its own quotient and remainder. Adding two normalized remainders needs at most one carry, including when the row increment is negative. Horizontal coverage uses the original biased edge sign. Both paths use the original edge values for depth interpolation and preserve the top-left rule.

The candidate uses at most 120 bytes of explicit bound state per triangle invocation, with no extra persistent buffers. The candidate trades conditional division for two quotient/remainder decompositions per nonhorizontal edge during setup and a comparison and carry update per edge per row. That trade can favor the control on short triangles or edges that rarely narrow the span. The candidate is selected by `DRE_CHAMBER_INCREMENTAL_SPANS`, which defaults to OFF.

## Reproduction

```sh
for variant in control candidate; do
  incremental=OFF
  if [ "$variant" = candidate ]; then incremental=ON; fi
  build=/tmp/dre-gfx020-$variant
  cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DDRE_DISPLAY=ON -DDRE_CHAMBER_STONE_RAYS=ON -DDRE_CHAMBER_PACKED_DEPTH=ON \
    -DDRE_CHAMBER_INCREMENTAL_SPANS="$incremental"
  cmake --build "$build" -j 1
done

out=/tmp/dre-gfx020-runs
mkdir -p "$out"
run() {
  label=$1 variant=$2 tick=$3 frames=$4
  taskset -c 1 perf stat -x, -e cycles:u,instructions:u -o "$out/$label.perf" -- \
    "/tmp/dre-gfx020-$variant/dre_chamber_bench" --room labyrinth --mode TC-007 \
    --maze-size 16 --seed 12345 --size 640x480 --view shaded --tick "$tick" \
    --warmup 10 --frames "$frames" > "$out/$label.csv"
}
run full-control-1 control 0 1820
run full-candidate-1 candidate 0 1820
run full-candidate-2 candidate 0 1820
run full-control-2 control 0 1820
run gate-control control 65 60
run gate-candidate candidate 65 60
run reveal-candidate candidate 700 90
run reveal-control control 700 90

lab() {
  local label=$1 variant=$2 frames=$3
  shift 3
  taskset -c 1 perf stat -x, -e cycles:u,instructions:u -o "$out/$label.perf" -- \
    "/tmp/dre-gfx020-$variant/dre_chamber_bench" --room lab --size 640x480 \
    --seed 12345 --warmup 30 --frames "$frames" "$@" > "$out/$label.csv"
}
lab fixed-control-1 control 120
lab fixed-candidate-1 candidate 120
lab fixed-candidate-2 candidate 120
lab fixed-control-2 control 120
lab moving-control-1 control 360 --lab-route --lab-open
lab moving-candidate-1 candidate 360 --lab-route --lab-open
lab moving-candidate-2 candidate 360 --lab-route --lab-open
lab moving-control-2 control 360 --lab-route --lab-open
```

Row profiling is disabled. Frame times include the full CPU redraw and exclude scene setup, state sampling, checksums and SDL presentation. The median averages the two middle samples for even counts. p95 and p99 use nearest rank. The benchmark hashes both output planes across all ticks and accumulates render work. Process counters also include warmup, setup and checksum work.

The fixed and moving [World Lab](chamber/LAB_BENCHMARK.md) runs use the same full serial redraw and authored materials as the Labyrinth build. The fixed view retains the spawn camera while the sparks animate. The moving view opens the gate and animates the camera with the populated readout.

## Results on the Core i5 M 520

The runs used logical CPU 1 of the Core i5 M 520 at 2.40 GHz with turbo enabled, the `schedutil` governor, 7.55 GiB of RAM and Linux 7.2.14-arch1-1. GCC 16.2.1 compiled the renderer and scene as C++20 with `-O3 -DNDEBUG -ffp-contract=off`. Both builds used camera-ray reuse and packed depth. The table is in capture order. [Raw benchmark and counter data](results/GFX-020-M520.csv)

| Run | Median, ms | p95, ms | p99, ms | User cycles, billions | User instructions, billions |
|---|---:|---:|---:|---:|---:|
| full-control-1 | 19.31 | 23.23 | 25.57 | 73.75 | 100.83 |
| full-candidate-1 | 16.93 | 20.35 | 22.91 | 70.31 | 102.75 |
| full-candidate-2 | 16.00 | 19.49 | 21.91 | 70.74 | 102.75 |
| full-control-2 | 14.66 | 19.05 | 21.25 | 74.55 | 100.83 |
| gate-control | 15.30 | 16.81 | 21.46 | 3.16 | 4.31 |
| gate-candidate | 14.35 | 16.07 | 16.38 | 3.02 | 4.44 |
| reveal-candidate | 12.81 | 14.82 | 15.30 | 3.80 | 5.55 |
| reveal-control | 13.23 | 16.01 | 18.52 | 3.90 | 5.47 |
| fixed-control-1 | 28.54 | 31.02 | 38.85 | 12.38 | 16.54 |
| fixed-candidate-1 | 29.98 | 37.92 | 39.69 | 13.13 | 17.81 |
| fixed-candidate-2 | 30.00 | 33.54 | 38.86 | 13.01 | 17.81 |
| fixed-control-2 | 28.38 | 30.22 | 37.10 | 12.30 | 16.54 |
| moving-control-1 | 19.38 | 28.55 | 34.59 | 23.39 | 30.85 |
| moving-candidate-1 | 20.14 | 29.77 | 34.44 | 23.98 | 32.97 |
| moving-candidate-2 | 19.88 | 29.48 | 35.46 | 23.96 | 32.97 |
| moving-control-2 | 19.29 | 28.25 | 32.14 | 23.35 | 30.85 |

For each workload, color and reciprocal-depth sequence checksums and all recorded render work counts matched across control and candidate runs. The full Labyrinth route also reproduced the GFX-017 sequence hashes. The persistent scene and renderer payload was 2,737,672 bytes for Labyrinth and 20,236,808 bytes for the World Lab. Measured payload was equal across kernels.

On the full Labyrinth route, candidate process cycles fell 4.7–5.1% and retired instructions rose 1.9% in the two pairs. Median render time fell 12.3% in the first pair and rose 9.2% in the reverse-order pair. p95 moved in the same direction as the median, with candidate values of 19.49–20.35 ms against the 16.67 ms target. The two control medians differed by 4.66 ms. The capture leaves the cause unresolved. Gate and reveal p95 improved in their single pairs.

World Lab median increased 5.0–5.7% in both fixed-view pairs and 3.0–3.9% in both moving pairs. Candidate p95 and process cycles also rose in each pair. These results leave the candidate opt-in. The experiment measures one machine at 640×480, and the counters cover the whole process. The runs do not isolate the cost of each edge update or measure interactive presentation latency.

## Validation

```sh
ctest --test-dir /tmp/dre-gfx020-control --output-on-failure -j 1
ctest --test-dir /tmp/dre-gfx020-candidate --output-on-failure -j 1

cmake -S . -B /tmp/dre-gfx020-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DDRE_DISPLAY=OFF -DDRE_CHAMBER_STONE_RAYS=ON -DDRE_CHAMBER_PACKED_DEPTH=ON \
  -DDRE_CHAMBER_INCREMENTAL_SPANS=ON
cmake --build /tmp/dre-gfx020-debug -j 1
ctest --test-dir /tmp/dre-gfx020-debug --output-on-failure -j 1

cmake -S . -B /tmp/dre-gfx020-san -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DDRE_DISPLAY=OFF -DDRE_CHAMBER_STONE_RAYS=ON -DDRE_CHAMBER_PACKED_DEPTH=ON \
  -DDRE_CHAMBER_INCREMENTAL_SPANS=ON \
  '-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie'
cmake --build /tmp/dre-gfx020-san -j 1
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx020-san --output-on-failure -j 1
```

Both Release builds passed 47/47 tests, including the SDL2 software path with the dummy driver. Headless Debug and ASan/UBSan each passed 39/39. Leak detection was disabled for the sanitizer run.
