# World Laboratory reference measurements on the Core i5 M 520

TC-01 v2 and TC-02 v1 establish CPU full-redraw controls for temporal reuse and visibility studies. The Labyrinth scaling hypothesis is that increasing the grid size raises total geometry submission substantially while the clipped workload from the entrance grows more slowly. The reference uses conventional backface and frustum rejection and a reciprocal-depth buffer. The comparison varies the workload size with the same renderer, resolution, seed and initial section of the scripted route.

The machine has an Intel Core i5 M 520 at 2.40 GHz, two cores, four logical CPUs, 3 MiB shared L3 and 7.6 GiB RAM. Release used GCC 16.2.1, C++20, `-O3 -DNDEBUG`, and `-ffp-contract=off` for the scene and reference renderer. Runs used logical CPU 1 with turbo enabled. The CSV reports elapsed render time and software counters.

## Reproduce

```sh
cmake -S . -B /tmp/dre-gfx011-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build /tmp/dre-gfx011-release -j 4
ctest --test-dir /tmp/dre-gfx011-release --output-on-failure

cmake -S . -B /tmp/dre-gfx011-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DDRE_DISPLAY=OFF
cmake --build /tmp/dre-gfx011-debug -j 2
ctest --test-dir /tmp/dre-gfx011-debug --output-on-failure

cmake -S . -B /tmp/dre-gfx011-san -G Ninja -DCMAKE_BUILD_TYPE=Debug -DDRE_DISPLAY=OFF \
  '-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie' \
  -DCMAKE_EXE_LINKER_FLAGS=-no-pie
cmake --build /tmp/dre-gfx011-san -j 2
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 ctest --test-dir /tmp/dre-gfx011-san --output-on-failure

bench=/tmp/dre-gfx011-release/dre_chamber_bench
out=/tmp/dre-world-runs
mkdir -p "$out"
run_case() {
    name=$1
    shift
    taskset -c 1 "$bench" --seed 12345 --size 640x480 --warmup 10 "$@" > "$out/$name-$run.csv"
}
for run in 1 2; do
    run_case throne --room throne --mode TC-007 --tick 137 --frames 60
    run_case central --room labyrinth --mode TC-001 --frames 60
    run_case gate --room labyrinth --mode TC-004 --frames 300
    for size in 8 16 32 64; do
        run_case "approach-$size" --room labyrinth --mode TC-007 --maze-size "$size" --tick 65 --frames 60
    done
    run_case reveal --room labyrinth --mode TC-007 --tick 700 --frames 90
    taskset -c 1 "$bench" --room labyrinth --mode TC-008 --maze-size 64 --maze-spacing 8 --maze-height 6 \
        --objects 4096 --seed 12345 --size 1366x768 --warmup 10 --tick 125 --frames 45 > "$out/target-stress-$run.csv"
done
```

Each run uses the same first measured tick regardless of warmup. The gate case covers a full opening and closing cycle. The approach cases include the gate crossing, and the reveal case begins 20 ticks before the route reaches the chamber turn. Generation, state sampling, checksum generation and presentation are outside the timed render. The median averages the middle observations for even counts. p95 and p99 are nearest rank. Memory describes scene and framebuffer payload and excludes process, window and allocator overhead.

The isolated Release build passed 37/37 tests, including the SDL dummy software window and start menu tests. Debug headless and ASan/UBSan headless each passed 31/31. The sanitizer invocation removes the inherited preload and disables leak detection. The tests cover all maze sizes for deterministic connectivity, compare the 8 × 8 topology against walking collision, and check gate traversal. For the renderer, they byte-compare all four frozen captures and compare a textured, moving gate through full, cached and backdrop redraw in color and reciprocal depth. An earlier checkout-local Release build reported Ninja dependency-log recovery and failed four tests. Validation and measurement used the isolated build above.

## Measured geometry

One full run of the [standard 60 FPS workload](WORLD_LAB.md#reference-and-measurement), pinned to logical CPU 1 with `taskset -c 1`, measured **40.16 ms median, 56.58 ms p95 and 66.70 ms p99** across 1,820 frames. The p95 is 3.4× the 60 FPS frame budget before simulation and presentation. Scene and renderer payload was 2,737,400 bytes, and the frame sequence checksum was `12602441519705390341`.

The [raw CSV](world/M520.csv) contains both repetitions. Each pair matched in sequence checksum, geometry, raster work and payload. Timing values below are in repetition order.

| Workload | Source faces | Mean faces after clip | Median, ms | p95, ms | p99, ms |
|---|---:|---:|---:|---:|---:|
| Throne Room v2 | 4,026 | 1,317 | 20.0 / 19.4 | 23.1 / 23.0 | 25.1 / 28.9 |
| Central chamber | 6,272 | 780 | 33.5 / 31.7 | 36.4 / 35.4 | 38.6 / 41.1 |
| Gate cycle | 6,272 | 2,674 | 54.9 / 52.0 | 62.0 / 61.6 | 66.0 / 72.5 |
| Approach, 8 × 8 | 2,810 | 871 | 48.4 / 45.9 | 52.5 / 51.2 | 59.3 / 57.7 |
| Approach, 16 × 16 | 6,272 | 2,621 | 54.0 / 50.9 | 61.0 / 60.2 | 62.6 / 63.0 |
| Approach, 32 × 32 | 18,596 | 8,410 | 65.2 / 59.0 | 75.2 / 64.1 | 77.6 / 71.9 |
| Approach, 64 × 64 | 64,736 | 30,332 | 104.8 / 93.6 | 115.7 / 106.1 | 117.2 / 109.7 |
| Chamber reveal | 6,272 | 846 | 44.0 / 40.8 | 64.3 / 56.6 | 70.8 / 62.2 |
| 1366 × 768 stress | 89,276 | 42,595 | 243.8 / 218.7 | 255.7 / 230.2 | 270.7 / 244.3 |

From the 8 × 8 to the 64 × 64 approach case, source geometry grew 23×, from 2,810 to 64,736 faces. An average frame after backface and frustum rejection grew about 35×, from 871 to 30,332 faces. The clipping workload grew faster than source geometry in this sequence. The far plane grows with maze size, and faces behind corridor walls can still pass the frustum test. The result establishes a baseline for testing spatial selection and occlusion at matched camera settings.

The target stress case at 1366 × 768 used 12,855,032 bytes of scene and renderer payload with a 64 × 64 maze and 4,096 rotors. It changes several workload dimensions together and serves as a stress workload. Validation on a physical 4 GB system remains open.
