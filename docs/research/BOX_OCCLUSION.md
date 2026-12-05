# GFX-014 · Box occlusion against the depth buffer

The hypothesis is that rejecting a hidden box before face submission can save enough clipping and raster work to pay for a conservative depth query. The control uses the [GFX-012 raster kernel](RASTER_SPANS.md). The candidate keeps the same submission order and queries the reciprocal-depth plane already produced by earlier boxes, using the existing framebuffer storage. Depth-buffer occlusion has established prior art. [Greene, Kass and Miller, 1993](https://www.cs.princeton.edu/courses/archive/spr01/cs598b/papers/greene93.pdf)

The query projects the eight posed box vertices using the renderer's normal rounding rule. It runs only when all vertices lie inside the frustum, so no clip-generated vertex can extend the bounds. The query forms a conservative pixel rectangle and uses the nearest vertex reciprocal depth, padded for double arithmetic before rounding to float. A box can be skipped if every sample in the rectangle already has at least that reciprocal depth. The control keeps the existing sample on a depth tie. This allows rejection without changing face or box order.

The candidate scans at most 4,096 samples per box and stops at the first sample that fails the bound. This cap bounds the cost of a failed query at large screen footprints. The benchmark flag selects full redraw through `--box-occlusion`. The row-block candidate remains available independently.

## Reproduction

```sh
cmake -S . -B /tmp/dre-span-release -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DDRE_DISPLAY=ON -DDRE_CHAMBER_RASTER_CONTROL=OFF
cmake --build /tmp/dre-span-release -j 3
ctest --test-dir /tmp/dre-span-release --output-on-failure

mkdir -p /tmp/dre-gfx014-runs
run_case() {
  name=$1
  shift
  taskset -c 1 /tmp/dre-span-release/dre_chamber_bench --room labyrinth \
    --mode TC-007 --maze-size 16 --seed 12345 --size 640x480 --view shaded \
    --warmup 10 --frames 1820 "$@" > "/tmp/dre-gfx014-runs/$name.csv"
}
run_case candidate-1 --box-occlusion
run_case control-1
run_case control-2
run_case candidate-2 --box-occlusion
```

Both paths time the full CPU render, including the occlusion queries when enabled. Setup, state sampling, checksums and SDL presentation are outside render timing. Ten warmup frames precede the measured route, which spans ticks 0–1819. The median averages the two middle samples, and p95 and p99 use nearest rank. The CSV counts admitted depth queries, actual depth samples read, and boxes skipped before face submission.

The measurements used logical CPU 1 on a Core i5 M 520 with two cores, four logical CPUs, 7.6 GiB RAM, turbo enabled, and the `schedutil` governor. Both paths use the same GCC 16.2.1 Release binary with C++20, `-O3 -DNDEBUG`, and `-ffp-contract=off` for the scene and renderer. The full-route measurements use software work counters.

## Results

| Kernel | Run | Median, ms | p95, ms | p99, ms |
|---|---:|---:|---:|---:|
| GFX-012 | 1 | 31.15 | 58.76 | 84.02 |
| Box occlusion | 1 | 24.50 | 32.71 | 40.54 |
| GFX-012 | 2 | 42.35 | 73.51 | 105.25 |
| Box occlusion | 2 | 45.51 | 72.54 | 91.43 |

Both candidate runs skipped 163,305 boxes (12.75% of box instances), removing 979,830 face submissions and 783,236 rasterized triangles (23.83%). Across 339,620 admitted queries, the candidate read 146,584,862 depth samples. All runs matched in color checksum (`12602441519705390341`), reciprocal-depth checksum (`12877506019699006974`), depth writes, and scene plus renderer payload (2,737,424 bytes). [Raw measurements](results/GFX-014-M520.csv)

The candidate reduced p95 by 44.33% in the first pair and 1.31% in the second. Its median rose by 7.46% in the second pair. The timing spread makes the speedup uncertain, despite repeatable reductions in submitted work. Box occlusion remains opt-in. Both candidate runs exceed the 16.67 ms headless target, and interactive frame intervals remain unmeasured.

### Gate and chamber reveal

For one pair per segment, prefix the benchmark command with `taskset -c 1 perf stat -x, -e cycles:u,instructions:u --`. Keep the same fixture and warmup and replace the measured range with `--tick 65 --frames 60` for the gate and `--tick 700 --frames 90` for the reveal. Run candidate first for the gate and control first for the reveal. The counters cover the entire process, including setup, warmup and checksums.

| Segment | Kernel | User cycles | User instructions | Median, ms | p95, ms | p99, ms |
|---|---|---:|---:|---:|---:|---:|
| Gate | GFX-012 | 6,296,429,855 | 6,025,807,621 | 56.16 | 75.93 | 88.29 |
| Gate | Box occlusion | 5,625,221,254 | 5,553,025,396 | 47.03 | 69.50 | 84.66 |
| Reveal | GFX-012 | 7,560,113,512 | 7,667,442,769 | 44.40 | 63.50 | 77.81 |
| Reveal | Box occlusion | 7,545,613,104 | 7,491,482,657 | 43.23 | 64.90 | 93.88 |

Color and depth checksums matched within each segment. The candidate skipped about 284 boxes per frame at the gate and 32 at the reveal. Process user cycles fell by 10.7% in the gate sample and 0.2% at the reveal. These samples suggest that the benefit depends on the view and occluder coverage. Queries are limited to boxes whose bounds lie wholly within the frustum and fit the sample cap.

## Verification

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

The box test compares the color and depth planes directly at width 101 in shaded and wireframe views. It exercises a fully hidden box, a box crossing the near plane, and a second render after removing the occluder. It also checks that each skipped box removes exactly six face submissions and that depth writes match the control.

The paths produced byte-identical snapshots at 319 × 241 for TC-007 ticks 65, 720 and 1440 in shaded, depth and wireframe views. They also matched for a shaded TC-008 capture at tick 720 with a 64 × 64 maze, seed 271828 and 4,096 rotors. To reproduce, run both paths using `--size 319x241 --tick TICK --view VIEW --snapshot FILE` and compare with `cmp`. For TC-008 add `--mode TC-008 --maze-size 64 --seed 271828 --objects 4096`. The first Release validation run exposed a test camera that left the hidden box outside the intended setup. The corrected test fixes the camera at the origin with zero pitch.

Release passed 39/39, including SDL software smoke tests. Debug headless and ASan/UBSan headless each passed 33/33. Ninja recovered from truncated dependency log warnings while reopening the Release build directory. An additional sanitizer smoke run used `dre_chamber_bench --room labyrinth --mode TC-007 --box-occlusion --size 319x241 --tick 720 --frames 3 --warmup 0` with the same sanitizer environment.
