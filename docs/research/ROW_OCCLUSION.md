# GFX-013 · Conservative row-block occlusion

The hypothesis is that cheap screen-space depth bounds can reject enough Labyrinth overdraw to reduce full-redraw time. The control uses the [GFX-012 raster kernel](RASTER_SPANS.md) in its normal submission order. The candidate uses that same kernel and order, with one float depth floor per aligned 16-pixel block of a framebuffer row. Every full redraw clears the floors alongside reciprocal depth.

A covered span can raise a block floor only when it covers all 16 samples. Reciprocal depth is affine over the span, so the candidate takes the smaller block-end depth and rounds it conservatively. Later triangles use their largest vertex reciprocal depth as an upper bound. A span segment can skip interpolation when its upper bound is no larger than the stored floor. The original depth test keeps the first sample on a tie. The lower and upper bounds include outward padding for double arithmetic before rounding to float. Short spans use the regular loop. The benchmark exposes the candidate for full redraw, while projection-cache replays and backdrop fills use the control.

The screen-space depth test has prior art in hierarchical Z-buffering. The experiment uses a single level of row blocks and evaluates its bookkeeping cost on this CPU workload. [Greene, Kass and Miller, 1993](https://www.cs.princeton.edu/courses/archive/spr01/cs598b/papers/greene93.pdf)

## Reproduction

```sh
cmake -S . -B /tmp/dre-span-release -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DDRE_DISPLAY=ON -DDRE_CHAMBER_RASTER_CONTROL=OFF
cmake --build /tmp/dre-span-release -j 3
ctest --test-dir /tmp/dre-span-release --output-on-failure

mkdir -p /tmp/dre-gfx013-runs
run_case() {
  name=$1
  shift
  taskset -c 1 /tmp/dre-span-release/dre_chamber_bench --room labyrinth \
    --mode TC-007 --maze-size 16 --seed 12345 --size 640x480 --view shaded \
    --warmup 10 --frames 1820 "$@" > "/tmp/dre-gfx013-runs/$name.csv"
}
run_case control-1
run_case candidate-1 --row-occlusion
run_case candidate-2 --row-occlusion
run_case control-2
```

Timing covers clearing, geometry, rasterization and final material resolve. Setup, state sampling, output checksums and SDL presentation are outside the timed section. Each run warms up for ten frames before measuring ticks 0–1819. Median averages the two middle samples, and p95 and p99 use nearest rank. The `samples_occluded` counter counts covered samples skipped by the bound. It is a subset of `samples_covered`.

The machine is a Core i5 M 520 with two cores, four logical CPUs and 7.6 GiB RAM. Both paths used the same GCC 16.2.1 Release binary, compiled as C++20 with `-O3 -DNDEBUG` and `-ffp-contract=off` for the scene and renderer. Runs used logical CPU 1 with turbo enabled and the `schedutil` governor. The measurements use software work counters.

## Results

| Kernel | Run | Median, ms | p95, ms | p99, ms |
|---|---:|---:|---:|---:|
| GFX-012 | 1 | 37.80 | 59.32 | 81.49 |
| Row-block occlusion | 1 | 44.10 | 74.00 | 112.66 |
| GFX-012 | 2 | 30.84 | 41.91 | 50.65 |
| Row-block occlusion | 2 | 38.77 | 64.62 | 94.08 |

Both candidate runs skipped 440,601,794 of 2,207,080,896 covered samples (19.96%). All four runs matched in color checksum (`12602441519705390341`), reciprocal-depth checksum (`12877506019699006974`), and depth writes. The candidate added 76,800 bytes of row-block storage to the 2,737,424-byte control payload. [Raw measurements](results/GFX-013-M520.csv)

Wall times varied substantially across repetitions. The candidate was slower in both pairs, with p95 rising 25% and 54%. The extra bookkeeping outweighed the saved depth calculations in this comparison. This result covers one block width and the original submission order. Floors certify whole spans from individual triangles, which misses coverage accumulated across partial spans. The GFX-012 kernel remains the default and row occlusion remains opt-in. The 16.67 ms headless target remains open. Hardware performance counters and interactive frame intervals remain unmeasured for this workload.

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

The occlusion test compares the full color and depth planes directly across competing surfaces, including equal-depth ties, width 101, shaded and wireframe output, and a second redraw with the occluding surfaces removed. It also checks that samples are skipped and that reported depth writes match the control. The existing frozen captures and SDL software smoke tests run in the Release suite.

Release passed 38/38, and Debug headless and ASan/UBSan headless each passed 32/32. ASan/UBSan ran with leak detection disabled. Ninja recovered from truncated dependency log warnings when reopening the Release build directories. The legacy `DRE_CHAMBER_RASTER_CONTROL=ON` build rendered a Labyrinth smoke frame and rejected `--row-occlusion` with a diagnostic.

At 319 × 241, the control and candidate produced byte-identical shaded, depth and wireframe PPMs at ticks 65, 720 and 1440. Use the same Labyrinth scenario and seed as the timed run with `--size 319x241 --tick TICK --view VIEW --snapshot FILE`, then compare the outputs with `cmp`.
